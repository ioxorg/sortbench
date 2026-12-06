package sortbench

import (
	"math"
	"slices"
)

// CountingSort sorts s in ascending order with counting sort.
//
// O(n + k) time and O(k) extra space, where k = max - min + 1 is the value
// range: ideal when k is close to n, wasteful when it is not.
func CountingSort(s []int32) {
	if len(s) < 2 {
		return
	}
	lo, hi := slices.Min(s), slices.Max(s)
	// Widen before subtracting: hi - lo can overflow int32.
	counts := make([]int, int64(hi)-int64(lo)+1)
	for _, x := range s {
		counts[int64(x)-int64(lo)]++
	}
	i := 0
	for offset, c := range counts {
		v := int32(int64(lo) + int64(offset))
		for range c {
			s[i] = v
			i++
		}
	}
}

// RadixSort sorts s in ascending order with an LSD radix sort: four stable
// counting passes over one byte each. Flipping the sign bit maps int32 to
// uint32 keys that order negatives first. O(n) time, O(n) extra space.
func RadixSort(s []int32) {
	if len(s) < 2 {
		return
	}
	src := make([]uint32, len(s))
	for i, x := range s {
		src[i] = uint32(x) ^ 0x8000_0000
	}
	dst := make([]uint32, len(s))

	for shift := 0; shift < 32; shift += 8 {
		var counts [256]int
		for _, k := range src {
			counts[(k>>shift)&0xFF]++
		}
		// Exclusive prefix sum: counts[d] becomes the first slot for digit d.
		total := 0
		for d, c := range counts {
			counts[d] = total
			total += c
		}
		for _, k := range src {
			d := (k >> shift) & 0xFF
			dst[counts[d]] = k
			counts[d]++
		}
		src, dst = dst, src
	}

	for i, k := range src {
		s[i] = int32(k ^ 0x8000_0000)
	}
}

// BucketSort sorts s in ascending order with bucket sort.
//
// Values are spread over len(s) equal-width buckets between the minimum and
// maximum, each bucket is insertion-sorted, and the buckets are concatenated.
// Expected O(n) for uniform input, O(n²) if everything lands in one bucket.
//
// BucketSort panics if s contains NaN.
func BucketSort(s []float64) {
	n := len(s)
	if n < 2 {
		return
	}
	if slices.ContainsFunc(s, math.IsNaN) {
		panic("sortbench: BucketSort: NaN is not orderable")
	}
	lo, hi := slices.Min(s), slices.Max(s)
	width := hi - lo
	if width == 0 || math.IsInf(width, 0) || math.IsNaN(width) {
		// All equal, or an infinite/NaN range (e.g. inf - inf): use a comparison sort.
		slices.Sort(s)
		return
	}

	buckets := make([][]float64, n)
	for _, x := range s {
		i := min(int((x-lo)/width*float64(n-1)), n-1)
		buckets[i] = append(buckets[i], x)
	}
	out := s[:0]
	for _, b := range buckets {
		InsertionSort(b)
		out = append(out, b...)
	}
}
