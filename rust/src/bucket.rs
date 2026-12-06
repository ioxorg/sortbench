/// Sorts `v` with bucket sort.
///
/// Spreads the values over `n` equal-width buckets between the minimum and
/// maximum, insertion-sorts each bucket, and concatenates them. Expected O(n)
/// for uniformly distributed input, O(n²) if everything lands in one bucket.
///
/// # Panics
///
/// Panics if `v` contains NaN.
pub fn bucket_sort(v: &mut [f64]) {
    let n = v.len();
    if n < 2 {
        return;
    }
    assert!(
        !v.iter().any(|x| x.is_nan()),
        "bucket_sort: NaN is not orderable"
    );

    let (min, max) = v
        .iter()
        .fold((f64::INFINITY, f64::NEG_INFINITY), |(lo, hi), &x| {
            (lo.min(x), hi.max(x))
        });
    let width = max - min;
    if width == 0.0 || !width.is_finite() {
        // All equal, or an infinite/NaN range (e.g. inf - inf): use a comparison sort.
        v.sort_by(f64::total_cmp);
        return;
    }

    let mut buckets: Vec<Vec<f64>> = vec![Vec::new(); n];
    for &x in v.iter() {
        buckets[bucket_index(x, min, width, n)].push(x);
    }

    let mut out = 0;
    for bucket in &mut buckets {
        insertion_sort(bucket);
        v[out..out + bucket.len()].copy_from_slice(bucket);
        out += bucket.len();
    }
}

#[expect(
    clippy::cast_possible_truncation,
    clippy::cast_sign_loss,
    clippy::cast_precision_loss,
    reason = "the scaled value is in [0, n - 1] by construction"
)]
fn bucket_index(x: f64, min: f64, width: f64, n: usize) -> usize {
    let scaled = (x - min) / width * (n - 1) as f64;
    (scaled as usize).min(n - 1)
}

fn insertion_sort(v: &mut [f64]) {
    for i in 1..v.len() {
        let mut j = i;
        while j > 0 && v[j] < v[j - 1] {
            v.swap(j - 1, j);
            j -= 1;
        }
    }
}
