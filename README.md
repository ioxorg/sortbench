# sortbench

The same twelve sorting algorithms implemented in **C, Go, Python, Rust and
Zig**, each written the way that language's community would write it, with
tests and benchmarks. [mise](https://mise.jdx.dev) manages every toolchain and
task.

## Quick start

```sh
mise install        # installs cmake, ninja, go, golangci-lint, python, uv, rust, zig, clang-format, clang-tidy
mise tasks          # list everything you can run
mise run test       # test all five languages
mise run bench      # benchmark all five languages
mise run bench:compare  # one comparison table across languages
mise run lint       # lint all five languages
```

Per-language tasks use the `<task>:<lang>` pattern, for example
`mise run test:rust`, `mise run bench:zig`, `mise run fmt:python`.
Available: `test`, `bench`, `lint`, `fmt` for every language, plus
`build:c`, `sync:python` and `clean`.

The only thing mise does not install is a C compiler. The system `cc` (Apple
clang, gcc or clang) is used.

## Algorithms

| Algorithm | Best | Average | Worst | Extra memory | Stable |
|---|---|---|---|---|---|
| Bubble sort (early exit) | n | n² | n² | 1 | yes |
| Selection sort | n² | n² | n² | 1 | no |
| Insertion sort | n | n² | n² | 1 | yes |
| Shell sort (Knuth gaps) | n log n | ~n^1.25 | n^1.5 | 1 | no |
| Merge sort (top-down) | n log n | n log n | n log n | n | yes |
| Quicksort (median-of-3, Hoare) | n log n | n log n | n² | log n | no |
| Heapsort | n log n | n log n | n log n | 1 | no |
| Introsort | n log n | n log n | n log n | log n | no |
| Timsort (simplified) | n | n log n | n log n | n | yes |
| Counting sort (`i32`) | n + k | n + k | n + k | k | – |
| Radix sort, LSD base 256 (`i32`) | n | n | n | n | – |
| Bucket sort (`f64`) | n | n | n² | n | – |

`k` is the value range (`max - min + 1`).

### Shared design decisions

All five implementations follow the same algorithmic choices, so the
benchmarks compare languages and not algorithm variants:

- **Quicksort** uses a median-of-three pivot with Hoare-style partitioning,
  which stays balanced when there are many duplicates. It recurses into the
  smaller partition and loops on the larger one, so stack depth is O(log n).
- **Introsort** uses the same partition, switches to heapsort after
  `2·⌊log₂ n⌋` levels, and finishes ranges of 16 or fewer elements with
  insertion sort.
- **Timsort** is simplified. It finds natural runs (reversing strictly
  descending ones), extends short runs to `minrun` with insertion sort, and
  merges adjacent runs pairwise. It has no galloping mode and no run-stack
  invariants.
- **Radix sort** flips the sign bit so that signed integers sort correctly as
  unsigned keys.
- **Bucket sort** uses `n` equal-width buckets and insertion-sorts each one. It
  rejects NaN (panic, error or exception, depending on the language).

## Layout and per-language conventions

```
sortbench/
├── mise.toml       # tool versions + all tasks
├── c/              # C17 · CMake + Ninja · CTest · ASan/UBSan · clang-format/clang-tidy
├── go/             # Go generics · table tests + native fuzzing · testing.B · golangci-lint
├── python/         # uv · src layout · strict mypy · ruff · pytest + hypothesis + pytest-benchmark
├── rust/           # Cargo · clippy pedantic · proptest · criterion
└── zig/            # build.zig · std.sort-style API · allocator-aware · in-tree tests
```

| | Generic API | Allocation / errors | Tests | Benchmarks |
|---|---|---|---|---|
| **C** | `qsort`-style `void *base, n, size, cmp` | Allocating sorts return `0` / `ENOMEM` / `EINVAL` | One CTest per algorithm, compared against `qsort`; tests run under ASan + UBSan | `bench/bench.c` with `clock_gettime` |
| **Go** | `func XSort[S ~[]E, E cmp.Ordered](s S)`, same shape as `slices.Sort` | Panics only on NaN (bucket) | Table tests, `-race`, fuzz target `FuzzIntSorts` | `testing.B` with `b.Loop()` |
| **Python** | `def x_sort[T: SupportsLessThan](items: MutableSequence[T]) -> None` (PEP 695) | `ValueError` on NaN | Hypothesis property tests, stability tests, `array.array` support | `pytest-benchmark` |
| **Rust** | `fn x_sort<T: Ord>(v: &mut [T])` (`+ Clone` for merge/tim) | Panics only on NaN (bucket); `unsafe` forbidden | proptest against `sort_unstable`, stability tests | `criterion` |
| **Zig** | `fn x(comptime T, items, context, comptime lessThan)`, same shape as `std.sort` | Allocating sorts take an `Allocator` and return error unions | `std.testing.allocator` leak checks, `checkAllAllocationFailures` | `zig build bench -Doptimize=ReleaseFast` |

## Benchmarks

To compare every language in one table, run:

```sh
mise run bench:compare                 # all five languages (~2 min)
mise run bench:compare --langs c,rust  # a subset
```

[`scripts/compare.py`](scripts/compare.py) runs each language's benchmark,
reads that tool's own output, converts everything to mean microseconds per
sort, and prints a Markdown table. The table is also saved to
[`BENCHMARKS.md`](BENCHMARKS.md). The fastest language for each algorithm is
shown in bold, and a final row gives each language's geometric-mean slowdown
relative to the fastest.

Every language uses the same workload. The O(n²) sorts get **1,000** random
32-bit integers, everything else gets **10,000**. Values are uniform in
`[-100_000, 100_000)`; bucket sort gets `f64` values in `[0, 1)`. Each suite
also benchmarks the language's built-in sort as a baseline (`qsort`,
`slices.Sort`, `list.sort`, `sort_unstable`, `std.sort.pdq`).

The C library uses the `qsort` calling convention: one indirect comparator
call per comparison and byte-wise swaps. That makes its comparison sorts
slower than the Rust and Zig versions, which monomorphize the comparison.
The non-comparison sorts operate on concrete types and avoid this cost.

## Extending

To add an algorithm, implement it in each language next to its siblings
(`quadratic`, `divide`, `hybrid`, `distribution`; Rust uses one module per
algorithm), export it, then add it to that language's test table and
benchmark list.
