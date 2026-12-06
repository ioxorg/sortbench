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
├── c-llvm/         # independent clang-specific C · explicit LLVM pipeline for Apple M4 (+ PGO)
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
sort, and prints a Markdown table. The table is saved to
[`BENCHMARKS.md`](BENCHMARKS.md) and also replaces the **Latest results**
section below. The fastest language for each algorithm is shown in bold, and
a final row gives each language's geometric-mean slowdown relative to the
fastest. Runs with `--langs` don't touch the README, because a subset would
replace the full table.

### Latest results

<!-- BENCHMARKS:START (generated by scripts/compare.py; do not edit) -->

Mean time per sort in **microseconds** (lower is better; fastest per row in bold). Random `i32` input uniform in [-100 000, 100 000); bucket sort uses `f64` in [0, 1).

Machine: Apple M4 · Darwin 25.3.0 · 2026-12-06

| Algorithm | n | C | C (LLVM·M4) | Go | Python | Rust | Zig |
|---|--:|--:|--:|--:|--:|--:|--:|
| bubble | 1,000 | 1,265 | **255.5** | 404.3 | 12,856 | 350.1 | 857.6 |
| selection | 1,000 | 1,375 | **89.2** | 277.4 | 6,145 | 807.8 | 803.0 |
| insertion | 1,000 | 206.1 | **66.4** | 72.9 | 6,046 | 72.2 | 76.1 |
| shell | 10,000 | 564.4 | **317.7** | 377.9 | 7,184 | 437.6 | 351.1 |
| merge | 10,000 | 741.8 | **247.7** | 328.7 | 7,506 | 317.6 | 291.8 |
| quick | 10,000 | 337.4 | 150.0 | **145.3** | 4,210 | 182.3 | 246.9 |
| heap | 10,000 | 388.1 | **148.1** | 276.5 | 11,145 | 184.1 | 273.3 |
| intro | 10,000 | 359.5 | 120.0 | **97.3** | 3,828 | 146.4 | 205.0 |
| tim | 10,000 | 673.4 | **185.1** | 206.3 | 7,532 | 219.1 | 202.5 |
| counting | 10,000 | **101.0** | 112.9 | 177.4 | 6,656 | 128.7 | 131.1 |
| radix | 10,000 | 67.5 | **47.3** | 79.5 | 1,586 | 69.1 | 66.7 |
| bucket | 10,000 | 70.4 | **33.0** | 219.3 | 2,266 | 213.1 | 45.0 |
| *best (c-llvm only)* ³ | 10,000 | – | **59.7** | – | – | – | – |
| built-in sort ¹ | 10,000 | 345.2 | 344.8 | 143.5 | 532.2 | **54.4** | 97.0 |
| *geomean vs fastest* ² | | 2.87× | 1.03× | 1.63× | 46.94× | 1.74× | 1.75× |

¹ Each language's standard-library sort: C `qsort`, C (LLVM·M4) `qsort`, Go `slices.Sort`, Python `list.sort`, Rust `sort_unstable`, Zig `std.sort.pdq`.  
² Geometric mean, over the 12 algorithms, of each time divided by the fastest language's time for that algorithm (1.00× = fastest everywhere).  
³ c-llvm's unrestricted int32 sort (branchless pdqsort-style introsort); not part of the shared design, so excluded from ².

<!-- BENCHMARKS:END -->

### Workload

Every language uses the same workload. The O(n²) sorts get **1,000** random
32-bit integers, everything else gets **10,000**. Values are uniform in
`[-100_000, 100_000)`; bucket sort gets `f64` values in `[0, 1)`. Each suite
also benchmarks the language's built-in sort as a baseline (`qsort`,
`slices.Sort`, `list.sort`, `sort_unstable`, `std.sort.pdq`).

The C library uses the `qsort` calling convention: one indirect comparator
call per comparison and byte-wise swaps. That makes its comparison sorts
slower than the Rust and Zig versions, which monomorphize the comparison.
The non-comparison sorts operate on concrete types and avoid this cost.

## C written for clang/LLVM (`c-llvm/`)

`c-llvm/` is an independent C implementation written for clang and built with
Homebrew LLVM (`brew install llvm`) through an explicit pipeline tuned for the
Apple M4. It doesn't use the `c/` sources.

```
.c ─clang -emit-llvm─▶ .bc ─llvm-link─▶ linked.bc ─opt internalize,O3 (+PGO)─▶ opt.bc ─llc -mcpu=apple-m4─▶ binary
```

```sh
mise run test:c-llvm      # tests under ASan/UBSan and through the optimizing pipeline
mise run bench:c-llvm     # final binary: whole-program + apple-m4 + PGO
mise run stages:c-llvm    # table of what the code and each pipeline step contribute
mise run inspect:c-llvm   # IR before/after opt, M4 assembly, llvm-mca report
make -C c-llvm CPU=apple-m1   # target a different chip
```

**How it differs from `c/`.** The 12 algorithms keep the design shared by
every language. Only the code changes:

- **Specialized types:** functions take `int32_t *` and `double *` instead of
  `void *` with a comparator, so every comparison is a single instruction.
- **Branchless code:** merge sort, Timsort's merge and bubble sort turn the
  comparison into conditional selects (`csel`) instead of jumps, so random
  data causes no branch mispredictions. Bubble sort carries the running
  maximum in a register.
- **SIMD through clang vector extensions:** selection sort finds each minimum
  16 lanes at a time using `ext_vector_type`, `__builtin_elementwise_min` and
  `__builtin_reduce_min`, which LLVM compiles to NEON. That makes it about
  15× faster than in `c/`.
- **Fewer memory operations:** heapsort sifts down with a "hole" and picks the
  larger child without a branch. Insertion sort keeps the element in a
  register and needs no bounds check. Radix sort builds all four histograms
  in one pass and skips passes that wouldn't change anything.
- **Extra `best` row:** an unrestricted int32 sort in the style of pdqsort
  (branchless Lomuto partition, ninther pivot, equal-key skipping, heapsort
  fallback). It's outside the shared design, so it's excluded from the
  summary score.

**What actually made it fast** (`c-llvm/STAGES.md`, measured on an M4):
rewriting the code gives about **2.7×** over `c/` with a plain `-O3` build.
The pipeline steps (whole-program IR, `-mcpu=apple-m4`, PGO) add little on
top. Whole-program IR mattered for `c/` because it removed the comparator's
indirect calls, and this code has none to remove. PGO still helps heapsort
by about 15%. Differences under about 10% are run-to-run noise.

**Fairness note:** the other languages haven't had this kind of code-level
tuning. So the `C (LLVM·M4)` column measures how much effort went into the
code as much as it measures the language. The same techniques would speed up
the Rust, Zig and Go versions too.

## Extending

To add an algorithm, implement it in each language next to its siblings
(`quadratic`, `divide`, `hybrid`, `distribution`; Rust uses one module per
algorithm), export it, then add it to that language's test table and
benchmark list.
