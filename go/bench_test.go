package sortbench_test

import (
	"fmt"
	"math/rand/v2"
	"slices"
	"testing"

	sortbench "github.com/ioxorg/sortbench/go"
)

// Inputs match the other languages in this repo: O(n²) sorts get 1,000 random
// int32s, everything else 10,000; values are uniform in [-100_000, 100_000)
// (float64 in [0, 1) for bucket sort).
const (
	smallN = 1_000
	largeN = 10_000
	seed   = 42
)

func randomInt32s(n int) []int32 {
	rng := rand.New(rand.NewPCG(seed, seed))
	s := make([]int32, n)
	for i := range s {
		s[i] = rng.Int32N(200_000) - 100_000
	}
	return s
}

func randomFloat64s(n int) []float64 {
	rng := rand.New(rand.NewPCG(seed, seed))
	s := make([]float64, n)
	for i := range s {
		s[i] = rng.Float64()
	}
	return s
}

// benchSort times sort on a fresh copy of input each iteration; the copy is
// excluded from the measurement.
func benchSort[E any](b *testing.B, input []E, sort func([]E)) {
	b.Helper()
	work := make([]E, len(input))
	for b.Loop() {
		b.StopTimer()
		copy(work, input)
		b.StartTimer()
		sort(work)
	}
}

func BenchmarkSorts(b *testing.B) {
	small, large := randomInt32s(smallN), randomInt32s(largeN)
	quadratic := map[string]bool{"Bubble": true, "Selection": true, "Insertion": true}

	for _, s := range intSorts {
		input := large
		if quadratic[s.name] {
			input = small
		}
		b.Run(fmt.Sprintf("%s/%d", s.name, len(input)), func(b *testing.B) {
			benchSort(b, input, s.fn)
		})
	}
	b.Run(fmt.Sprintf("Bucket/%d", largeN), func(b *testing.B) {
		benchSort(b, randomFloat64s(largeN), sortbench.BucketSort)
	})
	b.Run(fmt.Sprintf("StdSlicesSort/%d", largeN), func(b *testing.B) {
		benchSort(b, large, slices.Sort[[]int32])
	})
}
