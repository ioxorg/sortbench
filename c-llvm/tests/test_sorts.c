/* Test driver: `sortbench-tests [algorithm...]` checks each algorithm (all of
 * them if none is named) against qsort(3) on edge cases, structured inputs
 * and random data. Exit status 0 means every check passed.
 *
 * Run both as a sanitizer build (make test-asan) and through the optimized
 * LLVM pipeline (make test-optimized): aggressive optimization must not
 * change results. */
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sortbench_llvm.h"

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

static uint64_t rng_state = 42;

static uint64_t next_u64(void) {
  uint64_t z = (rng_state += UINT64_C(0x9E3779B97F4A7C15));
  z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
  z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
  return z ^ (z >> 31);
}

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

/* ---- Algorithm table --------------------------------------------------- */

typedef int (*int_sort)(int32_t *v, size_t n);

#define VOID_ADAPTER(name)                                                                         \
  static int name##_adapter(int32_t *v, size_t n) {                                                \
    sbl_##name(v, n);                                                                              \
    return 0;                                                                                      \
  }
VOID_ADAPTER(bubble)
VOID_ADAPTER(selection)
VOID_ADAPTER(insertion)
VOID_ADAPTER(shell)
VOID_ADAPTER(quick)
VOID_ADAPTER(heap)
VOID_ADAPTER(intro)
VOID_ADAPTER(best)

typedef struct {
  const char *name;
  int_sort sort;
  bool quadratic;  /* skip the largest inputs */
  bool full_range; /* can handle the full int32 range */
} algo;

static const algo algos[] = {
    {"bubble", bubble_adapter, true, true},
    {"selection", selection_adapter, true, true},
    {"insertion", insertion_adapter, true, true},
    {"shell", shell_adapter, false, true},
    {"merge", sbl_merge, false, true},
    {"quick", quick_adapter, false, true},
    {"heap", heap_adapter, false, true},
    {"intro", intro_adapter, false, true},
    {"tim", sbl_tim, false, true},
    {"counting", sbl_counting, false, false}, /* 2^32-entry table otherwise */
    {"radix", sbl_radix, false, true},
    {"best", best_adapter, false, true},
};

/* ---- Inputs ------------------------------------------------------------- */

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
static void fill_all_equal(int32_t *out, size_t n) {
  for (size_t i = 0; i < n; ++i) {
    out[i] = 7;
  }
}
static void fill_few_distinct(int32_t *out, size_t n) {
  for (size_t i = 0; i < n; ++i) {
    out[i] = (int32_t)(next_u64() % 4);
  }
}
static void fill_organ_pipe(int32_t *out, size_t n) {
  for (size_t i = 0; i < n; ++i) {
    out[i] = (int32_t)(i < n / 2 ? i : n - i);
  }
}
static void fill_sawtooth(int32_t *out, size_t n) {
  for (size_t i = 0; i < n; ++i) {
    out[i] = (int32_t)(i % 97);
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

enum { MAX_N = 100003 };

static void check(const algo *a, const int32_t *input, size_t n, const char *label) {
  static int32_t expected[MAX_N];
  static int32_t actual[MAX_N];
  memcpy(expected, input, n * sizeof *input);
  memcpy(actual, input, n * sizeof *input);
  qsort(expected, n, sizeof *expected, cmp_int32);
  int rc = a->sort(actual, n);
  CHECK(rc == 0, "%s on %s (n=%zu): returned %d", a->name, label, n, rc);
  CHECK(memcmp(actual, expected, n * sizeof *actual) == 0, "%s on %s (n=%zu): wrong order", a->name,
        label, n);
}

static void run_algo(const algo *a) {
  static int32_t input[MAX_N];
  const int32_t fixed[] = {5, -1, 3, -1, 0, 5, 2};
  const int32_t extremes[] = {INT32_MAX, INT32_MIN, 0, -1, 1, INT32_MIN, INT32_MAX};

  check(a, input, 0, "empty");
  check(a, fixed, 1, "single");
  check(a, fixed, 2, "pair");
  check(a, fixed, sizeof fixed / sizeof *fixed, "mixed-sign");
  if (a->full_range) {
    check(a, extremes, sizeof extremes / sizeof *extremes, "extremes");
  }

  const struct {
    const char *label;
    fill_fn fill;
    bool full_range;
  } shapes[] = {
      {"sorted", fill_sorted, false},
      {"reversed", fill_reversed, false},
      {"all-equal", fill_all_equal, false},
      {"few-distinct", fill_few_distinct, false},
      {"organ-pipe", fill_organ_pipe, false},
      {"sawtooth", fill_sawtooth, false},
      {"random", fill_random_small_range, false},
      {"random-full-range", fill_random_full_range, true},
  };
  /* Sizes straddle the internal thresholds (16, 24, 64, 128). */
  const size_t sizes[] = {3, 15, 16, 17, 24, 25, 63, 64, 65, 129, 1000, 2000, 10000, MAX_N};
  for (size_t s = 0; s < sizeof shapes / sizeof *shapes; ++s) {
    if (shapes[s].full_range && !a->full_range) {
      continue;
    }
    for (size_t k = 0; k < sizeof sizes / sizeof *sizes; ++k) {
      if (a->quadratic && sizes[k] > 2000) {
        continue;
      }
      shapes[s].fill(input, sizes[k]);
      check(a, input, sizes[k], shapes[s].label);
    }
  }
}

static void run_bucket(void) {
  enum { N = 20000 };
  static double data[N];
  static double expected[N];
  for (size_t i = 0; i < N; ++i) {
    data[i] = ((double)(next_u64() >> 11) / 9007199254740992.0 * 2e3) - 1e3;
  }
  const double fixed[] = {0.5, -3.25, 1e9, -1e9, 0.0, 7.0, 7.0};
  const double infinite[] = {INFINITY, 1.0, -INFINITY};
  const double all_neg_inf[] = {-INFINITY, -INFINITY};
  const struct {
    const double *data;
    size_t n;
  } cases[] = {{fixed, 0}, {fixed, 1}, {fixed, 7}, {infinite, 3}, {all_neg_inf, 2}, {data, N}};

  static double actual[N];
  for (size_t c = 0; c < sizeof cases / sizeof *cases; ++c) {
    size_t n = cases[c].n;
    memcpy(expected, cases[c].data, n * sizeof *expected);
    memcpy(actual, cases[c].data, n * sizeof *actual);
    qsort(expected, n, sizeof *expected, cmp_double);
    int rc = sbl_bucket(actual, n);
    CHECK(rc == 0, "bucket case %zu: returned %d", c, rc);
    CHECK(memcmp(actual, expected, n * sizeof *actual) == 0, "bucket case %zu: wrong order", c);
  }
  double with_nan[] = {1.0, NAN};
  CHECK(sbl_bucket(with_nan, 2) == EINVAL, "bucket sort must reject NaN");
}

static bool wanted(const char *name, int argc, char **argv) {
  if (argc < 2) {
    return true;
  }
  for (int i = 1; i < argc; ++i) {
    if (strcmp(argv[i], name) == 0) {
      return true;
    }
  }
  return false;
}

int main(int argc, char **argv) {
  for (size_t i = 0; i < sizeof algos / sizeof *algos; ++i) {
    if (wanted(algos[i].name, argc, argv)) {
      int before = failures;
      run_algo(&algos[i]);
      printf("%-10s %s\n", algos[i].name, failures == before ? "ok" : "FAILED");
    }
  }
  if (wanted("bucket", argc, argv)) {
    int before = failures;
    run_bucket();
    printf("%-10s %s\n", "bucket", failures == before ? "ok" : "FAILED");
  }
  if (failures > 0) {
    fprintf(stderr, "%d check(s) failed\n", failures);
    return 1;
  }
  return 0;
}
