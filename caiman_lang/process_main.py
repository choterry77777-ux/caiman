"""Recompile the original Caiman module when multiprocessing uses spawn."""

if __name__ == "__mp_main__":
    import os
    import types
    import sys
    from .compiler import Project
    from .runtime import Runtime

    _c_source = os.environ["_CAIMAN_SPAWN_SOURCE"]
    _c_main = types.ModuleType("__mp_main__")
    _c_main.__package__ = os.environ.get("_CAIMAN_SPAWN_PACKAGE") or None
    _c_runtime = Runtime(Project().build(_c_source), sys.argv[1:])
    _c_runtime.run(_c_main)
    globals().update(vars(_c_main))
