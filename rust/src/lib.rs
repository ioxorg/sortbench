//! Classic sorting algorithms implemented in idiomatic, safe Rust.
//!
//! Comparison sorts are generic over [`Ord`] and sort a mutable slice in place.
//! Sorts that need scratch space (merge sort, Timsort) additionally require
//! [`Clone`]. Non-comparison sorts work on concrete numeric types:
//! [`counting_sort`] and [`radix_sort`] on `i32`, [`bucket_sort`] on `f64`.
//!
//! | Algorithm        | Best       | Average    | Worst      | Memory   | Stable |
//! |------------------|------------|------------|------------|----------|--------|
//! | [`bubble_sort`]    | n          | n²         | n²         | 1        | yes    |
//! | [`selection_sort`] | n²         | n²         | n²         | 1        | no     |
//! | [`insertion_sort`] | n          | n²         | n²         | 1        | yes    |
//! | [`shell_sort`]     | n log n    | ~n^1.25    | n^1.5      | 1        | no     |
//! | [`merge_sort`]     | n log n    | n log n    | n log n    | n        | yes    |
//! | [`quick_sort`]     | n log n    | n log n    | n²         | log n    | no     |
//! | [`heap_sort`]      | n log n    | n log n    | n log n    | 1        | no     |
//! | [`intro_sort`]     | n log n    | n log n    | n log n    | log n    | no     |
//! | [`tim_sort`]       | n          | n log n    | n log n    | n        | yes    |
//! | [`counting_sort`]  | n + k      | n + k      | n + k      | k        | n/a    |
//! | [`radix_sort`]     | n          | n          | n          | n        | n/a    |
//! | [`bucket_sort`]    | n          | n          | n²         | n        | n/a    |

mod bubble;
mod bucket;
mod counting;
mod heap;
mod insertion;
mod intro;
mod merge;
mod quick;
mod radix;
mod selection;
mod shell;
mod tim;

pub use bubble::bubble_sort;
pub use bucket::bucket_sort;
pub use counting::counting_sort;
pub use heap::heap_sort;
pub use insertion::insertion_sort;
pub use intro::intro_sort;
pub use merge::merge_sort;
pub use quick::quick_sort;
pub use radix::radix_sort;
pub use selection::selection_sort;
pub use shell::shell_sort;
pub use tim::tim_sort;
