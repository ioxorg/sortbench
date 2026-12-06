//! Criterion benchmarks. Inputs match the other languages in this repo:
//! O(n²) sorts get 1,000 random `i32`s, everything else 10,000; values are
//! uniform in `[-100_000, 100_000)` (`f64` in `[0, 1)` for bucket sort).

use std::hint::black_box;

use criterion::{BatchSize, Criterion, criterion_group, criterion_main};
use sortbench::{
    bubble_sort, bucket_sort, counting_sort, heap_sort, insertion_sort, intro_sort, merge_sort,
    quick_sort, radix_sort, selection_sort, shell_sort, tim_sort,
};

const SMALL_N: usize = 1_000;
const LARGE_N: usize = 10_000;
const SEED: u64 = 42;

type Sort<T> = fn(&mut [T]);

/// Tiny deterministic PRNG (`SplitMix64`) so the benchmark needs no extra crates.
struct SplitMix64(u64);

impl SplitMix64 {
    fn next_u64(&mut self) -> u64 {
        self.0 = self.0.wrapping_add(0x9E37_79B9_7F4A_7C15);
        let mut z = self.0;
        z = (z ^ (z >> 30)).wrapping_mul(0xBF58_476D_1CE4_E5B9);
        z = (z ^ (z >> 27)).wrapping_mul(0x94D0_49BB_1331_11EB);
        z ^ (z >> 31)
    }
}

fn random_i32s(n: usize) -> Vec<i32> {
    let mut rng = SplitMix64(SEED);
    (0..n)
        .map(|_| i32::try_from(rng.next_u64() % 200_000).expect("< 200_000") - 100_000)
        .collect()
}

#[expect(clippy::cast_precision_loss, reason = "53 random bits fit exactly")]
fn random_f64s(n: usize) -> Vec<f64> {
    let mut rng = SplitMix64(SEED);
    (0..n)
        .map(|_| (rng.next_u64() >> 11) as f64 / (1u64 << 53) as f64)
        .collect()
}

fn bench<T: Clone>(c: &mut Criterion, name: &str, input: &[T], sort: Sort<T>) {
    c.bench_function(&format!("{name}/{}", input.len()), |b| {
        b.iter_batched_ref(
            || input.to_vec(),
            |v| sort(black_box(v)),
            BatchSize::SmallInput,
        );
    });
}

fn sorts(c: &mut Criterion) {
    let small = random_i32s(SMALL_N);
    let large = random_i32s(LARGE_N);

    let quadratic: [(&str, Sort<i32>); 3] = [
        ("bubble", bubble_sort),
        ("selection", selection_sort),
        ("insertion", insertion_sort),
    ];
    for (name, sort) in quadratic {
        bench(c, name, &small, sort);
    }

    let fast: [(&str, Sort<i32>); 8] = [
        ("shell", shell_sort),
        ("merge", merge_sort),
        ("quick", quick_sort),
        ("heap", heap_sort),
        ("intro", intro_sort),
        ("tim", tim_sort),
        ("counting", counting_sort),
        ("radix", radix_sort),
    ];
    for (name, sort) in fast {
        bench(c, name, &large, sort);
    }
    bench(c, "bucket", &random_f64s(LARGE_N), bucket_sort);

    // Baseline: the standard library's sort.
    bench(c, "std_sort_unstable", &large, <[i32]>::sort_unstable);
}

criterion_group!(benches, sorts);
criterion_main!(benches);
