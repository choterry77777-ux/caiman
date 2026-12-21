"""Project-local package installation. Never target the system environment."""

from __future__ import annotations

import os
from pathlib import Path
import subprocess
import sys


def local_env(create=False):
    path = Path.cwd() / ".venv"
    interpreter = path / ("Scripts/python.exe" if os.name == "nt" else "bin/python")
    if not interpreter.exists() and create:
        if path.exists() or path.is_symlink():
            raise ValueError("기존 .venv가 올바른 환경이 아니에요. 빈 프로젝트 폴더를 사용하세요.")
        import venv

        print(f"Caiman · 프로젝트 환경 생성 {path}", file=sys.stderr, flush=True)
        venv.EnvBuilder(with_pip=True, symlinks=os.name != "nt").create(str(path))
    if not interpreter.is_file() or not (path / "pyvenv.cfg").is_file():
        raise ValueError("이 폴더에는 .venv가 없어요. 먼저 caiman venv를 실행해 주세요.")
    return str(interpreter)


def manage(action, argv):
    if action == "venv":
        if argv:
            raise ValueError("프로젝트 폴더에서 caiman venv를 실행하세요. .venv가 생성돼요.")
        print(local_env(True))
        return 0
    if action == "doctor":
        import importlib.util
        import platform
        from . import VERSION

        print("Caiman", VERSION)
        print("Python", platform.python_version(), sys.executable)
        print(
            "프로젝트 환경", str(Path(sys.prefix)) if sys.prefix != sys.base_prefix else "기본 Python"
        )
        for mod in ("pip", "sqlite3", "tkinter", "asyncio", "numpy", "pandas", "sklearn"):
            print(mod, "✓" if importlib.util.find_spec(mod) else "–")
        return 0
    subcommand = {
        "add": "install",
        "install": "install",
        "remove": "uninstall",
        "list": "list",
        "freeze": "freeze",
    }.get(action)
    if subcommand == "install" and not argv:
        if Path("requirements.txt").is_file():
            argv = ["-r", "requirements.txt"]
        else:
            raise ValueError(
                "caiman add 패키지이름 또는 caiman install -r requirements.txt로 설치하세요."
            )
    py = local_env(subcommand == "install" or (action == "pip" and argv[:1] == ["install"]))
    cmd = [py, "-I", "-B", "-m", "pip", "--disable-pip-version-check", "--require-virtualenv"]
    if subcommand:
        cmd.append(subcommand)
    return subprocess.call(cmd + argv)
