"""Bundle a network-independent Pyodide distribution and the Caiman front end."""

from pathlib import Path
import base64
import json
import os
import sys

root = Path(__file__).resolve().parents[1]
web = root / "web"
lang = root / "caiman_lang"
engine = Path(os.environ.get("PYODIDE_DIR", root / "node_modules/pyodide"))
assert json.loads((engine / "package.json").read_text())["version"] == "314.0.8"


def data(path):
    return base64.b64encode((engine / path).read_bytes()).decode()


def encoded(obj):
    return json.dumps(obj, ensure_ascii=False, separators=(",", ":")).replace("<", r"\u003c")


examples = {
    p.name: p.read_text() for p in (root / "examples").glob("*") if p.suffix in (".json", ".cai")
}
sources = {
    p.name: p.read_text()
    for p in [
        web / "runner.py",
        *(
            lang / (name + ".py")
            for name in (
                "__init__",
                "lex",
                "blocks",
                "parser",
                "flow",
                "expressions",
                "compiler",
                "values",
                "routes",
                "runtime",
            )
        ),
    ]
}
assets = dict(
    wasm=data("pyodide.asm.wasm"),
    module=data("pyodide.asm.mjs"),
    api=data("pyodide.mjs"),
    stdlib=data("python_stdlib.zip"),
)
licenses = {p.name: p.read_text() for p in (root / "licenses").glob("*.txt")}
licenses["CAIMAN.txt"] = (root / "LICENSE").read_text()
parts = dict(
    VERSION="2.2.0",
    APP=(web / "editor.js").read_text(),
    WORKER=(web / "worker.js").read_text(),
    STYLE=(web / "style.css").read_text(),
    ASSETS=encoded(assets),
    EXAMPLES=encoded(examples),
    SOURCES=encoded(sources),
    LOCK=(engine / "pyodide-lock.json").read_text().replace("<", r"\u003c"),
    LICENSE=encoded(licenses),
)
page = (web / "index.html").read_text()
for k, v in parts.items():
    assert f"@@{k}@@" in page
    assert "</script" not in v.lower()
    page = page.replace(f"@@{k}@@", v)
dest = Path(sys.argv[1] if len(sys.argv) > 1 else root / "Caiman.html")
dest.write_text(page)
print(dest, len(page.encode("utf8")))
