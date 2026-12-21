"""Real loopback HTTP, per-request state and SQLite checks using temporary ports."""

from concurrent.futures import ThreadPoolExecutor
from contextlib import contextmanager
from pathlib import Path
import json
import re
import subprocess
import tempfile
import unittest
import urllib.error
import urllib.request

ROOT = Path(__file__).resolve().parents[1]
EXE = str(ROOT / "caiman")


def request(base, path, method="GET", data=None):
    if data is not None and not isinstance(data, bytes):
        data = json.dumps(data).encode()
    req = urllib.request.Request(
        base + path, data=data, method=method, headers={"Content-Type": "application/json"}
    )
    try:
        res = urllib.request.build_opener(urllib.request.ProxyHandler({})).open(req, timeout=8)
    except urllib.error.HTTPError as e:
        res = e
    with res:
        body = res.read()
        return res.status, json.loads(body) if body else None


class Http(unittest.TestCase):
    @contextmanager
    def server(self, *args):
        with subprocess.Popen(
            [EXE, *args], cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True
        ) as proc:
            try:
                banner = proc.stderr.readline()
                match = re.search("http://127.0.0.1:[0-9]+", banner)
                self.assertIsNotNone(match, banner)
                yield match[0]
            finally:
                if proc.poll() is None:
                    proc.terminate()
                    try:
                        proc.wait(timeout=5)
                    except subprocess.TimeoutExpired:
                        proc.kill()
                out, err = proc.communicate(timeout=5)
                self.assertEqual(proc.returncode, 0, (out, err))

    def test_concurrent(self):
        with self.server("examples/api.cai", "0") as base:

            def send(i):
                data = [{"price": i, "qty": 2, "paid": True}, {"price": 99, "qty": 1, "paid": False}]
                self.assertEqual(
                    request(base, "/summary", "POST", data),
                    (200, {"total": i * 2, "orders": 2, "paid": 1}),
                )
                self.assertEqual(
                    request(base, f"/hello/name{i}?greeting=CLI{i}"),
                    (200, {"message": f"CLI{i}, name{i}!"}),
                )

            with ThreadPoolExecutor(max_workers=12) as pool:
                list(pool.map(send, range(150)))
            res = subprocess.run(
                [EXE, "examples/client.cai", base],
                cwd=ROOT,
                text=True,
                capture_output=True,
                timeout=10,
                check=True,
            )
            self.assertEqual(json.loads(res.stdout), dict(orders=3, paid=2, total=8000))
            self.assertEqual(request(base, "/summary", "POST", b"{")[0], 400)
            self.assertEqual(request(base, "/summary", "GET")[0], 405)
            self.assertEqual(request(base, "/absent")[0], 404)

    def test_persistent_storage(self):
        with tempfile.TemporaryDirectory() as tmp:
            args = ["examples/notes_api.cai", str(Path(tmp) / "notes.db"), "0"]
            note = {"id": 1, "text": "따옴표 '와 한글"}
            with self.server(*args) as base:
                self.assertEqual(request(base, "/notes"), (200, []))
                self.assertEqual(request(base, "/notes", "POST", {})[0], 400)
                self.assertEqual(request(base, "/notes", "POST", {"text": note["text"]}), (201, note))
                self.assertEqual(request(base, "/notes/1"), (200, note))
            with self.server(*args) as base:
                self.assertEqual(request(base, "/notes"), (200, [note]))
                self.assertEqual(request(base, "/notes/1", "DELETE"), (204, None))
                self.assertEqual(request(base, "/notes/1")[0], 404)

    def test_async_and_isolation(self):
        with tempfile.TemporaryDirectory() as tmp:
            script = Path(tmp) / "async.cai"
            script.write_text("""
import asyncio
seen=[]
async GET "/item/:id" {
    seen.push(req.params.id)
    await asyncio.sleep(0.001)
    return seen
}
GET "/item/fixed" {return {constant: true}}
listen(0)
""")
            with self.server(str(script)) as base:
                self.assertEqual(request(base, "/item/1"), (200, ["1"]))
                self.assertEqual(request(base, "/item/2"), (200, ["2"]))
                self.assertEqual(request(base, "/item/fixed"), (200, {"constant": True}))
