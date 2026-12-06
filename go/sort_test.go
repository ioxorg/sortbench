package sortbench_test

import (
	"encoding/binary"
	"fmt"
	"math"
	"math/rand/v2"
	"slices"
	"testing"

	sortbench "github.com/ioxorg/sortbench/go"
)

type intSort struct {
	name string
	fn   func([]int32)
}

// comparisonSorts instantiates every generic sort for int32.
var comparisonSorts = []intSort{
	{"Bubble", sortbench.BubbleSort[[]int32]},
	{"Selection", sortbench.SelectionSort[[]int32]},
	{"Insertion", sortbench.InsertionSort[[]int32]},
	{"Shell", sortbench.ShellSort[[]int32]},
	{"Merge", sortbench.MergeSort[[]int32]},
	{"Quick", sortbench.QuickSort[[]int32]},
	{"Heap", sortbench.HeapSort[[]int32]},
	{"Intro", sortbench.IntroSort[[]int32]},
	{"Tim", sortbench.TimSort[[]int32]},
}

// intSorts is every algorithm that can sort []int32.
var intSorts = append(slices.Clone(comparisonSorts),
	intSort{"Counting", sortbench.CountingSort},
	intSort{"Radix", sortbench.RadixSort},
)

func edgeCases() map[string][]int32 {
	cases := map[string][]int32{
		"empty":      {},
		"single":     {1},
		"pair":       {2, 1},
		"all-equal":  {3, 3, 3, 3},
		"mixed-sign": {5, -1, 3, -1, 0, 5, 2},
		"extremes":   {math.MaxInt32, math.MinInt32, 0, -1, 1},
	}
	sorted, reversed, dups, pipe := make([]int32, 300), make([]int32, 300), make([]int32, 300), make([]int32, 300)
	for i := range int32(300) {
		sorted[i] = i
		reversed[i] = 299 - i
		dups[i] = i % 7
		if i%2 == 0 {
			pipe[i] = i
		} else {
			pipe[i] = 300 - i
		}
	}
	cases["sorted"], cases["reversed"], cases["duplicates"], cases["organ-pipe"] = sorted, reversed, dups, pipe

	rng := rand.New(rand.NewPCG(1, 2))
	for _, n := range []int{10, 100, 1000} {
		r := make([]int32, n)
		for i := range r {
			r[i] = rng.Int32N(2*int32(n)) - int32(n)
		}
		cases[fmt.Sprintf("random-%d", n)] = r
	}
	return cases
}

func checkSorted[E float64 | int32](t *testing.T, sort func([]E), input []E) {
	t.Helper()
	want := slices.Clone(input)
	slices.Sort(want)
	got := slices.Clone(input)
	sort(got)
	if !slices.Equal(got, want) {
		t.Errorf("sort(%v)\n got: %v\nwant: %v", input, got, want)
	}
}

func TestIntSorts(t *testing.T) {
	t.Parallel()
	for _, s := range intSorts {
		t.Run(s.name, func(t *testing.T) {
			t.Parallel()
			for name, input := range edgeCases() {
				if s.name == "Counting" && name == "extremes" {
					continue // a 2^32-entry count table would need 32 GiB
				}
				t.Run(name, func(t *testing.T) {
					checkSorted(t, s.fn, input)
				})
			}
		})
	}
}

// TestGenericOverStrings checks the generic sorts work for a non-numeric type.
func TestGenericOverStrings(t *testing.T) {
	t.Parallel()
	sorts := map[string]func([]string){
		"Bubble": sortbench.BubbleSort[[]string], "Selection": sortbench.SelectionSort[[]string],
		"Insertion": sortbench.InsertionSort[[]string], "Shell": sortbench.ShellSort[[]string],
		"Merge": sortbench.MergeSort[[]string], "Quick": sortbench.QuickSort[[]string],
		"Heap": sortbench.HeapSort[[]string], "Intro": sortbench.IntroSort[[]string],
		"Tim": sortbench.TimSort[[]string],
	}
	for name, sort := range sorts {
		t.Run(name, func(t *testing.T) {
			t.Parallel()
			got := []string{"pear", "apple", "fig", "banana", "apple"}
			sort(got)
			if want := []string{"apple", "apple", "banana", "fig", "pear"}; !slices.Equal(got, want) {
				t.Errorf("got %v, want %v", got, want)
			}
		})
	}
}

func TestBucketSort(t *testing.T) {
	t.Parallel()
	cases := map[string][]float64{
		"empty":       {},
		"single":      {1.5},
		"all-equal":   {2, 2, 2},
		"mixed":       {0.5, -3.25, 1e9, -1e9, 0, 7},
		"infinite":    {math.Inf(1), 1, math.Inf(-1)},
		"all-neg-inf": {math.Inf(-1), math.Inf(-1)},
	}
	rng := rand.New(rand.NewPCG(3, 4))
	r := make([]float64, 1000)
	for i := range r {
		r[i] = rng.NormFloat64() * 1e3
	}
	cases["random-normal"] = r

	for name, input := range cases {
		t.Run(name, func(t *testing.T) {
			t.Parallel()
			checkSorted(t, sortbench.BucketSort, input)
		})
	}
}

func TestBucketSortPanicsOnNaN(t *testing.T) {
	t.Parallel()
	defer func() {
		if recover() == nil {
			t.Error("expected a panic for NaN input")
		}
	}()
	sortbench.BucketSort([]float64{1, math.NaN()})
}

// int32sFromBytes decodes fuzzer bytes into int32 values.
func int32sFromBytes(data []byte) []int32 {
	out := make([]int32, 0, len(data)/4)
	for ; len(data) >= 4; data = data[4:] {
		out = append(out, int32(binary.LittleEndian.Uint32(data)))
	}
	return out
}

// FuzzIntSorts checks every int32 sort against slices.Sort.
// Run with: go test -fuzz=FuzzIntSorts
func FuzzIntSorts(f *testing.F) {
	f.Add([]byte{})
	f.Add([]byte{1, 0, 0, 0, 255, 255, 255, 255, 0, 0, 0, 128})
	f.Fuzz(func(t *testing.T, data []byte) {
		input := int32sFromBytes(data)
		for _, s := range intSorts {
			if s.name == "Counting" {
				// Clamp to keep the count table small.
				clamped := slices.Clone(input)
				for i := range clamped {
					clamped[i] %= 1 << 16
				}
				checkSorted(t, s.fn, clamped)
				continue
			}
			checkSorted(t, s.fn, input)
		}
	})
}
