//! Simple O(n²) sorts, plus Shell sort (a gapped insertion sort).

const std = @import("std");
const mem = std.mem;

/// Bubble sort with early exit: each pass shrinks the range to the last swap.
/// Stable; O(n) on sorted input, O(n²) otherwise.
pub fn bubble(
    comptime T: type,
    items: []T,
    context: anytype,
    comptime lessThan: fn (@TypeOf(context), lhs: T, rhs: T) bool,
) void {
    var end = items.len;
    while (end > 1) {
        var last_swap: usize = 0;
        for (1..end) |i| {
            if (lessThan(context, items[i], items[i - 1])) {
                mem.swap(T, &items[i - 1], &items[i]);
                last_swap = i;
            }
        }
        end = last_swap;
    }
}

/// Selection sort: O(n²) comparisons but at most n - 1 swaps. Not stable.
pub fn selection(
    comptime T: type,
    items: []T,
    context: anytype,
    comptime lessThan: fn (@TypeOf(context), lhs: T, rhs: T) bool,
) void {
    if (items.len < 2) return;
    for (0..items.len - 1) |i| {
        var least = i;
        for (i + 1..items.len) |j| {
            if (lessThan(context, items[j], items[least])) least = j;
        }
        mem.swap(T, &items[i], &items[least]);
    }
}

/// Insertion sort. Stable; O(n) on nearly-sorted input, O(n²) worst case.
pub fn insertion(
    comptime T: type,
    items: []T,
    context: anytype,
    comptime lessThan: fn (@TypeOf(context), lhs: T, rhs: T) bool,
) void {
    if (items.len < 2) return;
    for (1..items.len) |i| {
        const x = items[i];
        var j = i;
        while (j > 0 and lessThan(context, x, items[j - 1])) : (j -= 1) {
            items[j] = items[j - 1];
        }
        items[j] = x;
    }
}

/// Shell sort with Knuth's gap sequence (1, 4, 13, 40, ...). Not stable.
pub fn shell(
    comptime T: type,
    items: []T,
    context: anytype,
    comptime lessThan: fn (@TypeOf(context), lhs: T, rhs: T) bool,
) void {
    const n = items.len;
    if (n < 2) return;
    var gap: usize = 1;
    while (gap < n / 3) gap = 3 * gap + 1;
    while (gap > 0) : (gap /= 3) {
        for (gap..n) |i| {
            const x = items[i];
            var j = i;
            while (j >= gap and lessThan(context, x, items[j - gap])) : (j -= gap) {
                items[j] = items[j - gap];
            }
            items[j] = x;
        }
    }
}
