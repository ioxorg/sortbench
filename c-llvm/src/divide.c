#include <errno.h>
#include <stdlib.h>

#include "internal.h"

/* ---- Merge sort -------------------------------------------------------- */

/* Branchless merge: the comparison result advances exactly one of the two
 * cursors, so random data causes no branch mispredictions. Takes from the
 * left on ties (stable). */
static void merge_into(const int32_t *left, size_t nl, const int32_t *right, size_t nr,
                       int32_t *out) {
  size_t i = 0;
  size_t j = 0;
  size_t k = 0;
  while (i < nl && j < nr) {
    int32_t a = left[i];
    int32_t b = right[j];
    bool take_right = b < a;
    out[k++] = take_right ? b : a;
    j += (size_t)take_right;
    i += (size_t)!take_right;
  }
  memcpy(out + k, left + i, (nl - i) * sizeof *out);
  memcpy(out + k + (nl - i), right + j, (nr - j) * sizeof *out);
}

/* Sorts the elements of src into dst (same contents on entry; src is scratch). */
static void sort_into(int32_t *src, int32_t *dst, size_t n) {
  if (n < 2) {
    return;
  }
  size_t mid = n / 2;
  sort_into(dst, src, mid);
  sort_into(dst + mid, src + mid, n - mid);
  merge_into(src, mid, src + mid, n - mid, dst);
}

int sbl_merge(int32_t *v, size_t n) {
  if (n < 2) {
    return 0;
  }
  int32_t *scratch = malloc(n * sizeof *scratch);
  if (SBL_UNLIKELY(scratch == NULL)) {
    return ENOMEM;
  }
  memcpy(scratch, v, n * sizeof *v);
  sort_into(scratch, v, n);
  free(scratch);
  return 0;
}

/* ---- Quicksort --------------------------------------------------------- */

size_t sbl_partition(int32_t *v, size_t n) {
  size_t mid = n / 2;
  if (n >= 3) {
    sbl_sort3(v, 0, mid, n - 1);
  }
  sbl_swap(&v[0], &v[mid]);
  const int32_t pivot = v[0]; /* kept in a register for the whole scan */

  size_t i = 1;
  size_t j = n - 1;
  for (;;) {
    while (i <= j && v[i] < pivot) {
      ++i;
    }
    while (i <= j && pivot < v[j]) {
      --j;
    }
    if (i >= j) {
      break;
    }
    sbl_swap(&v[i], &v[j]);
    ++i;
    --j;
  }
  v[0] = v[j];
  v[j] = pivot;
  return j;
}

void sbl_quick(int32_t *v, size_t n) {
  while (n > 1) {
    size_t p = sbl_partition(v, n);
    size_t right_n = n - p - 1;
    if (p < right_n) {
      sbl_quick(v, p);
      v += p + 1;
      n = right_n;
    } else {
      sbl_quick(v + p + 1, right_n);
      n = p;
    }
  }
}

/* ---- Heapsort ---------------------------------------------------------- */

/* Sift-down with a "hole": the root value stays in a register and children
 * are moved up into the hole, one store per level instead of a swap. */
static void sift_down(int32_t *v, size_t root, size_t end) {
  const int32_t x = v[root];
  for (;;) {
    size_t child = (2 * root) + 1;
    if (child >= end) {
      break;
    }
    if (child + 1 < end) {
      child += (size_t)(v[child] < v[child + 1]);
    }
    if (!(x < v[child])) {
      break;
    }
    v[root] = v[child];
    root = child;
  }
  v[root] = x;
}

void sbl_heap(int32_t *v, size_t n) {
  for (size_t root = n / 2; root-- > 0;) {
    sift_down(v, root, n);
  }
  for (size_t end = n; end-- > 1;) {
    sbl_swap(&v[0], &v[end]);
    sift_down(v, 0, end);
  }
}
