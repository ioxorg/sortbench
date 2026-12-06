#include <errno.h>
#include <stdlib.h>

#include "internal.h"

/* ---- Introsort --------------------------------------------------------- */

enum { INSERTION_THRESHOLD = 16 };

static unsigned floor_log2(size_t n) {
  return (unsigned)((sizeof(unsigned long long) * 8U) - 1U) -
         (unsigned)__builtin_clzll((unsigned long long)n);
}

static void intro(int32_t *v, size_t n, unsigned depth) {
  while (n > INSERTION_THRESHOLD) {
    if (SBL_UNLIKELY(depth == 0)) {
      sbl_heap(v, n);
      return;
    }
    --depth;
    size_t p = sbl_partition(v, n);
    size_t right_n = n - p - 1;
    if (p < right_n) {
      intro(v, p, depth);
      v += p + 1;
      n = right_n;
    } else {
      intro(v + p + 1, right_n, depth);
      n = p;
    }
  }
  sbl_insertion_inline(v, n);
}

void sbl_intro(int32_t *v, size_t n) {
  if (n < 2) {
    return;
  }
  intro(v, n, 2 * floor_log2(n));
}

/* ---- Timsort (simplified) ---------------------------------------------- */

/* Top 6 bits of n, plus one if any remaining bit is set (as in CPython). */
static size_t min_run_length(size_t n) {
  size_t r = 0;
  while (n >= 64) {
    r |= n & 1U;
    n >>= 1U;
  }
  return n + r;
}

static void reverse(int32_t *v, size_t n) {
  for (size_t i = 0, j = n; i + 1 < j; ++i) {
    --j;
    sbl_swap(&v[i], &v[j]);
  }
}

/* End of the run starting at `start`; strictly descending runs are reversed. */
static size_t natural_run_end(int32_t *v, size_t start, size_t n) {
  size_t end = start + 1;
  if (end == n) {
    return end;
  }
  if (v[end] < v[start]) {
    while (end < n && v[end] < v[end - 1]) {
      ++end;
    }
    reverse(v + start, end - start);
  } else {
    while (end < n && !(v[end] < v[end - 1])) {
      ++end;
    }
  }
  return end;
}

/* Merges v[0..mid) and v[mid..n) in place, copying only the left run out.
 * Branchless like merge_into in divide.c. The write cursor never overtakes
 * the right-run read cursor, so leftover right elements are already placed. */
static void merge_adjacent(int32_t *v, size_t mid, size_t n, int32_t *scratch) {
  memcpy(scratch, v, mid * sizeof *v);
  size_t i = 0;
  size_t j = mid;
  size_t k = 0;
  while (i < mid && j < n) {
    int32_t a = scratch[i];
    int32_t b = v[j];
    bool take_right = b < a;
    v[k++] = take_right ? b : a;
    j += (size_t)take_right;
    i += (size_t)!take_right;
  }
  memcpy(v + k, scratch + i, (mid - i) * sizeof *v);
}

int sbl_tim(int32_t *v, size_t n) {
  if (n < 2) {
    return 0;
  }
  size_t min_run = min_run_length(n);
  /* At most n runs. A left run may exceed n / 2 after an odd run is carried
   * over between levels, so the scratch buffer gets n elements. */
  size_t *bounds = malloc((n + 1) * sizeof *bounds);
  int32_t *scratch = malloc(n * sizeof *scratch);
  if (SBL_UNLIKELY(bounds == NULL || scratch == NULL)) {
    free(bounds);
    free(scratch);
    return ENOMEM;
  }

  size_t count = 0;
  bounds[count++] = 0;
  for (size_t start = 0; start < n;) {
    size_t end = natural_run_end(v, start, n);
    if (end - start < min_run) {
      end = (start + min_run < n) ? start + min_run : n;
      sbl_insertion_inline(v + start, end - start);
    }
    bounds[count++] = end;
    start = end;
  }

  while (count > 2) {
    size_t out = 0;
    size_t k = 0;
    for (; k + 2 < count; k += 2) {
      size_t lo = bounds[k];
      merge_adjacent(v + lo, bounds[k + 1] - lo, bounds[k + 2] - lo, scratch);
      bounds[out++] = lo;
    }
    for (; k < count; ++k) {
      bounds[out++] = bounds[k];
    }
    count = out;
  }

  free(bounds);
  free(scratch);
  return 0;
}
