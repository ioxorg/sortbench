# C through the LLVM pipeline, step by step

Mean time per sort in **microseconds** (lower is better; fastest per row in bold). The first column is the generic `c/` code; the second is c-llvm's own clang-specific code with a plain `-O3` build; each later column adds one pipeline step (see `c-llvm/Makefile`).

Machine: Apple M4 · Darwin 25.3.0 · 2026-12-06

| Algorithm | n | c/ · Apple clang -O3 | c-llvm code · -O3 | + whole-program IR | + apple-m4 | + PGO |
|---|--:|--:|--:|--:|--:|--:|
| bubble | 1,000 | 1,325 | 255.2 | **253.9** | 263.2 | 262.1 |
| selection | 1,000 | 1,376 | 92.0 | 89.3 | 89.8 | **88.1** |
| insertion | 1,000 | 205.2 | **66.7** | 67.0 | 67.3 | 66.8 |
| shell | 10,000 | 563.1 | 315.9 | **313.0** | 322.2 | 317.9 |
| merge | 10,000 | 748.7 | **243.2** | 243.8 | 243.5 | 251.4 |
| quick | 10,000 | 340.9 | **160.5** | 183.7 | 179.1 | 166.4 |
| heap | 10,000 | 388.4 | 168.0 | 169.4 | 170.3 | **145.0** |
| intro | 10,000 | 365.5 | 141.0 | 160.5 | 161.6 | **140.1** |
| tim | 10,000 | 678.4 | **181.7** | 183.8 | 182.8 | 188.1 |
| counting | 10,000 | **100.7** | 105.7 | 105.2 | 105.9 | 111.9 |
| radix | 10,000 | 65.9 | 47.7 | 48.7 | 47.9 | **47.1** |
| bucket | 10,000 | 71.8 | 33.0 | 33.7 | 33.3 | **32.9** |
| *best (c-llvm only)* ³ | 10,000 | – | 62.3 | 62.4 | 62.7 | **59.8** |
| built-in sort ¹ | 10,000 | 376.1 | **360.1** | 366.6 | 377.5 | 365.7 |
| *geomean speedup* ² | | 1.00× | 2.74× | 2.68× | 2.67× | 2.74× |

¹ libc `qsort`: precompiled, so LLVM cannot optimize it; a noise reference.  
² Geometric mean, over the 12 algorithms, of the `c/` time divided by this column's time (higher is better).  
³ Only exists in c-llvm; excluded from ².
