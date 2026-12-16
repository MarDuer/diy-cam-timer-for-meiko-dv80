"""Example application in the workspace.

Deliberately small: it shows the directory layout, the test wiring and the
style Ruff expects — not a meaningful application.
"""

from __future__ import annotations

__all__ = ["greet"]


def greet(name: str) -> str:
    """Return a greeting for ``name``.

    >>> greet("world")
    'Hello, world!'
    """
    return f"Hello, {name}!"
