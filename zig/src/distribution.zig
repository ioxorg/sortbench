//! Non-comparison (distribution) sorts: counting, radix and bucket sort.

const std = @import("std");
const math = std.math;
const mem = std.mem;
const Allocator = mem.Allocator;

const quadratic = @import("quadratic.zig");

/// Counting sort. O(n + k) time and O(k) memory, where `k = max - min + 1` is
/// the value range: ideal when `k` is close to `n`, wasteful when it is not.
pub fn counting(gpa: Allocator, items: []i32) Allocator.Error!void {
    if (items.len < 2) return;
    const lo = mem.min(i32, items);
    const hi = mem.max(i32, items);
    // Widen before subtracting: hi - lo can overflow i32.
    const range: usize = @intCast(@as(i64, hi) - lo + 1);
    const counts = try gpa.alloc(usize, range);
    defer gpa.free(counts);
    @memset(counts, 0);

    for (items) |x| counts[@intCast(@as(i64, x) - lo)] += 1;
    var out: usize = 0;
    for (counts, 0..) |c, offset| {
        const value: i32 = @intCast(@as(i64, lo) + @as(i64, @intCast(offset)));
        @memset(items[out..][0..c], value);
        out += c;
    }
}

/// LSD radix sort: four stable counting passes over one byte each. Flipping the
/// sign bit maps `i32` to `u32` keys that order negatives first.
/// O(n) time, O(n) memory.
pub fn radix(gpa: Allocator, items: []i32) Allocator.Error!void {
    if (items.len < 2) return;
    var src = try gpa.alloc(u32, items.len);
    defer gpa.free(src);
    var dst = try gpa.alloc(u32, items.len);
    defer gpa.free(dst);

    for (items, src) |x, *k| k.* = toKey(x);

    var shift: u5 = 0;
    while (true) : (shift += 8) {
        var counts: [256]usize = @splat(0);
        for (src) |k| counts[digit(k, shift)] += 1;
        // Exclusive prefix sum: counts[d] becomes the first slot for digit d.
        var total: usize = 0;
        for (&counts) |*c| {
            const here = c.*;
            c.* = total;
            total += here;
        }
        for (src) |k| {
            const d = digit(k, shift);
            dst[counts[d]] = k;
            counts[d] += 1;
        }
        mem.swap([]u32, &src, &dst);
        if (shift == 24) break;
    }

    for (items, src) |*x, k| x.* = fromKey(k);
}

fn toKey(x: i32) u32 {
    return @as(u32, @bitCast(x)) ^ 0x8000_0000;
}

fn fromKey(k: u32) i32 {
    return @bitCast(k ^ 0x8000_0000);
}

fn digit(k: u32, shift: u5) u8 {
    return @truncate(k >> shift);
}

pub const BucketError = Allocator.Error || error{NotANumber};

/// Bucket sort. Values are spread over `n` equal-width buckets between the
/// minimum and maximum, each bucket is insertion-sorted, and the buckets are
/// concatenated. Expected O(n) for uniform input, O(n²) if everything lands in
/// one bucket. Returns `error.NotANumber` if `items` contains NaN.
pub fn bucket(gpa: Allocator, items: []f64) BucketError!void {
    const n = items.len;
    if (n < 2) return;
    for (items) |x| if (math.isNan(x)) return error.NotANumber;

    const lo = mem.min(f64, items);
    const hi = mem.max(f64, items);
    const width = hi - lo;
    if (width == 0 or !math.isFinite(width)) {
        // All equal, or an infinite/NaN range (e.g. inf - inf): use a comparison sort.
        std.sort.pdq(f64, items, {}, std.sort.asc(f64));
        return;
    }

    // Flat layout instead of n separate lists: bucket b occupies
    // scratch[starts[b]..starts[b + 1]].
    const starts = try gpa.alloc(usize, n + 1);
    defer gpa.free(starts);
    const cursor = try gpa.alloc(usize, n);
    defer gpa.free(cursor);
    const scratch = try gpa.alloc(f64, n);
    defer gpa.free(scratch);

    @memset(starts, 0);
    for (items) |x| starts[bucketIndex(x, lo, width, n) + 1] += 1;
    for (0..n) |b| starts[b + 1] += starts[b];
    @memcpy(cursor, starts[0..n]);
    for (items) |x| {
        const b = bucketIndex(x, lo, width, n);
        scratch[cursor[b]] = x;
        cursor[b] += 1;
    }
    for (0..n) |b| {
        quadratic.insertion(f64, scratch[starts[b]..starts[b + 1]], {}, std.sort.asc(f64));
    }
    @memcpy(items, scratch);
}

fn bucketIndex(x: f64, lo: f64, width: f64, n: usize) usize {
    const scaled = (x - lo) / width * @as(f64, @floatFromInt(n - 1));
    return @min(@as(usize, @intFromFloat(scaled)), n - 1);
}
