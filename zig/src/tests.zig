//! Tests: every algorithm is checked against `std.sort.pdq` on edge cases and
//! random inputs. `std.testing.allocator` fails the test on any leak.

const std = @import("std");
const testing = std.testing;
const Allocator = std.mem.Allocator;

const sb = @import("root.zig");

const asc_i32 = std.sort.asc(i32);

/// A uniform signature so every i32 sort fits in one table.
const SortFn = *const fn (Allocator, []i32) anyerror!void;

fn inPlace(comptime sortFn: anytype) SortFn {
    return &struct {
        fn run(_: Allocator, items: []i32) anyerror!void {
            sortFn(i32, items, {}, asc_i32);
        }
    }.run;
}

fn allocating(comptime sortFn: anytype) SortFn {
    return &struct {
        fn run(gpa: Allocator, items: []i32) anyerror!void {
            try sortFn(i32, gpa, items, {}, asc_i32);
        }
    }.run;
}

const Algo = struct { name: []const u8, sortFn: SortFn, full_range: bool = true };

const int_sorts = [_]Algo{
    .{ .name = "bubble", .sortFn = inPlace(sb.bubble) },
    .{ .name = "selection", .sortFn = inPlace(sb.selection) },
    .{ .name = "insertion", .sortFn = inPlace(sb.insertion) },
    .{ .name = "shell", .sortFn = inPlace(sb.shell) },
    .{ .name = "merge", .sortFn = allocating(sb.merge) },
    .{ .name = "quick", .sortFn = inPlace(sb.quick) },
    .{ .name = "heap", .sortFn = inPlace(sb.heap) },
    .{ .name = "intro", .sortFn = inPlace(sb.intro) },
    .{ .name = "tim", .sortFn = allocating(sb.tim) },
    // A full-range i32 input would need a 2^32-entry count table.
    .{ .name = "counting", .sortFn = &sb.counting, .full_range = false },
    .{ .name = "radix", .sortFn = &sb.radix },
};

fn expectSortsLikeStd(algo: Algo, input: []const i32) !void {
    const gpa = testing.allocator;
    const expected = try gpa.dupe(i32, input);
    defer gpa.free(expected);
    std.sort.pdq(i32, expected, {}, asc_i32);

    const actual = try gpa.dupe(i32, input);
    defer gpa.free(actual);
    try algo.sortFn(gpa, actual);

    testing.expectEqualSlices(i32, expected, actual) catch |err| {
        std.debug.print("algorithm {s} failed on n={d}\n", .{ algo.name, input.len });
        return err;
    };
}

test "edge cases" {
    var buf: [300]i32 = undefined;
    for (int_sorts) |algo| {
        try expectSortsLikeStd(algo, &.{});
        try expectSortsLikeStd(algo, &.{1});
        try expectSortsLikeStd(algo, &.{ 2, 1 });
        try expectSortsLikeStd(algo, &.{ 3, 3, 3, 3 });
        try expectSortsLikeStd(algo, &.{ 5, -1, 3, -1, 0, 5, 2 });
        if (algo.full_range) {
            try expectSortsLikeStd(algo, &.{ std.math.maxInt(i32), std.math.minInt(i32), 0, -1, 1 });
        }

        for (&buf, 0..) |*x, i| x.* = @intCast(i); // sorted
        try expectSortsLikeStd(algo, &buf);
        for (&buf, 0..) |*x, i| x.* = @intCast(buf.len - i); // reversed
        try expectSortsLikeStd(algo, &buf);
        for (&buf, 0..) |*x, i| x.* = @intCast(i % 7); // many duplicates
        try expectSortsLikeStd(algo, &buf);
        for (&buf, 0..) |*x, i| x.* = @intCast(if (i % 2 == 0) i else buf.len - i); // organ pipe
        try expectSortsLikeStd(algo, &buf);
    }
}

test "random inputs" {
    var prng: std.Random.DefaultPrng = .init(42);
    const rng = prng.random();
    var buf: [2000]i32 = undefined;
    for (int_sorts) |algo| {
        for ([_]usize{ 3, 10, 17, 100, 1000, 2000 }) |n| {
            for (buf[0..n]) |*x| {
                x.* = if (algo.full_range) rng.int(i32) else rng.intRangeLessThan(i32, -10_000, 10_000);
            }
            try expectSortsLikeStd(algo, buf[0..n]);
        }
    }
}

test "generic sorts work on strings" {
    const lessThan = struct {
        fn lt(_: void, a: []const u8, b: []const u8) bool {
            return std.mem.lessThan(u8, a, b);
        }
    }.lt;
    const want = [_][]const u8{ "apple", "apple", "banana", "fig", "pear" };
    const input = [_][]const u8{ "pear", "apple", "fig", "banana", "apple" };

    inline for (.{ sb.bubble, sb.selection, sb.insertion, sb.shell, sb.quick, sb.heap, sb.intro }) |sortFn| {
        var words = input;
        sortFn([]const u8, &words, {}, lessThan);
        for (want, words) |w, got| try testing.expectEqualStrings(w, got);
    }
    inline for (.{ sb.merge, sb.tim }) |sortFn| {
        var words = input;
        try sortFn([]const u8, testing.allocator, &words, {}, lessThan);
        for (want, words) |w, got| try testing.expectEqualStrings(w, got);
    }
}

const Record = struct {
    key: u8,
    seq: usize,

    fn keyLessThan(_: void, a: Record, b: Record) bool {
        return a.key < b.key;
    }
};

fn expectStable(records: []const Record) !void {
    for (records[0 .. records.len - 1], records[1..]) |a, b| {
        try testing.expect(a.key < b.key or (a.key == b.key and a.seq < b.seq));
    }
}

test "stable sorts keep equal keys in order" {
    var prng: std.Random.DefaultPrng = .init(7);
    const rng = prng.random();
    var input: [500]Record = undefined;
    for (&input, 0..) |*r, i| r.* = .{ .key = rng.uintLessThan(u8, 8), .seq = i };

    inline for (.{ sb.bubble, sb.insertion }) |sortFn| {
        var records = input;
        sortFn(Record, &records, {}, Record.keyLessThan);
        try expectStable(&records);
    }
    inline for (.{ sb.merge, sb.tim }) |sortFn| {
        var records = input;
        try sortFn(Record, testing.allocator, &records, {}, Record.keyLessThan);
        try expectStable(&records);
    }
}

fn sortWithAllocator(gpa: Allocator, sortFn: SortFn) !void {
    var items = [_]i32{ 9, -3, 7, 7, 0, 12, -8, 5, 1, 2, 3, 100, -100, 4 };
    try sortFn(gpa, &items);
}

test "allocating sorts handle allocation failure without leaking" {
    for (int_sorts) |algo| {
        try testing.checkAllAllocationFailures(testing.allocator, sortWithAllocator, .{algo.sortFn});
    }
    try testing.checkAllAllocationFailures(testing.allocator, struct {
        fn run(gpa: Allocator) !void {
            var items = [_]f64{ 0.5, -1.0, 3.25, 0.0 };
            try sb.bucket(gpa, &items);
        }
    }.run, .{});
}

test "bucket sort" {
    const gpa = testing.allocator;
    var prng: std.Random.DefaultPrng = .init(3);
    const rng = prng.random();
    var random: [2000]f64 = undefined;
    for (&random) |*x| x.* = rng.floatNorm(f64) * 1e3;

    const cases = [_][]const f64{
        &.{},
        &.{1.5},
        &.{ 2, 2, 2 },
        &.{ 0.5, -3.25, 1e9, -1e9, 0, 7 },
        &.{ std.math.inf(f64), 1, -std.math.inf(f64) },
        &.{ -std.math.inf(f64), -std.math.inf(f64) },
        &random,
    };
    for (cases) |case| {
        const expected = try gpa.dupe(f64, case);
        defer gpa.free(expected);
        std.sort.pdq(f64, expected, {}, std.sort.asc(f64));
        const actual = try gpa.dupe(f64, case);
        defer gpa.free(actual);
        try sb.bucket(gpa, actual);
        try testing.expectEqualSlices(f64, expected, actual);
    }

    var with_nan = [_]f64{ 1, std.math.nan(f64) };
    try testing.expectError(error.NotANumber, sb.bucket(gpa, &with_nan));
}
