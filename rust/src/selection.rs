/// Sorts `v` in place with selection sort.
///
/// Always performs O(n²) comparisons but at most n - 1 swaps, which makes it
/// useful only when writes are much more expensive than reads.
pub fn selection_sort<T: Ord>(v: &mut [T]) {
    let n = v.len();
    for i in 0..n.saturating_sub(1) {
        let mut min = i;
        for j in i + 1..n {
            if v[j] < v[min] {
                min = j;
            }
        }
        if min != i {
            v.swap(i, min);
        }
    }
}
