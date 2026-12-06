"""Hybrid sorts that combine simpler algorithms: introsort and Timsort."""

from collections.abc import MutableSequence

from sortbench._types import SupportsLessThan, write_back
from sortbench.divide import heap_sort, merge, partition
from sortbench.quadratic import insertion_sort

_INSERTION_THRESHOLD = 16


def intro_sort[T: SupportsLessThan](items: MutableSequence[T]) -> None:
    """Sort ``items`` in place with introsort.

    Quicksort that switches to heapsort once recursion exceeds
    ``2 * floor(log2(n))`` levels, guaranteeing O(n log n); small ranges finish
    with insertion sort. Not stable.
    """
    n = len(items)
    if n > 1:
        _intro(items, 0, n, 2 * (n.bit_length() - 1))


def _intro[T: SupportsLessThan](items: MutableSequence[T], lo: int, hi: int, depth: int) -> None:
    while hi - lo > _INSERTION_THRESHOLD:
        if depth == 0:
            heap_sort(items, lo, hi)
            return
        depth -= 1
        p = partition(items, lo, hi)
        if p - lo < hi - p - 1:
            _intro(items, lo, p, depth)
            lo = p + 1
        else:
            _intro(items, p + 1, hi, depth)
            hi = p
    insertion_sort(items, lo, hi)


def tim_sort[T: SupportsLessThan](items: MutableSequence[T]) -> None:
    """Sort ``items`` with a simplified Timsort.

    Finds natural runs (reversing strictly descending ones), extends short runs
    to ``minrun`` with insertion sort, then merges adjacent runs pairwise.
    Unlike CPython's real Timsort/Powersort it has no galloping mode or
    run-stack invariants. Stable; O(n) on sorted input.
    """
    n = len(items)
    if n < 2:
        return
    min_run = _min_run_length(n)

    # Run k is items[bounds[k]:bounds[k + 1]].
    bounds = [0]
    start = 0
    while start < n:
        end = _natural_run_end(items, start)
        if end - start < min_run:
            end = min(start + min_run, n)
            insertion_sort(items, start, end)
        bounds.append(end)
        start = end

    while len(bounds) > 2:
        merged: list[int] = []
        k = 0
        while k + 2 < len(bounds):
            lo, mid, hi = bounds[k], bounds[k + 1], bounds[k + 2]
            write_back(items, merge(items[lo:mid], items[mid:hi]), lo)
            merged.append(lo)
            k += 2
        merged.extend(bounds[k:])
        bounds = merged


def _natural_run_end[T: SupportsLessThan](items: MutableSequence[T], start: int) -> int:
    """Return the end of the run at ``start``, reversing it if strictly descending."""
    n = len(items)
    end = start + 1
    if end == n:
        return end
    if items[end] < items[start]:
        while end < n and items[end] < items[end - 1]:
            end += 1
        write_back(items, reversed(items[start:end]), start)
    else:
        while end < n and not items[end] < items[end - 1]:
            end += 1
    return end


def _min_run_length(n: int) -> int:
    """Top 6 bits of ``n``, plus one if any remaining bit is set (as in CPython)."""
    r = 0
    while n >= 64:
        r |= n & 1
        n >>= 1
    return n + r
