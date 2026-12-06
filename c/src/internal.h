/* Helpers shared between the translation units of the library. Not installed. */
#ifndef SORTBENCH_INTERNAL_H
#define SORTBENCH_INTERNAL_H

#include <stdbool.h>
#include <stddef.h>

#include "sortbench/sortbench.h"

/** Address of element @p i of an array of @p size-byte elements. */
static inline unsigned char *sb_at(void *base, size_t i, size_t size) {
  return (unsigned char *)base + (i * size);
}

/** Swaps two non-overlapping @p size-byte elements. */
static inline void sb_swap(void *a, void *b, size_t size) {
  unsigned char *p = a;
  unsigned char *q = b;
  for (size_t k = 0; k < size; ++k) {
    unsigned char tmp = p[k];
    p[k] = q[k];
    q[k] = tmp;
  }
}

/** True if element @p i is strictly less than element @p j. */
static inline bool sb_less(void *base, size_t i, size_t j, size_t size, sb_cmp_fn cmp) {
  return cmp(sb_at(base, i, size), sb_at(base, j, size)) < 0;
}

/** Partitions n >= 2 elements around a median-of-three pivot; returns its index. */
size_t sb_partition(void *base, size_t n, size_t size, sb_cmp_fn cmp);

#endif /* SORTBENCH_INTERNAL_H */
