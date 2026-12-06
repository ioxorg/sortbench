/* sbl_best: the unrestricted entry. An introsort in the style of pdqsort
 * (Orson Peters), specialized for int32:
 *
 *  - branchless Lomuto partition: the comparison result is added to a
 *    counter instead of deciding a jump, so random data causes no branch
 *    mispredictions (the main cost of classic Hoare partitioning);
 *  - ninther (median of three medians) pivot for large ranges;
 *  - equal-key skipping: if the pivot equals the element just left of the
 *    range, every key equal to it is gathered on the left and not recursed
 *    into, so inputs with many duplicates stay O(n log n) without heapsort;
 *  - heapsort fallback after 2*log2(n) bad partitions; insertion sort for
 *    small ranges. */
#include "internal.h"

enum { SMALL = 24, NINTHER_THRESHOLD = 128 };

/* Moves a good pivot to v[0]. */
static void choose_pivot(int32_t *v, size_t n) {
  size_t mid = n / 2;
  if (n > NINTHER_THRESHOLD) {
    sbl_sort3(v, 0, mid, n - 1);
    sbl_sort3(v, 1, mid - 1, n - 2);
    sbl_sort3(v, 2, mid + 1, n - 3);
    sbl_sort3(v, mid - 1, mid, mid + 1);
  } else {
    sbl_sort3(v, 0, mid, n - 1);
  }
  sbl_swap(&v[0], &v[mid]);
}

/* Branchless Lomuto partition around p = v[0]. With `or_equal` false, the
 * result is v[0..m) < p, v[m] = p, v(m..n) >= p; with it true, the left side
 * takes keys <= p instead. Returns m.
 *
 * Every iteration does the same two stores; whether x belongs to the left is
 * only added to `lt`. When it does not, the "swap" just rewrites the left
 * edge of the right-hand region with an element that is also >= p. */
static size_t partition(int32_t *v, size_t n, bool or_equal) {
  const int32_t p = v[0];
  size_t lt = 1;
  if (or_equal) {
    for (size_t i = 1; i < n; ++i) {
      int32_t x = v[i];
      v[i] = v[lt];
      v[lt] = x;
      lt += (size_t)(x <= p);
    }
  } else {
    for (size_t i = 1; i < n; ++i) {
      int32_t x = v[i];
      v[i] = v[lt];
      v[lt] = x;
      lt += (size_t)(x < p);
    }
  }
  size_t m = lt - 1;
  v[0] = v[m];
  v[m] = p;
  return m;
}

/* `has_pred`: v[-1] exists and is <= every element of v[0..n). */
static void best(int32_t *v, size_t n, unsigned depth, bool has_pred) {
  while (n > SMALL) {
    if (SBL_UNLIKELY(depth == 0)) {
      sbl_heap(v, n);
      return;
    }
    --depth;
    choose_pivot(v, n);

    if (has_pred && !(v[-1] < v[0])) {
      /* Pivot equals the predecessor, so it is the minimum of this range:
       * everything equal to it is already in its final place once gathered. */
      size_t m = partition(v, n, true);
      v += m + 1;
      n -= m + 1;
      continue;
    }

    size_t m = partition(v, n, false);
    size_t right_n = n - m - 1;
    if (m < right_n) {
      best(v, m, depth, has_pred);
      v += m + 1;
      n = right_n;
      has_pred = true;
    } else {
      best(v + m + 1, right_n, depth, true);
      n = m;
    }
  }
  sbl_insertion_inline(v, n);
}

void sbl_best(int32_t *v, size_t n) {
  if (n < 2) {
    return;
  }
  unsigned log2n = 0;
  for (size_t m = n; m > 1; m >>= 1U) {
    ++log2n;
  }
  best(v, n, 2 * log2n, false);
}
