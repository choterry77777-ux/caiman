"""Module loading, traceback translation and shared execution for native and WebAssembly hosts."""

from __future__ import annotations

import builtins
import inspect
import linecache
import os
import sys
import types

from .lex import Diagnostic
from .routes import Reply, Routes, reply
from .values import environment, message


class Runtime:
    def __init__(self, project, args=(), *, web=None, modules=None):
        self.project = project
        self.args = args
        self.web = web
        self.modules = {} if modules is None else modules
        self.last_preview = None
        self.routes = None
        self.main = None
        self.last_env = None
        self.builtins = vars(builtins)
        for path, unit in self.project.units.items():
            code = unit.src.text
            linecache.cache[path] = (len(code), None, code.splitlines(keepends=True), path)

    def native(self, values, unit, ns):
        from .http_host import client, serve

        values["http"] = client

        def listen(port, **options):
            self.routes = Routes(unit, ns)
            return serve(self.routes, port, **options)

        values["_c_listen"] = listen

    def imported(self, path):
        if path not in self.modules:
            unit = self.project.units[path]
            if unit.routes:
                raise ImportError(
                    "모듈에서 서버를 자동 실행할 수 없어요. 서버를 메인 파일에 선언하세요."
                )
            label = (
                "_caiman_module_" + str(len(self.modules)) + "_" + os.path.basename(path).split(".")[0]
            )
            mod = types.ModuleType(label)
            self.modules[path] = mod
            sys.modules[label] = mod
            try:
                _, base = self.execute(path, mod, False)
                mod._c_exports = {
                    k: v
                    for k, v in vars(mod).items()
                    if not k.startswith("_") and (k not in base or base[k] is not v)
                }
            except BaseException:
                self.modules.pop(path, None)
                sys.modules.pop(label, None)
                raise
        return self.modules[path]

    def execute(self, path, mod, main):
        ns = vars(mod)
        unit = self.project.units[path]

        def local(index):
            dep, alias, items = self.project.edges[path][index]
            other = self.imported(dep)
            if alias:
                ns[alias] = other
            elif not items or items[0][0] == "*":
                ns.update(other._c_exports)
            else:
                for label, target in items:
                    if label not in other._c_exports:
                        raise ImportError(f"{dep} 모듈에 {label}이 없어요.")
                    ns[target or label] = other._c_exports[label]

        values = environment(self.args)
        values.update(
            {
                "__builtins__": self.builtins,
                "__file__": path,
                "__package__": None,
                "response": Reply,
                "_c_reply": reply,
                "_c_import": local,
            }
        )
        if self.web is not None:
            self.web.bind(self, values, unit, ns)
        else:
            self.native(values, unit, ns)
        for k, v in values.items():
            if k not in ns or k in ("_c_listen", "_c_import", "__file__"):
                ns[k] = v
        if main:
            self.last_env = ns
        return eval(unit.code, ns), values

    def start(self, module=None):
        self.main = module or types.ModuleType("__main__")
        sys.modules[self.main.__name__] = self.main
        path = self.project.root
        if self.web is None:
            sys.argv = [path, *self.args]
            if self.main.__name__ == "__main__" and not path.startswith("<"):
                import importlib.util

                self.main.__spec__ = importlib.util.find_spec("caiman_lang.process_main")
                os.environ["_CAIMAN_SPAWN_SOURCE"] = path
                os.environ["_CAIMAN_SPAWN_PACKAGE"] = self.main.__package__ or ""
            directory = os.path.dirname(path) or os.getcwd()
            from .imports import enable_imports

            enable_imports(directory)
            if directory not in sys.path:
                sys.path.insert(0, directory)
        return self.execute(path, self.main, True)[0]

    def run(self, module=None):
        result = self.start(module)
        if inspect.isawaitable(result):
            import asyncio

            return asyncio.run(result)
        return result

    def diagnostic(self, e):
        if isinstance(e, Diagnostic):
            return e
        tb = e.__traceback__
        locations = []
        while tb:
            frame = tb.tb_frame
            path = frame.f_code.co_filename
            if path in self.project.units or path.endswith(".cai") or path.startswith("<대화"):
                line = tb.tb_lineno or 1
                col = 1
                row = linecache.getline(path, line).rstrip("\r\n")
                try:
                    import traceback

                    info = traceback.extract_tb(tb, limit=1)[0]
                    if info.colno is not None:
                        col = len(row.encode("utf-8")[: info.colno].decode("utf-8", "ignore")) + 1
                except (AttributeError, LookupError, ValueError):
                    pass
                locations.append((path, line, col, row, frame.f_code.co_name))
            tb = tb.tb_next
        if not locations:
            locations.append((self.project.root, 1, 1, "", ""))
        path, line, col, row, _ = locations[-1]
        try:
            msg = message(e)
        except Exception:
            msg = type(e).__name__
        if len(locations) > 1:
            msg += "\n" + "\n".join(f"  {fn} · {f} {ln}줄" for f, ln, _, _, fn in locations[:-1][-7:])
        return Diagnostic(msg, path, line, col, "실행 오류 · " + type(e).__name__, row)
