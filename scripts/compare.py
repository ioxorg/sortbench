#!/usr/bin/env python3
"""Run every language's benchmark and print one comparison table.

Each benchmark suite reports in its own native format (criterion, ``go test
-bench``, pytest-benchmark JSON, and the plain-text output of the C and Zig
drivers). This script runs them all, normalises the results to the *mean time
per sort in microseconds*, and renders a Markdown table.

Usage (normally via ``mise run bench:compare``)::

    python3 scripts/compare.py [--langs c,go,python,rust,zig] [--output FILE]
"""

# ruff: noqa: RUF001  (the en dashes and multiplication signs in the report are intentional)
from __future__ import annotations

import argparse
import json
import math
import platform
import re
import subprocess
import sys
import tempfile
from collections.abc import Callable
from datetime import date
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

LANGS = ("c", "c-llvm", "go", "python", "rust", "zig")
LANG_TITLES = {
    "c": "C",
    "c-llvm": "C (LLVM·M4)",
    "go": "Go",
    "python": "Python",
    "rust": "Rust",
    "zig": "Zig",
}

# Builds of the C code compared by --llvm-stages, in pipeline order.
STAGES = {
    "c": "c/ · Apple clang -O3",
    "plain": "c-llvm code · -O3",
    "wpo": "+ whole-program IR",
    "wpo-m4": "+ apple-m4",
    "wpo-m4-pgo": "+ PGO",
}

# Canonical algorithm order and the input size each one is benchmarked at.
ALGORITHMS = (
    ("bubble", 1_000),
    ("selection", 1_000),
    ("insertion", 1_000),
    ("shell", 10_000),
    ("merge", 10_000),
    ("quick", 10_000),
    ("heap", 10_000),
    ("intro", 10_000),
    ("tim", 10_000),
    ("counting", 10_000),
    ("radix", 10_000),
    ("bucket", 10_000),
    ("best", 10_000),
    ("builtin", 10_000),
)

# Rows that are not part of the shared 12-algorithm design, so they are left
# out of the geometric-mean summary.
EXTRA_ROWS = {"best", "builtin"}

# Every suite names its standard-library baseline differently.
ALIASES = {
    "libc_qsort": "builtin",
    "stdslicessort": "builtin",
    "builtin_list_sort": "builtin",
    "std_sort_unstable": "builtin",
    "std_pdq": "builtin",
}

BUILTIN_NAMES = {
    "c": "qsort",
    "c-llvm": "qsort",
    "go": "slices.Sort",
    "python": "list.sort",
    "rust": "sort_unstable",
    "zig": "std.sort.pdq",
}

UNIT_TO_US = {"ns": 1e-3, "µs": 1.0, "us": 1.0, "ms": 1e3, "s": 1e6}

type Results = dict[str, float]  # canonical algorithm name -> mean µs


def canonical(name: str) -> str:
    """Map a suite's benchmark name to the canonical algorithm name."""
    key = name.lower()
    return ALIASES.get(key, key)


def run(cmd: list[str], cwd: str) -> str:
    """Run ``cmd`` in ``ROOT / cwd`` and return its combined output; raise on failure."""
    print(f"  $ {' '.join(cmd)}", file=sys.stderr)
    try:
        proc = subprocess.run(cmd, cwd=ROOT / cwd, capture_output=True, text=True, check=False)
    except FileNotFoundError:
        msg = f"`{cmd[0]}` not found on PATH; run this via `mise run bench:compare`"
        raise SystemExit(msg) from None
    if proc.returncode != 0:
        sys.stderr.write(proc.stdout + proc.stderr)
        msg = f"command failed in {cwd}/: {' '.join(cmd)}"
        raise RuntimeError(msg)
    return proc.stdout + proc.stderr


# Lines printed by the C and Zig drivers, e.g.
#   "quick        n=10000  min        384.0 us   mean        440.8 us   (1135 rounds)"
DRIVER_LINE = re.compile(r"^(\w+)\s+n=(\d+)\s+min\s+([\d.]+) us\s+mean\s+([\d.]+) us", re.M)


def parse_driver(output: str) -> Results:
    """Parse the plain-text output of the C and Zig benchmark drivers."""
    return {canonical(m[1]): float(m[4]) for m in DRIVER_LINE.finditer(output)}


def bench_c() -> Results:
    """Build the C project in Release mode and run its benchmark."""
    run(["cmake", "-S", ".", "-B", "build", "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release"], "c")
    run(["cmake", "--build", "build"], "c")
    return parse_driver(run(["./build/sortbench_bench"], "c"))


def bench_c_llvm() -> Results:
    """Build the C code through the explicit LLVM pipeline (c-llvm/) and run it."""
    run(["make"], "c-llvm")
    return parse_driver(run(["./build/sortbench-bench"], "c-llvm"))


def bench_llvm_stages() -> dict[str, Results]:
    """Benchmark every build variant of the C code, from plain -O3 to PGO."""
    results = {"c": bench_c()}
    run(["make", "variants"], "c-llvm")
    for variant in list(STAGES)[1:]:
        results[variant] = parse_driver(run([f"./build/{variant}/sortbench-bench"], "c-llvm"))
    return results


def bench_zig() -> Results:
    """Build the Zig benchmark with ReleaseFast and run it."""
    run(["zig", "build", "-Doptimize=ReleaseFast"], "zig")
    return parse_driver(run(["./zig-out/bin/sortbench-bench"], "zig"))


# "BenchmarkSorts/Quick/10000-10   7611   146693 ns/op   0 B/op ..."
GO_LINE = re.compile(r"^BenchmarkSorts/(\w+)/(\d+)(?:-\d+)?\s+\d+\s+([\d.]+) ns/op", re.M)


def bench_go() -> Results:
    """Run ``go test -bench`` and parse ns/op."""
    output = run(["go", "test", "-run=^$", "-bench=.", "-benchmem", "./..."], "go")
    return {canonical(m[1]): float(m[3]) / 1e3 for m in GO_LINE.finditer(output)}


def bench_python() -> Results:
    """Run pytest-benchmark and read its JSON report."""
    with tempfile.TemporaryDirectory() as tmp:
        report = Path(tmp) / "bench.json"
        run(
            ["uv", "run", "pytest", "--benchmark-only", f"--benchmark-json={report}", "-q"],
            "python",
        )
        data = json.loads(report.read_text())
    results: Results = {}
    for bench in data["benchmarks"]:
        name = bench["param"] if "param" in bench else re.sub(r".*\[(.*)\]", r"\1", bench["name"])
        results[canonical(name)] = bench["stats"]["mean"] * 1e6
    return results


# criterion: "quick/10000   time:   [146.12 µs 146.69 µs 147.31 µs]" (the name and
# "time:" may be on separate lines when the name is long). The middle value is
# the point estimate of the mean.
CRITERION = re.compile(r"^(\w+)/(\d+)\s+time:\s+\[\S+ \S+ ([\d.]+) (\S+) \S+ \S+\]", re.M)


def bench_rust() -> Results:
    """Run criterion (shortened measurement) and parse its estimates."""
    output = run(
        [
            "cargo",
            "bench",
            "--bench",
            "sorts",
            "--",
            "--warm-up-time",
            "1",
            "--measurement-time",
            "3",
            "--noplot",
        ],
        "rust",
    )
    return {canonical(m[1]): float(m[3]) * UNIT_TO_US[m[4]] for m in CRITERION.finditer(output)}


RUNNERS: dict[str, Callable[[], Results]] = {
    "c": bench_c,
    "c-llvm": bench_c_llvm,
    "go": bench_go,
    "python": bench_python,
    "rust": bench_rust,
    "zig": bench_zig,
}


def fmt_us(us: float) -> str:
    """Format microseconds with precision suited to the magnitude."""
    if us < 10:
        return f"{us:.2f}"
    if us < 1_000:
        return f"{us:.1f}"
    return f"{us:,.0f}"


def render(
    results: dict[str, Results],
    langs: list[str],
    titles_by_key: dict[str, str],
    baseline: str | None = None,
) -> str:
    """Render the comparison as a Markdown table.

    The summary row is the geometric-mean slowdown versus the fastest column,
    or, when ``baseline`` is given, the geometric-mean speedup over it.
    """
    titles = [titles_by_key[lang] for lang in langs]
    lines = [
        "| Algorithm | n | " + " | ".join(titles) + " |",
        "|---|--:|" + "--:|" * len(langs),
    ]
    ratios: dict[str, list[float]] = {lang: [] for lang in langs}
    for algo, n in ALGORITHMS:
        times = {lang: results[lang].get(algo) for lang in langs}
        present = [t for t in times.values() if t is not None]
        best = min(present) if present else None
        cells = []
        for lang in langs:
            t = times[lang]
            if t is None:
                cells.append("–")
                continue
            if best is not None and algo not in EXTRA_ROWS:
                if baseline is None:
                    ratios[lang].append(t / best)
                elif (base := times[baseline]) is not None:
                    ratios[lang].append(base / t)
            cell = fmt_us(t)
            cells.append(f"**{cell}**" if t == best else cell)
        label = {"builtin": "built-in sort ¹", "best": "*best (c-llvm only)* ³"}.get(algo, algo)
        lines.append(f"| {label} | {n:,} | " + " | ".join(cells) + " |")

    geo = []
    for lang in langs:
        r = ratios[lang]
        geo.append(f"{math.exp(sum(map(math.log, r)) / len(r)):.2f}×" if r else "–")
    summary = "geomean vs fastest" if baseline is None else "geomean speedup"
    lines.append(f"| *{summary}* ² | | " + " | ".join(geo) + " |")
    return "\n".join(lines)


def machine_info() -> str:
    """Describe the CPU, OS and date for the report header."""
    cpu = platform.processor() or platform.machine()
    if sys.platform == "darwin":
        cpu = (
            subprocess.run(
                ["sysctl", "-n", "machdep.cpu.brand_string"],
                capture_output=True,
                text=True,
                check=False,
            ).stdout.strip()
            or cpu
        )
    elif Path("/proc/cpuinfo").exists():
        for line in Path("/proc/cpuinfo").read_text().splitlines():
            if line.startswith("model name"):
                cpu = line.split(":", 1)[1].strip()
                break
    return f"{cpu} · {platform.system()} {platform.release()} · {date.today().isoformat()}"


def llvm_stages_report(results: dict[str, Results]) -> str:
    """Markdown report showing what each step of the LLVM pipeline contributes."""
    columns = list(STAGES)
    return "\n".join(
        [
            "# C through the LLVM pipeline, step by step",
            "",
            "Mean time per sort in **microseconds** (lower is better; fastest per row in bold). "
            "The first column is the generic `c/` code; the second is c-llvm's own "
            "clang-specific code with a plain `-O3` build; each later column adds one "
            "pipeline step (see `c-llvm/Makefile`).",
            "",
            f"Machine: {machine_info()}",
            "",
            render(results, columns, STAGES, baseline="c"),
            "",
            "¹ libc `qsort`: precompiled, so LLVM cannot optimize it; a noise reference.  ",
            "² Geometric mean, over the 12 algorithms, of the `c/` time divided "
            "by this column's time (higher is better).  ",
            "³ Only exists in c-llvm; excluded from ².",
            "",
        ]
    )


README_START = "<!-- BENCHMARKS:START (generated by scripts/compare.py; do not edit) -->"
README_END = "<!-- BENCHMARKS:END -->"


def update_readme(readme: Path, report: str) -> None:
    """Replace the README section between the benchmark markers with ``report``.

    The report's own H1 title is dropped so it sits under the README's heading.
    """
    text = readme.read_text()
    start, end = text.find(README_START), text.find(README_END)
    if start == -1 or end == -1 or end < start:
        msg = f"{readme}: benchmark markers not found; add {README_START!r} and {README_END!r}"
        raise SystemExit(msg)
    body = report.split("\n", 1)[1].strip() if report.startswith("# ") else report.strip()
    new = text[: start + len(README_START)] + "\n\n" + body + "\n\n" + text[end:]
    readme.write_text(new)
    print(f"Updated {readme}", file=sys.stderr)


def main() -> int:
    """Entry point."""
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument(
        "--langs", default=",".join(LANGS), help="comma-separated subset of: " + ", ".join(LANGS)
    )
    parser.add_argument("--output", type=Path, help="also write the Markdown report here")
    parser.add_argument(
        "--readme",
        type=Path,
        help="also replace the generated benchmark section of this README",
    )
    parser.add_argument(
        "--llvm-stages",
        action="store_true",
        help="instead compare the C builds step by step through the LLVM pipeline",
    )
    args = parser.parse_args()

    if args.llvm_stages:
        report = llvm_stages_report(bench_llvm_stages())
        print(report)
        if args.output:
            args.output.write_text(report)
            print(f"Saved to {args.output}", file=sys.stderr)
        return 0

    langs = [lang.strip() for lang in args.langs.split(",") if lang.strip()]
    unknown = set(langs) - set(LANGS)
    if unknown:
        parser.error(f"unknown language(s): {', '.join(sorted(unknown))}")

    results: dict[str, Results] = {}
    for lang in langs:
        print(f"[{lang}] running benchmarks…", file=sys.stderr)
        results[lang] = RUNNERS[lang]()
        missing = [a for a, _ in ALGORITHMS if a not in results[lang]]
        if missing:
            print(f"[{lang}] warning: no result for {', '.join(missing)}", file=sys.stderr)

    builtins = ", ".join(f"{LANG_TITLES[lang]} `{BUILTIN_NAMES[lang]}`" for lang in langs)
    report = "\n".join(
        [
            "# Benchmark comparison",
            "",
            "Mean time per sort in **microseconds** (lower is better; fastest per row in bold). "
            "Random `i32` input uniform in [-100 000, 100 000); bucket sort uses `f64` in [0, 1).",
            "",
            f"Machine: {machine_info()}",
            "",
            render(results, langs, LANG_TITLES),
            "",
            f"¹ Each language's standard-library sort: {builtins}.  ",
            "² Geometric mean, over the 12 algorithms, of each time divided by the fastest "
            "language's time for that algorithm (1.00× = fastest everywhere).  ",
            "³ c-llvm's unrestricted int32 sort (branchless pdqsort-style introsort); "
            "not part of the shared design, so excluded from ².",
            "",
        ]
    )
    print(report)
    if args.output:
        args.output.write_text(report)
        print(f"Saved to {args.output}", file=sys.stderr)
    if args.readme:
        if langs != list(LANGS):
            print("Not updating the README: it shows all languages, not a subset.", file=sys.stderr)
        else:
            update_readme(args.readme, report)
    return 0


if __name__ == "__main__":
    sys.exit(main())
