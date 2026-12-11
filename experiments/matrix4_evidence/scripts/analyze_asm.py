# SPDX-License-Identifier: Apache-2.0
"""Summarize MSVC /FAs listings of the evidence harness: per function, instruction counts that
matter for the Single-stored-N question. Usage: python -I analyze_asm.py <asm_dir> [out_file]"""
import re
import sys
from collections import Counter
from pathlib import Path

KEYS = ("divss", "vdivss", "divps", "vdivps", "mulss", "vmulss", "mulps", "vmulps",
        "addss", "vaddss", "addps", "vaddps", "subss", "vsubss", "subps", "vsubps")
FMA = re.compile(r"^v?fn?m(add|sub)\d*[sp]s$")

def functions(text):
    cur, name = [], None
    for line in text.splitlines():
        m = re.match(r"^(\S+)\s+PROC\b", line)
        if m:
            name, cur = m.group(1), []
            continue
        if name and re.match(r"^\S+\s+ENDP\b", line):
            yield name, cur
            name = None
            continue
        if name is not None:
            cur.append(line)

def demangle_hint(name):
    tags = ("SrcExpr", "SrcArray", "SrcCopy", "SrcVolatile", "SrcOpaque")
    for tag in tags:
        if tag in name:
            if "run" in name:
                return "run<" + tag + ">"
            if "??0" in name:
                return "ctor<" + tag + ">"
            if "??A" in name:
                return "View::operator[]<" + tag + ">"
            return "other<" + tag + ">"
    for tag in ("produce_opaque", "eval_plain", "eval_fused1", "eval_fused2", "muladd",
                "add_off", "add_on", "mul_off", "mul_on", "div_off", "div_on",
                "ctx_a_expr", "ctx_b_expr"):
        if tag in name:
            return tag
    return None

def main():
    asm_dir = Path(sys.argv[1])
    lines_out = []
    for f in sorted(asm_dir.glob("*.asm")):
        text = f.read_text(errors="replace")
        for name, body in functions(text):
            hint = demangle_hint(name)
            if not hint:
                continue
            ops = Counter()
            calls = Counter()
            volatile_reads = 0
            for ln in body:
                m = re.match(r"^\t([a-z][a-z0-9]*)\b\s*(.*)$", ln)
                if not m:
                    continue
                op, rest = m.group(1), m.group(2)
                ops[op] += 1
                if op == "call":
                    calls[rest.split(";")[0].strip()] += 1
            n_total = sum(ops.values())
            n_fma = sum(c for o, c in ops.items() if FMA.match(o))
            n_div = sum(c for o, c in ops.items() if o in ("divss", "vdivss", "divps", "vdivps"))
            row = {k: ops[k] for k in KEYS if ops[k]}
            lines_out.append(
                "ASM file=%s func=%s total_instr=%d fma_instr=%d div_instr_static=%d %s calls=%s"
                % (f.name, hint, n_total, n_fma, n_div, " ".join("%s=%d" % kv for kv in row.items()),
                   dict(calls))
            )
    out = "\n".join(lines_out) + "\n"
    if len(sys.argv) > 2:
        Path(sys.argv[2]).write_text(out)
    sys.stdout.write(out)

if __name__ == "__main__":
    main()
