#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"

int sb_counting_sort(int32_t *values, size_t n) {
  if (n < 2) {
    return 0;
  }
  int32_t lo = values[0];
  int32_t hi = values[0];
  for (size_t i = 1; i < n; ++i) {
    lo = values[i] < lo ? values[i] : lo;
    hi = values[i] > hi ? values[i] : hi;
  }
  /* Widen before subtracting: hi - lo can overflow int32_t. */
  size_t range = (size_t)((int64_t)hi - (int64_t)lo) + 1;
  size_t *counts = calloc(range, sizeof *counts);
  if (counts == NULL) {
    return ENOMEM;
  }
  for (size_t i = 0; i < n; ++i) {
    ++counts[(int64_t)values[i] - lo];
  }
  size_t out = 0;
  for (size_t offset = 0; offset < range; ++offset) {
    int32_t v = (int32_t)((int64_t)lo + (int64_t)offset);
    for (size_t c = counts[offset]; c > 0; --c) {
      values[out++] = v;
    }
  }
  free(counts);
  return 0;
}

/* Flipping the sign bit maps int32_t onto uint32_t keys with the same order. */
static uint32_t to_key(int32_t x) {
  return (uint32_t)x ^ UINT32_C(0x80000000);
}
static int32_t from_key(uint32_t k) {
  return (int32_t)(k ^ UINT32_C(0x80000000));
}

int sb_radix_sort(int32_t *values, size_t n) {
  if (n < 2) {
    return 0;
  }
  uint32_t *src = malloc(n * sizeof *src);
  uint32_t *dst = malloc(n * sizeof *dst);
  if (src == NULL || dst == NULL) {
    free(src);
    free(dst);
    return ENOMEM;
  }
  for (size_t i = 0; i < n; ++i) {
    src[i] = to_key(values[i]);
  }

  for (unsigned shift = 0; shift < 32; shift += 8) {
    size_t counts[256] = {0};
    for (size_t i = 0; i < n; ++i) {
      ++counts[(src[i] >> shift) & 0xFFU];
    }
    /* Exclusive prefix sum: counts[d] becomes the first slot for digit d. */
    size_t total = 0;
    for (size_t d = 0; d < 256; ++d) {
      size_t c = counts[d];
      counts[d] = total;
      total += c;
    }
    for (size_t i = 0; i < n; ++i) {
      dst[counts[(src[i] >> shift) & 0xFFU]++] = src[i];
    }
    uint32_t *tmp = src;
    src = dst;
    dst = tmp;
  }

  for (size_t i = 0; i < n; ++i) {
    values[i] = from_key(src[i]);
  }
  free(src);
  free(dst);
  return 0;
}

static int compare_doubles(const void *lhs, const void *rhs) {
  double a = *(const double *)lhs;
  double b = *(const double *)rhs;
  return (a > b) - (a < b);
}

/* Maps x into one of n equal-width buckets covering [lo, lo + width]. */
static size_t bucket_index(double x, double lo, double width, size_t n) {
  size_t b = (size_t)((x - lo) / width * (double)(n - 1));
  return b < n ? b : n - 1;
}

int sb_bucket_sort(double *values, size_t n) {
  if (n < 2) {
    return 0;
  }
  double lo = values[0];
  double hi = values[0];
  for (size_t i = 0; i < n; ++i) {
    if (isnan(values[i])) {
      return EINVAL;
    }
    lo = fmin(lo, values[i]);
    hi = fmax(hi, values[i]);
  }
  double width = hi - lo;
  if (width == 0.0 || !isfinite(width)) {
    /* All equal, or an infinite/NaN range (e.g. inf - inf): use a comparison sort. */
    qsort(values, n, sizeof *values, compare_doubles);
    return 0;
  }

  /* Flat layout instead of n linked lists: bucket b occupies
   * scratch[starts[b] .. starts[b + 1]). */
  size_t *starts = calloc(n + 1, sizeof *starts);
  size_t *cursor = malloc(n * sizeof *cursor);
  double *scratch = malloc(n * sizeof *scratch);
  int err = 0;
  if (starts == NULL || cursor == NULL || scratch == NULL) {
    err = ENOMEM;
    goto cleanup;
  }

  for (size_t i = 0; i < n; ++i) {
    ++starts[bucket_index(values[i], lo, width, n) + 1];
  }
  for (size_t b = 0; b < n; ++b) {
    starts[b + 1] += starts[b];
  }
  memcpy(cursor, starts, n * sizeof *cursor);
  for (size_t i = 0; i < n; ++i) {
    scratch[cursor[bucket_index(values[i], lo, width, n)]++] = values[i];
  }
  for (size_t b = 0; b < n; ++b) {
    sb_insertion_sort(scratch + starts[b], starts[b + 1] - starts[b], sizeof *scratch,
                      compare_doubles);
  }
  memcpy(values, scratch, n * sizeof *values);

cleanup:
  free(starts);
  free(cursor);
  free(scratch);
  return err;
}
