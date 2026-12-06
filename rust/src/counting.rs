/// Sorts `v` in place with counting sort.
///
/// Runs in O(n + k) time and O(k) memory, where `k = max - min + 1` is the
/// value range. Excellent when `k` is close to `n`, wasteful when it is not.
///
/// # Panics
///
/// Panics if the count table (`k` entries) cannot be allocated.
pub fn counting_sort(v: &mut [i32]) {
    let (Some(&min), Some(&max)) = (v.iter().min(), v.iter().max()) else {
        return;
    };
    // `max - min` can overflow i32 (e.g. i32::MIN..=i32::MAX), so widen first.
    let range = usize::try_from(i64::from(max) - i64::from(min) + 1)
        .expect("value range must fit in memory");
    let mut counts = vec![0usize; range];
    for &x in v.iter() {
        counts[offset(x, min)] += 1;
    }

    let mut out = v.iter_mut();
    for (value, &count) in (i64::from(min)..).zip(&counts) {
        let value = i32::try_from(value).expect("value lies within [min, max]");
        for slot in out.by_ref().take(count) {
            *slot = value;
        }
    }
}

fn offset(x: i32, min: i32) -> usize {
    usize::try_from(i64::from(x) - i64::from(min)).expect("x >= min")
}
