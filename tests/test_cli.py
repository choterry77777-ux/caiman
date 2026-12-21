"""Test the actual bundled command in a directory with spaces and Korean characters."""

import json
from pathlib import Path
import subprocess
import sys
import tempfile
import time
import unittest

ROOT = Path(__file__).resolve().parents[1]
EXE = str(ROOT / "caiman")


class Cli(unittest.TestCase):
    def setUp(self):
        self.work = tempfile.TemporaryDirectory(prefix="카이만 테스트 ")
        self.addCleanup(self.work.cleanup)
        self.cwd = Path(self.work.name)
        self.main = self.cwd / "기본 프로그램.cai"

    def run_cli(self, *argv, stdin="", rc=0):
        run = subprocess.run(
            [EXE, *argv], cwd=self.cwd, input=stdin, text=True, capture_output=True, timeout=20
        )
        self.assertEqual(run.returncode, rc, (run.stdout, run.stderr))
        return run

    def test_basics(self):
        self.assertEqual(self.run_cli("--version").stdout.strip(), "Caiman 2.2.0")
        self.assertEqual(self.run_cli("-", stdin="print(4*7)").stdout, "28\n")
        self.assertEqual(self.run_cli("-e", "print(args[0])", "hello world").stdout, "hello world\n")
        self.assertEqual(self.run_cli("-e", 'warn("오류");exit(17)', rc=17).stderr, "오류\n")
        res = self.run_cli("-i", stdin="a=14\nfunction add(x){\nreturn x+1\n}\nadd(a)\n:quit\n")
        self.assertIn("15\n", res.stdout)
        self.assertFalse(res.stderr)
        res = subprocess.run(
            [sys.executable, "-B", "-I", ROOT / "caiman.pyz", "-e", "print(6**2)"],
            text=True,
            capture_output=True,
            cwd=self.cwd,
            timeout=10,
            check=True,
        )
        self.assertEqual(res.stdout, "36\n")

    def test_check_never_executes(self):
        (self.cwd / "library.cai").write_text(
            'fs.write("side-effect","oops")\nfunction hello(n){return n}'
        )
        (self.cwd / "trap.py").write_text('open("side-effect","w").close()')
        txt = 'import trap\nimport "library.cai"\nprint(hello(1))\n'
        self.main.write_text(txt)
        self.run_cli("check", self.main)
        raw = self.run_cli("check", "--stdin", self.main, stdin=txt).stdout
        data = json.loads(raw)
        self.assertIsNone(data["Problem"])
        self.assertTrue(data["Symbols"])
        raw = self.run_cli(
            "check", "--stdin", self.main, stdin=txt.replace("hello(1)", "hello()")
        ).stdout
        self.assertEqual(json.loads(raw)["Problem"]["Line"], 3)
        self.assertFalse((self.cwd / "side-effect").exists())

    def test_runtime_error(self):
        self.main.write_text("function divide(n){\n    return 1 / n\n}\nprint(divide(0))")
        res = self.run_cli(self.main, rc=1)
        self.assertIn("0으로 나눌 수 없어요.", res.stderr)
        self.assertIn("return 1 / n", res.stderr)
        self.assertIn(self.main.name, res.stderr)
        self.assertNotIn("Traceback", res.stderr)

    def test_format(self):
        self.main.write_bytes("x=42\r\nprint(x)\r\n".encode())
        self.run_cli("fmt", "--check", self.main, rc=1)
        self.run_cli("fmt", "--write", self.main)
        self.assertEqual(self.main.read_bytes(), b"x = 42\r\nprint(x)\r\n")
        self.run_cli("fmt", "--check", self.main)

    def test_discovery(self):
        res = self.run_cli("test", ROOT / "examples")
        self.assertIn("Ran 20 tests", res.stderr)
        self.assertIn("test_hundred_cycles", res.stderr)
        file = self.cwd / "test_error.cai"
        file.write_text('function test_false(){assert false, "실패 메시지"}')
        self.assertIn("실패 메시지", self.run_cli("test", self.cwd, rc=1).stderr)

    def test_processes(self):
        self.assertEqual(self.run_cli(ROOT / "examples/processes.cai").stdout, "[1, 4, 9, 16]\n")

    def test_watch_module(self):
        module = self.cwd / "mod.cai"
        flag = self.cwd / "result.txt"
        self.main.write_text('import "mod.cai"\nfs.write("result.txt",string(value))')
        module.write_text("value=10")
        with subprocess.Popen(
            [EXE, "watch", self.main],
            cwd=self.cwd,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
        ) as proc:

            def wait_for(n):
                deadline = time.monotonic() + 7
                while time.monotonic() < deadline:
                    if flag.is_file() and flag.read_text() == str(n):
                        return
                    time.sleep(0.05)
                self.fail("watch did not notice module change")

            try:
                wait_for(10)
                module.write_text("value=12")
                wait_for(12)
            finally:
                proc.terminate()
                try:
                    proc.wait(timeout=6)
                except subprocess.TimeoutExpired:
                    proc.kill()
                out, err = proc.communicate(timeout=3)
            self.assertEqual(proc.returncode, 0, (out, err))

    def test_mixed_package(self):
        pkg = self.cwd / "myapp"
        pkg.mkdir()
        (pkg / "__init__.cai").write_text("from .maths import square")
        (pkg / "__main__.cai").write_text("from . import square\nprint(square(int(args[0])))")
        (pkg / "maths.cai").write_text("function square(n) {return n**2}")
        (self.cwd / "worker.py").write_text("from myapp import square\nprint(square(12))")
        self.assertEqual(self.run_cli("-m", "myapp", "7").stdout, "49\n")
        self.assertEqual(self.run_cli("-m", "worker").stdout, "144\n")
        self.assertEqual(self.run_cli("-e", "import myapp;print(myapp.square(5))").stdout, "25\n")
        (pkg / "maths.py").write_text("def square(n): return 123")
        self.assertEqual(self.run_cli("-m", "myapp", "8").stdout, "123\n")

    def test_examples_and_csv_flags(self):
        examples = ROOT / "examples"
        report = self.run_cli(examples / "sales.cai", "--min", "2000", "--json")
        self.assertEqual(json.loads(report.stdout), {"노트": 5000, "볼펜": 3200})
        self.assertIn("--min", self.run_cli(examples / "sales.cai", "--help").stdout)
        self.assertEqual(self.run_cli(examples / "bridge.cai").stdout, "세금 포함 7,700원\n")
        self.assertIn("3400", self.run_cli(examples / "typing.cai").stdout)
        self.run_cli("fmt", "--check", *sorted(examples.rglob("*.cai")))
