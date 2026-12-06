#include <string.h>

#include "internal.h"

void sb_bubble_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp) {
  /* Shrink the range to the last swap: everything after it is in place. */
  size_t end = n;
  while (end > 1) {
    size_t last_swap = 0;
    for (size_t i = 1; i < end; ++i) {
      if (sb_less(base, i, i - 1, size, cmp)) {
        sb_swap(sb_at(base, i - 1, size), sb_at(base, i, size), size);
        last_swap = i;
      }
    }
    end = last_swap;
  }
}

void sb_selection_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp) {
  for (size_t i = 0; i + 1 < n; ++i) {
    size_t least = i;
    for (size_t j = i + 1; j < n; ++j) {
      if (sb_less(base, j, least, size, cmp)) {
        least = j;
      }
    }
    if (least != i) {
      sb_swap(sb_at(base, i, size), sb_at(base, least, size), size);
    }
  }
}

/* Elements up to this size are held in a stack buffer while inserting. */
enum { INLINE_ELEM_MAX = 64 };

void sb_insertion_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp) {
  if (size > INLINE_ELEM_MAX) {
    /* Large elements: fall back to adjacent swaps (no temporary needed). */
    for (size_t i = 1; i < n; ++i) {
      for (size_t j = i; j > 0 && sb_less(base, j, j - 1, size, cmp); --j) {
        sb_swap(sb_at(base, j - 1, size), sb_at(base, j, size), size);
      }
    }
    return;
  }
  /* Hold element i aside, find its slot, then shift the block once. Repeated
   * swaps would re-read memory that was just written in an overlapping way,
   * which defeats store-to-load forwarding. */
  unsigned char tmp[INLINE_ELEM_MAX];
  for (size_t i = 1; i < n; ++i) {
    unsigned char *elem = sb_at(base, i, size);
    size_t j = i;
    while (j > 0 && cmp(elem, sb_at(base, j - 1, size)) < 0) {
      --j;
    }
    if (j != i) {
      memcpy(tmp, elem, size);
      memmove(sb_at(base, j + 1, size), sb_at(base, j, size), (i - j) * size);
      memcpy(sb_at(base, j, size), tmp, size);
    }
  }
}

void sb_shell_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp) {
  size_t gap = 1;
  while (gap < n / 3) {
    gap = (3 * gap) + 1;
  }
  for (; gap > 0; gap /= 3) {
    for (size_t i = gap; i < n; ++i) {
      for (size_t j = i; j >= gap && sb_less(base, j, j - gap, size, cmp); j -= gap) {
        sb_swap(sb_at(base, j - gap, size), sb_at(base, j, size), size);
      }
    }
  }
}
