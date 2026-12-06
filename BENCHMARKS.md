# Benchmark comparison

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
