"""Caiman language front end and execution hosts."""

VERSION = "2.2.0"


def enable_imports(directory="."):
    """Allow Python imports from a project's Caiman sources."""
    from .imports import enable_imports as register

    return register(directory)
