package sortbench

import "cmp"

// MergeSort sorts s in ascending order with a top-down merge sort.
//
// It allocates one scratch buffer of len(s) elements and alternates between
// it and s, so no recursion level copies data back.
// Stable; O(n log n) time, O(n) extra space.
func MergeSort[S ~[]E, E cmp.Ordered](s S) {
	if len(s) < 2 {
		return
	}
	scratch := make([]E, len(s))
	copy(scratch, s)
	sortInto(scratch, s)
}

// sortInto sorts the elements of src into dst. Both must start out holding the
// same elements; src is used as scratch space.
func sortInto[E cmp.Ordered](src, dst []E) {
	n := len(dst)
	if n < 2 {
		return
	}
	mid := n / 2
	sortInto(dst[:mid], src[:mid])
	sortInto(dst[mid:], src[mid:])
	merge(src[:mid], src[mid:], dst)
}

// merge merges sorted left and right into out, taking from left on ties.
func merge[E cmp.Ordered](left, right, out []E) {
	i, j := 0, 0
	for k := range out {
		if j == len(right) || (i < len(left) && left[i] <= right[j]) {
			out[k] = left[i]
			i++
		} else {
			out[k] = right[j]
			j++
		}
	}
}

// QuickSort sorts s in ascending order with quicksort.
//
// Median-of-three pivot with Hoare-style partitioning (balanced on duplicate
// keys). Recurses into the smaller side only, so stack depth is O(log n).
// Not stable; O(n log n) average, O(n²) worst case.
func QuickSort[S ~[]E, E cmp.Ordered](s S) {
	for len(s) > 1 {
		p := partition(s)
		if p < len(s)-p-1 {
			QuickSort(s[:p])
			s = s[p+1:]
		} else {
			QuickSort(s[p+1:])
			s = s[:p]
		}
	}
}

// partition partitions s (len >= 2) around a median-of-three pivot and returns
// the pivot's final index.
func partition[E cmp.Ordered](s []E) int {
	n := len(s)
	mid := n / 2
	if n >= 3 {
		sort3(s, 0, mid, n-1)
	}
	s[0], s[mid] = s[mid], s[0]
	pivot := s[0]

	i, j := 1, n-1
	for {
		for i <= j && s[i] < pivot {
			i++
		}
		for i <= j && pivot < s[j] {
			j--
		}
		if i >= j {
			break
		}
		s[i], s[j] = s[j], s[i]
		i++
		j--
	}
	s[0], s[j] = s[j], s[0]
	return j
}

// sort3 orders s[a] <= s[b] <= s[c].
func sort3[E cmp.Ordered](s []E, a, b, c int) {
	if s[b] < s[a] {
		s[a], s[b] = s[b], s[a]
	}
	if s[c] < s[b] {
		s[b], s[c] = s[c], s[b]
		if s[b] < s[a] {
			s[a], s[b] = s[b], s[a]
		}
	}
}

// HeapSort sorts s in ascending order with heapsort.
//
// Not stable; O(n log n) in every case, O(1) extra space.
func HeapSort[S ~[]E, E cmp.Ordered](s S) {
	n := len(s)
	for root := n/2 - 1; root >= 0; root-- {
		siftDown(s, root, n)
	}
	for end := n - 1; end > 0; end-- {
		s[0], s[end] = s[end], s[0]
		siftDown(s, 0, end)
	}
}

// siftDown restores the max-heap property for the subtree at root within s[:end].
func siftDown[E cmp.Ordered](s []E, root, end int) {
	for {
		child := 2*root + 1
		if child >= end {
			return
		}
		if child+1 < end && s[child] < s[child+1] {
			child++
		}
		if s[child] <= s[root] {
			return
		}
		s[root], s[child] = s[child], s[root]
		root = child
	}
}
