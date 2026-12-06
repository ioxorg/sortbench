//! Hybrid sorts that combine simpler algorithms: introsort and Timsort.

const std = @import("std");
const mem = std.mem;
const Allocator = mem.Allocator;

const quadratic = @import("quadratic.zig");
const divide = @import("divide.zig");

const insertion_threshold = 16;

/// Introsort: quicksort that switches to heapsort once recursion exceeds
/// `2 * floor(log2(n))` levels, guaranteeing O(n log n). Small ranges finish
/// with insertion sort. Not stable.
pub fn intro(
    comptime T: type,
    items: []T,
    context: anytype,
    comptime lessThan: fn (@TypeOf(context), lhs: T, rhs: T) bool,
) void {
    if (items.len < 2) return;
    introLoop(T, items, 2 * std.math.log2_int(usize, items.len), context, lessThan);
}

fn introLoop(
    comptime T: type,
    items: []T,
    depth_limit: usize,
    context: anytype,
    comptime lessThan: fn (@TypeOf(context), lhs: T, rhs: T) bool,
) void {
    var s = items;
    var depth = depth_limit;
    while (s.len > insertion_threshold) {
        if (depth == 0) {
            divide.heap(T, s, context, lessThan);
            return;
        }
        depth -= 1;
        const p = divide.partition(T, s, context, lessThan);
        if (p < s.len - p - 1) {
            introLoop(T, s[0..p], depth, context, lessThan);
            s = s[p + 1 ..];
        } else {
            introLoop(T, s[p + 1 ..], depth, context, lessThan);
            s = s[0..p];
        }
    }
    quadratic.insertion(T, s, context, lessThan);
}

/// Simplified Timsort. Finds natural runs (reversing strictly descending
/// ones), extends short runs to `minrun` with insertion sort, then merges
/// adjacent runs pairwise. Unlike CPython's Timsort it has no galloping mode
/// or run-stack invariants. Stable; O(n) on sorted input, O(n log n) worst case.
pub fn tim(
    comptime T: type,
    gpa: Allocator,
    items: []T,
    context: anytype,
    comptime lessThan: fn (@TypeOf(context), lhs: T, rhs: T) bool,
) Allocator.Error!void {
    const n = items.len;
    if (n < 2) return;
    const min_run = minRunLength(n);

    // Run k is items[bounds[k]..bounds[k + 1]]; there are at most n runs.
    // A left run can exceed n / 2 after an odd run is carried over, so the
    // scratch buffer gets n elements.
    const bounds = try gpa.alloc(usize, n + 1);
    defer gpa.free(bounds);
    const scratch = try gpa.alloc(T, n);
    defer gpa.free(scratch);

    var count: usize = 0;
    bounds[count] = 0;
    count += 1;
    var start: usize = 0;
    while (start < n) {
        var end = naturalRunEnd(T, items, start, context, lessThan);
        if (end - start < min_run) {
            end = @min(start + min_run, n);
            quadratic.insertion(T, items[start..end], context, lessThan);
        }
        bounds[count] = end;
        count += 1;
        start = end;
    }

    // Merge adjacent runs pairwise, compacting `bounds` in place.
    while (count > 2) {
        var out: usize = 0;
        var k: usize = 0;
        while (k + 2 < count) : (k += 2) {
            const lo = bounds[k];
            const mid = bounds[k + 1];
            const hi = bounds[k + 2];
            const left = scratch[0 .. mid - lo];
            @memcpy(left, items[lo..mid]);
            mergeAdjacent(T, left, items[lo..hi], mid - lo, context, lessThan);
            bounds[out] = lo;
            out += 1;
        }
        while (k < count) : (k += 1) {
            bounds[out] = bounds[k];
            out += 1;
        }
        count = out;
    }
}

/// Merges `left` (a copy of `run[0..mid]`) with the sorted `run[mid..]` back
/// into `run`. Leftover right-run elements are already in place.
fn mergeAdjacent(
    comptime T: type,
    left: []const T,
    run: []T,
    mid: usize,
    context: anytype,
    comptime lessThan: fn (@TypeOf(context), lhs: T, rhs: T) bool,
) void {
    var i: usize = 0;
    var j = mid;
    var k: usize = 0;
    while (i < left.len and j < run.len) : (k += 1) {
        if (lessThan(context, run[j], left[i])) {
            run[k] = run[j];
            j += 1;
        } else {
            run[k] = left[i];
            i += 1;
        }
    }
    @memcpy(run[k..][0 .. left.len - i], left[i..]);
}

/// Returns the end of the run at `start`, reversing it if strictly descending.
fn naturalRunEnd(
    comptime T: type,
    items: []T,
    start: usize,
    context: anytype,
    comptime lessThan: fn (@TypeOf(context), lhs: T, rhs: T) bool,
) usize {
    const n = items.len;
    var end = start + 1;
    if (end == n) return end;
    if (lessThan(context, items[end], items[start])) {
        while (end < n and lessThan(context, items[end], items[end - 1])) end += 1;
        mem.reverse(T, items[start..end]);
    } else {
        while (end < n and !lessThan(context, items[end], items[end - 1])) end += 1;
    }
    return end;
}

/// Top 6 bits of `n`, plus one if any remaining bit is set (as in CPython).
fn minRunLength(len: usize) usize {
    var n = len;
    var r: usize = 0;
    while (n >= 64) {
        r |= n & 1;
        n >>= 1;
    }
    return n + r;
}
