"""O(n log n) divide-and-conquer sorts: merge sort, quicksort and heapsort."""

from collections.abc import MutableSequence, Sequence

from sortbench._types import SupportsLessThan, write_back


def merge_sort[T: SupportsLessThan](items: MutableSequence[T]) -> None:
    """Sort ``items`` with a top-down merge sort. Stable; O(n) extra space."""
    if len(items) > 1:
        write_back(items, _merge_sorted(list(items)))


def _merge_sorted[T: SupportsLessThan](items: list[T]) -> list[T]:
    if len(items) <= 1:
        return items
    mid = len(items) // 2
    return merge(_merge_sorted(items[:mid]), _merge_sorted(items[mid:]))


def merge[T: SupportsLessThan](left: Sequence[T], right: Sequence[T]) -> list[T]:
    """Merge two sorted sequences, taking from ``left`` on ties (stable)."""
    out: list[T] = []
    i = j = 0
    while i < len(left) and j < len(right):
        if right[j] < left[i]:
            out.append(right[j])
            j += 1
        else:
            out.append(left[i])
            i += 1
    out.extend(left[i:])
    out.extend(right[j:])
    return out


def quick_sort[T: SupportsLessThan](items: MutableSequence[T]) -> None:
    """Sort ``items`` in place with quicksort.

    Median-of-three pivot and Hoare-style partitioning (balanced on duplicate
    keys). Recurses into the smaller side only, so stack depth is O(log n).
    Not stable; O(n²) worst case.
    """
    _quick_sort(items, 0, len(items))


def _quick_sort[T: SupportsLessThan](items: MutableSequence[T], lo: int, hi: int) -> None:
    while hi - lo > 1:
        p = partition(items, lo, hi)
        if p - lo < hi - p - 1:
            _quick_sort(items, lo, p)
            lo = p + 1
        else:
            _quick_sort(items, p + 1, hi)
            hi = p


def partition[T: SupportsLessThan](items: MutableSequence[T], lo: int, hi: int) -> int:
    """Partition ``items[lo:hi]`` (at least two elements) around a median-of-three pivot.

    Returns:
        The pivot's final index. Everything left of it is not greater than the
        pivot, everything right of it is not less.
    """
    mid = lo + (hi - lo) // 2
    if hi - lo >= 3:
        _sort3(items, lo, mid, hi - 1)
    items[lo], items[mid] = items[mid], items[lo]
    pivot = items[lo]

    i, j = lo + 1, hi - 1
    while True:
        while i <= j and items[i] < pivot:
            i += 1
        while i <= j and pivot < items[j]:
            j -= 1
        if i >= j:
            break
        items[i], items[j] = items[j], items[i]
        i += 1
        j -= 1
    items[lo], items[j] = items[j], items[lo]
    return j


def _sort3[T: SupportsLessThan](items: MutableSequence[T], a: int, b: int, c: int) -> None:
    """Order ``items[a] <= items[b] <= items[c]``."""
    if items[b] < items[a]:
        items[a], items[b] = items[b], items[a]
    if items[c] < items[b]:
        items[b], items[c] = items[c], items[b]
        if items[b] < items[a]:
            items[a], items[b] = items[b], items[a]


def heap_sort[T: SupportsLessThan](
    items: MutableSequence[T], lo: int = 0, hi: int | None = None
) -> None:
    """Sort ``items[lo:hi]`` in place with heapsort. Not stable; O(n log n) always."""
    if hi is None:
        hi = len(items)
    n = hi - lo
    for root in reversed(range(n // 2)):
        _sift_down(items, lo, root, n)
    for end in reversed(range(1, n)):
        items[lo], items[lo + end] = items[lo + end], items[lo]
        _sift_down(items, lo, 0, end)


def _sift_down[T: SupportsLessThan](
    items: MutableSequence[T], base: int, root: int, end: int
) -> None:
    """Restore the max-heap property for ``root`` in the heap ``items[base:base+end]``."""
    while (child := 2 * root + 1) < end:
        if child + 1 < end and items[base + child] < items[base + child + 1]:
            child += 1
        if not items[base + root] < items[base + child]:
            return
        items[base + root], items[base + child] = items[base + child], items[base + root]
        root = child
