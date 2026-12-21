#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
python3 scripts/build.py
mkdir -p vscode/bin
cp caiman caiman.pyz vscode/bin/
cp AI.md vscode/AI.md
cp LICENSE vscode/LICENSE.txt
cd vscode
node --check extension.js
node --check terminal.js
node --check ai.js
: "${VSCE:=vsce}"
"$VSCE" package --no-dependencies --out ../Caiman-2.2.0.vsix
python3 - <<'PYTHON'
from pathlib import Path
import json
from zipfile import ZipFile
pkg = json.loads(Path("package.json").read_text())
with ZipFile(f"../Caiman-{pkg['version']}.vsix") as archive:
    for filename in pkg["files"]:
        if archive.read("extension/" + filename) != Path(filename).read_bytes():
            raise RuntimeError("VSIX source mismatch: " + filename)
print("Verified bundled runner, extension and syntax reference.")
PYTHON
