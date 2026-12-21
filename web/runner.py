"""In-memory host for the standalone HTML. Runs inside a dedicated web worker."""

import io
import json
import os
import sys
import inspect
import types
import js

from caiman_lang.runtime import Runtime
from caiman_lang.compiler import Project
from caiman_lang.lex import Diagnostic
from caiman_lang.routes import Routes
from caiman_lang.values import message


class InputNeeded(BaseException):
    """Fallback on browsers without stack switching."""


class Limit(BaseException):
    pass


class Console(io.TextIOBase):
    def __init__(self, options, answers, allow_sync):
        self.options = options
        self.answers = answers
        self.sync = allow_sync
        self.pos = 0
        self.count = 0
        self.out = []

    def write(self, text):
        if self.pos < len(self.answers):
            return len(text)
        self.count += len(text.encode("utf-8"))
        if self.count > 256 * 1024:
            raise Limit("브라우저 출력 한도는 256 KiB예요.")
        self.out.append(text)
        if len(self.out) > 512:
            self.flush()
        return len(text)

    def flush(self):
        if self.out:
            js.caimanWrite("".join(self.out))
            self.out.clear()

    def input(self, prompt=""):
        self.write(str(prompt))
        self.flush()
        if self.pos < len(self.answers):
            result = self.answers[self.pos]
            self.pos += 1
            return result
        if self.sync:
            from pyodide.ffi import run_sync

            return run_sync(js.caimanRead())
        raise InputNeeded()

    def bind(self, rt, env, unit, ns):
        def unavailable(*a, **kw):
            raise ValueError("실제 네트워크 요청은 VS Code 또는 터미널에서 실행하세요.")

        def listen(port, **kw):
            rt.routes = Routes(unit, ns)

        env.update(
            {
                "input": self.input,
                "env": lambda key, default=None: default,
                "_c_listen": listen,
                "http": types.SimpleNamespace(get=unavailable, post=unavailable, request=unavailable),
            }
        )


def event(kind, text="", line=0, column=0):
    js.caimanEvent(kind, str(text), line, column)


def trace(frame, ev, arg):
    if ev == "line":
        global budget
        budget -= 1
        if budget <= 0:
            raise Limit("브라우저 실행 한도에 도달했어요. 반복 조건을 확인하세요.")
    return trace


async def run_preview(rt, options):
    if rt.routes:
        res = await rt.routes.preview(
            options["method"],
            options["target"],
            options["body"].encode(),
            {"content-type": "application/json"},
        )
        code, headers, body = res.result()
        print("HTTP", code)
        if options["method"] != "HEAD":
            print(body.decode("utf-8", errors="replace"))


async def run_caiman(source, filename, config, answers, sync):
    global budget
    budget = 300000
    options = json.loads(config)
    console = Console(options, json.loads(answers), sync)
    rt = None
    code = 0
    try:
        sys.stdout = sys.stderr = console
        sys.stdin = io.StringIO(options["stdin"])
        proj = Project().build(filename, source)
        rt = Runtime(proj, options["args"], web=console)
        sys.settrace(trace)
        result = rt.start(types.ModuleType("__main__"))
        if inspect.isawaitable(result):
            await result
        await run_preview(rt, options)
    except InputNeeded:
        return "need"
    except SystemExit as e:
        code = e.code or 0
    except BaseException as e:
        sys.settrace(None)
        console.flush()
        if isinstance(e, Diagnostic):
            d = e
        elif rt:
            d = rt.diagnostic(e)
        else:
            event("error", message(e))
            return "end"
        here = os.path.abspath(filename) == d.data["File"]
        event("error", str(d), d.data["Line"] if here else 0, d.data["Column"] if here else 0)
        return "end"
    finally:
        sys.settrace(None)
        console.flush()
    event("done", code)
    return "end"
