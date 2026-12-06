"""Simple O(n²) sorts, plus Shell sort (a gapped insertion sort)."""

from collections.abc import MutableSequence

from sortbench._types import SupportsLessThan


def bubble_sort[T: SupportsLessThan](items: MutableSequence[T]) -> None:
    """Sort ``items`` in place with bubble sort.

    Each pass shrinks the range to the position of the last swap and the sort
    stops once a pass makes no swaps, so sorted input is O(n). Stable.
    """
    end = len(items)
    while end > 1:
        last_swap = 0
        for i in range(1, end):
            if items[i] < items[i - 1]:
                items[i - 1], items[i] = items[i], items[i - 1]
                last_swap = i
        end = last_swap


def selection_sort[T: SupportsLessThan](items: MutableSequence[T]) -> None:
    """Sort ``items`` in place with selection sort.

    Always O(n²) comparisons but at most n - 1 swaps. Not stable.
    """
    n = len(items)
    for i in range(n - 1):
        least = i
        for j in range(i + 1, n):
            if items[j] < items[least]:
                least = j
        items[i], items[least] = items[least], items[i]


def insertion_sort[T: SupportsLessThan](
    items: MutableSequence[T], lo: int = 0, hi: int | None = None
) -> None:
    """Sort ``items[lo:hi]`` in place with insertion sort.

    O(n) on nearly-sorted input, which is why the hybrid sorts use it for small
    ranges. Stable.
    """
    if hi is None:
        hi = len(items)
    for i in range(lo + 1, hi):
        x = items[i]
        j = i
        while j > lo and x < items[j - 1]:
            items[j] = items[j - 1]
            j -= 1
        items[j] = x


def shell_sort[T: SupportsLessThan](items: MutableSequence[T]) -> None:
    """Sort ``items`` in place with Shell sort using Knuth's gaps (1, 4, 13, 40, ...).

    Not stable; roughly O(n^1.5) worst case.
    """
    n = len(items)
    gap = 1
    while gap < n // 3:
        gap = 3 * gap + 1
    while gap > 0:
        for i in range(gap, n):
            x = items[i]
            j = i
            while j >= gap and x < items[j - gap]:
                items[j] = items[j - gap]
                j -= gap
            items[j] = x
        gap //= 3
