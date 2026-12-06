package sortbench

import "cmp"

// BubbleSort sorts s in ascending order with bubble sort.
//
// Each pass shrinks the range to the position of the last swap and the sort
// stops as soon as a pass makes no swaps, so sorted input costs O(n).
// Stable; O(n²) time, O(1) extra space.
func BubbleSort[S ~[]E, E cmp.Ordered](s S) {
	for end := len(s); end > 1; {
		lastSwap := 0
		for i := 1; i < end; i++ {
			if s[i] < s[i-1] {
				s[i-1], s[i] = s[i], s[i-1]
				lastSwap = i
			}
		}
		end = lastSwap
	}
}

// SelectionSort sorts s in ascending order with selection sort.
//
// Always O(n²) comparisons, but at most n-1 swaps.
// Not stable; O(1) extra space.
func SelectionSort[S ~[]E, E cmp.Ordered](s S) {
	for i := range len(s) - 1 {
		least := i
		for j := i + 1; j < len(s); j++ {
			if s[j] < s[least] {
				least = j
			}
		}
		s[i], s[least] = s[least], s[i]
	}
}

// InsertionSort sorts s in ascending order with insertion sort.
//
// O(n) on nearly-sorted input, which is why the hybrid sorts in this package
// use it for small ranges. Stable; O(n²) worst case, O(1) extra space.
func InsertionSort[S ~[]E, E cmp.Ordered](s S) {
	for i := 1; i < len(s); i++ {
		x := s[i]
		j := i
		for ; j > 0 && x < s[j-1]; j-- {
			s[j] = s[j-1]
		}
		s[j] = x
	}
}

// ShellSort sorts s in ascending order with Shell sort using Knuth's gap
// sequence (1, 4, 13, 40, ...).
//
// Not stable; roughly O(n^1.5) worst case, O(1) extra space.
func ShellSort[S ~[]E, E cmp.Ordered](s S) {
	n := len(s)
	gap := 1
	for gap < n/3 {
		gap = 3*gap + 1
	}
	for ; gap > 0; gap /= 3 {
		for i := gap; i < n; i++ {
			x := s[i]
			j := i
			for ; j >= gap && x < s[j-gap]; j -= gap {
				s[j] = s[j-gap]
			}
			s[j] = x
		}
	}
}
