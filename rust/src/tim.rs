use crate::insertion_sort;

/// Sorts `v` with a simplified Timsort.
///
/// 1. Scan for natural runs (non-descending, or strictly descending ones,
///    which are reversed in place).
/// 2. Extend runs shorter than `minrun` with insertion sort.
/// 3. Merge adjacent runs pairwise until one run remains.
///
/// Compared with `CPython`'s Timsort this skips galloping mode and the run-stack
/// invariants, but keeps the key properties: stable, O(n) on sorted or
/// reverse-sorted input, O(n log n) worst case.
pub fn tim_sort<T: Ord + Clone>(v: &mut [T]) {
    let n = v.len();
    if n < 2 {
        return;
    }
    let min_run = min_run_length(n);

    // `bounds` holds run boundaries: run k is v[bounds[k]..bounds[k + 1]].
    let mut bounds = vec![0];
    let mut start = 0;
    while start < n {
        let mut end = natural_run_end(v, start);
        if end - start < min_run {
            end = (start + min_run).min(n);
            insertion_sort(&mut v[start..end]);
        }
        bounds.push(end);
        start = end;
    }

    let mut scratch = Vec::with_capacity(n / 2 + 1);
    while bounds.len() > 2 {
        let mut merged = Vec::with_capacity(bounds.len() / 2 + 2);
        let mut k = 0;
        while k + 2 < bounds.len() {
            let (lo, mid, hi) = (bounds[k], bounds[k + 1], bounds[k + 2]);
            merge_adjacent(&mut v[lo..hi], mid - lo, &mut scratch);
            merged.push(lo);
            k += 2;
        }
        // An odd run out is carried over unchanged.
        merged.extend_from_slice(&bounds[k..]);
        bounds = merged;
    }
}

/// Returns the end (exclusive) of the natural run starting at `start`,
/// reversing it first if it is strictly descending.
fn natural_run_end<T: Ord>(v: &mut [T], start: usize) -> usize {
    let n = v.len();
    let mut end = start + 1;
    if end == n {
        return end;
    }
    if v[end] < v[start] {
        // Strictly descending: reversing keeps equal elements in order.
        while end < n && v[end] < v[end - 1] {
            end += 1;
        }
        v[start..end].reverse();
    } else {
        while end < n && v[end] >= v[end - 1] {
            end += 1;
        }
    }
    end
}

/// Same computation as `CPython`: take the top 6 bits of `n`, adding one if any
/// of the remaining bits are set. Result is in `32..=64` for `n >= 64`.
fn min_run_length(mut n: usize) -> usize {
    let mut r = 0;
    while n >= 64 {
        r |= n & 1;
        n >>= 1;
    }
    n + r
}

/// Merges the sorted runs `v[..mid]` and `v[mid..]` in place, copying only the
/// left run into `scratch`.
fn merge_adjacent<T: Ord + Clone>(v: &mut [T], mid: usize, scratch: &mut Vec<T>) {
    scratch.clear();
    scratch.extend_from_slice(&v[..mid]);
    let (mut i, mut j, mut k) = (0, mid, 0);
    while i < scratch.len() && j < v.len() {
        if v[j] < scratch[i] {
            v.swap(k, j);
            j += 1;
        } else {
            v[k].clone_from(&scratch[i]);
            i += 1;
        }
        k += 1;
    }
    // Whatever is left of the right run is already in place.
    for item in &scratch[i..] {
        v[k].clone_from(item);
        k += 1;
    }
}
