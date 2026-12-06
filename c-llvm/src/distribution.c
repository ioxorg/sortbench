#include <errno.h>
#include <math.h>
#include <stdlib.h>

#include "internal.h"

int sbl_counting(int32_t *v, size_t n) {
  if (n < 2) {
    return 0;
  }
  int32_t lo = v[0];
  int32_t hi = v[0];
  for (size_t i = 1; i < n; ++i) { /* min/max reductions vectorize */
    lo = sbl_min(lo, v[i]);
    hi = sbl_max(hi, v[i]);
  }
  size_t range = (size_t)((int64_t)hi - (int64_t)lo) + 1;
  size_t *counts = calloc(range, sizeof *counts);
  if (SBL_UNLIKELY(counts == NULL)) {
    return ENOMEM;
  }
  for (size_t i = 0; i < n; ++i) {
    ++counts[(uint32_t)v[i] - (uint32_t)lo]; /* wrap-around subtraction == offset */
  }
  int32_t *out = v;
  for (size_t offset = 0; offset < range; ++offset) {
    int32_t value = (int32_t)((int64_t)lo + (int64_t)offset);
    for (size_t c = counts[offset]; c > 0; --c) {
      *out++ = value;
    }
  }
  free(counts);
  return 0;
}

static uint32_t to_key(int32_t x) {
  return (uint32_t)x ^ UINT32_C(0x80000000);
}
static int32_t from_key(uint32_t k) {
  return (int32_t)(k ^ UINT32_C(0x80000000));
}

int sbl_radix(int32_t *v, size_t n) {
  if (n < 2) {
    return 0;
  }
  uint32_t *src = malloc(n * sizeof *src);
  uint32_t *dst = malloc(n * sizeof *dst);
  if (SBL_UNLIKELY(src == NULL || dst == NULL)) {
    free(src);
    free(dst);
    return ENOMEM;
  }

  /* One read pass builds all four byte histograms at once. */
  size_t counts[4][256] = {{0}};
  for (size_t i = 0; i < n; ++i) {
    uint32_t k = to_key(v[i]);
    src[i] = k;
    ++counts[0][k & 0xFFU];
    ++counts[1][(k >> 8U) & 0xFFU];
    ++counts[2][(k >> 16U) & 0xFFU];
    ++counts[3][k >> 24U];
  }

  for (unsigned pass = 0; pass < 4; ++pass) {
    unsigned shift = pass * 8U;
    size_t *c = counts[pass];
    /* Skip a pass when every key has the same digit (e.g. the top byte of
     * small-range data): it would only copy the array. */
    if (c[(src[0] >> shift) & 0xFFU] == n) {
      continue;
    }
    size_t total = 0;
    for (size_t d = 0; d < 256; ++d) {
      size_t here = c[d];
      c[d] = total;
      total += here;
    }
    for (size_t i = 0; i < n; ++i) {
      uint32_t k = src[i];
      dst[c[(k >> shift) & 0xFFU]++] = k;
    }
    uint32_t *tmp = src;
    src = dst;
    dst = tmp;
  }

  for (size_t i = 0; i < n; ++i) {
    v[i] = from_key(src[i]);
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

static void insertion_f64(double *v, size_t n) {
  for (size_t i = 1; i < n; ++i) {
    double x = v[i];
    size_t j = i;
    while (j > 0 && x < v[j - 1]) {
      v[j] = v[j - 1];
      --j;
    }
    v[j] = x;
  }
}

int sbl_bucket(double *v, size_t n) {
  if (n < 2) {
    return 0;
  }
  double lo = v[0];
  double hi = v[0];
  for (size_t i = 0; i < n; ++i) {
    if (SBL_UNLIKELY(isnan(v[i]))) {
      return EINVAL;
    }
    lo = fmin(lo, v[i]);
    hi = fmax(hi, v[i]);
  }
  double width = hi - lo;
  if (width == 0.0 || !isfinite(width)) {
    /* All equal, or an infinite/NaN range (e.g. inf - inf). */
    qsort(v, n, sizeof *v, compare_doubles);
    return 0;
  }

  /* Flat bucket layout: bucket b is scratch[starts[b] .. starts[b + 1]).
   * Each element's bucket is computed once (a multiply, not a divide) and
   * remembered for the scatter pass. */
  if (SBL_UNLIKELY(n > UINT32_MAX)) {
    return ENOMEM;
  }
  size_t *starts = calloc(n + 1, sizeof *starts);
  size_t *cursor = malloc(n * sizeof *cursor);
  uint32_t *bucket_of = malloc(n * sizeof *bucket_of);
  double *scratch = malloc(n * sizeof *scratch);
  int err = 0;
  if (SBL_UNLIKELY(starts == NULL || cursor == NULL || bucket_of == NULL || scratch == NULL)) {
    err = ENOMEM;
    goto cleanup;
  }

  const double scale = (double)(n - 1) / width;
  for (size_t i = 0; i < n; ++i) {
    size_t b = (size_t)((v[i] - lo) * scale);
    b = b < n ? b : n - 1;
    bucket_of[i] = (uint32_t)b;
    ++starts[b + 1];
  }
  for (size_t b = 0; b < n; ++b) {
    starts[b + 1] += starts[b];
  }
  memcpy(cursor, starts, n * sizeof *cursor);
  for (size_t i = 0; i < n; ++i) {
    scratch[cursor[bucket_of[i]]++] = v[i];
  }
  for (size_t b = 0; b < n; ++b) {
    insertion_f64(scratch + starts[b], starts[b + 1] - starts[b]);
  }
  memcpy(v, scratch, n * sizeof *v);

cleanup:
  free(starts);
  free(cursor);
  free(bucket_of);
  free(scratch);
  return err;
}
