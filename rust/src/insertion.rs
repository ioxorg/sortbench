/// Sorts `v` in place with insertion sort.
///
/// O(n) on nearly-sorted input, which is why hybrid sorts ([`crate::intro_sort`],
/// [`crate::tim_sort`]) use it for small or almost-ordered ranges.
pub fn insertion_sort<T: Ord>(v: &mut [T]) {
    for i in 1..v.len() {
        let mut j = i;
        while j > 0 && v[j] < v[j - 1] {
            v.swap(j - 1, j);
            j -= 1;
        }
    }
}
