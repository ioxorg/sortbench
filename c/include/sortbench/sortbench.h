/**
 * @file sortbench.h
 * @brief Classic sorting algorithms in portable C17.
 *
 * Comparison sorts follow the qsort(3) convention: they sort @p n elements of
 * @p size bytes starting at @p base, ordered by @p cmp, which returns a
 * negative, zero or positive value like strcmp(3).
 *
 * Functions that allocate scratch memory return 0 on success and a positive
 * errno value on failure (ENOMEM, EINVAL); the array is unchanged on failure.
 */
#ifndef SORTBENCH_SORTBENCH_H
#define SORTBENCH_SORTBENCH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Three-way comparison function, as used by qsort(3). */
typedef int (*sb_cmp_fn)(const void *lhs, const void *rhs);

/* ---- O(n^2) and Shell sort: in place, no allocation ------------------- */

/** Bubble sort with early exit. Stable. */
void sb_bubble_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp);
/** Selection sort: O(n^2) compares, at most n - 1 swaps. Not stable. */
void sb_selection_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp);
/** Insertion sort; O(n) on nearly-sorted input. Stable. */
void sb_insertion_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp);
/** Shell sort with Knuth's gaps (1, 4, 13, 40, ...). Not stable. */
void sb_shell_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp);

/* ---- O(n log n) ------------------------------------------------------- */

/** Top-down merge sort. Stable. Returns 0 or ENOMEM. */
int sb_merge_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp);
/** Quicksort: median-of-three, Hoare partition, O(log n) stack. Not stable. */
void sb_quick_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp);
/** Heapsort: O(n log n) worst case, O(1) memory. Not stable. */
void sb_heap_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp);
/** Introsort: quicksort falling back to heapsort. Not stable. */
void sb_intro_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp);
/** Simplified Timsort (natural runs + pairwise merging). Stable. Returns 0 or ENOMEM. */
int sb_tim_sort(void *base, size_t n, size_t size, sb_cmp_fn cmp);

/* ---- Non-comparison sorts --------------------------------------------- */

/** Counting sort; O(n + k) memory for value range k. Returns 0 or ENOMEM. */
int sb_counting_sort(int32_t *values, size_t n);
/** LSD radix sort, 4 passes of 8 bits. Returns 0 or ENOMEM. */
int sb_radix_sort(int32_t *values, size_t n);
/** Bucket sort. Returns 0, ENOMEM, or EINVAL if any value is NaN. */
int sb_bucket_sort(double *values, size_t n);

#ifdef __cplusplus
}
#endif

#endif /* SORTBENCH_SORTBENCH_H */
