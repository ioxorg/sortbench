"""Classic sorting algorithms implemented in idiomatic, typed Python.

Every function sorts a mutable sequence in place and returns ``None``, like
:meth:`list.sort`. Comparison sorts only use ``<``, so they work for any type
that implements ``__lt__`` (ints, floats, strings, tuples, dataclasses with
``order=True``, ...). Non-comparison sorts need concrete types:
:func:`counting_sort` and :func:`radix_sort` take ints, :func:`bucket_sort`
takes floats.

These implementations are for learning and comparison; in real code use the
built-in :func:`sorted` / :meth:`list.sort` (Powersort, written in C).
"""

from sortbench.distribution import bucket_sort, counting_sort, radix_sort
from sortbench.divide import heap_sort, merge_sort, quick_sort
from sortbench.hybrid import intro_sort, tim_sort
from sortbench.quadratic import bubble_sort, insertion_sort, selection_sort, shell_sort

__all__ = [
    "bubble_sort",
    "bucket_sort",
    "counting_sort",
    "heap_sort",
    "insertion_sort",
    "intro_sort",
    "merge_sort",
    "quick_sort",
    "radix_sort",
    "selection_sort",
    "shell_sort",
    "tim_sort",
]
