#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"

/* ---- Introsort --------------------------------------------------------- */

enum { INSERTION_THRESHOLD = 16 };

static void intro(void *base, size_t n, size_t size, sb_cmp_fn cmp, unsigned depth) {
  while (n > INSERTION_THRESHOLD) {
    if (depth == 0) {
      sb_heap_sort(base, n, size, cmp);
      return;
    }
    --depth;
    size_t p = sb_partition(base, n, size, cmp);
    size_t right_n = n - p - 1;
    if (p < right_n) {
      intro(base, p, size, cmp, depth);
      base = sb_at(base, p + 1, size);
      n = right_n;
    } else {
      intro(sb_at(base, p + 1, size), right_n, size, cmp, depth);
      n = p;
    }
  }
  sb_insertion_sort(base, n, size, cmp);
}

void sb_intro_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp) {
  unsigned log2n = 0;
  for (size_t m = n; m > 1; m >>= 1U) {
    ++log2n;
  }
  intro(base, n, size, cmp, 2 * log2n);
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

static void reverse(void *base, size_t lo, size_t hi, size_t size) {
  while (lo + 1 < hi) {
    --hi;
    sb_swap(sb_at(base, lo, size), sb_at(base, hi, size), size);
    ++lo;
  }
}

/* Returns the end of the run starting at start, reversing it in place if it is
 * strictly descending (strictness keeps equal elements in order). */
static size_t natural_run_end(void *base, size_t start, size_t n, size_t size, sb_cmp_fn cmp) {
  size_t end = start + 1;
  if (end == n) {
    return end;
  }
  if (sb_less(base, end, start, size, cmp)) {
    while (end < n && sb_less(base, end, end - 1, size, cmp)) {
      ++end;
    }
    reverse(base, start, end, size);
  } else {
    while (end < n && !sb_less(base, end, end - 1, size, cmp)) {
      ++end;
    }
  }
  return end;
}

/* Merges sorted runs base[lo..mid) and base[mid..hi), copying only the left
 * run into scratch. */
static void merge_adjacent(unsigned char *base, size_t lo, size_t mid, size_t hi,
                           unsigned char *scratch, size_t size, sb_cmp_fn cmp) {
  size_t nl = mid - lo;
  memcpy(scratch, base + (lo * size), nl * size);
  size_t i = 0;
  size_t j = mid;
  size_t k = lo;
  while (i < nl && j < hi) {
    if (cmp(base + (j * size), scratch + (i * size)) < 0) {
      memcpy(base + (k * size), base + (j * size), size);
      ++j;
    } else {
      memcpy(base + (k * size), scratch + (i * size), size);
      ++i;
    }
    ++k;
  }
  /* Leftover right-run elements are already in place. */
  memcpy(base + (k * size), scratch + (i * size), (nl - i) * size);
}

int sb_tim_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp) {
  if (n < 2) {
    return 0;
  }
  size_t min_run = min_run_length(n);

  /* Run k is base[bounds[k]..bounds[k + 1]); there are at most n runs. The
   * scratch buffer holds a left run, which after carrying an odd run over
   * from a previous level can be longer than n / 2. */
  size_t *bounds = malloc((n + 1) * sizeof *bounds);
  unsigned char *scratch = malloc(n * size);
  if (bounds == NULL || scratch == NULL) {
    free(bounds);
    free(scratch);
    return ENOMEM;
  }

  size_t count = 0;
  bounds[count++] = 0;
  for (size_t start = 0; start < n;) {
    size_t end = natural_run_end(base, start, n, size, cmp);
    if (end - start < min_run) {
      end = (start + min_run < n) ? start + min_run : n;
      sb_insertion_sort(sb_at(base, start, size), end - start, size, cmp);
    }
    bounds[count++] = end;
    start = end;
  }

  /* Merge adjacent runs pairwise, compacting bounds in place. */
  while (count > 2) {
    size_t out = 0;
    size_t k = 0;
    for (; k + 2 < count; k += 2) {
      merge_adjacent(base, bounds[k], bounds[k + 1], bounds[k + 2], scratch, size, cmp);
      bounds[out++] = bounds[k];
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
