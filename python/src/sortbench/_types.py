"""Shared typing helpers."""

from collections.abc import Iterable, MutableSequence
from typing import Any, Protocol


class SupportsLessThan(Protocol):
    """Any value that can be ordered with ``<``."""

    def __lt__(self, other: Any, /) -> bool:
        """Return ``self < other``."""
        ...


def write_back[T](items: MutableSequence[T], values: Iterable[T], start: int = 0) -> None:
    """Copy ``values`` into ``items`` from index ``start`` on, element by element.

    Slice assignment (``items[a:b] = some_list``) is not supported by every
    mutable sequence (``array.array`` only accepts arrays), so this works for
    any :class:`~collections.abc.MutableSequence`.
    """
    for i, value in enumerate(values, start):
        items[i] = value
