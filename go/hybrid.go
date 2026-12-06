package sortbench

import (
	"cmp"
	"math/bits"
	"slices"
)

// insertionThreshold is the range length at or below which IntroSort switches
// to insertion sort.
const insertionThreshold = 16

// IntroSort sorts s in ascending order with introsort.
//
// Quicksort that switches to heapsort once recursion exceeds 2*floor(log2 n)
// levels, guaranteeing O(n log n); small ranges finish with insertion sort.
// Not stable; O(log n) extra space.
func IntroSort[S ~[]E, E cmp.Ordered](s S) {
	if len(s) < 2 {
		return
	}
	intro([]E(s), 2*(bits.Len(uint(len(s)))-1))
}

func intro[E cmp.Ordered](s []E, depth int) {
	for len(s) > insertionThreshold {
		if depth == 0 {
			HeapSort(s)
			return
		}
		depth--
		p := partition(s)
		if p < len(s)-p-1 {
			intro(s[:p], depth)
			s = s[p+1:]
		} else {
			intro(s[p+1:], depth)
			s = s[:p]
		}
	}
	InsertionSort(s)
}

// TimSort sorts s in ascending order with a simplified Timsort.
//
// It finds natural runs (reversing strictly descending ones), extends short
// runs to minrun with insertion sort, then merges adjacent runs pairwise.
// Unlike CPython's Timsort it has no galloping mode or run-stack invariants.
// Stable; O(n) on sorted input, O(n log n) worst case, O(n) extra space.
func TimSort[S ~[]E, E cmp.Ordered](s S) {
	n := len(s)
	if n < 2 {
		return
	}
	minRun := minRunLength(n)

	// Run k is s[bounds[k]:bounds[k+1]].
	bounds := []int{0}
	for start := 0; start < n; {
		end := naturalRunEnd(s, start)
		if end-start < minRun {
			end = min(start+minRun, n)
			InsertionSort(s[start:end])
		}
		bounds = append(bounds, end)
		start = end
	}

	scratch := make([]E, 0, n/2+1)
	for len(bounds) > 2 {
		merged := make([]int, 0, len(bounds)/2+2)
		k := 0
		for ; k+2 < len(bounds); k += 2 {
			lo, mid, hi := bounds[k], bounds[k+1], bounds[k+2]
			scratch = mergeAdjacent(s[lo:hi], mid-lo, scratch)
			merged = append(merged, lo)
		}
		bounds = append(merged, bounds[k:]...)
	}
}

// naturalRunEnd returns the end of the run starting at start, reversing it in
// place if it is strictly descending.
func naturalRunEnd[E cmp.Ordered](s []E, start int) int {
	n := len(s)
	end := start + 1
	if end == n {
		return end
	}
	if s[end] < s[start] {
		for end < n && s[end] < s[end-1] {
			end++
		}
		slices.Reverse(s[start:end])
	} else {
		for end < n && s[end] >= s[end-1] {
			end++
		}
	}
	return end
}

// minRunLength mirrors CPython: the top 6 bits of n, plus one if any of the
// remaining bits are set.
func minRunLength(n int) int {
	r := 0
	for n >= 64 {
		r |= n & 1
		n >>= 1
	}
	return n + r
}

// mergeAdjacent merges the sorted runs s[:mid] and s[mid:] in place, copying
// only the left run into scratch. It returns scratch for reuse.
func mergeAdjacent[E cmp.Ordered](s []E, mid int, scratch []E) []E {
	scratch = append(scratch[:0], s[:mid]...)
	i, j, k := 0, mid, 0
	for i < len(scratch) && j < len(s) {
		if s[j] < scratch[i] {
			s[k] = s[j]
			j++
		} else {
			s[k] = scratch[i]
			i++
		}
		k++
	}
	copy(s[k:], scratch[i:])
	return scratch
}
