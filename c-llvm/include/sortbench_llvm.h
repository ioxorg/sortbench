/**
 * @file sortbench_llvm.h
 * @brief The sortbench algorithms rewritten for clang/LLVM and specialized
 *        for the benchmark's element types.
 *
 * Unlike ../c (qsort-style `void *` + comparator), every function here works
 * on a concrete type, so the compiler sees plain integer comparisons. The
 * code uses clang features: vector extensions (lowered to NEON on Apple
 * silicon), branchless selects, and __builtin_expect hints.
 *
 * The twelve classic algorithms keep the shared design used by every other
 * language in the repo. sbl_best() is an extra, unrestricted entry: the
 * fastest int32 sort this project knows how to write.
 *
 * Functions that allocate return 0 on success, or ENOMEM / EINVAL.
 */
#ifndef SORTBENCH_LLVM_H
#define SORTBENCH_LLVM_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- O(n^2) and Shell sort -------------------------------------------- */
void sbl_bubble(int32_t *v, size_t n);
void sbl_selection(int32_t *v, size_t n);
void sbl_insertion(int32_t *v, size_t n);
void sbl_shell(int32_t *v, size_t n);

/* ---- O(n log n) ------------------------------------------------------- */
int sbl_merge(int32_t *v, size_t n);
void sbl_quick(int32_t *v, size_t n);
void sbl_heap(int32_t *v, size_t n);
void sbl_intro(int32_t *v, size_t n);
int sbl_tim(int32_t *v, size_t n);

/* ---- Non-comparison --------------------------------------------------- */
int sbl_counting(int32_t *v, size_t n);
int sbl_radix(int32_t *v, size_t n);
int sbl_bucket(double *v, size_t n);

/* ---- Unrestricted ----------------------------------------------------- */
/** Pattern-defeating-style introsort: branchless Lomuto partition, ninther
 *  pivot, equal-key skipping, heapsort fallback. Not stable. */
void sbl_best(int32_t *v, size_t n);

#ifdef __cplusplus
}
#endif

#endif /* SORTBENCH_LLVM_H */
