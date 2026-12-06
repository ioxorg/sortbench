#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"

/* ---- Merge sort -------------------------------------------------------- */

/* Merges sorted left[0..nl) and right[0..nr) into out. Takes from left on
 * ties, which keeps the sort stable. */
static void merge(const unsigned char *left, size_t nl, const unsigned char *right, size_t nr,
                  unsigned char *out, size_t size, sb_cmp_fn cmp) {
  size_t i = 0;
  size_t j = 0;
  while (i < nl && j < nr) {
    if (cmp(right + (j * size), left + (i * size)) < 0) {
      memcpy(out, right + (j * size), size);
      ++j;
    } else {
      memcpy(out, left + (i * size), size);
      ++i;
    }
    out += size;
  }
  memcpy(out, left + (i * size), (nl - i) * size);
  memcpy(out + ((nl - i) * size), right + (j * size), (nr - j) * size);
}

/* Sorts the n elements of src into dst. Both start with identical contents;
 * src is used as scratch space. */
static void sort_into(unsigned char *src, unsigned char *dst, size_t n, size_t size,
                      sb_cmp_fn cmp) {
  if (n < 2) {
    return;
  }
  size_t mid = n / 2;
  sort_into(dst, src, mid, size, cmp);
  sort_into(dst + (mid * size), src + (mid * size), n - mid, size, cmp);
  merge(src, mid, src + (mid * size), n - mid, dst, size, cmp);
}

int sb_merge_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp) {
  if (n < 2) {
    return 0;
  }
  unsigned char *scratch = malloc(n * size);
  if (scratch == NULL) {
    return ENOMEM;
  }
  memcpy(scratch, base, n * size);
  sort_into(scratch, base, n, size, cmp);
  free(scratch);
  return 0;
}

/* ---- Quicksort --------------------------------------------------------- */

/* Orders base[a] <= base[b] <= base[c]. */
static void sort3(void *base, size_t a, size_t b, size_t c, size_t size, sb_cmp_fn cmp) {
  if (sb_less(base, b, a, size, cmp)) {
    sb_swap(sb_at(base, a, size), sb_at(base, b, size), size);
  }
  if (sb_less(base, c, b, size, cmp)) {
    sb_swap(sb_at(base, b, size), sb_at(base, c, size), size);
    if (sb_less(base, b, a, size, cmp)) {
      sb_swap(sb_at(base, a, size), sb_at(base, b, size), size);
    }
  }
}

size_t sb_partition(void *base, size_t n, size_t size, sb_cmp_fn cmp) {
  size_t mid = n / 2;
  if (n >= 3) {
    sort3(base, 0, mid, n - 1, size, cmp);
  }
  /* Park the pivot at index 0 so it stays put while partitioning. */
  sb_swap(sb_at(base, 0, size), sb_at(base, mid, size), size);

  size_t i = 1;
  size_t j = n - 1;
  for (;;) {
    while (i <= j && sb_less(base, i, 0, size, cmp)) {
      ++i;
    }
    while (i <= j && sb_less(base, 0, j, size, cmp)) {
      --j;
    }
    if (i >= j) {
      break;
    }
    sb_swap(sb_at(base, i, size), sb_at(base, j, size), size);
    ++i;
    --j;
  }
  sb_swap(sb_at(base, 0, size), sb_at(base, j, size), size);
  return j;
}

void sb_quick_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp) {
  /* Recurse into the smaller side, loop on the larger: O(log n) stack. */
  while (n > 1) {
    size_t p = sb_partition(base, n, size, cmp);
    size_t right_n = n - p - 1;
    if (p < right_n) {
      sb_quick_sort(base, p, size, cmp);
      base = sb_at(base, p + 1, size);
      n = right_n;
    } else {
      sb_quick_sort(sb_at(base, p + 1, size), right_n, size, cmp);
      n = p;
    }
  }
}

/* ---- Heapsort ---------------------------------------------------------- */

/* Restores the max-heap property for the subtree at root within base[0..end). */
static void sift_down(void *base, size_t root, size_t end, size_t size, sb_cmp_fn cmp) {
  for (;;) {
    size_t child = (2 * root) + 1;
    if (child >= end) {
      return;
    }
    if (child + 1 < end && sb_less(base, child, child + 1, size, cmp)) {
      ++child;
    }
    if (!sb_less(base, root, child, size, cmp)) {
      return;
    }
    sb_swap(sb_at(base, root, size), sb_at(base, child, size), size);
    root = child;
  }
}

void sb_heap_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp) {
  for (size_t root = n / 2; root-- > 0;) {
    sift_down(base, root, n, size, cmp);
  }
  for (size_t end = n; end-- > 1;) {
    sb_swap(sb_at(base, 0, size), sb_at(base, end, size), size);
    sift_down(base, 0, end, size, cmp);
  }
}
