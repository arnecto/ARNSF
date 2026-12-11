# Results: first compiled validation (MSVC only), revision 2

Experimental evidence on one compiler, one operating system and one CPU. It does not change
the status of any item: OB-5 NOT PASSED, T2 NOT APPROVED, Matrix4 production implementation
NOT AUTHORIZED, Single-stored-N OPEN, K21 CONDITIONAL, K22 CONDITIONAL, K23 PARTIAL, K27 OPEN.
**This document does not establish Single-stored-N.**

**Revision note.** Revision 1 of this file overstated several results. This revision corrects
them using [`AUDIT.md`](AUDIT.md), a same-agent audit (not an independent review). The harness
sources, scripts, raw outputs and assembly listings are unchanged and were **not rerun or
rebuilt** for this revision. Every superseded statement is listed in Section 7 with the
correction; none was silently removed.

**Evidence labels used below**

| Label | Meaning |
|---|---|
| **[O]** | Observed in retained raw output under `output/<config>/` |
| **[A]** | Observed in a retained assembly listing (`output/<config>/asm/ssn_probe.asm`) or `asm_summary.txt` |
| **[S]** | Observed only in audit scratch programs or in the git-ignored `build/` tree; **not retained in the repository**; it cannot be re-checked from the files in `experiments/matrix4_evidence/` |
| **[D]** | Deduction from observations (interpretation) |
| **[X]** | Not established: not inspected, not tested, or only assumed |

## 0. What was tested

| Compiler | Status |
|---|---|
| MSVC 19.51.36260 x64 (`_MSC_FULL_VER` 195136260, `_MSVC_STL_VERSION` 145, `/std:c++latest`), Windows 11, x86-64 host that executed AVX2 and FMA code | **TESTED** |
| MSVC 19.52.37029 (the CI version in README) | NOT TESTED |
| GCC 14.2.0, Clang 19.1.1 (libstdc++ and libc++) | **NOT TESTED**: no compiler on PATH, no Linux environment, Docker daemon not running; nothing simulated |
| AArch64 or any non-x86 target | NOT TESTED |
| `double` | NOT TESTED (harness is `float` only) |

Build configurations (all add `/W4 /FAs`, `/EHsc`; Release adds `/O2 /Ob2 /DNDEBUG`, Debug adds `/Ob0 /Od /RTC1`; no fast-math):

| Name | Flags |
|---|---|
| msvc-O2-fp-precise | Release `/fp:precise` |
| msvc-O2-fp-strict | Release `/fp:strict` |
| msvc-O2-fp-precise-avx2 | Release `/fp:precise /arch:AVX2` |
| msvc-O2-fp-precise-contract-avx2 | Release `/fp:precise /fp:contract /arch:AVX2` |
| msvc-Od-fp-precise | Debug `/fp:precise` |
| msvc-O2-fp-precise-LTCG | Release `/fp:precise /GL`, link `/LTCG` |

Per configuration `ssn_probe` ran 2000 trials per cell for each of 5 storage strategies
× {normal, subnormal-range} inputs × MXCSR {gradual, FTZ, DAZ, FTZ+DAZ}, rounding to nearest
(240 `RESULT` lines in total). All executables exited 0. Raw output: `output/<config>/`.

**Input sets (corrected).** The command line passes seed 12345, but the seed does **not**
determine the input set across builds. `make_inputs` evaluates two generator calls inside one
product, and the evaluation order of the operands of `*` is unspecified [D]. In an audit
scratch run, the input hash was identical for the five `/O2`-family configurations and
**different for `/Od`** (the `N` zero counts differ: 5017 versus 4959) [S]. Per-configuration
counts are therefore not on identical data, and a GCC or Clang run would likely use a further
set [D]. Results are valid for the inputs each run actually used.

**Reproducibility (corrected).** In the audit, the six `ssn_probe.exe` and six `fpenv_probe.exe`
executables that produced the retained outputs were **rerun**, and their output is
byte-identical to `output/*/ssn_probe.txt` and `fpenv_probe.txt` (12 of 12) [S]. This shows
run-time determinism of those binaries. They were **not rebuilt from source** in the audit, so it
does not show that a fresh build from the checked-in source reproduces them.

Strategies: `expr` (no storage, N re-evaluated at each use), `array` (local array filled inline),
`copy` (each consumer copies the array), `volatile` (`volatile float[16]`, volatile reads),
`opaque` (array filled by a non-inlined function). `N = (a·b + c·e)/d` is a stand-in; inputs are
chosen so fused and unfused evaluation differ.

**Consumer coverage (corrected: partial).** Present: norm (`‖N‖∞`-like row sums and maximum),
residual `B·N − I` with its norm, `scalbn(N, −e)`, and a finiteness count over `N`. Each records the
raw bits of every `N` value it reads. **Absent:** the condition-number product and guards
(spec steps 13–15), the finiteness test on `R` (step 20; `isfinite` is applied to `N`, not to
the scaled values), and any stored, shared `B` (the `B` array is a plain input). The producer of
every strategy ends in a division, so the case of a final multiplication fused into a
consumer's multiply-add is not exercised [D]. The residual data are not an inverse pair: `N` has
magnitude about 1e-6, so the residual is about `−I` [S].

## 1. Directly observed behaviour (this build, this CPU)

1. **No inconsistency was observed for any strategy [O].** In all 240 `RESULT` lines
   (`witness_mismatch_trials=0`), every consumer read the same bit pattern for every element,
   for all five strategies, including `array` and `expr`. The harness therefore did not
   discriminate between strategies, and it contains no case in which re-evaluation of `N`
   produced different bits for different consumers [D]. The witness is the register value that
   the arithmetic consumed in the inspected `/O2 /fp:precise` listing of `run<SrcVolatile>`
   (one load feeds both the witness store and the arithmetic) [A]; that is a property of this
   code generation, not of the language [D].
2. **The negative control detects a one-rounding difference in five of six configurations
   (corrected).** It compares two evaluations of `N` (a reference built from separate
   multiply and add, and `fma(a,b,c*e)/d`):

   | Configuration | trials where `N` differs | trials where residual-norm bits differ |
   |---|---|---|
   | `/O2` precise, strict, AVX2, LTCG [O] | 2000/2000 | 1521/2000 |
   | `/Od` [O] | 2000/2000 | 1500/2000 |
   | `/O2 /fp:contract /arch:AVX2` [O] | **0/2000** | **0/2000** |

   In the last configuration the control is **void**: the reference, written with
   `_mm_mul_ss`/`_mm_add_ss`, was itself compiled with an FMA (`asm_summary.txt`: `eval_plain
   fma_instr=1`) [A], so both sides were fused evaluations. The 2000/2000 result must **not** be
   generalized to all configurations. The `/Od` figure 1500 versus 1521 reflects different input
   sets (Section 0), not a property of `/Od` [D]. Interpretation: the control shows that `ρ̂`
   is bit-sensitive to which evaluation of `N` is used. It does **not** show that the certificate
   would fail: the inputs are built to cancel, so `ρ̂` is about 1 and any one-rounding change
   alters bits; the two evaluations are equivalent only as members of the model M2 [D].
3. **Consumer outputs matched the software flush model, but this carries no weight for
   flush behaviour (corrected).** `norm_matches_model` and `rho_matches_model` are 2000/2000
   in all 240 lines, `scalbn` met premise S′ and all values were finite [O]. In an audit scratch
   run of the unmodified source, **in every flush mode (FTZ, DAZ, FTZ+DAZ) all 32000 `N`
   elements of the subnormal case were exactly zero**; the normal case contains no subnormal `N`
   in any mode; only the `gradual` mode saw nonzero subnormal `N` (17853 of 32000), where no flush
   exists [S]. The reason: the products are about 2⁻¹²⁸, flushed by FTZ or as DAZ operands of the
   sum [D]. So no consumer ever received a nonzero subnormal `N` under a flush mode, and the model's
   flush function never acted on `N`. For the normal case the match is an indirect check that the
   arithmetic used the witnessed bits [D]. The model is my own re-implementation of the flush
   premise; agreement would at best show the compiled code behaved like the model on this data.
   **A latent disagreement exists and was never triggered:** in the `/fp:strict` and `/Od` builds
   the compiled `std::fabs` flushes under FTZ/DAZ (observation 7), whereas the model treats `fabs`
   as a bit operation [D].
4. **Contraction is configuration- and context-dependent.** Only with `/fp:contract` and
   `/arch:AVX2` did the compiler emit FMA for `a*b + c*e`; there `N` equalled `fma(c,e,a*b)/d`
   in 32000/32000 elements for every strategy (`NCLASS`, normal case) [O]. `/arch:AVX2` alone,
   `/fp:strict`, `/Od` and LTCG emitted no FMA for this source [A] (LTCG: see Section 2).
   **Qualifications (added):** (a) in that configuration the intrinsic-written reference
   `eval_plain` is itself contracted, so the raw fields named `equal_plain` and
   `ctx_*_equals_unfused_intrinsics` do not mean "unfused" there [A]; an audit scratch check found
   that it fuses the other way, `fma(a,b,c*e)/d` [S]. The compiler therefore chose different
   fusions of the same sum depending on how it was written [D]. (b) The `CONTRACT` probe in
   `fpenv_probe.cpp` is **confounded** in that configuration: the translation unit contains
   `#pragma fenv_access(on/off)` (see observation 5), and `muladd` is unfused there [A]. Its
   `matches_separate_mul_add=4000` must not be read as "`/fp:contract` has no effect".
5. **A pragma changes the bits of the same expression (retained; one compiler).** With
   `/fp:contract /arch:AVX2`, the identical expression compiled in `ctx_a.cpp` and in `ctx_b.cpp`
   (which differs only by a `#pragma fenv_access(on)` / `(off)` pair earlier in the file) gave
   different bits in 32000/32000 elements (`CTXTEST`); in the other five configurations they never
   differ [O]. The MSVC documentation of this pragma/`/fp:contract` interaction was not
   consulted [X]. This shows that conditions a consumer's translation unit can change affect the
   bits of an identical expression; it is not a test of `N` consumers [D].
6. **FTZ/DAZ on compiled scalar code** (x = 2⁻¹⁴⁰) [O]: FTZ turned `x*1`, `x+0`, `x/1` into 0;
   DAZ made `x>0` false and `x==0` true; `y−x` of two subnormals became 0 under either.
   `fmax(x,0)` and `fpclassify` still returned the subnormal under DAZ.
7. **`fabs` differs by flags [O]; mechanism established for `/fp:strict` only.** Under FTZ and DAZ,
   `fabs(x)` returned the subnormal with `/O2 /fp:precise` (and `/arch:AVX2`) and 0 with
   `/fp:strict` and with `/Od`. Mechanism, from build-tree listings [S]: with `/O2 /fp:precise`,
   `op_fabs` is a single `andps` with a mask (a bit operation cannot flush); with `/fp:strict` it
   jumps to the out-of-line `fabs(float)`, whose body is `cvtss2sd; call fabs; cvtsd2ss`, so DAZ
   acts on the conversion's input and FTZ on its result [D]; with `/Od` it calls `fabsf` in the C
   runtime, **whose body was not inspected, so why it returns 0 is not established [X]**. Hence
   whether `std::fabs` flushes is a property of how it was compiled, and the library call and
   the inline bit operation are not interchangeable under flush modes. Whether the draft's flush
   premise counts a flush inside `fabs` was not derived [X].
8. **Tininess [O]:** `(2⁻⁶³(1+2⁻²³))·(2⁻⁶³(1−2⁻²³))`, whose exact value is 2⁻¹²⁶(1−2⁻⁴⁶), returned
   FLT_MIN (0x00800000) in all four modes including FTZ: consistent with tininess detected
   after rounding on this CPU for this one case [D]. A single data point.
9. **Rounding mode [O].** Compiled `+ * /` followed `fesetround` and direct MXCSR changes in all six
   configurations, with and without `#pragma fenv_access(on)`; the `ROUND` lines are identical
   across the six configurations. Operands came from `volatile` objects, so nothing was
   constant-folded; behaviour with constant operands, or in inlined regions that straddle a mode
   change, was not tested. `fegetround` tracked MXCSR changes. In `ssn_probe` the active mode is
   not read back per `RESULT` line; its effect is inferred from `fpenv_probe`.
10. **`scalbn` (UCRT, this build) [O]:** over 75 non-overflow value/exponent pairs × 4 flush
    environments × 4 rounding modes, 0 violations of "exact for normal→normal" and of the
    subnormal-result bound. (A first run of this check reported 10 violations; they were an error
    in the harness's own `x == 0.0f` classification under DAZ and were fixed by integer-based
    classification.) Overflow cases are **skipped** by the checker; three explicit probes remain,
    which returned ±infinity in RN, RD, RU **and RZ** (not the largest finite value). The label
    `scalbn(FLT_MAX,0x7fff..)` in the `SCALBN-OVERFLOW` lines is wrong: the exponent argument is
    1001. This describes this UCRT build, not IEEE 754 §7.4 or Annex F [X]. `ilogb` returned −140
    for 2⁻¹⁴⁰ and `FP_ILOGB0` for 0 in all flush modes.
11. The ssn probe ran only in round-to-nearest (with FTZ/DAZ combinations); **directed rounding was exercised only in `fpenv_probe`**.
12. **The finiteness consumer had no power (added).** The largest `|N|` was 1.9e-6 (normal case)
    and 3e-43 (subnormal case) [S]; no inf, NaN or overflow value was ever supplied, so
    `finite_all` could only be 2000/2000 [D]. The saturation argument (a finite entry of
    magnitude Ω forces `κ̂ > 2¹⁹`) was not exercised.

## 2. Compiler-specific observations (assembly, MSVC `/FAs`; see `output/*/asm_summary.txt`)

Static counts per instantiation of the consumer function [A]; these are not execution counts
(a count inside a loop is one) and the analysis script does not follow calls.

| Config | expr | array | copy | volatile | opaque |
|---|---|---|---|---|---|
| `/O2 /fp:precise` `divss` | 49 | 16 | 4 (`divps`) | 1 | 0 (16 in producer) |
| `/O2 /fp:strict` `divss` | 25 | 0 | 0 | 1 | 0 |
| contract+AVX2 FMA ops | 61 | 12 | 12 | 1 | 12 |
| `/Od` `divss` in `run<>` | 0 | 0 | 0 | 0 | 0 |

- `expr`: the division and multiplications were emitted again at each use (about 3× the
  divisions of `array` at `/O2 /fp:precise`; consistent with 16 for the norm, 16 for the residual,
  16 for the rescale and 1 in the finiteness loop, a decomposition that is a deduction [D]).
  Rematerialization is real in the emitted code, but every re-evaluation used the same instruction
  form in the same function, so the bits agreed (observation 1).
- `array`/`copy`: the optimizer vectorized or unrolled (`divps`, `mulps`) at `/O2 /fp:precise`. In
  the `/fp:strict` row the zeros mean that `ctor<SrcArray>`, `ctor<SrcCopy>` and the producer of
  `opaque` are **separate functions** in the listing, so their `divss` are not counted in `run<>`;
  the zeros do not mean no division occurs.
- `volatile`: `run<SrcVolatile>` contains one `divss` (the producing loop, inlined) and per-use
  memory loads of the stored float; the optimizer did not re-compute from the inputs. The volatile
  read is emitted as an **ordinary `movss`**, so the instruction stream alone does not distinguish
  it from the array version [A].
- `/Od`: all strategies compile to the same 246-instruction consumer shape and the work is in
  non-inlined `ctor<>` and `View::operator[]` functions; `/Od` says nothing about optimized behaviour.
- **LTCG (corrected).** The `/FAs` listing under `/GL` shows the per-translation-unit code from
  before link-time code generation; it is **not** final post-LTCG machine code. Its counts are
  identical to the non-LTCG listing [A], but that does not establish the per-function claim for
  the final executable. In an audit scratch check, `dumpbin /disasm` of the final executables showed
  equal global `divss`/`mulss`/`addss` counts (86/271/238) but different total length (8953 versus
  8643 lines) [S]: no FP-arithmetic difference was visible, and no more is established. The earlier
  statement "no cross-module rematerialization was seen" is withdrawn [X]. Release links also use
  `/OPT:ICF`, which may merge identical functions; this was not checked [X].
- **Retention gap.** `output/` keeps only `ssn_probe.asm`. The `fpenv_probe` and `ctx_*` listings
  that support the `fabs`, `fmax`, `muladd` and `ctx` mechanism statements exist only in the
  git-ignored build tree [S].
- `scripts/analyze_asm.py` is reliable for what it counts (existence of divide, multiply, add and
  FMA instructions per named function) and **not sufficient to show data flow**: it classifies
  functions by substring of the mangled name and cannot say whether a consumer's operand came from a
  load or a computation. That was read by hand for `run<SrcVolatile>` only.

## 3. Abstract-machine conclusions (reasoning, not measurement)

- **One allocated object ≠ one stored value.** A non-volatile object may be read from memory,
  from a register copy, or re-derived from its defining expression, as long as the observable
  behaviour is preserved; C++ gives no ordering of such choices among consumers. *(This is my
  reasoning; the standard text was not inspected [X], K23.)*
- **`volatile` analysis.** Accesses to a volatile object are observable behaviour, which stops the
  compiler from replacing a read by a value from a different evaluation of its source. What counts
  as an access is implementation-defined. It does not constrain how the *stored value* was
  computed (the producer may contract or not, once, consistently across consumers), does not stop
  re-evaluation of a **non-stored** expression, and says nothing about DAZ/FTZ: a volatile read
  returns a bit pattern; the arithmetic that consumes it still applies the current mode. In this run
  `volatile` made the stored bits the single source for every consumer (per-use loads), but the
  non-volatile strategies also agreed, so the run does **not** show that `volatile` is needed, and
  nothing here shows it is **sufficient**. It supports P1 (same bits handed to every consumer) only for
  the volatile-read mechanism, not P1 for any other path, not equal effective operands, and not
  M3 (directed rounding).
- The required property is about values consumed by the certificate's stages. A test that finds
  agreement proves agreement on its inputs and compiler, not an invariant of the program text.
- **Hazard motivated by observations 4 and 5 (wording corrected).** Under contraction, the same
  expression gave different bits depending on a pragma in the translation unit and on how it was
  written. This motivates treating re-evaluation of `N` as a risk. It does **not** by itself show
  that re-evaluation must be forbidden: what the certificate needs is that every consumer reads the
  same stored bit pattern, and a ban on re-evaluation is a sufficient but stronger obligation
  (see `SINGLE_STORED_N_PROPOSAL.md`). Revision 1 stated that the certificate "must therefore
  forbid re-evaluation of `N`"; that overstated what the evidence shows.

## 4. Assumptions not verified

- That the draft's flush premise (S_E, S′) is the right abstraction of every consumer on every target.
- That agreement over 2000 random trials per cell covers the data relevant to the certificate (no
  adversarial or boundary search; `float` only; 4×4 stand-in structures, not the production algorithm).
  **Added:** the flush-mode subnormal cases and the finiteness consumer carried no information
  (observations 3 and 12), and the guard steps, `R` finiteness and stored `B` are not covered.
- That x86 SSE results transfer to AArch64 (FPCR semantics unchecked) or to other x86 compilers.
- That `/GL` and AVX2 behave the same on other MSVC versions (19.52.37029 untested), and that the
  LTCG final code matches the listing (Section 2).
- That my software flush model matches hardware for flush events not exercised here (e.g.
  comparisons, `fmax`/`maxss` inside the norm, and `fabs` in the `/fp:strict` and `/Od` builds).
- That the input sets used by different configurations are comparable (they are not for `/Od`).

## 5. Questions needing external documentation (not retrieved)

1. C++23 wording on volatile accesses and on a compiler's freedom to re-derive a stored value (second-hand only, K23).
2. Intel SDM Vol. 2: DAZ on COMISS/MAXSS/FMA operands; whether FTZ applies to FMA results.
3. MSVC documentation of `fenv_access`, `/fp:contract` and `/fp:strict` interplay, including why a
   `fenv_access` pragma pair suppressed contraction for the rest of the translation unit.
4. UCRT: the body of `fabsf` (why `/Od` returns 0 under FTZ/DAZ), and `scalbnf` overflow in directed
   rounding versus IEEE 754 §7.4 and C Annex F.
5. AArch64 FPCR.FZ semantics (inputs and outputs flushed together?) and GCC/Clang behaviour of the same experiments.
6. Whether IEEE 754 tininess-after-rounding is guaranteed by the ISA, or only observed here.

## 6. Answer to the key question (revised)

On the six tested MSVC x64 configurations, in round-to-nearest, **no consumer read a different bit
pattern for any of the five storage strategies** on the inputs each run used, and `volatile` was not
distinguishable from plain storage in what it produced. This is a negative result on one compiler. It
does not establish that any strategy preserves the property in general; it carries **no** information
about nonzero subnormal `N` under FTZ/DAZ, about non-finite `N`, about the guard steps, `R`
finiteness or a stored `B`; and the negative control that shows the test's sensitivity is void in the
`/fp:contract /arch:AVX2` configuration. The most informative result is observations 4 and 5: the same
expression produced different bits depending on context and spelling under contraction.
Single-stored-N remains OPEN: it needs an owner-approved formulation, evidence on GCC and Clang,
directed rounding and `double`, and an owner decision. See `SINGLE_STORED_N_PROPOSAL.md` for a draft
formulation (not approved).

## 7. Corrections log (revision 1 → revision 2)

| # | Revision 1 statement | Correction | Source |
|---|---|---|---|
| 1 | Obs 2: control changed `N` in 2000/2000 trials and `ρ̂` bits in 1521/2000 (1500 at `/Od`) | True for five configurations only; **0/2000 and 0/2000 under `/fp:contract /arch:AVX2`** (reference also contracted); 1500 versus 1521 reflects different inputs | AUDIT F-08, F-07 |
| 2 | Obs 3: outputs matched the flush model; `scalbn` met S′ | Valid as a fact; **vacuous for flush behaviour** (all `N` zero in the flush modes of the subnormal case; no subnormal `N` in the normal case); latent `fabs` model mismatch never triggered | AUDIT F-05, F-06, E-02 |
| 3 | Section 0: "seed 12345" | The seed does not fix the inputs across builds (`/Od` differs); same-binary reruns reproduce | AUDIT F-07 |
| 4 | Retained outputs "reproducible" (implied) | Reruns of the existing binaries reproduce byte-for-byte; binaries were **not rebuilt** | AUDIT §2 |
| 5 | Section 2: "LTCG produced the same counts … no cross-module rematerialization was seen" | The `/GL` listing is not final code; the claim is withdrawn; only global counts of the final executable were compared | AUDIT F-14 |
| 6 | Section 0: consumers listed as the four stages, implied coverage | Coverage is partial: guard steps, finiteness of `R`, stored `B` absent; producer ends in a division | AUDIT F-03, F-04 |
| 7 | Obs 3/Section 6: "all values were finite" | The finiteness consumer had no power: no inf/NaN input | AUDIT F-09 |
| 8 | Obs 7: `fabs` returns 0 with `/fp:strict` and `/Od`; "library call and bit operation not interchangeable" | Observation retained; mechanism confirmed for `/fp:strict` (conversion path), **not established for `/Od`** (`fabsf` body not inspected) | AUDIT E-02 |
| 9 | Obs 4: `CONTRACT` probe read as no contraction | Confounded in config 4 by a `fenv_access` pragma in the translation unit; `eval_plain` is itself contracted there, so "plain/unfused" field names mislead | AUDIT F-10, F-11 |
| 10 | Section 2 table: `/fp:strict` array "0 (loop)" | Zeros reflect non-inlined `ctor<>` functions, not absence of division | AUDIT §5 |
| 11 | Section 3: "The certificate must therefore forbid re-evaluation of `N`" | Withdrawn as stated: the evidence motivates the risk; the mathematically needed property is the same stored bit pattern at every consumer, and a ban on re-evaluation is a stronger sufficient obligation | AUDIT §7.1 |
| 12 | Obs 10: scalbn counts | Overflow cases skipped by the checker; label `0x7fff..` is wrong (exponent 1001) | AUDIT E-06 |
| 13 | Obs 9: rounding mode followed in all configurations | Retained, limited to volatile (non-constant) operands; per-run active mode not read back in `ssn_probe` | AUDIT E-01, E-03 |
| 14 | Section 6: all five strategies "satisfied" the property | Reworded: no mismatch observed on one compiler; no discrimination; not general | AUDIT F-01, F-12 |

**Findings retained unchanged:** observation 1 (no witness mismatch, 240 of 240 lines) and its
reading; observations 5, 6, 8, 11; the NOT TESTED rows of Section 0; the volatile analysis in
Section 3 (apart from the last bullet).
