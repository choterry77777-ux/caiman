"""Small stdio debug adapter for .cai code. Breakpoint coordinates are Caiman lines."""

from __future__ import annotations

import ast
import io
import json
import os
import queue
import sys
import threading
import types

from .compiler import Project
from .runtime import Runtime
from .values import kind, string, environment


class Stream(io.TextIOBase):
    def __init__(self, adapter, channel):
        self.adapter = adapter
        self.channel = channel

    @property
    def encoding(self):
        return "utf-8"

    def write(self, text):
        if text:
            self.adapter.event("output", category=self.channel, output=text)
        return len(text)

    def readline(self, size=-1):
        self.adapter.input_waiting = True
        self.adapter.event(
            "output",
            category="console",
            output="\n[카이만] 디버그 콘솔에 입력한 뒤 Enter를 누르세요.\n",
        )
        answer = self.adapter.answers.get()
        self.adapter.input_waiting = False
        return answer + "\n"


class Adapter:
    def __init__(self):
        self.sequence = 0
        self.io_lock = threading.Lock()
        self.protocol = os.fdopen(os.dup(sys.stdout.fileno()), "wb", buffering=0)
        self.reader = os.fdopen(os.dup(sys.stdin.fileno()), "rb")
        self.args = {}
        self.start = threading.Event()
        self.resume = threading.Event()
        self.files = set()
        self.stops = {}
        self.frames = []
        self.objects = {}
        self.mode = "continue"
        self.depth = 0
        self.input_waiting = False
        self.answers = queue.Queue()
        self.hidden = set(environment([])) | {"http", "response"}
        self.finished = False
        self.exceptions = False

    def send(self, **packet):
        with self.io_lock:
            self.sequence += 1
            packet["seq"] = self.sequence
            data = json.dumps(packet, ensure_ascii=True, separators=(",", ":")).encode()
            block = memoryview(f"Content-Length: {len(data)}\r\n\r\n".encode() + data)
            while block:
                block = block[self.protocol.write(block) :]

    def event(self, what, **args):
        self.send(type="event", event=what, body=args)

    def reply(self, q, body=None, error=None):
        self.send(
            type="response",
            request_seq=q["seq"],
            command=q["command"],
            success=not error,
            body=body or {},
            **({"message": str(error)} if error else {}),
        )

    def read(self):
        while True:
            n = None
            while True:
                line = self.reader.readline()
                if not line:
                    return
                if not line.strip():
                    break
                k, _, v = line.partition(b":")
                if k.lower() == b"content-length":
                    n = int(v)
            if n is None or n < 1 or n > 8 * 1024 * 1024:
                return
            packet = json.loads(self.reader.read(n))
            if packet.get("type") != "request":
                continue
            try:
                self.handle(packet)
            except Exception as e:
                self.reply(packet, error=str(e) or type(e).__name__)

    def requests(self):
        try:
            self.read()
        finally:
            os._exit(0)

    def collect(self, frame):
        frames = []
        while frame:
            if frame.f_code.co_filename in self.files:
                frames.append(frame)
            frame = frame.f_back
        return frames

    def trace(self, frame, event, arg):
        path = frame.f_code.co_filename
        if path not in self.files:
            return None
        why = None
        if (
            event == "exception"
            and self.exceptions
            and not issubclass(arg[0], (StopIteration, StopAsyncIteration, GeneratorExit))
        ):
            why = "exception"
        if event == "line":
            if frame.f_lineno in self.stops.get(path, set()):
                why = "breakpoint"
            elif self.mode in ("entry", "pause"):
                why = self.mode
            elif self.mode == "stepIn":
                why = "step"
            elif self.mode in ("next", "stepOut") and len(self.collect(frame)) <= self.depth:
                why = "step"
        if why:
            self.frames = self.collect(frame)
            self.objects.clear()
            self.mode = "continue"
            self.resume.clear()
            data = dict(reason=why, threadId=1, allThreadsStopped=True)
            if why == "exception":
                data["text"] = str(arg[1])
            self.event("stopped", **data)
            self.resume.wait()
        return self.trace

    def ref(self, obj):
        r = len(self.objects) + 1
        self.objects[r] = obj
        return r

    def variable(self, k, obj):
        try:
            text = (
                string(obj) if type(obj) in (bool, int, float, str, complex, type(None)) else repr(obj)
            )
            if type(obj) is str:
                text = json.dumps(obj, ensure_ascii=False)
            if len(text) > 600:
                text = text[:597] + "..."
        except Exception:
            text = "<" + type(obj).__name__ + ">"
        ref = 0
        if type(obj) in (dict, tuple, list, set, frozenset) and obj:
            ref = self.ref(obj)
        elif not isinstance(obj, (type, types.ModuleType, types.FunctionType)) and hasattr(
            obj, "__dict__"
        ):
            ref = self.ref(vars(obj))
        return dict(name=str(k), value=text, type=kind(obj), variablesReference=ref)

    def visible(self, values):
        return {
            k: v
            for k, v in values.items()
            if not k.startswith(("_c_", "__")) and k not in self.hidden - {"args"}
        }

    def lookup(self, node, frame):
        if isinstance(node, ast.Name):
            if node.id in frame.f_locals:
                return frame.f_locals[node.id]
            return frame.f_globals[node.id]
        if isinstance(node, ast.Attribute):
            obj = self.lookup(node.value, frame)
            if node.attr == "length" and isinstance(obj, (list, tuple, str)):
                return len(obj)
            return (obj if isinstance(obj, dict) else vars(obj))[node.attr]
        if isinstance(node, ast.Subscript):
            return self.lookup(node.value, frame)[ast.literal_eval(node.slice)]
        raise ValueError("변수 이름, 필드 또는 인덱스를 확인할 수 있어요.")

    def handle(self, q):
        op = q["command"]
        args = q.get("arguments") or {}
        if op == "initialize":
            self.reply(
                q,
                dict(
                    supportsConfigurationDoneRequest=True,
                    supportsTerminateRequest=True,
                    supportsEvaluateForHovers=True,
                    supportsDelayedStackTraceLoading=False,
                    exceptionBreakpointFilters=[
                        dict(filter="raised", label="실행 오류가 발생하면 중지", default=False)
                    ],
                ),
            )
            return
        if op == "launch":
            self.args = args
            self.mode = "entry" if args.get("stopOnEntry") else "continue"
            self.reply(q)
            self.event("initialized")
            return
        if op == "setBreakpoints":
            path = os.path.abspath(args["source"]["path"])
            lines = [b["line"] for b in args.get("breakpoints", [])]
            self.stops[path] = set(lines)
            return self.reply(q, dict(breakpoints=[dict(verified=True, line=n) for n in lines]))
        if op == "setExceptionBreakpoints":
            self.exceptions = "raised" in args.get("filters", [])
        if op == "configurationDone":
            self.reply(q)
            self.start.set()
            return
        if op == "threads":
            return self.reply(q, dict(threads=[dict(id=1, name="Caiman")]))
        if op == "stackTrace":
            frames = []
            for i, f in enumerate(self.frames):
                path = f.f_code.co_filename
                frames.append(
                    dict(
                        id=i + 1,
                        name=f.f_code.co_name,
                        source={"path": path, "name": os.path.basename(path)},
                        line=max(1, f.f_lineno or 1),
                        column=1,
                    )
                )
            return self.reply(q, dict(stackFrames=frames, totalFrames=len(frames)))
        if op == "scopes":
            f = self.frames[args["frameId"] - 1]
            data = [
                dict(
                    name="지역 변수",
                    variablesReference=self.ref(self.visible(f.f_locals)),
                    expensive=False,
                )
            ]
            if f.f_locals is not f.f_globals:
                data.append(
                    dict(
                        name="전역 변수",
                        variablesReference=self.ref(self.visible(f.f_globals)),
                        expensive=False,
                    )
                )
            return self.reply(q, dict(scopes=data))
        if op == "variables":
            obj = self.objects.get(args["variablesReference"], {})
            it = obj.items() if isinstance(obj, dict) else enumerate(obj)
            import itertools

            start = max(0, args.get("start", 0))
            count = max(0, args.get("count", 0) or 300)
            vals = [
                self.variable(k, v) for k, v in itertools.islice(it, start, start + min(1000, count))
            ]
            return self.reply(q, dict(variables=vals))
        if op == "evaluate":
            expr = args["expression"]
            if self.input_waiting and args.get("context") == "repl":
                self.answers.put(expr)
                return self.reply(q, dict(result=expr, variablesReference=0))
            if not self.frames:
                raise ValueError("중단점에서 변수 이름을 입력하세요.")
            f = self.frames[args.get("frameId", 1) - 1]
            v = self.variable(expr, self.lookup(ast.parse(expr.strip(), mode="eval").body, f))
            return self.reply(
                q, dict(result=v["value"], variablesReference=v["variablesReference"], type=v["type"])
            )
        if op in ("continue", "next", "stepIn", "stepOut"):
            self.mode = op
            self.depth = len(self.frames) - int(op == "stepOut")
            self.reply(q, dict(allThreadsContinued=True) if op == "continue" else {})
            self.frames = []
            self.objects = {}
            self.resume.set()
            return
        if op == "pause":
            self.mode = "pause"
        if op in ("disconnect", "terminate"):
            self.reply(q)
            if not self.finished:
                self.event("terminated")
            os._exit(0)
        self.reply(q)

    def run(self):
        threading.Thread(target=self.requests, daemon=True).start()
        self.start.wait()
        sys.stdout = Stream(self, "stdout")
        sys.stderr = Stream(self, "stderr")
        sys.stdin = Stream(self, "stdin")
        runtime = None
        rc = 0
        try:
            path = os.path.abspath(self.args["program"])
            os.chdir(self.args.get("cwd") or os.path.dirname(path))
            p = Project().build(path)
            self.files = set(p.units)
            runtime = Runtime(p, self.args.get("args") or [])
            sys.settrace(self.trace)
            runtime.run()
        except SystemExit as e:
            rc = e.code if isinstance(e.code, int) else 1
        except BaseException as e:
            rc = 1
            print(runtime.diagnostic(e) if runtime else e, file=sys.stderr)
        finally:
            sys.settrace(None)
            self.finished = True
            self.event("exited", exitCode=rc)
            self.event("terminated")
        return rc


def main():
    return Adapter().run()
