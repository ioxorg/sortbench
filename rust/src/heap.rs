/// Sorts `v` in place with heapsort.
///
/// Builds a max-heap bottom-up in O(n), then repeatedly moves the maximum to
/// the end of the unsorted range. O(n log n) in every case with O(1) memory.
pub fn heap_sort<T: Ord>(v: &mut [T]) {
    let n = v.len();
    for root in (0..n / 2).rev() {
        sift_down(v, root, n);
    }
    for end in (1..n).rev() {
        v.swap(0, end);
        sift_down(v, 0, end);
    }
}

/// Restores the max-heap property for the subtree at `root`, considering only
/// `v[..end]`.
fn sift_down<T: Ord>(v: &mut [T], mut root: usize, end: usize) {
    loop {
        let mut child = 2 * root + 1;
        if child >= end {
            return;
        }
        if child + 1 < end && v[child] < v[child + 1] {
            child += 1;
        }
        if v[child] <= v[root] {
            return;
        }
        v.swap(root, child);
        root = child;
    }
}
