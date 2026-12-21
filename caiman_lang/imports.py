"""Opt-in Caiman modules for Python tools and mixed-language projects."""

from __future__ import annotations

import importlib.machinery
import importlib.util
import inspect
import os
from pathlib import Path
import runpy
import sys

from .compiler import Project
from .runtime import Runtime


class ModuleLoader:
    def __init__(self, path):
        self.path = str(path)

    def create_module(self, spec):
        return None

    def exec_module(self, module):
        project = Project().build(self.path)
        unit = project.units[self.path]
        if unit.routes:
            raise ImportError("라우트와 listen()이 있는 파일은 메인 프로그램으로 실행하세요.")
        if unit.code.co_flags & inspect.CO_COROUTINE:
            raise ImportError("가져올 모듈의 최상위 await는 async function 안으로 옮겨 주세요.")
        rt = Runtime(project, sys.argv[1:])
        _, base = rt.execute(self.path, module, False)
        if "__all__" not in vars(module):
            module.__all__ = [
                k
                for k, v in vars(module).items()
                if not k.startswith("_") and (k not in base or base[k] is not v)
            ]

    def get_filename(self, fullname):
        return self.path

    def get_source(self, fullname):
        return Path(self.path).read_text(encoding="utf-8-sig")


class ModuleFinder:
    """Search only explicitly registered project directories. Python files take precedence."""

    def __init__(self, root):
        self.root = root

    def find_spec(self, fullname, path=None, target=None):
        part = fullname.rpartition(".")[-1]
        if not part.isidentifier():
            return None
        for folder in path if path is not None else (self.root,):
            try:
                parent = Path(folder).resolve()
                if not parent.is_relative_to(self.root):
                    continue
                package = parent / part / "__init__.cai"
                candidate = package if package.is_file() else parent / (part + ".cai")
                if not candidate.is_file():
                    continue
            except (OSError, RuntimeError, ValueError):
                continue
            other = importlib.machinery.PathFinder.find_spec(fullname, path)
            if other is not None and other.loader is not None:
                return None
            kw = {"submodule_search_locations": [str(candidate.parent)]} if candidate == package else {}
            return importlib.util.spec_from_file_location(
                fullname, candidate, loader=ModuleLoader(candidate), **kw
            )
        return None


def enable_imports(directory="."):
    """Enable 'import mymodule' for .cai files under a project root."""
    root = Path(directory).resolve()
    if str(root) not in sys.path:
        sys.path.insert(0, str(root))
    for finder in sys.meta_path:
        if isinstance(finder, ModuleFinder) and finder.root == root:
            return finder
    finder = ModuleFinder(root)
    standard = importlib.machinery.PathFinder
    slot = sys.meta_path.index(standard) if standard in sys.meta_path else len(sys.meta_path)
    sys.meta_path.insert(slot, finder)
    return finder


def run_module(argv):
    """Run a Caiman entry point or a Python tool with Caiman imports enabled."""
    if not argv or any(not s.isidentifier() for s in argv[0].split(".")):
        raise ValueError("caiman -m 패키지.모듈 [인자...] 형식으로 입력하세요.")
    key = argv[0]
    sys.argv = argv[:]
    sys.path.insert(0, os.getcwd())
    enable_imports()
    try:
        spec = importlib.util.find_spec(key)
        if spec and spec.submodule_search_locations is not None:
            key += ".__main__"
            spec = importlib.util.find_spec(key)
        if not spec:
            raise ValueError(f"실행할 모듈 {key!r}을 찾을 수 없어요.")
        if isinstance(spec.loader, ModuleLoader):
            project = Project().build(spec.origin)
            from types import ModuleType

            module = ModuleType("__main__")
            module.__package__ = spec.parent
            from .cli import execute

            return execute(project, argv[1:], module)
        runpy.run_module(key, run_name="__main__", alter_sys=True)
    except ImportError as e:
        raise ValueError(f"모듈을 불러올 수 없어요. {e}") from None
    return 0
