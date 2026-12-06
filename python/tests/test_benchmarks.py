"""pytest-benchmark suite. Run with ``mise run bench:python``.

Inputs match the other languages in this repo: O(n²) sorts get 1,000 random
ints, everything else 10,000; values are uniform in [-100_000, 100_000)
(floats in [0, 1) for bucket sort).
"""

import random
from collections.abc import Callable
from typing import Any

import pytest
from pytest_benchmark.fixture import BenchmarkFixture

import sortbench

SMALL_N = 1_000
LARGE_N = 10_000
SEED = 42

_rng = random.Random(SEED)
SMALL = [_rng.randrange(-100_000, 100_000) for _ in range(SMALL_N)]
LARGE = [_rng.randrange(-100_000, 100_000) for _ in range(LARGE_N)]
FLOATS = [_rng.random() for _ in range(LARGE_N)]

CASES: dict[str, tuple[Callable[[Any], None], list[Any]]] = {
    "bubble": (sortbench.bubble_sort, SMALL),
    "selection": (sortbench.selection_sort, SMALL),
    "insertion": (sortbench.insertion_sort, SMALL),
    "shell": (sortbench.shell_sort, LARGE),
    "merge": (sortbench.merge_sort, LARGE),
    "quick": (sortbench.quick_sort, LARGE),
    "heap": (sortbench.heap_sort, LARGE),
    "intro": (sortbench.intro_sort, LARGE),
    "tim": (sortbench.tim_sort, LARGE),
    "counting": (sortbench.counting_sort, LARGE),
    "radix": (sortbench.radix_sort, LARGE),
    "bucket": (sortbench.bucket_sort, FLOATS),
    "builtin_list_sort": (list.sort, LARGE),
}


@pytest.mark.parametrize(("sort", "data"), CASES.values(), ids=CASES.keys())
def test_bench(benchmark: BenchmarkFixture, sort: Callable[[Any], None], data: list[Any]) -> None:
    benchmark.group = f"n={len(data)}"
    # Copy the input in setup so only the sort itself is timed.
    benchmark.pedantic(  # type: ignore[no-untyped-call]
        sort, setup=lambda: ((list(data),), {}), rounds=10, warmup_rounds=1
    )
