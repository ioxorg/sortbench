/* Helpers shared between the translation units. Not installed. */
#ifndef SORTBENCH_LLVM_INTERNAL_H
#define SORTBENCH_LLVM_INTERNAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "sortbench_llvm.h"

#ifndef __clang__
#error "c-llvm is written for clang: it uses clang vector extensions and builtins"
#endif

#define SBL_LIKELY(x) __builtin_expect(!!(x), 1)
#define SBL_UNLIKELY(x) __builtin_expect(!!(x), 0)

/** Four int32 lanes; clang lowers operations on it to NEON on arm64. */
typedef int32_t sbl_i32x4 __attribute__((ext_vector_type(4)));

static inline int32_t sbl_min(int32_t a, int32_t b) {
  return a < b ? a : b;
}
static inline int32_t sbl_max(int32_t a, int32_t b) {
  return a < b ? b : a;
}

static inline void sbl_swap(int32_t *a, int32_t *b) {
  int32_t t = *a;
  *a = *b;
  *b = t;
}

/** Orders v[a] <= v[b] <= v[c] with min/max only (compiles to csel, no branches). */
static inline void sbl_sort3(int32_t *v, size_t a, size_t b, size_t c) {
  int32_t x = v[a];
  int32_t y = v[b];
  int32_t z = v[c];
  int32_t lo = sbl_min(x, y);
  int32_t hi = sbl_max(x, y);
  int32_t top = sbl_max(hi, z);
  hi = sbl_min(hi, z);
  v[a] = sbl_min(lo, hi);
  v[b] = sbl_max(lo, hi);
  v[c] = top;
}

/** Insertion sort that keeps the element in a register and shifts the block.
 *  If the element is a new minimum it is placed with one memmove, so the
 *  inner loop needs no `j > 0` bounds check ("unguarded" insertion). */
static inline void sbl_insertion_inline(int32_t *v, size_t n) {
  for (size_t i = 1; i < n; ++i) {
    int32_t x = v[i];
    if (x < v[0]) {
      memmove(v + 1, v, i * sizeof *v);
      v[0] = x;
      continue;
    }
    size_t j = i;
    while (x < v[j - 1]) {
      v[j] = v[j - 1];
      --j;
    }
    v[j] = x;
  }
}

/** Median-of-three Hoare partition shared by quicksort and introsort.
 *  Requires n >= 2; returns the pivot's final index. */
size_t sbl_partition(int32_t *v, size_t n);

#endif /* SORTBENCH_LLVM_INTERNAL_H */
