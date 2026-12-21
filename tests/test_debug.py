"""End-to-end DAP checks over stdio; no VS Code settings or user files involved."""

import json
from pathlib import Path
import queue
import subprocess
import tempfile
import threading
import unittest

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "caiman"


class DebugTests(unittest.TestCase):
    def test_steps(self):
        with tempfile.TemporaryDirectory() as tmp:
            program = Path(tmp) / "한글 테스트.cai"
            program.write_text(
                "function add(a, b) {\n    n = a + b\n    return n\n}\nprice = 2\nqty = 5\nresult = add(price, qty)\nprint(result)\n"
            )
            child = subprocess.Popen(
                [str(EXE), "debug-adapter", str(program)],
                stdin=subprocess.PIPE,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
            )
            replies = queue.Queue()

            def read():
                while line := child.stdout.readline():
                    size = int(line.split(b":")[1])
                    child.stdout.readline()
                    replies.put(json.loads(child.stdout.read(size)))

            reader = threading.Thread(target=read, daemon=True)
            reader.start()
            seq = 0

            def get():
                try:
                    return replies.get(timeout=7)
                except queue.Empty:
                    child.kill()
                    raise ValueError(child.stderr.read().decode())

            def send(cmd, **kw):
                nonlocal seq
                seq += 1
                body = json.dumps(dict(seq=seq, type="request", command=cmd, arguments=kw)).encode()
                child.stdin.write(f"Content-Length: {len(body)}\r\n\r\n".encode() + body)
                child.stdin.flush()
                result = get()
                self.assertTrue(result.get("success"), result)
                self.assertEqual(result["request_seq"], seq)
                return result["body"]

            try:
                send("initialize")
                send("launch", program=str(program), cwd=tmp)
                self.assertEqual(get()["event"], "initialized")
                send("setBreakpoints", source=dict(path=str(program)), breakpoints=[dict(line=7)])
                send("configurationDone")
                self.assertEqual(get()["body"]["reason"], "breakpoint")
                self.assertEqual(send("stackTrace")["stackFrames"][0]["line"], 7)
                ref = send("scopes", frameId=1)["scopes"][0]["variablesReference"]
                local = {
                    v["name"]: v["value"]
                    for v in send("variables", variablesReference=ref)["variables"]
                }
                self.assertEqual(local["price"], "2")
                self.assertEqual(send("evaluate", expression="qty")["result"], "5")
                send("stepIn")
                self.assertEqual(get()["event"], "stopped")
                self.assertEqual(send("stackTrace")["stackFrames"][0]["name"], "add")
                send("next")
                self.assertEqual(get()["event"], "stopped")
                self.assertEqual(send("evaluate", expression="n")["result"], "7")
                send("stepOut")
                self.assertEqual(get()["event"], "stopped")
                self.assertEqual(send("stackTrace")["stackFrames"][0]["line"], 8)
                send("continue")
                output = ""
                while (msg := get())["event"] != "terminated":
                    if msg["event"] == "output":
                        output += msg["body"]["output"]
                self.assertEqual(output, "7\n")
                self.assertEqual(child.wait(timeout=4), 0)
            finally:
                if child.poll() is None:
                    child.kill()
                    child.wait()
                reader.join(1)
                for stream in (child.stdin, child.stdout, child.stderr):
                    stream.close()


if __name__ == "__main__":
    unittest.main()
