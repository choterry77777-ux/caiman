"""Run all examples from the release manual in a clean workspace. Use Python 3.14+."""

from contextlib import contextmanager
import os
from pathlib import Path
import re
import subprocess
import tempfile
import urllib.request
import json
import sys

ROOT = Path(__file__).resolve().parents[1]
EXE = str(ROOT / "caiman")
guide = ROOT / (sys.argv[1] if len(sys.argv) > 1 else "GUIDE.en.md")
source = guide.read_text()
blocks = re.findall(r"~~~caiman\n(.*?)\n~~~", source, re.S)
links = re.findall(r"\]\(([^):#]+)\)", re.sub(r"~~~.*?~~~|`[^`]*`", "", source, flags=re.S))


@contextmanager
def server(file):
    with subprocess.Popen(
        [EXE, str(file)], cwd=file.parent, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True
    ) as p:
        try:
            banner = p.stderr.readline()
            result = re.search(r"http://127\.0\.0\.1:[0-9]+", banner)
            assert result, banner
            yield result[0]
        finally:
            p.terminate()
            try:
                p.wait(timeout=5)
            except subprocess.TimeoutExpired:
                p.kill()
            p.communicate(timeout=3)


def run(exe, *args, data=""):
    r = subprocess.run(
        [exe, *args], cwd=scratch, text=True, capture_output=True, input=data, timeout=15
    )
    if r.returncode or ("실행 오류" in r.stderr):
        raise RuntimeError(str(args) + "\n" + r.stderr[:650])
    return r.stdout, r.stderr


with tempfile.TemporaryDirectory(prefix="caiman-guide-") as td:
    scratch = Path(td)
    for n, code in enumerate(blocks):
        if "subtotal(price, qty) =" in code:
            (scratch / "prices.cai").write_text(code)
    for n, code in enumerate(blocks):
        file = scratch / f"guide-{n}.cai"
        file.write_text(code + "\n")
        run(EXE, "check", file)
        if "listen(8080" in code:
            file.write_text(code.replace("listen(8080", "listen(0"))
            with server(file) as url:
                if '"/status"' in code:
                    with urllib.request.urlopen(url + "/status", timeout=4) as res:
                        assert json.load(res) == {"ok": True}
                else:
                    client = scratch / "client.cai"
                    client.write_text(blocks[n + 1].replace("http://127.0.0.1:8080", url))
                    out, err = run(EXE, client)
                    assert "200 42" in out and "200 true" in out and not err, (out, err)
        elif "http.get(base +" in code:
            continue
        elif "test_amount():" in code:
            run(EXE, "test", file)
        else:
            data = (
                "민수\n3\n" if "이름을 입력" in code or "Name? " in code else "3\n" if "input(" in code else "하나 둘 셋\n"
            )
            out, err = run(EXE, file, data=data)
            assert not err, (file, err)
            print(n, out.strip().replace("\n", " / ")[:100])
    if py := re.search(r"~~~python\n(.*?)\n~~~", source, re.S):
        script = scratch / "host.py"
        script.write_text(py[1].replace("Path(__file__).resolve().parent", f"Path({str(ROOT)!r})"))
        env = {**os.environ, "PYTHONDONTWRITEBYTECODE": "1"}
        check = subprocess.run(
            [sys.executable, "-I", "-B", str(script)],
            cwd=scratch,
            text=True,
            capture_output=True,
            env=env,
            timeout=12,
        )
        assert check.stdout.strip() == "5000", (check.stdout, check.stderr)

for link in links:
    assert (ROOT / link).exists(), link
print(f"PASS {guide.name}: {len(blocks)} Caiman blocks, Python host, {len(links)} links.")
