/// Sorts `v` in place with Shell sort using Knuth's gap sequence (1, 4, 13, 40, …).
///
/// A gapped insertion sort: large gaps move elements far in few steps, and the
/// final gap of 1 is a plain insertion sort over nearly-sorted data.
pub fn shell_sort<T: Ord>(v: &mut [T]) {
    let n = v.len();
    let mut gap = 1;
    while gap < n / 3 {
        gap = 3 * gap + 1;
    }
    while gap > 0 {
        for i in gap..n {
            let mut j = i;
            while j >= gap && v[j] < v[j - gap] {
                v.swap(j - gap, j);
                j -= gap;
            }
        }
        gap /= 3;
    }
}
