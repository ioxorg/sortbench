# Benchmark comparison

Mean time per sort in **microseconds** (lower is better; fastest per row in bold). Random `i32` input uniform in [-100 000, 100 000); bucket sort uses `f64` in [0, 1).

Machine: Apple M4 · Darwin 25.3.0 · 2026-12-06

| Algorithm | n | C | Go | Python | Rust | Zig |
|---|--:|--:|--:|--:|--:|--:|
| bubble | 1,000 | 1,340 | 445.8 | 13,316 | **361.6** | 861.2 |
| selection | 1,000 | 1,554 | **293.2** | 6,324 | 861.9 | 845.4 |
| insertion | 1,000 | 391.0 | 75.4 | 6,303 | **72.6** | 76.3 |
| shell | 10,000 | 705.2 | 405.9 | 7,456 | 464.0 | **339.8** |
| merge | 10,000 | 767.7 | 372.4 | 7,766 | 337.9 | **305.1** |
| quick | 10,000 | 436.5 | **211.1** | 4,394 | 216.3 | 275.0 |
| heap | 10,000 | 505.8 | 298.8 | 11,674 | **191.4** | 272.7 |
| intro | 10,000 | 397.9 | **105.8** | 3,995 | 145.6 | 213.9 |
| tim | 10,000 | 655.0 | 224.4 | 7,822 | 226.6 | **205.3** |
| counting | 10,000 | **109.0** | 163.6 | 7,147 | 123.5 | 131.7 |
| radix | 10,000 | 71.8 | 80.6 | 1,641 | 69.6 | **67.5** |
| bucket | 10,000 | 51.4 | 224.4 | 2,363 | 213.7 | **45.6** |
| built-in sort ¹ | 10,000 | 388.0 | 209.1 | 582.6 | **54.3** | 97.4 |
| *geomean vs fastest* ² | | 2.43× | 1.32× | 36.62× | 1.35× | 1.34× |

¹ Each language's standard-library sort: C `qsort`, Go `slices.Sort`, Python `list.sort`, Rust `sort_unstable`, Zig `std.sort.pdq`.  
² Geometric mean, over the 12 algorithms, of each time divided by the fastest language's time for that algorithm (1.00× = fastest everywhere).
