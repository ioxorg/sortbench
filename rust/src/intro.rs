use crate::{heap_sort, insertion_sort, quick::partition};

/// Ranges at or below this length are finished with insertion sort.
const INSERTION_THRESHOLD: usize = 16;

/// Sorts `v` in place with introsort.
///
/// Quicksort that watches its own recursion depth: past `2·⌊log₂ n⌋` levels it
/// switches to heapsort, guaranteeing O(n log n). Small ranges are finished
/// with insertion sort. This is the scheme used by most C++ `std::sort`s.
pub fn intro_sort<T: Ord>(v: &mut [T]) {
    if v.len() < 2 {
        return;
    }
    let depth_limit = 2 * v.len().ilog2();
    intro(v, depth_limit);
}

fn intro<T: Ord>(mut v: &mut [T], mut depth: u32) {
    while v.len() > INSERTION_THRESHOLD {
        if depth == 0 {
            heap_sort(v);
            return;
        }
        depth -= 1;
        let p = partition(v);
        let (left, rest) = v.split_at_mut(p);
        let right = &mut rest[1..];
        if left.len() < right.len() {
            intro(left, depth);
            v = right;
        } else {
            intro(right, depth);
            v = left;
        }
    }
    insertion_sort(v);
}
