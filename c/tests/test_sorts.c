/* Test driver: `sortbench_tests <algorithm>` checks one algorithm against
 * qsort(3) on edge cases and random inputs. Exit status 0 means success. */
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sortbench/sortbench.h"

static int failures = 0;

#define CHECK(cond, ...)                                                                           \
  do {                                                                                             \
    if (!(cond)) {                                                                                 \
      fprintf(stderr, "%s:%d: CHECK(%s) failed: ", __FILE__, __LINE__, #cond);                     \
      fprintf(stderr, __VA_ARGS__);                                                                \
      fputc('\n', stderr);                                                                         \
      ++failures;                                                                                  \
    }                                                                                              \
  } while (0)

/* ---- Deterministic PRNG (SplitMix64) ---------------------------------- */

static uint64_t rng_state = 42;

static uint64_t next_u64(void) {
  uint64_t z = (rng_state += UINT64_C(0x9E3779B97F4A7C15));
  z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
  z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
  return z ^ (z >> 31);
}

/* ---- Comparators ------------------------------------------------------- */

static int cmp_int32(const void *lhs, const void *rhs) {
  int32_t a = *(const int32_t *)lhs;
  int32_t b = *(const int32_t *)rhs;
  return (a > b) - (a < b);
}

static int cmp_double(const void *lhs, const void *rhs) {
  double a = *(const double *)lhs;
  double b = *(const double *)rhs;
  return (a > b) - (a < b);
}

/* A record ordered by key only, to observe stability. */
typedef struct {
  int key;
  size_t seq;
} record;

static int cmp_record(const void *lhs, const void *rhs) {
  int a = ((const record *)lhs)->key;
  int b = ((const record *)rhs)->key;
  return (a > b) - (a < b);
}

static int cmp_string(const void *lhs, const void *rhs) {
  return strcmp(*(const char *const *)lhs, *(const char *const *)rhs);
}

/* ---- Algorithm table --------------------------------------------------- */

typedef int (*generic_sort)(void *base, size_t n, size_t size, sb_cmp_fn cmp);

/* Adapters giving every comparison sort the same int-returning signature. */
#define VOID_ADAPTER(name)                                                                         \
  static int name##_adapter(void *base, size_t n, size_t size, sb_cmp_fn cmp) {                    \
    sb_##name(base, n, size, cmp);                                                                 \
    return 0;                                                                                      \
  }
VOID_ADAPTER(bubble_sort)
VOID_ADAPTER(selection_sort)
VOID_ADAPTER(insertion_sort)
VOID_ADAPTER(shell_sort)
VOID_ADAPTER(quick_sort)
VOID_ADAPTER(heap_sort)
VOID_ADAPTER(intro_sort)

typedef struct {
  const char *name;
  generic_sort sort;
  bool stable;
} comparison_algo;

static const comparison_algo comparison_algos[] = {
    {"bubble", bubble_sort_adapter, true},
    {"selection", selection_sort_adapter, false},
    {"insertion", insertion_sort_adapter, true},
    {"shell", shell_sort_adapter, false},
    {"merge", sb_merge_sort, true},
    {"quick", quick_sort_adapter, false},
    {"heap", heap_sort_adapter, false},
    {"intro", intro_sort_adapter, false},
    {"tim", sb_tim_sort, true},
};

/* ---- Inputs ------------------------------------------------------------- */

enum { MAX_N = 2000 };

typedef void (*fill_fn)(int32_t *out, size_t n);

static void fill_sorted(int32_t *out, size_t n) {
  for (size_t i = 0; i < n; ++i) {
    out[i] = (int32_t)i;
  }
}
static void fill_reversed(int32_t *out, size_t n) {
  for (size_t i = 0; i < n; ++i) {
    out[i] = (int32_t)(n - i);
  }
}
static void fill_dups(int32_t *out, size_t n) {
  for (size_t i = 0; i < n; ++i) {
    out[i] = (int32_t)(i % 7);
  }
}
static void fill_organ_pipe(int32_t *out, size_t n) {
  for (size_t i = 0; i < n; ++i) {
    out[i] = (int32_t)(i % 2 == 0 ? i : n - i);
  }
}
static void fill_random_small_range(int32_t *out, size_t n) {
  for (size_t i = 0; i < n; ++i) {
    out[i] = (int32_t)(next_u64() % 20001) - 10000;
  }
}
static void fill_random_full_range(int32_t *out, size_t n) {
  for (size_t i = 0; i < n; ++i) {
    out[i] = (int32_t)(uint32_t)next_u64();
  }
}

/* Sorts a copy of input with `sort` and compares against qsort. */
static void check_int32(const char *name, generic_sort sort, const int32_t *input, size_t n,
                        const char *label) {
  static int32_t expected[MAX_N];
  static int32_t actual[MAX_N];
  memcpy(expected, input, n * sizeof *input);
  memcpy(actual, input, n * sizeof *input);
  qsort(expected, n, sizeof *expected, cmp_int32);
  int rc = sort(actual, n, sizeof *actual, cmp_int32);
  CHECK(rc == 0, "%s on %s (n=%zu): returned %d", name, label, n, rc);
  CHECK(memcmp(actual, expected, n * sizeof *actual) == 0, "%s on %s (n=%zu): wrong order", name,
        label, n);
}

static void run_int32_cases(const char *name, generic_sort sort, bool full_range) {
  static int32_t input[MAX_N];
  const int32_t fixed[] = {5, -1, 3, -1, 0, 5, 2};
  const int32_t extremes[] = {INT32_MAX, INT32_MIN, 0, -1, 1};

  check_int32(name, sort, input, 0, "empty");
  check_int32(name, sort, fixed, 1, "single");
  check_int32(name, sort, fixed, 2, "pair");
  check_int32(name, sort, fixed, sizeof fixed / sizeof *fixed, "mixed-sign");
  if (full_range) {
    check_int32(name, sort, extremes, sizeof extremes / sizeof *extremes, "extremes");
  }

  const struct {
    const char *label;
    fill_fn fill;
    bool needs_full_range;
  } shapes[] = {
      {"sorted", fill_sorted, false},
      {"reversed", fill_reversed, false},
      {"duplicates", fill_dups, false},
      {"organ-pipe", fill_organ_pipe, false},
      {"random", fill_random_small_range, false},
      {"random-full-range", fill_random_full_range, true},
  };
  const size_t sizes[] = {3, 10, 17, 100, 1000, MAX_N};
  for (size_t s = 0; s < sizeof shapes / sizeof *shapes; ++s) {
    if (shapes[s].needs_full_range && !full_range) {
      continue;
    }
    for (size_t k = 0; k < sizeof sizes / sizeof *sizes; ++k) {
      shapes[s].fill(input, sizes[k]);
      check_int32(name, sort, input, sizes[k], shapes[s].label);
    }
  }
}

static void check_stable(const char *name, generic_sort sort) {
  enum { N = 500 };
  static record records[N];
  for (size_t i = 0; i < N; ++i) {
    records[i] = (record){.key = (int)(next_u64() % 8), .seq = i};
  }
  int rc = sort(records, N, sizeof *records, cmp_record);
  CHECK(rc == 0, "%s: returned %d", name, rc);
  for (size_t i = 1; i < N; ++i) {
    const record *a = &records[i - 1];
    const record *b = &records[i];
    CHECK(a->key < b->key || (a->key == b->key && a->seq < b->seq), "%s is not stable at index %zu",
          name, i);
  }
}

static void check_strings(const char *name, generic_sort sort) {
  const char *words[] = {"pear", "apple", "fig", "banana", "apple"};
  const char *want[] = {"apple", "apple", "banana", "fig", "pear"};
  int rc = sort((void *)words, 5, sizeof *words, cmp_string);
  CHECK(rc == 0, "%s: returned %d", name, rc);
  for (size_t i = 0; i < 5; ++i) {
    CHECK(strcmp(words[i], want[i]) == 0, "%s on strings: index %zu is %s", name, i, words[i]);
  }
}

/* ---- Non-comparison sorts ---------------------------------------------- */

static int counting_adapter(void *base, size_t n, size_t size, sb_cmp_fn cmp) {
  (void)size;
  (void)cmp;
  return sb_counting_sort(base, n);
}

static int radix_adapter(void *base, size_t n, size_t size, sb_cmp_fn cmp) {
  (void)size;
  (void)cmp;
  return sb_radix_sort(base, n);
}

static void check_bucket(void) {
  static double expected[MAX_N];
  static double actual[MAX_N];
  const double fixed[] = {0.5, -3.25, 1e9, -1e9, 0.0, 7.0, 7.0};
  const double infinite[] = {INFINITY, 1.0, -INFINITY};
  const double all_neg_inf[] = {-INFINITY, -INFINITY};

  struct {
    const double *data;
    size_t n;
  } cases[] = {{fixed, 0},    {fixed, 1},       {fixed, 7},
               {infinite, 3}, {all_neg_inf, 2}, {expected, MAX_N}};
  for (size_t i = 0; i < MAX_N; ++i) {
    expected[i] = (double)(next_u64() >> 11) / 9007199254740992.0 * 2e3 - 1e3;
  }
  static double input[MAX_N];
  for (size_t c = 0; c < sizeof cases / sizeof *cases; ++c) {
    size_t n = cases[c].n;
    memcpy(input, cases[c].data, n * sizeof *input);
    memcpy(expected, input, n * sizeof *input);
    memcpy(actual, input, n * sizeof *input);
    qsort(expected, n, sizeof *expected, cmp_double);
    int rc = sb_bucket_sort(actual, n);
    CHECK(rc == 0, "bucket case %zu: returned %d", c, rc);
    CHECK(memcmp(actual, expected, n * sizeof *actual) == 0, "bucket case %zu: wrong order", c);
  }

  double with_nan[] = {1.0, NAN};
  CHECK(sb_bucket_sort(with_nan, 2) == EINVAL, "bucket sort must reject NaN");
}

int main(int argc, char **argv) {
  if (argc != 2) {
    fprintf(stderr, "usage: %s <algorithm>\n", argv[0]);
    return 2;
  }
  const char *name = argv[1];

  bool found = false;
  for (size_t i = 0; i < sizeof comparison_algos / sizeof *comparison_algos; ++i) {
    const comparison_algo *a = &comparison_algos[i];
    if (strcmp(a->name, name) == 0) {
      found = true;
      run_int32_cases(name, a->sort, true);
      check_strings(name, a->sort);
      if (a->stable) {
        check_stable(name, a->sort);
      }
    }
  }
  if (strcmp(name, "counting") == 0) {
    found = true;
    run_int32_cases(name, counting_adapter, false);
  } else if (strcmp(name, "radix") == 0) {
    found = true;
    run_int32_cases(name, radix_adapter, true);
  } else if (strcmp(name, "bucket") == 0) {
    found = true;
    check_bucket();
  }

  if (!found) {
    fprintf(stderr, "unknown algorithm: %s\n", name);
    return 2;
  }
  if (failures > 0) {
    fprintf(stderr, "%s: %d check(s) failed\n", name, failures);
    return 1;
  }
  printf("%s: ok\n", name);
  return 0;
}
