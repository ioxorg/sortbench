/// Sorts `v` with a top-down merge sort.
///
/// Allocates one scratch buffer of `v.len()` elements and ping-pongs between it
/// and `v`, so no level of the recursion copies data back.
pub fn merge_sort<T: Ord + Clone>(v: &mut [T]) {
    if v.len() < 2 {
        return;
    }
    let mut scratch = v.to_vec();
    sort_into(&mut scratch, v);
}

/// Sorts the elements of `src` into `dst`. Both slices must start out holding
/// the same elements; `src` is used as scratch space.
fn sort_into<T: Ord + Clone>(src: &mut [T], dst: &mut [T]) {
    let n = dst.len();
    if n < 2 {
        return;
    }
    let mid = n / 2;
    // Sort each half of `dst` into `src`, then merge the halves back into `dst`.
    sort_into(&mut dst[..mid], &mut src[..mid]);
    sort_into(&mut dst[mid..], &mut src[mid..]);
    merge(&src[..mid], &src[mid..], dst);
}

/// Merges two sorted slices into `out`. Takes from `left` on ties, which keeps
/// the sort stable.
fn merge<T: Ord + Clone>(left: &[T], right: &[T], out: &mut [T]) {
    debug_assert_eq!(left.len() + right.len(), out.len());
    let (mut i, mut j) = (0, 0);
    for slot in out.iter_mut() {
        let take_left = j == right.len() || (i < left.len() && left[i] <= right[j]);
        if take_left {
            slot.clone_from(&left[i]);
            i += 1;
        } else {
            slot.clone_from(&right[j]);
            j += 1;
        }
    }
}
