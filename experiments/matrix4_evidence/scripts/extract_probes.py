# SPDX-License-Identifier: Apache-2.0
# EXPERIMENTAL. Extracts the probe functions and the `evaluate` instantiations from a dumpbin
# /disasm listing of the final executable, and counts instruction classes. Usage:
#   python -I extract_probes.py <dumpbin disasm> <out probes_final_disasm.txt> <cert_probe.asm> <out summary>
# The counts say what instructions exist in a function; they do not prove data flow by themselves.
import re, sys, collections

disasm, out_disasm, asm_listing, out_summary = sys.argv[1:5]
lines = open(disasm, encoding="utf-8", errors="replace").read().splitlines()
label = re.compile(r"^(\S.*):$")
blocks, cur, name = {}, None, None
for ln in lines:
    m = label.match(ln)
    if m and not ln.startswith("  "):
        name = m.group(1); cur = blocks.setdefault(name, []); continue
    if cur is not None and ln.startswith("  0000"):
        cur.append(ln)
    elif cur is not None and ln.strip() == "" :
        pass
# every instruction line of the listing, in order, to follow tail-jump thunks (a probe whose body is
# `jmp <addr>` forwards to an unlabeled, non-public function such as the anonymous-namespace `run<>`)
allins = []
for ln in lines:
    if ln.startswith("  0000"):
        allins.append(ln)
index = {l.split(":")[0].strip(): i for i, l in enumerate(allins)}
def follow(b):
    if len(b) == 1 or (len(b) == 2 and b[1].split(":", 1)[1].strip().startswith("CC")):
        m = re.match(r"^\s+[0-9A-F]{16}: jmp\s+([0-9A-F]{16})\s*$", b[0])
        if m and m.group(1) in index:
            out, i = [], index[m.group(1)]
            far = int(m.group(1), 16)  # furthest branch target seen; a `ret` at or beyond it ends the function
            while i < len(allins) and not allins[i].split(":", 1)[1].strip().startswith("CC CC"):
                l = allins[i]; out.append(l)
                a = int(l.split(":")[0], 16)
                mm = re.match(r"^\s+[0-9A-F]{16}: j\w+\s+([0-9A-F]{16})\s*$", l)
                if mm: far = max(far, int(mm.group(1), 16))
                i += 1
                if re.match(r"^\s+[0-9A-F]{16}: ret\s*$", l) and a >= far: break
            return b[:1] + out, m.group(1)
    return b, None
wanted = {}
for n, b in blocks.items():
    if n.startswith("probe_") or "evaluate@" in n:
        b2, tgt = follow(b)
        wanted[n + (f"  [thunk -> {tgt}]" if tgt else "")] = b2
ins = re.compile(r"^\s+[0-9A-F]{16}: (\S+)\s*(.*)$")
summ = []
with open(out_disasm, "w", encoding="utf-8") as fo:
    for n, b in sorted(wanted.items()):
        fo.write(f"==== {n}  ({len(b)} instructions)\n")
        fo.write("\n".join(b) + "\n\n")
        hist = collections.Counter(); stores = collections.Counter(); loads = collections.Counter(); calls = []
        for l in b:
            m = ins.match(l)
            if not m: continue
            op, rest = m.group(1), m.group(2)
            hist[op] += 1
            if op == "call": calls.append(rest)
            mem = re.search(r"ptr \[([^\]]+)\]", rest)
            if op in ("movss", "movsd", "vmovss", "vmovsd") and mem:
                first = rest.split(",")[0]
                if "ptr" in first: stores[mem.group(1)] += 1      # store: memory is the destination
                else: loads[mem.group(1)] += 1
        div = hist["divss"] + hist["divsd"] + hist["vdivss"] + hist["vdivsd"]
        fma = sum(v for k, v in hist.items() if k.startswith("vfmadd") or k.startswith("vfmsub") or k.startswith("vfnmadd"))
        mul = sum(hist[k] for k in ("mulss", "mulsd", "vmulss", "vmulsd"))
        add = sum(hist[k] for k in ("addss", "addsd", "vaddss", "vaddsd", "subss", "subsd", "vsubss", "vsubsd"))
        both = sorted(set(stores) & set(loads))
        summ.append(f"{n}\n  instructions={len(b)} div={div} mul={mul} add/sub={add} fma={fma} scalar_loads={sum(loads.values())} scalar_stores={sum(stores.values())}"
                    f"\n  slots both stored and reloaded: {len(both)}; reloads of those slots: {sum(loads[k] for k in both)}"
                    f"\n  calls: {', '.join(calls) if calls else 'none'}\n")
open(out_summary, "w", encoding="utf-8").write("\n".join(summ) if summ else "no probe or evaluate function found in the disassembly\n")
