/// Sorts `v` in place with bubble sort.
///
/// Stops early once a full pass makes no swaps, so already-sorted input is
/// O(n). Each pass also shrinks the range to the position of the last swap,
/// because everything after it is already in its final place.
pub fn bubble_sort<T: Ord>(v: &mut [T]) {
    let mut end = v.len();
    while end > 1 {
        let mut last_swap = 0;
        for i in 1..end {
            if v[i] < v[i - 1] {
                v.swap(i - 1, i);
                last_swap = i;
            }
        }
        end = last_swap;
    }
}
