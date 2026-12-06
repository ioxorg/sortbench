#include "internal.h"

void sbl_bubble(int32_t *v, size_t n) {
  /* The pass "carries" the running maximum in a register instead of swapping
   * through memory: each element is loaded once and stored once, and the
   * comparison becomes two selects (csel) rather than a branch. */
  size_t end = n;
  while (end > 1) {
    size_t last_swap = 0;
    int32_t carry = v[0];
    for (size_t i = 1; i < end; ++i) {
      int32_t x = v[i];
      bool swap = x < carry;
      v[i - 1] = swap ? x : carry;
      carry = swap ? carry : x;
      last_swap = swap ? i : last_swap;
    }
    v[end - 1] = carry;
    end = last_swap;
  }
}

/* Index of the first minimum of v[0..n), n >= 1. The minimum value is found
 * with 16 lanes at a time (four NEON registers, so four independent
 * dependency chains), then a short scalar scan finds its first position. */
static size_t first_min_index(const int32_t *v, size_t n) {
  int32_t m = v[0];
  size_t k = 1;
  if (n >= 16) {
    sbl_i32x4 a;
    sbl_i32x4 b;
    sbl_i32x4 c;
    sbl_i32x4 d;
    memcpy(&a, v, sizeof a);
    memcpy(&b, v + 4, sizeof b);
    memcpy(&c, v + 8, sizeof c);
    memcpy(&d, v + 12, sizeof d);
    for (k = 16; k + 16 <= n; k += 16) {
      sbl_i32x4 x;
      memcpy(&x, v + k, sizeof x);
      a = __builtin_elementwise_min(a, x);
      memcpy(&x, v + k + 4, sizeof x);
      b = __builtin_elementwise_min(b, x);
      memcpy(&x, v + k + 8, sizeof x);
      c = __builtin_elementwise_min(c, x);
      memcpy(&x, v + k + 12, sizeof x);
      d = __builtin_elementwise_min(d, x);
    }
    m = __builtin_reduce_min(__builtin_elementwise_min(__builtin_elementwise_min(a, b),
                                                       __builtin_elementwise_min(c, d)));
  }
  for (; k < n; ++k) {
    m = sbl_min(m, v[k]);
  }
  size_t idx = 0;
  while (v[idx] != m) {
    ++idx;
  }
  return idx;
}

void sbl_selection(int32_t *v, size_t n) {
  for (size_t i = 0; i + 1 < n; ++i) {
    size_t least = i + first_min_index(v + i, n - i);
    sbl_swap(&v[i], &v[least]);
  }
}

void sbl_insertion(int32_t *v, size_t n) {
  sbl_insertion_inline(v, n);
}

void sbl_shell(int32_t *v, size_t n) {
  size_t gap = 1;
  while (gap < n / 3) {
    gap = (3 * gap) + 1;
  }
  for (; gap > 0; gap /= 3) {
    for (size_t i = gap; i < n; ++i) {
      int32_t x = v[i];
      size_t j = i;
      while (j >= gap && x < v[j - gap]) {
        v[j] = v[j - gap];
        j -= gap;
      }
      v[j] = x;
    }
  }
}
