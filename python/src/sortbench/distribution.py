"""Non-comparison (distribution) sorts: counting, radix and bucket sort."""

import math
from collections.abc import MutableSequence
from itertools import chain

from sortbench._types import write_back
from sortbench.quadratic import insertion_sort


def counting_sort(items: MutableSequence[int]) -> None:
    """Sort integers in place with counting sort.

    O(n + k) time and O(k) memory, where ``k = max - min + 1`` is the value
    range: ideal when ``k`` is close to ``n``, wasteful when it is not.
    """
    if len(items) < 2:
        return
    lo, hi = min(items), max(items)
    counts = [0] * (hi - lo + 1)
    for x in items:
        counts[x - lo] += 1
    write_back(items, (value for value, c in enumerate(counts, start=lo) for _ in range(c)))


def radix_sort(items: MutableSequence[int]) -> None:
    """Sort integers with an LSD radix sort (base 256).

    Python ints are unbounded, so negatives are handled by sorting their
    magnitudes separately and reversing. O(n * d) time for ``d`` bytes of the
    largest magnitude.
    """
    if len(items) < 2:
        return
    negatives = _radix_sort_non_negative([-x for x in items if x < 0])
    non_negatives = _radix_sort_non_negative([x for x in items if x >= 0])
    write_back(items, chain((-x for x in reversed(negatives)), non_negatives))


def _radix_sort_non_negative(values: list[int]) -> list[int]:
    if not values:
        return values
    largest = max(values)
    shift = 0
    while largest >> shift:
        buckets: list[list[int]] = [[] for _ in range(256)]
        for v in values:
            buckets[(v >> shift) & 0xFF].append(v)
        values = list(chain.from_iterable(buckets))
        shift += 8
    return values


def bucket_sort(items: MutableSequence[float]) -> None:
    """Sort floats with bucket sort.

    Values are spread over ``n`` equal-width buckets between the minimum and
    maximum, each bucket is insertion-sorted, and the buckets are concatenated.
    Expected O(n) for uniform input, O(n²) if everything lands in one bucket.

    Raises:
        ValueError: If ``items`` contains NaN.
    """
    n = len(items)
    if n < 2:
        return
    if any(math.isnan(x) for x in items):
        msg = "bucket_sort: NaN is not orderable"
        raise ValueError(msg)
    lo, hi = min(items), max(items)
    width = hi - lo
    if width == 0 or not math.isfinite(width):
        # All equal, or an infinite/NaN range (e.g. inf - inf): use a comparison sort.
        write_back(items, sorted(items))
        return

    buckets: list[list[float]] = [[] for _ in range(n)]
    for x in items:
        buckets[min(int((x - lo) / width * (n - 1)), n - 1)].append(x)
    for bucket in buckets:
        insertion_sort(bucket)
    write_back(items, chain.from_iterable(buckets))
