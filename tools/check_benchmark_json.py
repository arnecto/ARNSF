# SPDX-License-Identifier: Apache-2.0
"""Checks a Google Benchmark JSON file for the metadata of TECHNICAL_SPECIFICATION §9.8.

Usage: python check_benchmark_json.py <benchmark.json>
Exit status 0 if the context holds every required key (non-empty), no benchmark
ended with an error (for example a failed input check) and, when repetitions
were run, a p95 aggregate is present; 1 otherwise.
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

REQUIRED_CONTEXT_KEYS = [
    # ARNSF custom context (benchmark::AddCustomContext)
    "arnsf_git_commit",
    "arnsf_git_dirty",
    "arnsf_compiler",
    "arnsf_compiler_version",
    "arnsf_build_type",
    "arnsf_preset",
    "arnsf_cxx_flags",
    "arnsf_compile_options",
    "arnsf_assert_level",
    "arnsf_geometry_input_seed",
    # Google Benchmark built-in context (hardware)
    "num_cpus",
    "caches",
]


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__, file=sys.stderr)
        return 2
    path = Path(sys.argv[1])
    data = json.loads(path.read_text(encoding="utf-8"))
    context = data.get("context", {})
    problems: list[str] = []
    for key in REQUIRED_CONTEXT_KEYS:
        if key not in context:
            problems.append(f"missing context key '{key}'")
        elif isinstance(context[key], str) and key not in ("arnsf_cxx_flags", "arnsf_compile_options") and not context[key]:
            problems.append(f"empty context key '{key}'")
    benchmarks = data.get("benchmarks", [])
    if not benchmarks:
        problems.append("no benchmark results")
    for entry in benchmarks:
        if entry.get("error_occurred"):
            problems.append(f"benchmark '{entry.get('name', '?')}' ended with an error: {entry.get('error_message', '')}")
    repeated = any(entry.get("run_type") == "aggregate" for entry in benchmarks)
    if repeated and not any(entry.get("aggregate_name") == "p95" for entry in benchmarks):
        problems.append("repetitions were run but no p95 aggregate is present")

    for problem in problems:
        print(f"check_benchmark_json: {problem}")
    if problems:
        return 1
    summary = ", ".join(f"{key}={context[key]!s}" for key in REQUIRED_CONTEXT_KEYS[:6])
    print(f"check_benchmark_json: OK ({len(benchmarks)} entries; {summary})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
