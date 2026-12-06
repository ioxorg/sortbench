/// Sorts `v` with an LSD (least-significant digit first) radix sort.
///
/// Four stable counting passes, one per byte. Signed values are mapped to
/// unsigned keys by flipping the sign bit, so negatives order before positives.
/// O(n) time with an `n`-element scratch buffer.
pub fn radix_sort(v: &mut [i32]) {
    if v.len() < 2 {
        return;
    }
    let mut src: Vec<u32> = v.iter().map(|&x| key(x)).collect();
    let mut dst = vec![0u32; v.len()];

    for shift in (0..32).step_by(8) {
        let mut counts = [0usize; 256];
        for &k in &src {
            counts[digit(k, shift)] += 1;
        }
        // Exclusive prefix sum: counts[d] becomes the first slot for digit d.
        let mut total = 0;
        for c in &mut counts {
            (*c, total) = (total, total + *c);
        }
        for &k in &src {
            let d = digit(k, shift);
            dst[counts[d]] = k;
            counts[d] += 1;
        }
        std::mem::swap(&mut src, &mut dst);
    }

    for (slot, &k) in v.iter_mut().zip(&src) {
        *slot = from_key(k);
    }
}

fn key(x: i32) -> u32 {
    x.cast_unsigned() ^ 0x8000_0000
}

fn from_key(k: u32) -> i32 {
    (k ^ 0x8000_0000).cast_signed()
}

fn digit(k: u32, shift: u32) -> usize {
    ((k >> shift) & 0xFF) as usize
}
