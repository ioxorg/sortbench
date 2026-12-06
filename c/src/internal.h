/* Helpers shared between the translation units of the library. Not installed. */
#ifndef SORTBENCH_INTERNAL_H
#define SORTBENCH_INTERNAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "sortbench/sortbench.h"

/** Address of element @p i of an array of @p size-byte elements. */
static inline unsigned char *sb_at(void *base, size_t i, size_t size) {
  return (unsigned char *)base + (i * size);
}

/** Swaps two non-overlapping @p size-byte elements.
 *
 * 4- and 8-byte elements (the common case) are swapped as whole words. A
 * byte-wise loop would compile to several 1-byte stores, and the next read of
 * that element as a word would then miss store-to-load forwarding and stall.
 * memcpy keeps this free of alignment and strict-aliasing problems; compilers
 * lower fixed-size memcpy to a single load/store. */
static inline void sb_swap(void *a, void *b, size_t size) {
  switch (size) {
  case sizeof(uint32_t): {
    uint32_t x;
    uint32_t y;
    memcpy(&x, a, sizeof x);
    memcpy(&y, b, sizeof y);
    memcpy(a, &y, sizeof y);
    memcpy(b, &x, sizeof x);
    return;
  }
  case sizeof(uint64_t): {
    uint64_t x;
    uint64_t y;
    memcpy(&x, a, sizeof x);
    memcpy(&y, b, sizeof y);
    memcpy(a, &y, sizeof y);
    memcpy(b, &x, sizeof x);
    return;
  }
  default: {
    unsigned char *p = a;
    unsigned char *q = b;
    for (size_t k = 0; k < size; ++k) {
      unsigned char tmp = p[k];
      p[k] = q[k];
      q[k] = tmp;
    }
  }
  }
}

/** True if element @p i is strictly less than element @p j. */
static inline bool sb_less(void *base, size_t i, size_t j, size_t size, sb_cmp_fn cmp) {
  return cmp(sb_at(base, i, size), sb_at(base, j, size)) < 0;
}

/** Partitions n >= 2 elements around a median-of-three pivot; returns its index. */
size_t sb_partition(void *base, size_t n, size_t size, sb_cmp_fn cmp);

#endif /* SORTBENCH_INTERNAL_H */
