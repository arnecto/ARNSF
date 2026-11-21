# SPDX-License-Identifier: Apache-2.0
"""Static source checks (TECHNICAL_SPECIFICATION §11.5, ROADMAP M0-AC-10).

Rules:
  forbidden  libs/ C++ code must not contain throw, try, catch, .value(), or the
             malloc family (malloc, calloc, realloc, free). Comments and string
             literals are ignored.
  include    libs/<m>/{include,src} may include <arnsf/<x>/...> only for modules
             <x> that <m> may depend on (ARCHITECTURE §3).
  spdx       every C++, CMake, Python and YAML source file starts with an
             SPDX-License-Identifier: Apache-2.0 line.

An exception requires an inline marker on the same line:
    // arnsf-check: allow <rule> — <reason>
(a reason is mandatory; the marker is reviewed in the pull request).

Usage: python check_sources.py --root <repository root>
Exit status 0 if no violation is found, 1 otherwise.
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

# ARCHITECTURE §3: allowed direct dependencies (a module may include itself).
ALLOWED_DEPENDENCIES: dict[str, set[str]] = {
    "core": set(),
    "math": {"core"},
    "geometry": {"math", "core"},
    "numerics": {"math", "core"},
    "materials": {"math", "core"},
    "collision": {"geometry", "math", "core"},
    "dynamics": {"geometry", "numerics", "math", "core"},
    "deformation": {"materials", "numerics", "geometry", "math", "core"},
    "world": {"core", "math", "geometry", "numerics", "materials", "collision", "dynamics", "deformation"},
}

CPP_SUFFIXES = {".hpp", ".cpp", ".h", ".cc", ".cxx", ".hxx", ".ipp"}
SPDX_LINE = "SPDX-License-Identifier: Apache-2.0"
EXCLUDED_DIRS = {".git", ".github_cache", "build", "out", "_deps", "__pycache__", ".vs", ".idea", ".vscode"}

FORBIDDEN_PATTERNS: list[tuple[str, re.Pattern[str]]] = [
    ("throw", re.compile(r"\bthrow\b")),
    ("try", re.compile(r"\btry\b")),
    ("catch", re.compile(r"\bcatch\b")),
    ("value", re.compile(r"\.\s*value\s*\(\s*\)")),
    ("malloc", re.compile(r"\b(?:malloc|calloc|realloc|free)\s*\(")),
]
INCLUDE_PATTERN = re.compile(r"^\s*#\s*include\s*[<\"]arnsf/([A-Za-z0-9_]+)/")
MARKER_PATTERN = re.compile(r"arnsf-check:\s*allow\s+([a-z-]+)\s*(?:—|--|-|:)\s*(\S.*)$")


def strip_comments_and_literals(text: str) -> list[str]:
    """Returns the source lines with comments and string/char literals blanked."""
    out: list[str] = []
    i, n = 0, len(text)
    state = "code"
    buffer: list[str] = []
    raw_delimiter = ""
    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if state == "code":
            if c == "/" and nxt == "/":
                state = "line_comment"
                i += 2
                continue
            if c == "/" and nxt == "*":
                state = "block_comment"
                i += 2
                continue
            raw = re.match(r'R"([^(\s]{0,16})\(', text[i:])
            if raw and (i == 0 or not (text[i - 1].isalnum() or text[i - 1] == "_")):
                raw_delimiter = ")" + raw.group(1) + '"'
                state = "raw_string"
                i += len(raw.group(0))
                buffer.append('""')
                continue
            if c == '"':
                state = "string"
                buffer.append('"')
                i += 1
                continue
            if c == "'" and not (i > 0 and (text[i - 1].isalnum())):
                state = "char"
                buffer.append("'")
                i += 1
                continue
            buffer.append(c)
            i += 1
        elif state == "line_comment":
            if c == "\n":
                state = "code"
                buffer.append("\n")
            i += 1
        elif state == "block_comment":
            if c == "*" and nxt == "/":
                state = "code"
                i += 2
                continue
            if c == "\n":
                buffer.append("\n")
            i += 1
        elif state in ("string", "char"):
            quote = '"' if state == "string" else "'"
            if c == "\\":
                i += 2
                continue
            if c == quote:
                buffer.append(quote)
                state = "code"
            elif c == "\n":
                buffer.append("\n")
                state = "code"
            i += 1
        elif state == "raw_string":
            if text.startswith(raw_delimiter, i):
                state = "code"
                i += len(raw_delimiter)
                continue
            if c == "\n":
                buffer.append("\n")
            i += 1
    out = "".join(buffer).split("\n")
    return out


def allowed_by_marker(original_line: str, rule: str, violations: list[str], location: str) -> bool:
    match = MARKER_PATTERN.search(original_line)
    if not match:
        return False
    if match.group(1) != rule:
        return False
    if not match.group(2).strip():
        violations.append(f"{location}: marker: exception for '{rule}' needs a reason")
    return True


def iter_files(root: Path):
    for path in sorted(root.rglob("*")):
        if not path.is_file():
            continue
        relative = path.relative_to(root)
        if any(part in EXCLUDED_DIRS or part.startswith("build") for part in relative.parts[:-1]):
            continue
        yield path, relative


def check_spdx(path: Path, relative: Path, violations: list[str]) -> None:
    suffix = path.suffix.lower()
    is_source = (
        suffix in CPP_SUFFIXES
        or suffix in {".cmake", ".py", ".yml", ".yaml"}
        or path.name == "CMakeLists.txt"
    )
    if not is_source:
        return
    with path.open(encoding="utf-8") as handle:
        first = handle.readline()
    if SPDX_LINE not in first:
        violations.append(f"{relative.as_posix()}:1: spdx: first line must contain '{SPDX_LINE}'")


def check_library_file(path: Path, relative: Path, violations: list[str]) -> None:
    parts = relative.parts
    # libs/<module>/<include|src>/...
    if len(parts) < 4 or parts[0] != "libs" or parts[2] not in {"include", "src"}:
        return
    if path.suffix.lower() not in CPP_SUFFIXES:
        return
    module = parts[1]
    text = path.read_text(encoding="utf-8")
    original_lines = text.split("\n")
    code_lines = strip_comments_and_literals(text)
    allowed_modules = ALLOWED_DEPENDENCIES.get(module)
    if allowed_modules is None:
        violations.append(f"{relative.as_posix()}:1: include: unknown module '{module}' (not in ARCHITECTURE section 3)")
        return
    for number, original in enumerate(original_lines, start=1):
        location = f"{relative.as_posix()}:{number}"
        code = code_lines[number - 1] if number - 1 < len(code_lines) else ""
        include = INCLUDE_PATTERN.match(original)
        if include:
            target = include.group(1)
            if target != module and target not in allowed_modules:
                if not allowed_by_marker(original, "include", violations, location):
                    violations.append(
                        f"{location}: include: module '{module}' may not include arnsf/{target}/ "
                        f"(allowed: {sorted(allowed_modules | {module})})")
            continue
        if code.lstrip().startswith("#"):
            continue  # other preprocessor lines
        for rule, pattern in FORBIDDEN_PATTERNS:
            if pattern.search(code) and not allowed_by_marker(original, rule, violations, location):
                violations.append(f"{location}: forbidden: '{rule}' is not allowed in libs/ (spec 5.3, 6.5)")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--root", type=Path, required=True, help="repository root")
    args = parser.parse_args()
    root: Path = args.root.resolve()
    if not (root / "libs").is_dir():
        print(f"check_sources: '{root}' does not look like the ARNSF repository root", file=sys.stderr)
        return 2

    violations: list[str] = []
    checked = 0
    for path, relative in iter_files(root):
        check_spdx(path, relative, violations)
        check_library_file(path, relative, violations)
        checked += 1

    for violation in violations:
        print(violation)
    if violations:
        print(f"check_sources: {len(violations)} violation(s) in {checked} files", file=sys.stderr)
        return 1
    print(f"check_sources: OK ({checked} files)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
