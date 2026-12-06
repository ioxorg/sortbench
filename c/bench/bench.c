/* Micro-benchmark. Inputs match the other languages in this repo: O(n^2)
 * sorts get 1,000 random int32s, everything else 10,000; values are uniform in
 * [-100000, 100000) (doubles in [0, 1) for bucket sort).
 *
 * Each algorithm runs on a fresh copy of the same input until at least
 * MIN_TOTAL_NS have elapsed (and at least MIN_ROUNDS times); the minimum and
 * mean per-sort times are reported.
 *
 * Usage: sortbench_bench [seed]   (default seed 42; PGO training uses another
 * seed so the profile is not recorded on the exact data being measured). */
#define _POSIX_C_SOURCE 199309L /* clock_gettime */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "sortbench/sortbench.h"

enum { SMALL_N = 1000, LARGE_N = 10000, MIN_ROUNDS = 10 };
static const double MIN_TOTAL_NS = 5e8; /* 0.5 s per algorithm */

static uint64_t rng_state = 42;

static uint64_t next_u64(void) {
  uint64_t z = (rng_state += UINT64_C(0x9E3779B97F4A7C15));
  z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
  z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
  return z ^ (z >> 31);
}

static double now_ns(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ((double)ts.tv_sec * 1e9) + (double)ts.tv_nsec;
}

static int cmp_int32(const void *lhs, const void *rhs) {
  int32_t a = *(const int32_t *)lhs;
  int32_t b = *(const int32_t *)rhs;
  return (a > b) - (a < b);
}

/* Uniform signature for the benchmark loop: sorts `n` elements of `data`. */
typedef int (*bench_fn)(void *data, size_t n);

#define INT32_CMP_BENCH(name)                                                                      \
  static int bench_##name(void *data, size_t n) {                                                  \
    sb_##name(data, n, sizeof(int32_t), cmp_int32);                                                \
    return 0;                                                                                      \
  }
INT32_CMP_BENCH(bubble_sort)
INT32_CMP_BENCH(selection_sort)
INT32_CMP_BENCH(insertion_sort)
INT32_CMP_BENCH(shell_sort)
INT32_CMP_BENCH(quick_sort)
INT32_CMP_BENCH(heap_sort)
INT32_CMP_BENCH(intro_sort)

static int bench_merge_sort(void *data, size_t n) {
  return sb_merge_sort(data, n, sizeof(int32_t), cmp_int32);
}
static int bench_tim_sort(void *data, size_t n) {
  return sb_tim_sort(data, n, sizeof(int32_t), cmp_int32);
}
static int bench_counting_sort(void *data, size_t n) {
  return sb_counting_sort(data, n);
}
static int bench_radix_sort(void *data, size_t n) {
  return sb_radix_sort(data, n);
}
static int bench_bucket_sort(void *data, size_t n) {
  return sb_bucket_sort(data, n);
}
static int bench_libc_qsort(void *data, size_t n) {
  qsort(data, n, sizeof(int32_t), cmp_int32);
  return 0;
}

static int run(const char *name, bench_fn fn, const void *input, size_t n, size_t elem_size) {
  void *work = malloc(n * elem_size);
  if (work == NULL) {
    return 1;
  }
  double best = 1e300;
  double total = 0;
  size_t rounds = 0;
  while (rounds < MIN_ROUNDS || total < MIN_TOTAL_NS) {
    memcpy(work, input, n * elem_size);
    double start = now_ns();
    int rc = fn(work, n);
    double elapsed = now_ns() - start;
    if (rc != 0) {
      fprintf(stderr, "%s failed with %d\n", name, rc);
      free(work);
      return 1;
    }
    best = elapsed < best ? elapsed : best;
    total += elapsed;
    ++rounds;
  }
  printf("%-12s n=%-6zu min %12.1f us   mean %12.1f us   (%zu rounds)\n", name, n, best / 1e3,
         total / (double)rounds / 1e3, rounds);
  free(work);
  return 0;
}

int main(int argc, char **argv) {
  if (argc > 1) {
    char *end = NULL;
    rng_state = strtoull(argv[1], &end, 10);
    if (end == argv[1] || *end != '\0') {
      fprintf(stderr, "usage: %s [seed]\n", argv[0]);
      return 2;
    }
  }
  static int32_t small[SMALL_N];
  static int32_t large[LARGE_N];
  static double floats[LARGE_N];
  for (size_t i = 0; i < SMALL_N; ++i) {
    small[i] = (int32_t)(next_u64() % 200000) - 100000;
  }
  for (size_t i = 0; i < LARGE_N; ++i) {
    large[i] = (int32_t)(next_u64() % 200000) - 100000;
  }
  for (size_t i = 0; i < LARGE_N; ++i) {
    floats[i] = (double)(next_u64() >> 11) / 9007199254740992.0;
  }

  const struct {
    const char *name;
    bench_fn fn;
    const void *input;
    size_t n;
    size_t elem_size;
  } cases[] = {
      {"bubble", bench_bubble_sort, small, SMALL_N, sizeof(int32_t)},
      {"selection", bench_selection_sort, small, SMALL_N, sizeof(int32_t)},
      {"insertion", bench_insertion_sort, small, SMALL_N, sizeof(int32_t)},
      {"shell", bench_shell_sort, large, LARGE_N, sizeof(int32_t)},
      {"merge", bench_merge_sort, large, LARGE_N, sizeof(int32_t)},
      {"quick", bench_quick_sort, large, LARGE_N, sizeof(int32_t)},
      {"heap", bench_heap_sort, large, LARGE_N, sizeof(int32_t)},
      {"intro", bench_intro_sort, large, LARGE_N, sizeof(int32_t)},
      {"tim", bench_tim_sort, large, LARGE_N, sizeof(int32_t)},
      {"counting", bench_counting_sort, large, LARGE_N, sizeof(int32_t)},
      {"radix", bench_radix_sort, large, LARGE_N, sizeof(int32_t)},
      {"bucket", bench_bucket_sort, floats, LARGE_N, sizeof(double)},
      {"libc_qsort", bench_libc_qsort, large, LARGE_N, sizeof(int32_t)},
  };

  int status = 0;
  for (size_t i = 0; i < sizeof cases / sizeof *cases; ++i) {
    status |= run(cases[i].name, cases[i].fn, cases[i].input, cases[i].n, cases[i].elem_size);
  }
  return status;
}
