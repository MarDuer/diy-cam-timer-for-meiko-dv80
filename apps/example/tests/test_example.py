"""Tests for the example application.

Location: apps/<name>/tests/ — pytest finds them via testpaths = ["apps"] in
the root pyproject.toml.
"""

from example import greet


def test_greet_with_name() -> None:
    assert greet("world") == "Hello, world!"


def test_greet_empty() -> None:
    assert greet("") == "Hello, !"
