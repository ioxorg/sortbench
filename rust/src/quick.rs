/// Sorts `v` in place with quicksort.
///
/// Uses a median-of-three pivot and Hoare-style partitioning, which stays
/// balanced on inputs with many duplicates. It recurses into the smaller
/// partition and loops on the larger one, bounding stack depth to O(log n).
/// Worst case is still O(n²); see [`crate::intro_sort`] for a guaranteed bound.
pub fn quick_sort<T: Ord>(mut v: &mut [T]) {
    while v.len() > 1 {
        let p = partition(v);
        let (left, rest) = v.split_at_mut(p);
        let right = &mut rest[1..];
        if left.len() < right.len() {
            quick_sort(left);
            v = right;
        } else {
            quick_sort(right);
            v = left;
        }
    }
}

/// Partitions `v` around a median-of-three pivot and returns the pivot's final
/// index. Everything before it is `<=` the pivot and everything after is `>=`.
///
/// `v` must contain at least two elements.
pub(crate) fn partition<T: Ord>(v: &mut [T]) -> usize {
    let n = v.len();
    debug_assert!(n >= 2);
    let mid = n / 2;
    if n >= 3 {
        sort3(v, 0, mid, n - 1);
    }
    // Park the pivot at the front so it stays put while we partition.
    v.swap(0, mid);

    let (mut i, mut j) = (1, n - 1);
    loop {
        while i <= j && v[i] < v[0] {
            i += 1;
        }
        while i <= j && v[0] < v[j] {
            j -= 1;
        }
        if i >= j {
            break;
        }
        v.swap(i, j);
        i += 1;
        j -= 1;
    }
    v.swap(0, j);
    j
}

/// Orders `v[a] <= v[b] <= v[c]`.
fn sort3<T: Ord>(v: &mut [T], a: usize, b: usize, c: usize) {
    if v[b] < v[a] {
        v.swap(a, b);
    }
    if v[c] < v[b] {
        v.swap(b, c);
        if v[b] < v[a] {
            v.swap(a, b);
        }
    }
}
