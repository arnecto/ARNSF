# SPDX-License-Identifier: Apache-2.0
"""Condense output/*/ssn_probe.txt into a table of exceptions: every RESULT line in which some
count is below `trials` (or witness_mismatch_trials is non-zero). Usage: python -I summarize.py output"""
import re
import sys
from pathlib import Path

def kv(line):
    return dict(re.findall(r"([\w()*+,]+)=(\S+)", line))

for d in sorted(Path(sys.argv[1]).iterdir()):
    f = d / "ssn_probe.txt"
    if not f.exists():
        continue
    text = f.read_text(encoding="utf-8-sig", errors="replace")
    res = [kv(l) for l in text.splitlines() if l.startswith("RESULT")]
    ncl = [kv(l) for l in text.splitlines() if l.startswith("NCLASS")]
    neg = [kv(l) for l in text.splitlines() if l.startswith("NEGCTRL")]
    exit_ = re.findall(r"EXITCODE (\d+)", text)
    bad = [r for r in res if int(r["witness_mismatch_trials"]) or any(
        int(r[k]) != int(r["trials"]) for k in ("norm_matches_model", "rho_matches_model", "scalbn_Sprime_ok", "finite_all"))]
    print("== %s : exit=%s, RESULT lines=%d, lines with any exception=%d" % (d.name, exit_, len(res), len(bad)))
    if neg:
        print("   negative control:", neg[0])
    for r in bad:
        print("   EXC mode=%s case=%s strat=%s trials=%s witness_mismatch=%s norm=%s rho=%s sprime=%s finite=%s" % (
            r["mode"], r["case"], r["strategy"], r["trials"], r["witness_mismatch_trials"],
            r["norm_matches_model"], r["rho_matches_model"], r["scalbn_Sprime_ok"], r["finite_all"]))
    # which evaluation did each strategy's N match? (gradual, normal case)
    for n in ncl:
        if n["mode"] == "gradual" and n["case"] == "normal":
            print("   N-class gradual/normal %-8s equal_plain=%s fusedA=%s fusedB=%s of %s" % (
                n["strategy"], n["equal_plain"], n["equal_fused(a*b,+c*e)"], n["equal_fused(c*e,+a*b)"], n["elements"]))
