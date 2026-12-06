// Package sortbench implements classic sorting algorithms in idiomatic Go.
//
// Comparison sorts are generic over [cmp.Ordered] element types and accept any
// slice type whose underlying type is []E, mirroring the signature of
// [slices.Sort]. They sort in place.
//
// Non-comparison sorts operate on concrete types: [CountingSort] and
// [RadixSort] on int32, [BucketSort] on float64.
//
// Floating-point NaN values are not supported by any algorithm here.
package sortbench
