# Results: compiled-C++ evidence for checklists B and C and the single-stored-N/B premise

**Experimental, non-normative evidence. Same-agent work: not an independent review. Not an approval.**
OB-5 NOT PASSED; T2 NOT APPROVED; Matrix4 implementation NOT AUTHORIZED; Single-stored-N/B OPEN
(an evidence-based, per-configuration mechanism is chosen in the spec draft, S2 = `volatile`, but nothing is
established). Nothing here changes a status. This file does not touch `docs/`.

Task: `docs/analysis/matrix4/V30_FINAL_BLOCKER_RESOLUTION.md` section 6 item 6 and section 4 (checklists B, C),
section 3 (single stored N/B). Draft under test: `docs/TECHNICAL_SPECIFICATION.md` section 8.4.4 steps 4 and
11-21; `docs/analysis/matrix4/RESIDUAL_CERTIFICATE_DRAFT.md` sections 3-6.

## 0. Headline

1. **No result contradicts the proof or the spec draft.** Over the 9 completed MSVC configurations (11 built; the two `Od` runs did not finish and are not evidence) no executed check failed: no accepted exactly singular matrix, no violated
   residual or returned-matrix bound, no consumer reading a bit pattern other than the stored one.
2. **Two plain qualifications come first, because they limit what that sentence is worth.**
   * **Power.** Several tests could not have failed even if the draft were wrong in the way they target. In
     particular the platform `scalbn` (UCRT) did **not** honour DAZ or FTZ on the probed inputs (section 4,
     B2), so the mechanism that makes `e_lo` and `e_hi` necessary was never triggered, and with the exponent
     check disabled no `||m*R - I|| >= 1` case appeared either. B4 accepted every input and its residuals were
     about `6e-8`, far below anything flush-sensitive. Section 6 lists the known limits.
   * **Coverage.** One compiler family only: MSVC 19.51.36260 (x64, Windows 11, a CPU with AVX2/FMA).
     GCC, Clang (libstdc++, libc++), MSVC 19.52, AArch64 and the CI platforms were **not run**.
3. **Observation relevant to the owner (not a contradiction).** With contraction (`/fp:contract /arch:AVX2`)
   the *same source* of the certificate, compiled twice (the `volatile` and the plain instantiation), gave
   different `rho_hat` bits on identical stored `B` and `N` in about 10 000 of the evaluations (section 5, B6).
   Model M2 allows that, and the exact bounds held for both copies. It does mean that "single stored `N` and
   `B`" does **not** imply "single value of `rho_hat`": two code copies of the certificate (for example the
   level-2 assertion of `inverse(m)` re-evaluating the test) may disagree near `rho_hat = 1/2`. The harness
   did not measure how often such a disagreement flips the accept/reject status (section 6).

## 1. What was built

All under `experiments/matrix4_evidence/` (untracked, not in `libs/`, not in any default CMake target, no
`Matrix4` type, no inverse algorithm, no public API). New files only; the earlier files of that folder are untouched.

| File | Content |
|---|---|
| `src/cert.hpp` | The certificate over caller-supplied `B`, `N`: exponent check (step 4), finite test of `N` (11), norms (12), `kappa_hat` and `maxCondition` (13-14), guard `kappa_hat <= 1/(16 eps)` (15), residual (16), `rho_hat` (17), `rho_hat <= 1/2` NaN-rejecting (18), `scalbn` rescale and finite test (19-20). Template switches: storage of `N` and `B` `volatile` (S2) or plain; residual written as `b0*n0 + b1*n1; + b2*n2; + b3*n3; - delta` (compiler may contract) or one explicit `std::fma` chain; test-only hook recording the bit pattern each consumer reads; `runAll` (test only) to keep going after a rejection. Optional `CERT_FORCE_INLINE`. |
| `src/cert_run.hpp/.cpp` | Non-inlined entry points, so no compiler can move arithmetic across the MXCSR change made by the driver; this TU has no `fenv_access` pragma. |
| `src/standin.hpp`, `src/cert_probe.hpp/.cpp` | Stand-in producers `N = (a*b + c*e)/d` and `B = scalbn(m, -e)` (a stand-in for "adjugate / determinant", **not** an inverse), and four out-of-line probe functions `probe_f32_vol`, `probe_f32_plain`, `probe_f64_vol`, `probe_f64_plain` for generated-code inspection. |
| `src/cert_main.cpp` | Driver for B1-B6 and the behavioural part of B8; exact oracle: the repository's `tests/support` (`arnsf_test::Rational`), reused read-only and compiled into the harness. A test-only double-precision Gauss-Jordan routine produces candidate `N`. |
| `scripts/run_cert_msvc.ps1`, `scripts/extract_probes.py` | Build, run and listing extraction. |
| `output_B_C/<config>/` | `build_command.txt`, `build.txt`, `run.txt` (raw output), `cert_probe.asm` (`/FAs` listing of the probe translation unit), `probes_final_disasm.txt` (post-link `dumpbin /disasm` of the probe and `evaluate` functions), `probes_summary.txt` (instruction counts). |

## 2. Toolchains and configurations

| Toolchain | Status |
|---|---|
| MSVC 19.51.36260 (`_MSC_FULL_VER 195136260`), Visual Studio 2026, x64, `/std:c++latest`, Windows 11, x86-64 CPU executing AVX2/FMA | **run** |
| MSVC 19.52.37029 (CI version) | not run (not installed) |
| GCC 14.2.0; Clang 19.1.1 with libstdc++ and with libc++ | **not run**: no compiler on PATH or in the Visual Studio install (no Clang component), WSL has only `docker-desktop` (no distribution), the Docker daemon is stopped. Nothing was installed and nothing was simulated. |
| AArch64 / any non-x86 target | not run |

Configurations built and run (flags are in `output_B_C/<config>/build_command.txt`; all add
`/std:c++latest /EHsc /W4 /Zi /FAs`; linker `/DEBUG /INCREMENTAL:NO /OPT:REF /OPT:NOICF`; **no fast-math
option anywhere**):

| Config | Flags | Run result |
|---|---|---|
| O2-fp-precise | `/O2 /fp:precise` | 1 578 133 checks, 0 failed |
| O2-fp-strict | `/O2 /fp:strict` | 1 578 133 checks, 0 failed |
| O2-fp-precise-avx2 | `/O2 /fp:precise /arch:AVX2` | 1 578 133 checks, 0 failed |
| O2-fp-precise-contract | `/O2 /fp:precise /fp:contract` | 1 578 133 checks, 0 failed |
| O2-fp-precise-contract-avx2 | `/O2 /fp:precise /fp:contract /arch:AVX2` | 1 578 229 checks, 0 failed |
| O2-fp-precise-forceinline | `/O2 /fp:precise /DCERT_FORCE_INLINE` | 1 578 133 checks, 0 failed |
| O2-fp-precise-contract-avx2-forceinline | contract + AVX2 + force inline | 1 578 229 checks, 0 failed |
| O2-fp-precise-LTCG | `/O2 /fp:precise /GL` + `/LTCG` | 1 578 133 checks, 0 failed |
| O2-fp-precise-contract-avx2-LTCG | contract + AVX2 + `/GL` `/LTCG` | 1 578 229 checks, 0 failed |
| Od-fp-precise | `/Od /Ob0 /RTC1 /fp:precise` (debug CRT) | built; **run not completed** (stopped after more than 2 h of CPU; no SUMMARY line) |
| Od-fp-precise-contract-avx2 | `/Od /Ob0 /RTC1 /fp:precise /fp:contract /arch:AVX2` | built; **run not completed** (same) |

"Checks" counts every evaluated assertion (about 6040 distinct check names). Each run has four FP modes
set through MXCSR around the evaluated code: gradual, FTZ, DAZ, FTZ+DAZ (round to nearest; rounding mode was
never changed), for `float` and `double`.

## 3. Status per item

| Item | Status | Where |
|---|---|---|
| B1 known accept/reject incl. F1 | partially run (MSVC 19.51 only); nothing contradicted; F1 only by its consequence; X7 input flawed | 4 |
| B2 exponent boundaries | partially run, passed as a *policy* test; the flush mechanism behind the range was **not** exercised | 4 |
| B3 guard boundary, huge `N` | partially run (MSVC only), passed | 4 |
| B4 subnormal-heavy, FTZ/DAZ on and off | partially run, passed; low discriminating power | 4 |
| B5 residual and norm vs exact oracle | partially run, passed (all inequalities as transcribed) | 4 |
| B6 contraction on and off | partially run (MSVC only), passed; contraction **was** effective in the AVX2+contract builds | 5 |
| B7 compile-fail (`#error`, `static_assert`) | **not run**: no header exists, out of scope here | 6 |
| B8 single stored N/B: listings | partially run: MSVC only; one function read line by line, others by counts | 7 |
| B8 hook test (bit patterns per consumer) | partially run, passed (0 mismatching reads) | 7 |
| C1 per-instruction DAZ/FTZ semantics, AArch64 FPCR | **not run** (no Intel SDM/Arm ARM read); only observations on this CPU | 8 |
| C2 `scalbn` in each supported library | UCRT only, partly observed; others not run | 8 |
| C3 C++23/IEC 60559 text | **not run** | 8 |
| C4 compiler documentation on contraction/rematerialization | **not run** (observations only) | 8 |
| C5 rounding-mode precondition | **not run** (the harness never changes the rounding mode) | 8 |

## 4. B1-B5: what ran and the exact results

Common to all configurations (same check names in the nine finished configurations; totals are 1 578 133 or 1 578 229 because the generated inputs differ slightly between contracting and non-contracting builds, section 6; per-section counts are for `O2-fp-precise`): B1 150 414 checks, B2 154 783, B3 1 474, B4
384 000, B5 887 384, B8 78; failures 0 in each.

**B1.** `identity`, `N = I/2` (`rho_hat = 1/2` exactly: accepted), `N = (1/2 - 2^-p) I` (`rho_hat = 1/2 + 2^-p`: `RejResidual`), `N = 0`
(`RejResidual`), NaN and infinity entries in `N` (`RejNonFiniteN`), `maxCondition` below `kappa_hat`
(`RejMaxCond`), `kappa_hat` overflow (`RejKappaNonFinite`); the audit's F1 matrix **X1** (exactly singular) with
`N = 0` (the F1 outcome: zero adjugate) and with `N = I`; **X2**, **X3** (nonsingular, `det = g` and `t`) with
`N = 0`, `N = I` and an accurate `N` (`RejGuard`, as `|N|` is about `2^40`/`2^80`); **X9** (rank 2) with `N = 0`, `N = I` and eight
regularised inverses; **X7** and **X8** (see the caveat after this list) with candidate `N`; 1500 random exactly singular rank-1..3 integer matrices per
`T` and mode with regularised-inverse `N` (`float`, gradual: 1499 trials, 0 accepted: 849 `RejGuard`,
650 `RejResidual`). All statuses as expected; no singular `B` was accepted in any mode (an exactly singular `B` cannot pass if the guard holds, because `BN - I` then has an eigenvalue `-1` and the rounding terms are about `5/32`, so this item tests implementation sanity, not the draft's constants). **X7 caveat (review finding):** the driver builds `T(1.5)*al*Es`, which rounds `1.5*al` to `2*al`, so the `m` used is **not** exactly singular (the audit's X7 is); the scaled `B` is the same as for the intended `m`, so the certificate's input is unaffected, but the `||m*R - I||` check was not made for the intended `m`. `X7` in `double` and `X8` used `N = I` (no Gauss candidate: `INFO ... cand_N=identity-fallback`); only `X7` `float` used a Gauss `N`, rejected as `RejNonFiniteN`. **Not run here:** the real F1 reproduction needs the adjugate algorithm (excluded): here
F1 is represented only by its consequence (`B` = X1, `N` = 0).

**B2.** For `e` in `{lo-1, lo, lo+1, 0, hi-1, hi, hi+1}` (`float` `-104, -103, -102, 0, 118, 119, 120`; `double`
`-971, -970, -969, 0, 1014, 1015, 1016`), 150 random matrices per mode and type (half diagonally dominant, half with a near-singular 2x2 block of
condition up to about `2^16`/`2^32`), `m = scalbn(M, e)`, `e` and `B` computed by `ilogb`/`scalbn` *under the mode*:
inside the range 150 of 150 inputs were accepted in nearly every cell (one cell, `float` `e=-102` gradual, accepted 149 of 150 in all configurations; the rejecting status was not logged) and `ilogb` returned the intended `e`; outside
it every input was `RejExponent` (150/150). Exact `||m*R - I||` of accepted inputs: at most about `3.2e-3` (`float`),
`1.5e-7` (`double`) over the configurations. **Power note:** these inputs are far from the bound (`0.66`/`0.907`). With the exponent
check **disabled** at `e` up to 4 outside each end, no accepted input had `||m*R - I|| >= 1` (worst `9e-8`). The
reason, observed directly (`INFO B2scalbn`): UCRT `scalbnf(2^-127, 125)` returned `0.25` under DAZ and
`scalbnf(2^-122, -8)` returned the subnormal `7.3e-40` under FTZ, i.e. this `scalbn` flushed neither input nor
result. The draft's own DAZ counterexample (`m = [[2l, l], [l, l/2]] (+) 2l*I2`) therefore produced an exactly
singular `B` in every mode and no candidate `N`, so **the certificate was never evaluated on it** (with the exponent check on or off; the driver skips the case; review finding). The draft's prediction (accepted under DAZ without the exponent
check) could not be reproduced on this platform and is **neither confirmed nor refuted**. The general statement "out of range gives `RejExponent`" rests on the `lo-1` / `hi+1` cells (150/150).

**B3.** `B = diag(1, 2^-k, 2^-k, 2^-k)`, `N = diag(1, 2^k, ...)` with `k = 19` (`float`), `48` (`double`): `kappa_hat = 2^k`
is **accepted** with `rho_hat = 0`; the next float above (one entry) is `RejGuard` (the residual would be only
`2^(1-p)`, so the guard is what rejects); the next float below is accepted; a `maxCondition` of the largest finite value does not widen
acceptance. The same at the three non-leading diagonal positions (entries `N[5*pos]`) in all four modes. `N` entry = largest finite: `RejGuard`
(`||B|| = 1`) or `RejKappaNonFinite` (`||B|| = 1.5`); `2^100`/`2^900` entry: `RejGuard`; infinity: `RejNonFiniteN`.
`1/(16 eps) == 2^19 / 2^48` checked exactly.

**B4.** 2000 trials per mode and type: `B = diag in [1,2)` plus off-diagonal entries that are subnormal with probability 0.6,
just-normal 0.2, zero 0.2; `N` = rounded double-precision inverse. Every trial had a subnormal in `B` and in the
stored `N` (2000/2000), and every trial was accepted, in all four modes, with exact `rho <= 5.93e-8`.
**Power note:** because the subnormal entries sit at about `2^-130` the effect of flushing them is below the
resolution of these residuals, so this test does not discriminate between flush modes; it shows only that
nothing fails. There is no adversarial case here in which flushing changes the outcome.

**B5.** In every evaluated case where a stage was reached, with exact rational arithmetic on the stored `B`, `N`
(and `B' = DAZ(B)` under DAZ) and the computed `R_hat`, the harness checked (transcribed from the draft, section 4.5 / 4.1 / 5;
the transcription is mine and is itself unreviewed): the norm lemma interval
`(1-g3)||X|| - 5 lambda < nu_hat <= (1+g3)||X||` for `N`, `B` and `R_hat`; the condition bound
`kappa < [(kappa_hat+lambda)/(1-u) + 5 lambda beta_hat + 4 lambda nu_hat + 20 lambda^2]/(1-g3)^2`; the residual bound
`rho <= ||R_hat|| + g5 kappa + g4 + 16(1+u)^4 eta` (plus `96 lambda + 4 lambda ||N||` under FTZ/DAZ), for `B` and
for `B'`; and for every **accepted** case `rho < rho_M` (0.6562505/0.6562501, plus the flush allowance), `rho < 1`,
`rho_hat <= 1/2`, and, when an original `m` and an in-range `e` were given, `||m*R - I|| < 0.66` (gradual) /
`0.907` (flush) and `< 1`. Zero violations in all 9 finished configurations.
The residual-targeted set (`N = (1-t) inv(B)`, `t` uniform in 0.2..0.8, 3000 trials per mode and type, a third with
subnormal-heavy `B`) accepted 1483 (`float`) / 1510 (`double`) and rejected the rest; the largest exact `rho`
among accepted cases was `0.499875` (`float`, gradual) (all reached, including rejected: `0.7995`). **Power
note:** the accepted cases lie below `rho_hat = 1/2`, not near the proved bound `rho_M = 0.656`, so the slack in the
rounding terms is not probed; the harness has no tight-bound adversarial search.

## 5. B6: contraction

In the builds without usable FMA hardware flags (`/fp:precise`, `/fp:strict`, `/arch:AVX2` alone, and
`/fp:contract` **without** `/arch:AVX2`) the written residual compiled to separate multiply and add: its `rho_hat`
bits equal the M1 reference (separate roundings, `volatile` temporaries) in 3000 of 3000 trials per cell, and differ from the explicit `std::fma`
chain in 246 (`float`) / 297 (`double`) of 3000. In `/fp:contract /arch:AVX2` (also with `/GL /LTCG` and with
forced inlining) the written residual compiled to `vfmadd` (listings, section 7) and **equals** the explicit
fma chain in 3000 of 3000 while differing from the M1 reference in 246 / 295 of 3000: contraction took effect on the
certificate code. Accepted counts were equal for `plain` and `fma` (1483/1483, 1510/1510). All exact-oracle
checks (section 4, B5) passed for the written (possibly contracted) evaluation and the explicit fma evaluation; the M1 reference evaluation was **only compared bitwise** and was not passed to the exact checks (in the contracting builds it differs from the verified evaluations in 246/295 trials and those values got no oracle check; the M1 constants 0.625/0.63/0.876 were not tested anywhere).
Second observation: in the contract+AVX2 builds the volatile and the plain instantiation (same source, but different `volatile` qualification, hence different generated code; the cause being different contraction choices is **inferred**, the lambda-producer `evaluate` instances were not extracted or inspected)
differed in `rho_hat` bits or status on identical `B`, `N` in 10 480 evaluations (9 578 with `/GL`, with
forced inlining), against 0 in all non-contracting builds (`INFO variant_diff` in `run.txt`). The norms and the
returned `R` were bit-equal between the two variants in every case (a pass/fail check). The two variants are
the same source with different surrounding code, so different contraction choices are legitimate under M2.
The retained B5 counts show identical accepted sets for the two variants (1483/1483, 1510/1510), i.e. no status flip, but only 1-2 cases lay within `1e-4` of `1/2`, so that zero has no weight. **Consequence for the owner (review finding):** the precondition of `inverse(m)` ("`tryInverse(m)` would return a value; the result equals that value") may not be reproducible across separate code copies under M2; in a real implementation `N` itself (adjugate/d) can also be contracted differently, so `N`, `kappa_hat` and `R` could differ between copies, not only `rho_hat`.

## 6. Limits and what was not run

* One compiler family, one CPU, one OS; `double` and `float` only; rounding mode never changed (M3 is outside the
  model and was not run). GCC, Clang, MSVC 19.52, AArch64: not run. Linux `-ffp-contract=fast/off` and
  `-flto`: not run.
* B7 compile-fail tests: not run. `RejRescaleNonFinite` (step 20) was never produced: with the guard and the exponent
  range, the rescale cannot overflow, and no out-of-range case was run far enough to overflow; that stage's rejection path is
  unexercised.
* Inputs are random or hand-made, generated by a splitmix64 stream with fixed seeds; the stream is the same on every build, but the test-only generators (Gauss-Jordan, stand-in inputs) are compiled with each configuration's flags and may be contracted, so the data differ slightly between contracting and non-contracting builds and cross-configuration counts (246 vs 295/297) are not paired; no
  adversarial search for the tight constants; B4 and B2 had low power as stated. The accept/reject expectations for random inputs are
  `RejGuard`, `RejResidual` etc. as observed; the harness asserted only the properties listed (no accepted singular matrix; bounds;
  exact policy outcomes for the hand-made cases). An in-range rejection of an invertible matrix is permitted by the draft and is
  reported, not failed.
* The B5 inequalities are my transcription of the draft; a failure would have meant either a draft error or a
  transcription error, and a pass shows only that this transcription held on these inputs.
* `N` candidates come from a double-precision Gauss-Jordan routine (test-only); no adjugate/determinant
  algorithm was implemented, so the F1 phenomenon itself (computed `d != 0`, adjugate 0) is represented, not reproduced.
* Whether the status flips of section 5 occur near `rho_hat = 1/2` was not measured.
* The two `Od` runs did **not finish**; only their builds and listings (instruction counts, section 7) exist.
* Redundant or weak checks (review finding): `accept_rhohat_le_half` is a tautology of the code; `accept_rho_lt_1` follows from `accept_rho_lt_rhoM`; `accept_mR_lt_1` from `accept_mR_lt_bound`; in B1, B3-B5 `m = B`, `e = 0`, so the `||m*R - I||` check repeats the residual check (the returned-matrix bound is independently tested only in B2); `kappa_bound` uses the flush-mode inequality also in gradual mode (weaker than the draft's gradual one). "1 578 133 checks" counts assertions, not independent evidence.
* B8 negative control: in every flush-mode cell of the subnormal-`N` class the stored `N` is `+-0` for both evaluations (flushed), so the 938-969 "differences" there can only be signs of zero, which P1 allows. The control has power in the normal-`N` cells and the gradual subnormal cell only. The hook run uses `runAll`, so its control flow differs from production; the comparator self-test flips a recorded bit and does not inject a re-evaluation into compiled code.
* Not asserted: that MXCSR holds the intended value *inside* `run_cert`; indirect evidence only (the producers in `hook_trial` flush in every mode). The `scalbn` conclusion rests on two probe inputs per mode and type. `std::fma` (UCRT, non-AVX2 builds) is assumed correctly rounded.
* The checklist completion criteria (CI toolchains, presets, green CI runs) are **not met**: every "run and passed" in section 3 means "run locally on MSVC 19.51 x64 only, checklist item not complete".

## 7. B8: single stored N/B

**Behavioural hook test (run and passed).** `evaluate<T, Vol, Hook=true>` with the stand-in producers records, per
consumer (finite test, norm, residual, rescale for `N`; norm, residual for `B`) and per element, the bit pattern read, and
asserts it equals the bit pattern the producer stored and that a consumer never reads two different patterns.
`float`/`double`, volatile and plain storage, all four modes, 1000 trials per cell, two input classes (normal
`N`, subnormal-range `N`): **0 mismatching reads in every cell**; all 96 element reads per trial occurred in every trial. The comparator was
self-tested (a flipped bit is detected). The test has a **negative control independent of compiler flags**: an explicit
fused evaluation of the stand-in `N` and an explicit unfused one (`volatile` temporaries) differ in 938-1000 of
1000 trials per cell (over all nine finished configurations), so a re-evaluation with different contraction would
have been visible. Limits: in every flush mode (FTZ, DAZ, FTZ+DAZ) the producer's own arithmetic flushes, so the stored
`N` was never a nonzero subnormal there; only the gradual mode had subnormal stored `N` (1000 of 1000 trials of the
subnormal class), i.e. this test says nothing about subnormal stored `N` read under a flush mode (B4 does supply such
`N`, but by caller-supplied data without the producer); the hook test records the
register value consumed by the arithmetic in a build that has the hook, which can change code generation relative to
the hook-free build; the hook-free build is what the listings below inspect. `probe_*_vol` and `probe_*_plain`
(hook-free, with the stand-in producers) returned bit-identical `kappa_hat`, `rho_hat` and `R` and equal status in
300 trials per mode and type in every configuration, the contracting ones included (this differs from the
caller-supplied-data variants of section 5, where the two instantiations did disagree under contraction).

**Generated-code inspection (hook-free `evaluate`, `Hook = false`).** Listings:
`output_B_C/<config>/probes_final_disasm.txt` (post-link `dumpbin /disasm` of the probes and of the `evaluate`
instantiations; for `/GL` this is the final machine code, not the pre-LTCG `/FAs` listing) and `cert_probe.asm`.
Counts are static instruction counts, not execution counts (a loop body counts once).

| Config (`float`, `double` alike) | `volatile` S2 instantiation | plain instantiation |
|---|---|---|
| `/O2 /fp:precise` (and `/arch:AVX2`, and `/fp:contract` alone) | loops; `divss` 1, `mulss` 7, `fma` 0; 2 `scalbn` calls | unrolled; `divss` 16, `mulss` 97, `fma` 0; 2 `scalbn` calls |
| `/O2 /fp:strict` | `divss` 1, `mulss` 7; `fabs`, `_fdclass` calls | `divss` 16, `mulss` 49; `_fdclass` calls |
| `/O2 /fp:precise /fp:contract /arch:AVX2` | `divss` 1, `mulss` 3, `vfmadd` 4 | `divss` 16, `mulss` 33, `vfmadd` 64 |
| forced inline, `/GL /LTCG`, with or without contract | same counts as the non-LTCG `evaluate` instance, now inside `probe_*` | same |
| `/Od` (both) | `divss` 1, `mulss` 6 in `evaluate`, with calls to non-inlined helper functions | identical to the volatile counts |

Reading of these counts: in every inspected optimized configuration the division sequence and the `a*b + c*e`
multiply-add of the producer occur **once** per element (1 in a loop, or 16 unrolled), the `B` producer's
`scalbn` once and the rescale's once. In the `/fp:precise` configurations the counts of `mulss`/`vfmadd`
match exactly one producer evaluation (32 multiplications), the 64 residual products and `kappa_hat` (97, or 33 multiplications plus
64 fused operations with contraction); `/fp:strict` has different multiplication counts (49 in the plain instance), also
with 16 divisions. So neither variant shows a recomputed `N` or `B`, in this compiler, with and without contraction, `/GL` and forced inlining. The assembly of the volatile float instantiation
(`O2-fp-precise-forceinline/probes_final_disasm.txt`, `probe_f32_vol`) was read line by line: the `B` array is
filled by a loop of `scalbnf` calls and stored; the `N` array by a loop of `mulss/addss/divss`; the finite-test loop, the norm loops, the residual loops
and the rescale loop each load their operands from those two arrays (`[rbp+i*4]`, `[rbp+i*4-40h]` ...); no
consumer recomputes an element. That line-by-line reading was done for this one function; the other
configurations were checked by the instruction counts above, which do not prove the data flow. The volatile read
compiles to an ordinary `movss` (as in `RESULTS.md`), so the instruction stream alone does not distinguish a `volatile`
read from a plain one. Nothing here shows that the **plain** (non-volatile) variant is unsafe on MSVC: its
consumers also did not recompute; the evidence does not show that `volatile` is needed, only that it did not hurt
and that no inspected configuration recomputed `N`. `/fp:strict` replaces `isfinite` and `fabs` by library calls
(`_fdclass`, `fabs`), which relates to the earlier finding that `fabs` can flush under FTZ/DAZ at `/fp:strict`.

## 8. Checklist C (platform evidence)

* **C1.** Observed on this CPU only: FTZ/DAZ set through MXCSR changed the stand-in producers' stored results (section 7)
  and not the norm/residual consumers' inequalities. No Intel SDM or Arm architecture text read; AArch64 not run.
* **C2.** UCRT `scalbn`/`scalbnf`: `scalbnf(2^-127, 125) = 0.25` under DAZ and `scalbnf(2^-122, -8) = 7.3e-40` under
  FTZ, i.e. no flush of the input or the result in these two probes per mode (`INFO B2scalbn`; `float` and `double`).
  Exactness over a wide range and overflow behaviour were observed in the earlier `RESULTS.md` (observation 10), not repeated here.
  Other libraries (glibc, libm of other platforms): not run.
* **C3, C4, C5.** Not run. C5: the harness never changes the rounding mode; round-to-nearest is only the default mode.

## 9. Commands to reproduce

From `experiments/matrix4_evidence/` in PowerShell (needs Visual Studio 2026 Community, `vcvars64.bat`, Python):

    powershell -NoProfile -ExecutionPolicy Bypass -File scripts\run_cert_msvc.ps1
    powershell -NoProfile -ExecutionPolicy Bypass -File scripts\run_cert_msvc.ps1 -Only O2-fp-precise-contract-avx2

The script builds into the git-ignored `build\matrix4_cert\<config>` and writes `output_B_C\<config>\`. Each configuration
takes about 25-40 minutes of CPU on one core (exact rational checks), the `Od` ones much longer; the driver accepts
`--only B1|B2|B3|B456|B8` to run one section. Build command of each configuration: `output_B_C\<config>\build_command.txt`.
Re-extract listings: `python -I scripts\extract_probes.py <cert.disasm.txt> <out disasm> <cert_probe.asm> <out summary>`
(the disassembly comes from `dumpbin /disasm:nobytes cert.exe`).

## 10. Review status

* Classification (stated before the review): **CRITICAL** (evidence about floating-point behaviour, the single-stored-N/B
  premise and determinism) -> `arnsf-reviewer-opus`, Round 1 of a new evidence gate (the two earlier Opus rounds were for the written proof).
  Result: STATUS COMPLETE, 0 blocker / 1 major / 7 minor. Router log shows the call allowed with `model_param = opus`;
  the resolved model was **not** verified from the subagent transcript (so strictly "unverified" under CLAUDE.md).
* The major finding (the DAZ counterexample was reported as run with the check on; it was never evaluated) and the minor
  findings (wrong numbers, the X7 input, the M1 reference not verified, input dependence on flags, negative-control power,
  strength of section 0/5 wording, power limits, status wording) are **corrected in this text**. The code was **not**
  changed and the harness was **not rerun** after the review, so the X7 input flaw, the unasserted MXCSR state and the
  missing evaluation of the counterexample remain as stated limits. No second Opus round was run.
* Routine Sonnet review of the harness code: **not run**. The router hook refused `arnsf-reviewer-sonnet` (classified critical, agent
  definition not resolved); the code-review questions were folded into the Opus brief instead.
* Review completion is not owner approval.
