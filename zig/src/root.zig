//! Classic sorting algorithms in idiomatic Zig.
//!
//! Comparison sorts follow the `std.sort` convention: they take the element
//! type, the slice, a context value and a comptime `lessThan` function, e.g.
//!
//!     sortbench.quick(i32, items, {}, std.sort.asc(i32));
//!
//! Sorts that need scratch memory (`merge`, `tim` and the non-comparison sorts)
//! take an `std.mem.Allocator` and return `error.OutOfMemory` on failure.
//! Non-comparison sorts work on concrete types: `counting` and `radix` on
//! `i32`, `bucket` on `f64`.

const quadratic = @import("quadratic.zig");
const divide = @import("divide.zig");
const hybrid = @import("hybrid.zig");
const distribution = @import("distribution.zig");

pub const bubble = quadratic.bubble;
pub const selection = quadratic.selection;
pub const insertion = quadratic.insertion;
pub const shell = quadratic.shell;

pub const merge = divide.merge;
pub const quick = divide.quick;
pub const heap = divide.heap;

pub const intro = hybrid.intro;
pub const tim = hybrid.tim;

pub const counting = distribution.counting;
pub const radix = distribution.radix;
pub const bucket = distribution.bucket;

test {
    _ = @import("tests.zig");
}
