//! Benchmark. Inputs match the other languages in this repo: O(n²) sorts get
//! 1,000 random i32s, everything else 10,000; values are uniform in
//! [-100_000, 100_000) (f64 in [0, 1) for bucket sort).
//!
//! Each algorithm runs on a fresh copy of the same input until at least
//! `min_total_ns` have elapsed (and at least `min_rounds` times); the minimum
//! and mean per-sort times are reported.
//!
//! Run with: zig build bench -Doptimize=ReleaseFast

const std = @import("std");
const Io = std.Io;
const Allocator = std.mem.Allocator;

const sb = @import("sortbench");

const small_n = 1_000;
const large_n = 10_000;
const min_rounds = 10;
const min_total_ns = 500 * std.time.ns_per_ms;

const asc_i32 = std.sort.asc(i32);

fn Bench(comptime T: type) type {
    return struct {
        name: []const u8,
        input: []const T,
        sortFn: *const fn (Allocator, []T) anyerror!void,
    };
}

fn inPlace(comptime sortFn: anytype) *const fn (Allocator, []i32) anyerror!void {
    return &struct {
        fn run(_: Allocator, items: []i32) anyerror!void {
            sortFn(i32, items, {}, asc_i32);
        }
    }.run;
}

fn allocating(comptime sortFn: anytype) *const fn (Allocator, []i32) anyerror!void {
    return &struct {
        fn run(gpa: Allocator, items: []i32) anyerror!void {
            try sortFn(i32, gpa, items, {}, asc_i32);
        }
    }.run;
}

fn stdPdq(_: Allocator, items: []i32) anyerror!void {
    std.sort.pdq(i32, items, {}, asc_i32);
}

fn run(comptime T: type, io: Io, gpa: Allocator, out: *Io.Writer, b: Bench(T)) !void {
    const work = try gpa.alloc(T, b.input.len);
    defer gpa.free(work);

    var best: i96 = std.math.maxInt(i96);
    var total: i96 = 0;
    var rounds: usize = 0;
    while (rounds < min_rounds or total < min_total_ns) : (rounds += 1) {
        @memcpy(work, b.input);
        const start = Io.Timestamp.now(io, .awake);
        try b.sortFn(gpa, work);
        const elapsed = start.durationTo(Io.Timestamp.now(io, .awake)).nanoseconds;
        best = @min(best, elapsed);
        total += elapsed;
    }
    const best_us = @as(f64, @floatFromInt(best)) / 1e3;
    const mean_us = @as(f64, @floatFromInt(total)) / @as(f64, @floatFromInt(rounds)) / 1e3;
    try out.print("{s:<12} n={d:<6} min {d:>12.1} us   mean {d:>12.1} us   ({d} rounds)\n", .{
        b.name, b.input.len, best_us, mean_us, rounds,
    });
    try out.flush();
}

pub fn main(init: std.process.Init) !void {
    const io = init.io;
    const gpa = init.gpa;

    var prng: std.Random.DefaultPrng = .init(42);
    const rng = prng.random();
    var small: [small_n]i32 = undefined;
    var large: [large_n]i32 = undefined;
    var floats: [large_n]f64 = undefined;
    for (&small) |*x| x.* = rng.intRangeLessThan(i32, -100_000, 100_000);
    for (&large) |*x| x.* = rng.intRangeLessThan(i32, -100_000, 100_000);
    for (&floats) |*x| x.* = rng.float(f64);

    var buf: [1024]u8 = undefined;
    var stdout: Io.File.Writer = .init(.stdout(), io, &buf);
    const out = &stdout.interface;

    const int_benches = [_]Bench(i32){
        .{ .name = "bubble", .input = &small, .sortFn = inPlace(sb.bubble) },
        .{ .name = "selection", .input = &small, .sortFn = inPlace(sb.selection) },
        .{ .name = "insertion", .input = &small, .sortFn = inPlace(sb.insertion) },
        .{ .name = "shell", .input = &large, .sortFn = inPlace(sb.shell) },
        .{ .name = "merge", .input = &large, .sortFn = allocating(sb.merge) },
        .{ .name = "quick", .input = &large, .sortFn = inPlace(sb.quick) },
        .{ .name = "heap", .input = &large, .sortFn = inPlace(sb.heap) },
        .{ .name = "intro", .input = &large, .sortFn = inPlace(sb.intro) },
        .{ .name = "tim", .input = &large, .sortFn = allocating(sb.tim) },
        .{ .name = "counting", .input = &large, .sortFn = &sb.counting },
        .{ .name = "radix", .input = &large, .sortFn = &sb.radix },
    };
    for (int_benches) |b| try run(i32, io, gpa, out, b);
    try run(f64, io, gpa, out, .{ .name = "bucket", .input = &floats, .sortFn = &bucketFn });
    try run(i32, io, gpa, out, .{ .name = "std_pdq", .input = &large, .sortFn = &stdPdq });
}

fn bucketFn(gpa: Allocator, items: []f64) anyerror!void {
    try sb.bucket(gpa, items);
}
