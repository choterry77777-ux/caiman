"""Build a relocatable POSIX executable and a cross-platform .pyz from the same files."""

from zipfile import ZIP_DEFLATED, ZipInfo, ZipFile
from pathlib import Path
import io
import os

root = Path(__file__).resolve().parents[1]
out = io.BytesIO()


def add(z, key, data):
    i = ZipInfo(key, (2026, 1, 1, 0, 0, 0))
    i.compress_type = ZIP_DEFLATED
    z.writestr(i, data)


with ZipFile(out, "w") as z:
    add(z, "LICENSE", (root / "LICENSE").read_bytes())
    add(
        z,
        "__main__.py",
        """import sys
if sys.version_info < (3,11):
    raise SystemExit("Caiman에는 Python 3.11 이상이 필요해요.")
from caiman_lang.cli import main
raise SystemExit(main())
""",
    )
    for p in sorted((root / "caiman_lang").glob("*.py")):
        add(z, p.relative_to(root).as_posix(), p.read_bytes())
for name, header in (
    ("caiman", (root / "scripts/launch.sh").read_bytes()),
    ("caiman.pyz", b"#!/usr/bin/env python3\n"),
):
    tmp = root / ("." + name + ".tmp")
    tmp.write_bytes(header + out.getvalue())
    tmp.chmod(0o755)
    os.replace(tmp, root / name)
