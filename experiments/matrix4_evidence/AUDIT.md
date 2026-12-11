# Audit of the Single-stored-N evidence harness

**Author and independence.** This is a focused audit by the same agent that wrote the
harness and `RESULTS.md`. It is **not** an independent review. Several findings below
are defects in my own earlier work.

**Status restrictions (unchanged by this document).** OB-5 NOT PASSED · T2 NOT APPROVED ·
Matrix4 production implementation NOT AUTHORIZED · Single-stored-N OPEN · K21 CONDITIONAL ·
K22 CONDITIONAL · K23 PARTIAL · K27 OPEN.

Labels used for each finding: **CONFIRMED**, **PARTIALLY CONFIRMED**, **NOT CONFIRMED**,
**NOT TESTED**. Each statement is tagged *Observation* (seen in code, output or assembly),
*Deduction* (follows from observations), *Assumption*, or *Recommendation*.

---

## 1. Executive Verdict

1. The harness is **sound as a smoke test** and **unsound as evidence for the claims in
   `RESULTS.md` that go beyond "no inconsistency was observed on one compiler"**.
2. Its central negative result, *no consumer ever read a different bit pattern for any
   storage strategy on MSVC 19.51 x64*, is reproducible (CONFIRMED). It cannot tell the
   strategies apart, and it contains no positive case in which re-evaluation of `N` actually
   produced different bits for different consumers (F-01, F-12).
3. **The subnormal / FTZ / DAZ part of the evidence is vacuous.** In every flush mode,
   32000 of 32000 `N` elements in the subnormal case were exactly zero, so no flushed run
   ever fed a nonzero subnormal `N` to a consumer (F-06, CONFIRMED). The statement
   "consumer outputs matched the software flush model" in `RESULTS.md` observation 3 must not
   be read as evidence about flush behaviour.
4. **The negative control is void in one of six configurations** (`/fp:contract /arch:AVX2`:
   0/2000, because the "plain" reference was itself contracted), contrary to the generic
   "2000/2000" in `RESULTS.md` observation 2 (F-08, CONFIRMED).
5. **The seed does not fix the input set.** `/Od` generated different inputs from all five
   `/O2`-family configurations (F-07, CONFIRMED). Cross-configuration comparisons are therefore
   not on identical data.
6. The most useful result is not the one the harness was built for: the **same source
   expression compiled to different bits** depending on translation-unit context (pragma) and
   on how it was written (C++ operators versus intrinsics) under `/fp:contract` (F-10,
   CONFIRMED on one compiler).
7. Single-stored-N, as the certificate needs it, is a requirement about **stored bit
   patterns read by every consumer**, not about one object, one expression, one mathematical
   value or equal effective operands (Section 7). No fully portable C++ guarantee has been
   established, and none is claimed.

---

## 2. Scope and Evidence Inspected

**Repository state before the audit (recorded first).** Branch `main`, HEAD
`a006d4d0e7b643c50e88b0673bd5671d99389e04`. `git status --short`: ` M docs/DECISIONS.md`,
` M docs/ROADMAP.md`, ` M docs/TECHNICAL_SPECIFICATION.md`, `?? docs/analysis/`,
`?? experiments/`. SHA-256 of all 59 modified or untracked files (the three docs, seven files
under `docs/analysis/`, and the 49 harness files) were recorded in the scratch area outside the
repository. `git status --porcelain | md5sum` = `beaa949f457ec2ca9219e9321facaf76`.

**Files read in full or in the relevant part:** `src/ssn_probe.cpp`, `src/common.hpp`,
`src/ctx.hpp`, `src/ctx_a.cpp`, `src/ctx_b.cpp`, `CMakeLists.txt`, `scripts/run_msvc.ps1`;
`src/fpenv_probe.cpp` (re-read through the checks that matter here, not line by line again);
`scripts/analyze_asm.py` and `scripts/summarize.py` (behaviour checked through their output);
`README.md`, `RESULTS.md`; spec lines 826–876 and 903–920; draft §7 item 9 and §8.
Raw output and assembly from all six configurations; additionally the git-ignored build
trees under `build/matrix4_evidence/` (the full `/FAs` listings of `fpenv_probe`, `ctx_a`,
`ctx_b`, which are **not** retained in `output/`).

**Checks run during the audit (all outside the repository, in the scratchpad):**

| Check | Result |
|---|---|
| Re-ran the six existing `ssn_probe.exe` and `fpenv_probe.exe` binaries; diffed against `output/*/ssn_probe.txt`, `fpenv_probe.txt` | Byte-identical (12 of 12). This shows run-time determinism of the same binaries. The binaries were **not** rebuilt from source in this audit. |
| SHA-256 of `output/<cfg>/asm/ssn_probe.asm` against `build/.../asm/ssn_probe.asm` | Identical for all six. Banner `config=` matches the directory name in all six. |
| Compiled a scratch program that `#include`s the **unmodified** `ssn_probe.cpp` (with `main` renamed) under four configurations; printed `N` class statistics, the negative-control counts, an input fingerprint | See F-06, F-07, F-08. The negative-control counts 2000/1521, 2000/1500, 0/0 were reproduced exactly. |
| `dumpbin /disasm` of the final `ssn_probe.exe` for `/O2 /fp:precise` and for `/GL` + `/LTCG` | See F-14. |

**Not examined:** the C++ standard text; Intel SDM; MSVC and UCRT documentation or source
(the UCRT `fabsf` body was not inspected); anything on GCC, Clang, AArch64, `double`.

---

## 3. Source-Level Data-Flow Audit

### 3.1 What the certificate consumes (spec lines 826–862; draft §7 item 9)

`N` is produced at step 10 and is then read by: step 11 (finiteness of `N`), step 12
(`‖N‖∞`), step 16 (residual `B·N − I`), step 19 (`R = scalbn(N, −e)`). Step 20 tests
finiteness of `R`, which is derived from the stored `N`. Step 16 states "using the stored
`B` and `N`". The spec's platform assumptions say FMA contraction and association are chosen
by the **consumer's** compiler and that ARNSF's own flags apply to ARNSF targets only.

### 3.2 Which of those the harness exercises

| Spec step | Harness code (`src/ssn_probe.cpp`) | Status |
|---|---|---|
| 10 produce `N` | Producers in `SrcExpr::View::operator[]`, `SrcArray`, `SrcCopy`, `SrcVolatile`, `produce_opaque` (all end in a division) | PARTIALLY CONFIRMED: producer ends in `/`, so the hazard of fusing a final multiply into a consumer's multiply-add is **not exercised** (Deduction) |
| 11 finiteness of `N` | `run<>`, consumer 4 (`std::isfinite`, count) | NOT TESTED in effect: max `|N|` is 1.9e-6 and no `N` was ever inf or NaN (F-09) |
| 12 `‖N‖∞` | `run<>`, consumer 1 | CONFIRMED for the normal case; vacuous under FTZ/DAZ (F-06) |
| 13–15 `κ̂ = ‖B‖·‖N‖` and guards | absent | NOT TESTED |
| 16–18 residual and `ρ̂` | `run<>`, consumer 2 (`B·N − I`, row sums, max) | CONFIRMED for the normal case; vacuous under FTZ/DAZ. The data are not an inverse pair: `N` has magnitude about 1e-6, so the residual is about `−I` |
| 19 `R = scalbn(N, −e)` | `run<>`, consumer 3 | CONFIRMED (normal case: exact equality with `ldexp` of the witnessed value, lines 358–361) |
| 20 finiteness of `R` | absent (`isfinite` is applied to `N`, not to the scaled values) | NOT TESTED |
| `B` stored and shared (P2) | `in.B` is a plain input array; it is never produced, stored or re-evaluated | NOT TESTED |

*Observation.* Consumers present: four. Consumers absent: the guard arithmetic (13–15), the
finiteness test on `R`, anything involving `B` as a stored value. *Deduction.* The harness
tests the **N-to-consumer** path for norm, residual and rescale only.

### 3.3 What the witness actually observes

*Observation.* In `run<>` each consumer does `const float x = n[...]; out.w.<c>[...] = bits(x);`
and then uses the **same local `x`** in its arithmetic (lines 157–160, 174–177, 190–192,
199–201). In the `/O2 /fp:precise` listing of `run<SrcVolatile>` a single
`movss xmm0, DWORD PTR src$[rsp+rcx*4]` feeds both the witness store
(`movss DWORD PTR [rdi+rcx*4+76], xmm0`) and the arithmetic (`andps`, `mulss`).

*Deduction.* The witness is the register value that the arithmetic consumed **in this build**.
That is stronger than a comparison of final outputs, but only because of this code generation:
a different compiler could keep the witness load and the arithmetic operand separate, or
re-evaluate. The harness does not observe the operand of each arithmetic instruction.

*Observation.* Consumer outputs (`norm`, `ρ̂`, `scalbn` result) are additionally compared
against a software model fed with the **witnessed** bits (`predict_norm`, `predict_rho`, S′ check).
*Deduction.* For the normal case this is an indirect check that the arithmetic used the
witnessed bits (an operand from a different evaluation would change the output bits with high
probability; compare the negative control). For the subnormal flush modes it checks nothing
(F-06). Finding: **PARTIALLY CONFIRMED** (F-02).

### 3.4 Findings of this section

| ID | Finding | Label |
|---|---|---|
| F-01 | No witness mismatch for any of five strategies, six configurations, four modes: all 240 `RESULT` lines in `output/*/ssn_probe.txt` show `witness_mismatch_trials=0` | CONFIRMED |
| F-02 | The witness is the consumed register value in the inspected listing; it is not a general observation of effective operands | PARTIALLY CONFIRMED |
| F-03 | Consumers absent: guard steps 13–15, finiteness of `R`; `B` (P2) not modelled | CONFIRMED (absence) |
| F-04 | The producer ends in a division, so a fuse-into-consumer hazard is untested | CONFIRMED (absence) |

---

## 4. Test Validity

**F-05 — Consumer outputs match the software flush model: CONFIRMED as a fact, NOT
CONFIRMED as evidence of flush behaviour.** See F-06.

**F-06 — The subnormal flush cases are vacuous. CONFIRMED.**
*Observation* (scratch program over the unmodified source, `STAT` lines, `/O2 /fp:precise`,
same figures for `/O2 /fp:strict`; `/Od` within 1%):

| Mode, case | zero | subnormal | normal (of 32000) |
|---|---|---|---|
| gradual, normal | 5017 | 0 | 26983 |
| gradual, subnormal | 14147 | 17853 | 0 |
| ftz, subnormal | 32000 | 0 | 0 |
| daz, subnormal | 32000 | 0 | 0 |
| ftz+daz, subnormal | 32000 | 0 | 0 |

*Deduction.* In the subnormal case the products `a·b` and `c·e` are about 2⁻¹²⁸, below the
normal range, so FTZ flushes them and DAZ flushes them as operands of the sum; `N` is zero.
Nothing reaches a consumer that the flush model could act on. The normal case contains no
subnormal `N` in any mode. The only run with subnormal `N` is `gradual`, where no flush
exists. Consequences: `RESULTS.md` observation 3 and the "FTZ/DAZ" half of Section 6 carry no
weight for the certificate's flush premise. Premise S′ (exact for normal-in/normal-out,
bounded otherwise) was exercised for real only in `fpenv_probe`'s `scalbn` checks.

**F-07 — The seed does not determine the input set. CONFIRMED (cause: Deduction).**
*Observation.* A scratch program printed an FNV hash of all inputs for seed 12345:
`f3b73be45ec4ae12` under `/O2 /fp:precise`, `/O2 /fp:strict`, `/arch:AVX2`, `/fp:contract
/arch:AVX2` and `/GL`; **`5503a8c1bf66b1a5` under `/Od`**. The `N` zero counts differ
accordingly (5017 versus 4959). *Deduction.* `make_inputs` (lines 279–283) evaluates
`g.sgn() * (0.5 + 1.5 * g.u01()) * std::ldexp(...)`; both calls consume the generator, and the
evaluation order of the operands of `*` is unspecified in C++. The comment "std::mt19937 is
specified exactly" is true of the engine and misleading for the input set. *Consequence:*
(a) the inputs differ between configurations of the same compiler, so per-configuration counts
(for example the 1521 versus 1500 residual-norm differences) are not comparable; (b) a GCC or
Clang run would very likely use yet another set; (c) the results remain valid for the inputs
each run actually used, but "seed 12345" in `RESULTS.md` section 0 is not a reproducibility
guarantee across builds. Same-binary reruns are reproducible (Section 2).

**F-08 — The negative control. PARTIALLY CONFIRMED.**
*Observation* (`negative_control`, lines 380–412; reproduced by the scratch program):

| Configuration | `N` differs | residual-norm bits differ |
|---|---|---|
| `/O2` precise, strict, AVX2, LTCG | 2000/2000 | 1521/2000 |
| `/Od` | 2000/2000 | 1500/2000 |
| `/O2 /fp:contract /arch:AVX2` | **0/2000** | **0/2000** |

The counts in `RESULTS.md` observation 2 are reproducible for five configurations. They are
**wrong for the sixth**, which the document does not mention.
*Why config 4 is void* (Observation): there `eval_plain`, built from `_mm_mul_ss`/`_mm_add_ss`,
was compiled with a fused multiply-add (`asm_summary.txt`: `eval_plain fma_instr=1`; scratch:
the intrinsic form equals the separately-rounded `volatile` form in 0 of 32000 elements, and
its input-wide fingerprint equals that of `eval_fused1`). So both sides of the comparison are
the same fused evaluation. *Deduction.* On this compiler, `/fp:contract` applies to SSE
intrinsics written with separate multiply and add.
*Mathematical equivalence.* The two evaluations are **not** equal as floating-point
functions; they approximate the same real quantity with different roundings. They are
equivalent only as members of the model M2 (association and FMA allowed), which is the
certificate's stated model for consumers. *Relevance.* The control shows that `ρ̂` is
**bit-sensitive** to which evaluation of `N` is used, and that the harness would detect two
evaluations differing at the level of one rounding. It does **not** show that the certificate
would fail: the inputs are built to cancel (every `N` is a few ulps of the numerator terms),
so a one-rounding change is a large relative change of `N`, and `ρ̂ ≈ 1` throughout. Bit
differences can arise for any unrelated one-rounding change. The count 1521 is therefore a
statement about sensitivity, not about certificate violation (do not overstate).

**F-09 — The finiteness consumer has no power. CONFIRMED.** Max `|N|` observed is 1.9e-6
(normal) or 3e-43 (subnormal); `finite_all` can only be 2000/2000. No test feeds inf, NaN or
overflow to consumer 4, and the saturation argument (finite entry of magnitude Ω forces
`κ̂ > 2¹⁹`) is not touched.

**F-12 — No strategy was shown to be necessary, and none was shown to fail. CONFIRMED.**
The `expr` strategy re-evaluates `N` at every use (listing: 49 `divss` in
`run<SrcExpr>` versus 16 in `run<SrcArray>`, consistent with 16 for the norm, 16 for the
residual after common-subexpression elimination across rows, 16 for the rescale, 1 inside the
finiteness loop; this decomposition is a Deduction). Every re-evaluation used the same
instruction form in the same function, so the bits agreed. The harness thus shows that
**re-evaluation is present in generated code** and that it **was harmless here**. The only
demonstration that identical source can produce different bits is F-10, and it is not an `N`
consumer test.

**F-10 — Same expression, different bits across context. CONFIRMED (one compiler).**
(a) `CTXTEST` in config 4: `ctx_a_expr` and `ctx_b_expr` (identical text; `ctx_b.cpp` has a
`#pragma fenv_access(on)` then `(off)` before the function) differ in 32000/32000 elements; in
the other five configurations they never differ. (b) Also in config 4, the same expression
`a*b + c*e`: `NCLASS` shows consumer `N` equal to `fma(c,e,a*b)/d` (`equal_fused(c*e,+a*b)=32000`),
while the intrinsic-written `eval_plain` contracts to the other variant, `fma(a,b,c*e)/d`
(fingerprint equal to `eval_fused1`). So the compiler chose **different fusions of the same
sum** depending on how it was written. *Mislabel (CONFIRMED):* the raw field
`ctx_a_equals_unfused_intrinsics` in config 4 is not "unfused": the reference is itself
contracted. The statement in `RESULTS.md` observation 5 is correct in substance; the output
label misleads.

**F-11 — `CONTRACT` probe in config 4 is confounded. CONFIRMED.** `fpenv_probe.cpp` contains
`#pragma fenv_access(on/off)`, which (F-10) suppressed contraction in that translation unit.
The line `matches_separate_mul_add=4000` in config 4 does not mean "`/fp:contract` has no
effect"; `RESULTS.md` observation 4 should have said so.

---

## 5. Assembly Audit

**What was verified for each of the six configurations.** `output/<cfg>/asm/ssn_probe.asm` is
byte-identical to the listing in the build tree produced by the same script run; the banner
inside `output/<cfg>/ssn_probe.txt` carries the same configuration name and flags
(`extra=[…]`); executable exit codes were 0 (CONFIRMED, all six).

| Configuration | Recompute versus load (Observation) | Notes |
|---|---|---|
| `/O2 /fp:precise` | `expr`: `divss` 49, `mulss` 114 inside `run<>` (recomputed per consumer). `array`: 16 `divss`, loads of the stack array (`movss … src$[rsp+…]`). `copy`: 4 `divps` (vectorized). `volatile`: one `divss` and per-use `movss` loads from the stack array. `opaque`: call to `produce_opaque`. | The volatile load is an **ordinary `movss`**; the instruction stream alone does not distinguish it from the array version. |
| `/O2 /fp:strict` | `expr` 25 `divss`; `array`, `copy`, `opaque` show 0 in `run<>` | Their producers are not inlined into `run<>` in this build; the listing then relies on separate `ctor<>` functions. `fabs` is a call (F-13). |
| `/O2 /fp:precise /arch:AVX2` | As precise, with `v`-prefixed instructions; no FMA in consumers | `vfmadd` only in the `std::fma` reference functions |
| `/O2 … /fp:contract /arch:AVX2` | `expr` 61 FMA, `array`/`copy`/`opaque` 12 each, `volatile` 1 | The producer fuses; consumers (`expr`) fuse per use. Config 4 is the only one with any contraction of `a*b+c*e` |
| `/Od /fp:precise` | `run<>` shows no `divss`; the work is in non-inlined `ctor<>` and `View::operator[]` functions | All strategies have the same 246-instruction consumer. Says nothing about optimized code |
| `/O2 /GL` + `/LTCG` | Listing counts identical to non-LTCG | **The listing is not the final code** (below) |

**`scripts/analyze_asm.py` reliability.** *Observation.* It extracts functions by `PROC`/`ENDP`
and classifies them by substring of the mangled name; instruction counts are static, from lines
that start with a tab and a mnemonic; FMA is matched by regex; `divss` and `divps` are merged
in `div_instr_static`. *Limits (Deduction).* (1) Counts are **static**, not executed; a count
inside a loop is one. (2) It does not follow calls: in `/Od` and partly in `/fp:strict` the
recompute-versus-load decision lives in functions it reports separately. (3) Name hints depend
on the mangled name containing `SrcExpr` etc.; a rename breaks them silently (no row is
emitted, which is how I noticed `ctor<>`/`View::operator[]` were missing in an earlier draft).
(4) It reports whether a **fused or divided instruction exists**, not whether a consumer's
operand came from a load or from a computation; that I read from the listing by hand for
`run<SrcVolatile>` only. Verdict on counting: reliable for what it counts, **not sufficient**
to show data flow. PARTIALLY CONFIRMED.

**F-14 — The LTCG listing is not the final code. CONFIRMED.** With `/GL`, `/FAs` still writes
a listing, but `ctx_a.asm` (707 bytes) shows the per-TU code, while `dumpbin /disasm` of the
final `ssn_probe.exe` has 8953 lines (`/O2` precise) versus 8643 (LTCG). Global counts of
`divss`/`mulss`/`addss` in the two executables are equal (86/271/238), so no FP-arithmetic
difference is visible, but the per-function claim "LTCG produced the same counts" in
`RESULTS.md` section 2 rests on a pre-link listing and is **NOT CONFIRMED** for the final
code. Also, `/OPT:ICF` is on in Release links and may merge identical functions (for example
`ctx_a_expr` and `ctx_b_expr` where they are identical); I did not check whether it did.

**F-15 — Evidence retention. CONFIRMED gap.** `output/` keeps only `ssn_probe.asm`. The listings
that support the `fabs`, `fmax`, `muladd` and `ctx_*` claims exist only in the git-ignored
build tree.

**Why identical bits here are not a language-level guarantee (Deduction).** (1) The
observation is one compiler version, one code generator, one target, six flag sets, one
function shape. (2) The cases where my own harness saw different compiler choices for the same
arithmetic (F-10) were produced by a pragma and by the spelling of the source, i.e. by
conditions a consumer's translation unit can change. (3) The consumer's compiler, not
ARNSF's, decides contraction (spec lines 910–913). (4) Without inspection of the standard
text (K23), I cannot say that C++ obliges a compiler to read a stored object rather than
re-derive it; I do not claim that it permits or forbids. (5) A test of agreement can only
show agreement on its inputs.

---

## 6. Floating-Point Environment Audit

**E-01 — Is the environment actually established? PARTIALLY CONFIRMED.** `me::MxcsrGuard`
(`common.hpp`, lines 47–59) saves MXCSR, clears FTZ/DAZ/RC, ORs the requested bits and
restores on destruction. `fpenv_probe` demonstrates **effects** of those bits on compiled
scalar code (FTZ: `x*1 → 0`; DAZ: `x>0` false and `x==0` true; rounding results change), so
the guard works in that program. In `ssn_probe` the active mode is not read back or printed per
`RESULT` line (only the mode name); the effect is inferred from `fpenv_probe`. Given F-06 this
does not change a conclusion, but a mode that silently failed to engage would be
indistinguishable from a passing run in `ssn_probe`.

**E-02 — `fabs`. CONFIRMED mechanism for `/fp:strict`; NOT CONFIRMED for `/Od`.**
*Observation* (build-tree listings, `op_fabs` and the `fabs(float)` COMDAT):
- `/O2 /fp:precise` and `/arch:AVX2`: `op_fabs` is a single `andps` / `vandps` with a mask.
  A bit operation cannot flush; the observed subnormal result under FTZ/DAZ follows.
- `/O2 /fp:strict`: `op_fabs` jumps to the out-of-line `fabs(float)`, whose body is
  `cvtss2sd xmm0, xmm0; call fabs; cvtsd2ss xmm0, xmm0`. *Deduction:* DAZ affects the
  `cvtss2sd` input and FTZ the `cvtsd2ss` result, which gives the observed 0.
- `/Od`: `op_fabs` calls `?fabs@@YAMM@Z`, which calls `fabsf` in the C runtime. The body of
  `fabsf` was **not inspected**, so why it returns 0 under FTZ/DAZ is NOT CONFIRMED.
*Consequence (Deduction).* Whether `std::fabs` flushes is a property of how it was compiled.
In the `/fp:strict` and `/Od` builds, the consumers' `std::fabs(x)` in `run<>` flushes under
FTZ/DAZ, while the software model (`predict_norm`, `predict_rho`) treats `fabs` as a pure bit
operation. The model and the compiled code **disagree** in those builds; the disagreement was
never triggered only because of F-06. *Open question (Recommendation).* Does the draft's
event-wise flush premise (S_E) count a flush inside `fabs`? I did not re-derive §4.1.

**E-03 — Rounding mode. CONFIRMED (narrow).** `ROUND` lines are byte-identical across all
six configurations, with and without `fenv_access`, through `fesetround` and through MXCSR.
Operands came from `volatile` objects. Not shown: behaviour with constant operands, or across
inlined regions that straddle a mode change. Not a claim about C++ or MSVC semantics.

**E-04 — Contraction and `fenv_access`. CONFIRMED observation, mechanism NOT CONFIRMED.**
F-10, F-11. A small scratch check outside the repository gave the same three-way result
(plain TU fused; TU with the pragma pair not fused; TU with `<cmath>` fused) but that run is
not retained, and the MSVC documentation of the pragma/`/fp:contract` interaction was not
consulted.

**E-05 — Tininess. PARTIALLY CONFIRMED.** One input pair, `2⁻¹²⁶(1−2⁻⁴⁶)`, returned `FLT_MIN`
in all four modes on this CPU. This is consistent with tininess detected after rounding
(Intel SDM Vol. 1, read earlier; not re-read) but is a single data point.

**E-06 — `scalbn`. PARTIALLY CONFIRMED.** `exact_from_bits` was added after the first run
exposed a harness error (my own `x == 0.0f` classification returned true for a subnormal
under DAZ); the current counts are 0 violations over 75 non-overflow pairs × 4 flush modes ×
4 rounding modes, UCRT only. Overflow cases are *skipped* by the checker; only three explicit
probes remain, and the label `scalbn(FLT_MAX,0x7fff..)` in `SCALBN-OVERFLOW` lines is wrong
(the exponent argument is 1001). The observation that overflow returns infinity in RZ/RD is
about this UCRT build, not about IEEE 754 §7.4 or Annex F.

**E-07 — Compiler flags. CONFIRMED.** `/fp:strict` and `/Od` change library-call choices
(`fabs`, `fmax`, `fpclassify` become calls); no flag changed basic `+ − × ÷` results except via
contraction. No fast-math flag was used; the banner would have printed `_M_FP_FAST`.

**Observed versus claimed.** Everything above is behaviour of MSVC 19.51.36260 + UCRT + one
x86-64 CPU. Statements about x86-64 or Intel semantics (DAZ on comparisons, FMA operands),
about C++ and IEEE 754 are **not** supported by this evidence and are listed as external
questions in `RESULTS.md` section 5.

---

## 7. Normative Single-stored-N Proposal

### 7.1 Which meaning the certificate needs (Deductions from the draft and spec)

| # | Concept | Needed? | Reason |
|---|---|---|---|
| 1 | One source-level expression | **No** | Neither necessary nor sufficient: one expression can compile to different bits (F-10), and a stored array can be filled by several expressions without harm |
| 2 | One C++ object holding the value | **No** | A non-volatile object does not by itself prevent re-derivation (F-12 shows re-evaluation in generated code for `expr`); `volatile` would be a technique, not the requirement |
| 3 | One stored floating-point representation | **Yes (core)** | The identity of §4.2, norm and residual bounds and the rescale all refer to *the* `N`; in floating point the only well-defined `N` is the stored one |
| 4 | One effective operand per arithmetic operation | **No** | Not achievable (DAZ acts per instruction) and **already covered** by the flush terms (S_E, S′) and by M2; requiring it would silently enlarge the assumptions |
| 5 | One mathematically identical value | **No** | An FP matrix has no value beyond its stored bits; two evaluations are only M2-equivalent |
| 6 | One bit-identical value per element | **Yes** | This is concept 3 stated as an equality every consumer must see |

The four candidate formulations are **not interchangeable**:
- "compute `N` once and retain its stored representation": necessary, but a statement about
  the producer only;
- "prohibit re-evaluation of the expression defining `N`": a *sufficient* obligation on the
  implementation, and the one that is checkable by inspection; **stronger** than the
  certificate needs (a recomputation that happens to give the same bits is harmless), so it
  must be justified as a safe over-approximation, not as the mathematical requirement;
- "every consumer uses the same stored representation": **this is the requirement**;
- "every consumer observes the same effective operand after FP-environment effects":
  **not** part of the requirement (concept 4).

### 7.2 Proposed rule (for owner review; not adopted, not reviewed)

> **SSN (Single stored `N`).**
> **SSN-1 (production).** The `d`, `adj` and `N = adj/d` evaluations of step 10 are performed
> once per element. Their results, as binary32/binary64 bit patterns of the type `T`, are
> written to a single array `N̂` of sixteen `T` and are never recomputed or rewritten for the
> remainder of the call.
> **SSN-2 (consumption).** Every later use of `N`: the finiteness test of step 11, `‖N‖∞`
> (step 12), the residual terms `B(i,k)·N(k,j)` (step 16) and the scaling `scalbn(N, −e)`
> (step 19), takes its operand from `N̂`. No consumer evaluates `adj/d`, nor any expression
> derived from `A`, `B`, `adj` or `d`, in place of reading `N̂`.
> **SSN-3 (finiteness).** The finiteness tests of steps 11 and 20 are applied to the elements
> of `N̂` and to the results `R` computed from `N̂` respectively, not to a recomputed value.
> **SSN-4 (scope).** SSN concerns **stored bit patterns**. It does not require equality of
> effective operands after DAZ, FTZ or rounding-mode effects, and it does not alter the models
> M1, M2 (which still allow a consumer's compiler any association and FMA contraction of the
> consumers' own arithmetic) or the exclusion of M3, nor the flush premises S_E and S′.
> **SSN-5 (`B`).** The same statement for the scaled `B` of step 5 (draft P2) is **open**: it
> is not tested here and its inclusion is an owner decision (Section 8).

**Does the proposal expand the numerical certificate's assumptions? Not numerically, but it
adds one assumption of a different kind (Assumption, to be stated, not hidden):** *the
toolchain compiling a consumer preserves SSN-2*, i.e. it does not substitute a
re-derivation of `N` for a read of `N̂`. The draft currently lists this as open (§7 item 9);
the spec's platform-assumption paragraph (lines 905–919) does not list it. Whether the
header can enforce it is the question below.

### 7.3 What cannot be claimed

- **No fully portable C++ guarantee has been established.** The standard text was not
  inspected (K23). From the evidence, ordinary storage, `std::array`, a non-inlined producer
  and `volatile` all behaved identically on one compiler.
- **Techniques are not the requirement.** Ordinary local storage, an array, a non-inlined
  producer, `volatile` storage, or explicit materialization through an opaque boundary are
  *implementation techniques* that may or may not realize SSN-2 on a given toolchain.
  `volatile` is **neither shown necessary nor shown sufficient**: it makes each read an
  observable access, which prevents substituting a different evaluation of the *read*, but it
  says nothing about how the value was *produced* once, and nothing about DAZ/FTZ. In the MSVC
  listing the volatile read is an ordinary load.
- **Code-generation evidence needed** for a toolchain to be accepted: for each supported
  compiler and flag set, evidence that in the compiled consumers the operands of steps 11, 12,
  16, 19 originate from loads of `N̂` (or registers holding the single computed value), not from
  recomputation; plus a detector test that would fail if a consumer re-derived `N` under that
  toolchain's contraction setting. Because consumers compile with the **consumer's** flags
  (spec lines 910–913), ARNSF CI can show it only for the flag sets it builds; the owner must
  decide whether that is enough (Section 8).

---

## 8. Remaining Evidence and Owner Decisions

Smallest set, in priority order. No harness rewrite is recommended.

**Source-level reasoning (no tools needed)**
1. Enumerate, from the final spec step list, every read of `N` and of `B` and decide which are
   in SSN scope; confirm that steps 13–15 and 20 need no further statement. (The harness covers
   steps 12, 16, 19 and, without power, 11.)
2. Decide whether the draft's S_E counts a flush inside `fabs` (E-02) or whether the
   implementation must avoid `std::fabs` through library calls that convert (a source-level
   change to the *specification of the consumers*, not to this proposal).
3. Obtain the C++ wording of the relevant clauses (K23): an external-document task.

**Compiler-specific evidence**
4. **Run the existing harness unchanged on GCC 14.2 and Clang 19.1** (libstdc++ and libc++),
   with their default and `-ffp-contract=off` / `=on` / `=fast` settings, **after** two
   corrections that are small and do not change the design: (a) make `make_inputs` order
   deterministic (named temporaries for each generator call, F-07); (b) record `fpenv`,
   `ctx_*` listings in `output/` (F-15). Without (a), results across compilers are not on the
   same data.
5. **One narrow experiment that the current harness cannot perform:** a producer ending in a
   *multiplication* (for example `adj * rd`) feeding a consumer multiply-add, with the producer
   inlined and the array local, under each contraction setting. This is the one case where
   contraction can fuse across the store boundary (F-04) and thereby produce a positive
   detection of SSN-2 violation. If it cannot be made to occur on a toolchain, that is
   evidence worth recording; if it can, it identifies the implementation technique required.
6. Make the subnormal case non-vacuous: choose inputs so that `N` is a nonzero subnormal when
   it reaches the consumers under FTZ/DAZ (for example build `N` directly from integers rather
   than from products) and include a case with an inf/NaN `N` for step 11. This is an input
   change only.

**Platform-specific evidence**
7. x86-64: Intel SDM Vol. 2 for DAZ on comparison and `maxss` operands (the compiled
   `maxss` in the norm consumer depends on it). AArch64: FPCR.FZ semantics (inputs and
   outputs flushed together?); not tested, not examined.

**Owner decisions**
8. Adopt, amend or reject SSN-1…SSN-4.
9. Include `B` (P2) in SSN?
10. Is "the consumer's toolchain preserves SSN-2" an acceptable listed platform assumption,
    backed by per-toolchain CI evidence, or must the implementation use a mechanism that does
    not depend on it? That choice needs the cost and portability of such a mechanism to be
    established first; I have not established either.
11. Whether `RESULTS.md` is to be corrected (Section 9).

**Narrow claims for which the existing harness is already sufficient (CONFIRMED):** (a) on MSVC
19.51.36260 x64, with the six listed flag sets, the five strategies never produced a witness
mismatch on the inputs each run used; (b) the same source expression produced different bits
under `/fp:contract /arch:AVX2` depending on a `fenv_access` pragma in the translation unit
and on whether it was written with operators or intrinsics; (c) `fabs` flushes under FTZ/DAZ
only when compiled through the `/fp:strict` conversion path or the `/Od` runtime call. It is
**not** sufficient for any claim about subnormal consumption, finiteness, `B`, other compilers,
`double`, or directed rounding in the storage tests.

---

## 9. Exact Status Recommendation

**All statuses unchanged.** This audit does not pass, approve, close or advance any gate.

| Item | Status |
|---|---|
| OB-5 | NOT PASSED |
| T2 | NOT APPROVED |
| Matrix4 production implementation | NOT AUTHORIZED |
| Single-stored-N | **OPEN** (a definition and evidence plan are proposed; neither is adopted) |
| K21 | CONDITIONAL |
| K22 | CONDITIONAL |
| K23 | PARTIAL |
| K27 | OPEN |

**Is the proposed rule ready for owner review?** Yes, as a **draft for review**. It is not
ready for adoption: SSN-5 is open, the compiler-preservation assumption is not yet
decided, and the proposal has not been reviewed by anyone other than its author.

**Corrections to `RESULTS.md` that I recommend but did not make (this task forbids editing it).**
The owner decides whether and by whom they are made.
1. Observation 2: state that the negative control is 0/2000 in the `/fp:contract /arch:AVX2`
   configuration and why (F-08); state that 1521 versus 1500 reflects different input sets (F-07).
2. Observation 3 and §6: state that the subnormal flush cases are vacuous (all `N` zero),
   and that "matches the flush model" says nothing about subnormal consumption (F-06).
3. Observation 4: note that the `CONTRACT` probe in config 4 is confounded by a pragma (F-11)
   and that `eval_plain` is itself contracted there (F-10).
4. Observation 7: replace "`/Od` returns 0" mechanism claim by "mechanism not inspected" and add
   the `/fp:strict` conversion path (E-02).
5. Section 2 LTCG row: the listing is not post-link code (F-14).
6. Section 0 "seed 12345": the seed does not fix the input set across configurations (F-07).
7. Observation 10 / `SCALBN-OVERFLOW` label (E-06).

**Repository effect of this audit.** One new file, `experiments/matrix4_evidence/AUDIT.md`.
No other repository file was created, changed or deleted. Scratch programs and listings used
for the checks are in the session scratchpad, outside the repository. Nothing was committed.
