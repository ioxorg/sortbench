"""Correctness tests: every algorithm is checked against the built-in ``sorted``."""

import array
import math
from collections.abc import Callable, MutableSequence
from dataclasses import dataclass, field

import pytest
from hypothesis import given
from hypothesis import strategies as st

import sortbench

type IntSort = Callable[[MutableSequence[int]], None]

COMPARISON_SORTS: dict[str, IntSort] = {
    "bubble": sortbench.bubble_sort,
    "selection": sortbench.selection_sort,
    "insertion": sortbench.insertion_sort,
    "shell": sortbench.shell_sort,
    "merge": sortbench.merge_sort,
    "quick": sortbench.quick_sort,
    "heap": sortbench.heap_sort,
    "intro": sortbench.intro_sort,
    "tim": sortbench.tim_sort,
}
STABLE_SORTS = ("bubble", "insertion", "merge", "tim")
INT_SORTS: dict[str, IntSort] = {
    **COMPARISON_SORTS,
    "counting": sortbench.counting_sort,
    "radix": sortbench.radix_sort,
}

EDGE_CASES: dict[str, list[int]] = {
    "empty": [],
    "single": [1],
    "pair": [2, 1],
    "all-equal": [3, 3, 3, 3],
    "mixed-sign": [5, -1, 3, -1, 0, 5, 2],
    "sorted": list(range(300)),
    "reversed": list(range(300, 0, -1)),
    "duplicates": [i % 7 for i in range(300)],
    "organ-pipe": [i if i % 2 == 0 else 300 - i for i in range(300)],
    "big-ints": [2**70, -(2**70), 0, -1, 1],
}

int_sorts = pytest.mark.parametrize("sort", INT_SORTS.values(), ids=INT_SORTS.keys())
comparison_sorts = pytest.mark.parametrize(
    "sort", COMPARISON_SORTS.values(), ids=COMPARISON_SORTS.keys()
)


def check(sort: Callable[[list[int]], None], data: list[int]) -> None:
    actual = list(data)
    sort(actual)
    assert actual == sorted(data)


@int_sorts
@pytest.mark.parametrize("data", EDGE_CASES.values(), ids=EDGE_CASES.keys())
def test_edge_cases(sort: IntSort, data: list[int]) -> None:
    if sort is sortbench.counting_sort and data == EDGE_CASES["big-ints"]:
        pytest.skip("a 2**71-entry count table cannot be allocated")
    check(sort, data)


@int_sorts
@given(data=st.lists(st.integers(min_value=-10_000, max_value=10_000), max_size=300))
def test_matches_sorted(sort: IntSort, data: list[int]) -> None:
    check(sort, data)


@comparison_sorts
def test_sorts_strings(sort: Callable[[list[str]], None]) -> None:
    words = ["pear", "apple", "fig", "banana", "apple"]
    sort(words)
    assert words == ["apple", "apple", "banana", "fig", "pear"]


@int_sorts
def test_sorts_a_non_list_mutable_sequence(sort: IntSort) -> None:
    data = array.array("i", [3, -1, 2, 2, 0])
    sort(data)
    assert list(data) == [-1, 0, 2, 2, 3]


@dataclass(order=True)
class Record:
    """Ordered by ``key`` only, so equal keys reveal whether order is kept."""

    key: int
    seq: int = field(compare=False)


@pytest.mark.parametrize("name", STABLE_SORTS)
@given(keys=st.lists(st.integers(min_value=0, max_value=7), max_size=300))
def test_stable_sorts_keep_equal_keys_in_order(name: str, keys: list[int]) -> None:
    records = [Record(key, seq) for seq, key in enumerate(keys)]
    COMPARISON_SORTS[name](records)  # type: ignore[arg-type]
    assert [(r.key, r.seq) for r in records] == sorted((r.key, r.seq) for r in records)


@given(data=st.lists(st.floats(allow_nan=False), max_size=300))
def test_bucket_sort_matches_sorted(data: list[float]) -> None:
    actual = list(data)
    sortbench.bucket_sort(actual)
    assert actual == sorted(data)


@pytest.mark.parametrize("data", [[-math.inf, -math.inf], [math.inf, math.inf, 1.0]])
def test_bucket_sort_handles_infinite_ranges(data: list[float]) -> None:
    actual = list(data)
    sortbench.bucket_sort(actual)
    assert actual == sorted(data)


def test_bucket_sort_rejects_nan() -> None:
    with pytest.raises(ValueError, match="NaN"):
        sortbench.bucket_sort([1.0, float("nan")])
