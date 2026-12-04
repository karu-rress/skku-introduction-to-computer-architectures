#!/usr/bin/env python3
"""Run Goal 1 cache experiments for the Spike RISC-V simulator.

Expected project layout:
    proj3/
    ├── build/spike
    ├── riscv-isa-sim/
    └── run_goal1.py

The script runs all 40 applications with all 9 cache configurations,
records each run, and creates riscv-isa-sim/goal1.txt when all runs succeed.
"""

from __future__ import annotations

import argparse
import csv
import re
import subprocess
import sys
import time
from pathlib import Path
from typing import Dict, Iterable, Optional, Tuple


APPLICATIONS = [
    "CCa", "CCe", "CCh", "CCh_st", "CCl", "CCm", "CF1", "CRd", "CRf", "CRm",
    "CS1", "CS3", "DP1d", "DP1f", "DPcvt", "DPT", "DPTd", "ED1", "EF", "EI",
    "EM1", "EM5", "M_Dyn", "MC", "MCS", "MD", "MI", "MIM", "MIM2", "MIP",
    "ML2", "ML2_BW_ld", "ML2_BW_ldst", "ML2_BW_st", "ML2_st", "MM", "MM_st",
    "STc", "STL2", "STL2b",
]

# Each tuple is (sets, ways, block size), matching the assignment specification.
CONFIGURATIONS = [
    (1, 256, 64),
    (2, 128, 64),
    (4, 64, 64),
    (8, 32, 64),
    (16, 16, 64),
    (32, 8, 64),
    (64, 4, 64),
    (128, 2, 64),
    (256, 1, 64),
]

MISS_RATE_RE = re.compile(r"D\$\s*Miss Rate:\s*([0-9]+(?:\.[0-9]+)?)\s*%")
CSV_FIELDS = [
    "application",
    "configuration",
    "sets",
    "ways",
    "block_size",
    "miss_rate_pct",
    "return_code",
    "elapsed_seconds",
    "status",
    "log_file",
]

ResultKey = Tuple[str, int, int, int]
ResultRow = Dict[str, str]


def parse_args() -> argparse.Namespace:
    project_dir = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(
        description="Run the 360 Goal 1 Spike data-cache experiments."
    )
    parser.add_argument(
        "--build-dir",
        type=Path,
        default=project_dir / "build",
        help="Spike build directory (default: ./build).",
    )
    parser.add_argument(
        "--bench-dir",
        type=Path,
        default=Path("~swe3005/2026f/proj3/bench"),
        help="Directory containing the 40 benchmark ELF files.",
    )
    parser.add_argument(
        "--pk",
        type=Path,
        default=Path("~swe3005/2026f/proj3/pk"),
        help="Path to the proxy-kernel binary.",
    )
    parser.add_argument(
        "--results-dir",
        type=Path,
        default=project_dir / "goal1-results",
        help="Directory for CSV results and per-run logs.",
    )
    parser.add_argument(
        "--goal1-file",
        type=Path,
        default=project_dir / "riscv-isa-sim" / "goal1.txt",
        help="Destination of the final goal1.txt.",
    )
    parser.add_argument(
        "--limit",
        type=int,
        default=None,
        help="Run at most N not-yet-completed combinations (useful for a smoke test).",
    )
    parser.add_argument(
        "--no-resume",
        action="store_true",
        help="Ignore previous successful CSV entries and run every combination again.",
    )
    parser.add_argument(
        "--timeout",
        type=float,
        default=None,
        help="Optional timeout in seconds for each Spike execution.",
    )
    return parser.parse_args()


def expand_path(path: Path) -> Path:
    return path.expanduser().resolve()


def all_jobs() -> Iterable[Tuple[str, int, int, int]]:
    for app in APPLICATIONS:
        for sets, ways, block_size in CONFIGURATIONS:
            yield app, sets, ways, block_size


def load_previous_results(csv_path: Path) -> Dict[ResultKey, ResultRow]:
    results: Dict[ResultKey, ResultRow] = {}
    if not csv_path.exists():
        return results

    with csv_path.open("r", newline="", encoding="utf-8") as csv_file:
        reader = csv.DictReader(csv_file)
        if reader.fieldnames != CSV_FIELDS:
            raise ValueError(
                "Existing CSV has an unexpected format: "
                f"{csv_path}. Move it aside or use another --results-dir."
            )
        for row in reader:
            try:
                key = (
                    row["application"],
                    int(row["sets"]),
                    int(row["ways"]),
                    int(row["block_size"]),
                )
            except (KeyError, TypeError, ValueError):
                continue
            results[key] = row
    return results


def save_results(csv_path: Path, results: Dict[ResultKey, ResultRow]) -> None:
    csv_path.parent.mkdir(parents=True, exist_ok=True)
    temp_path = csv_path.with_suffix(csv_path.suffix + ".tmp")

    with temp_path.open("w", newline="", encoding="utf-8") as csv_file:
        writer = csv.DictWriter(csv_file, fieldnames=CSV_FIELDS)
        writer.writeheader()
        for key in all_jobs():
            row = results.get(key)
            if row is not None:
                writer.writerow(row)

    temp_path.replace(csv_path)


def make_row(
    app: str,
    sets: int,
    ways: int,
    block_size: int,
    miss_rate: str,
    return_code: str,
    elapsed: str,
    status: str,
    log_file: Path,
) -> ResultRow:
    return {
        "application": app,
        "configuration": f"--dc={sets}:{ways}:{block_size}",
        "sets": str(sets),
        "ways": str(ways),
        "block_size": str(block_size),
        "miss_rate_pct": miss_rate,
        "return_code": return_code,
        "elapsed_seconds": elapsed,
        "status": status,
        "log_file": str(log_file),
    }


def run_one(
    spike: Path,
    build_dir: Path,
    pk: Path,
    bench_dir: Path,
    results_dir: Path,
    app: str,
    sets: int,
    ways: int,
    block_size: int,
    timeout: Optional[float],
) -> ResultRow:
    elf = bench_dir / f"{app}.elf"
    log_dir = results_dir / "logs"
    log_dir.mkdir(parents=True, exist_ok=True)
    log_file = log_dir / f"{app}__dc-{sets}-{ways}-{block_size}.log"

    command = [
        str(spike),
        f"--dc={sets}:{ways}:{block_size}",
        str(pk),
        str(elf),
    ]

    start = time.monotonic()
    try:
        completed = subprocess.run(
            command,
            cwd=str(build_dir),
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            errors="replace",
            timeout=timeout,
            check=False,
        )
        elapsed = time.monotonic() - start
        combined_output = completed.stdout + "\n" + completed.stderr

        with log_file.open("w", encoding="utf-8") as log:
            log.write("COMMAND: " + " ".join(command) + "\n")
            log.write(f"RETURN CODE: {completed.returncode}\n")
            log.write("\n===== STDOUT =====\n")
            log.write(completed.stdout)
            log.write("\n===== STDERR =====\n")
            log.write(completed.stderr)

        if completed.returncode != 0:
            return make_row(
                app, sets, ways, block_size, "", str(completed.returncode),
                f"{elapsed:.3f}", "failed", log_file
            )

        match = MISS_RATE_RE.search(combined_output)
        if match is None:
            return make_row(
                app, sets, ways, block_size, "", str(completed.returncode),
                f"{elapsed:.3f}", "missing_miss_rate", log_file
            )

        return make_row(
            app, sets, ways, block_size, match.group(1), str(completed.returncode),
            f"{elapsed:.3f}", "ok", log_file
        )

    except subprocess.TimeoutExpired as exc:
        elapsed = time.monotonic() - start
        stdout = exc.stdout or ""
        stderr = exc.stderr or ""
        if isinstance(stdout, bytes):
            stdout = stdout.decode("utf-8", errors="replace")
        if isinstance(stderr, bytes):
            stderr = stderr.decode("utf-8", errors="replace")
        with log_file.open("w", encoding="utf-8") as log:
            log.write("COMMAND: " + " ".join(command) + "\n")
            log.write(f"TIMEOUT after {timeout} seconds\n")
            log.write("\n===== STDOUT =====\n")
            log.write(stdout)
            log.write("\n===== STDERR =====\n")
            log.write(stderr)
        return make_row(
            app, sets, ways, block_size, "", "timeout", f"{elapsed:.3f}",
            "timeout", log_file
        )


def write_goal1(goal1_file: Path, results: Dict[ResultKey, ResultRow]) -> None:
    lines = []
    for app in APPLICATIONS:
        candidates = []
        for sets, ways, block_size in CONFIGURATIONS:
            row = results.get((app, sets, ways, block_size))
            if row is not None and row.get("status") == "ok":
                try:
                    miss_rate = float(row["miss_rate_pct"])
                except (KeyError, ValueError):
                    continue
                candidates.append((miss_rate, sets, ways, block_size, row["miss_rate_pct"]))

        if len(candidates) != len(CONFIGURATIONS):
            raise RuntimeError(f"Cannot write goal1.txt: incomplete results for {app}.")

        # min() is stable with respect to the configuration order for equal rates.
        _, sets, ways, block_size, original_rate = min(candidates, key=lambda item: item[0])
        lines.append(f"{app} --dc={sets}:{ways}:{block_size} {original_rate}%")

    goal1_file.parent.mkdir(parents=True, exist_ok=True)
    temp_path = goal1_file.with_suffix(goal1_file.suffix + ".tmp")
    temp_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    temp_path.replace(goal1_file)


def main() -> int:
    args = parse_args()

    if len(APPLICATIONS) != 40 or len(CONFIGURATIONS) != 9:
        raise RuntimeError("The application/configuration list does not match the assignment.")
    if args.limit is not None and args.limit < 1:
        raise ValueError("--limit must be a positive integer.")
    if args.timeout is not None and args.timeout <= 0:
        raise ValueError("--timeout must be greater than zero.")

    build_dir = expand_path(args.build_dir)
    bench_dir = expand_path(args.bench_dir)
    pk = expand_path(args.pk)
    results_dir = expand_path(args.results_dir)
    goal1_file = expand_path(args.goal1_file)
    spike = (build_dir / "spike").resolve()
    csv_path = results_dir / "results.csv"

    required_paths = [
        ("Spike executable", spike),
        ("Proxy kernel", pk),
    ]
    for description, path in required_paths:
        if not path.is_file():
            raise FileNotFoundError(f"{description} not found: {path}")
    if not spike.stat().st_mode & 0o111:
        raise PermissionError(f"Spike is not executable: {spike}")
    if not bench_dir.is_dir():
        raise NotADirectoryError(f"Benchmark directory not found: {bench_dir}")

    missing_elfs = [bench_dir / f"{app}.elf" for app in APPLICATIONS
                    if not (bench_dir / f"{app}.elf").is_file()]
    if missing_elfs:
        preview = "\n".join(str(path) for path in missing_elfs[:10])
        raise FileNotFoundError(
            f"{len(missing_elfs)} benchmark ELF file(s) are missing:\n{preview}"
        )

    results = {} if args.no_resume else load_previous_results(csv_path)
    jobs = list(all_jobs())
    successful_before = sum(
        1 for row in results.values() if row.get("status") == "ok"
    )

    print(f"Spike:       {spike}")
    print(f"Build dir:   {build_dir}")
    print(f"Proxy kernel:{pk}")
    print(f"Benchmarks:  {bench_dir}")
    print(f"CSV:         {csv_path}")
    print(f"Goal 1 file: {goal1_file}")
    print(f"Resume:      {'disabled' if args.no_resume else 'enabled'}")
    print(f"Completed successful runs already recorded: {successful_before}/360")
    print()

    pending = [
        job for job in jobs
        if results.get(job, {}).get("status") != "ok"
    ]
    if args.limit is not None:
        pending = pending[:args.limit]

    if not pending:
        print("All 360 combinations are already complete.")
    else:
        for index, (app, sets, ways, block_size) in enumerate(pending, start=1):
            print(
                f"[{index}/{len(pending)}] {app} --dc={sets}:{ways}:{block_size} ...",
                flush=True,
            )
            row = run_one(
                spike, build_dir, pk, bench_dir, results_dir,
                app, sets, ways, block_size, args.timeout
            )
            results[(app, sets, ways, block_size)] = row
            save_results(csv_path, results)

            if row["status"] == "ok":
                print(
                    f"    Miss Rate: {row['miss_rate_pct']}% "
                    f"({row['elapsed_seconds']} sec)",
                    flush=True,
                )
            else:
                print(
                    f"    ERROR: status={row['status']}, return_code={row['return_code']}",
                    file=sys.stderr,
                    flush=True,
                )
                print(f"    See log: {row['log_file']}", file=sys.stderr)
                print("    Stopping here. Fix the cause and rerun; successful runs will be resumed.", file=sys.stderr)
                return 1

    successful_total = sum(
        1 for job in jobs
        if results.get(job, {}).get("status") == "ok"
    )
    print(f"\nSuccessful combinations: {successful_total}/360")

    if successful_total == 360:
        write_goal1(goal1_file, results)
        print(f"Created: {goal1_file}")
        print(f"Raw logs: {results_dir / 'logs'}")
        print(f"CSV:      {csv_path}")
        return 0

    print("goal1.txt was not generated because the experiment set is incomplete.")
    print(f"Run the script again to continue. Results are saved in: {csv_path}")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except KeyboardInterrupt:
        print("\nInterrupted. Completed runs have been saved to the CSV.", file=sys.stderr)
        raise SystemExit(130)
    except (OSError, ValueError, RuntimeError) as error:
        print(f"ERROR: {error}", file=sys.stderr)
        raise SystemExit(1)
