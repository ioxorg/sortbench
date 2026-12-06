//! O(n log n) divide-and-conquer sorts: merge sort, quicksort and heapsort.

const std = @import("std");
const mem = std.mem;
const Allocator = mem.Allocator;

/// Top-down merge sort. Allocates one scratch buffer of `items.len` elements
/// and alternates between it and `items`, so no level copies data back.
/// Stable; O(n log n) time, O(n) memory.
pub fn merge(
    comptime T: type,
    gpa: Allocator,
    items: []T,
    context: anytype,
    comptime lessThan: fn (@TypeOf(context), lhs: T, rhs: T) bool,
) Allocator.Error!void {
    if (items.len < 2) return;
    const scratch = try gpa.dupe(T, items);
    defer gpa.free(scratch);
    sortInto(T, scratch, items, context, lessThan);
}

/// Sorts the elements of `src` into `dst`. Both must start with identical
/// contents; `src` is used as scratch space.
fn sortInto(
    comptime T: type,
    src: []T,
    dst: []T,
    context: anytype,
    comptime lessThan: fn (@TypeOf(context), lhs: T, rhs: T) bool,
) void {
    const n = dst.len;
    if (n < 2) return;
    const mid = n / 2;
    sortInto(T, dst[0..mid], src[0..mid], context, lessThan);
    sortInto(T, dst[mid..], src[mid..], context, lessThan);
    mergeInto(T, src[0..mid], src[mid..], dst, context, lessThan);
}

/// Merges sorted `left` and `right` into `out`, taking from `left` on ties.
pub fn mergeInto(
    comptime T: type,
    left: []const T,
    right: []const T,
    out: []T,
    context: anytype,
    comptime lessThan: fn (@TypeOf(context), lhs: T, rhs: T) bool,
) void {
    std.debug.assert(left.len + right.len == out.len);
    var i: usize = 0;
    var j: usize = 0;
    for (out) |*slot| {
        if (j == right.len or (i < left.len and !lessThan(context, right[j], left[i]))) {
            slot.* = left[i];
            i += 1;
        } else {
            slot.* = right[j];
            j += 1;
        }
    }
}

/// Quicksort with a median-of-three pivot and Hoare-style partitioning
/// (balanced on duplicate keys). Recurses into the smaller side only, so the
/// stack depth is O(log n). Not stable; O(n²) worst case.
pub fn quick(
    comptime T: type,
    items: []T,
    context: anytype,
    comptime lessThan: fn (@TypeOf(context), lhs: T, rhs: T) bool,
) void {
    var s = items;
    while (s.len > 1) {
        const p = partition(T, s, context, lessThan);
        if (p < s.len - p - 1) {
            quick(T, s[0..p], context, lessThan);
            s = s[p + 1 ..];
        } else {
            quick(T, s[p + 1 ..], context, lessThan);
            s = s[0..p];
        }
    }
}

/// Partitions `items` (at least two elements) around a median-of-three pivot
/// and returns the pivot's final index.
pub fn partition(
    comptime T: type,
    items: []T,
    context: anytype,
    comptime lessThan: fn (@TypeOf(context), lhs: T, rhs: T) bool,
) usize {
    const n = items.len;
    std.debug.assert(n >= 2);
    const mid = n / 2;
    if (n >= 3) sort3(T, items, 0, mid, n - 1, context, lessThan);
    mem.swap(T, &items[0], &items[mid]);
    const pivot = items[0];

    var i: usize = 1;
    var j: usize = n - 1;
    while (true) {
        while (i <= j and lessThan(context, items[i], pivot)) i += 1;
        while (i <= j and lessThan(context, pivot, items[j])) j -= 1;
        if (i >= j) break;
        mem.swap(T, &items[i], &items[j]);
        i += 1;
        j -= 1;
    }
    mem.swap(T, &items[0], &items[j]);
    return j;
}

/// Orders `items[a] <= items[b] <= items[c]`.
fn sort3(
    comptime T: type,
    items: []T,
    a: usize,
    b: usize,
    c: usize,
    context: anytype,
    comptime lessThan: fn (@TypeOf(context), lhs: T, rhs: T) bool,
) void {
    if (lessThan(context, items[b], items[a])) mem.swap(T, &items[a], &items[b]);
    if (lessThan(context, items[c], items[b])) {
        mem.swap(T, &items[b], &items[c]);
        if (lessThan(context, items[b], items[a])) mem.swap(T, &items[a], &items[b]);
    }
}

/// Heapsort. Not stable; O(n log n) in every case with O(1) memory.
pub fn heap(
    comptime T: type,
    items: []T,
    context: anytype,
    comptime lessThan: fn (@TypeOf(context), lhs: T, rhs: T) bool,
) void {
    const n = items.len;
    var root = n / 2;
    while (root > 0) {
        root -= 1;
        siftDown(T, items, root, n, context, lessThan);
    }
    var end = n;
    while (end > 1) {
        end -= 1;
        mem.swap(T, &items[0], &items[end]);
        siftDown(T, items, 0, end, context, lessThan);
    }
}

/// Restores the max-heap property for the subtree at `start` within `items[0..end]`.
fn siftDown(
    comptime T: type,
    items: []T,
    start: usize,
    end: usize,
    context: anytype,
    comptime lessThan: fn (@TypeOf(context), lhs: T, rhs: T) bool,
) void {
    var root = start;
    while (true) {
        var child = 2 * root + 1;
        if (child >= end) return;
        if (child + 1 < end and lessThan(context, items[child], items[child + 1])) child += 1;
        if (!lessThan(context, items[root], items[child])) return;
        mem.swap(T, &items[root], &items[child]);
        root = child;
    }
}
