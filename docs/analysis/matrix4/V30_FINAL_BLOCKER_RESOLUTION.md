# Matrix4 / OB-5: final blocker resolution (v30 exit)

**Status: analysis record. DRAFT. Same-author work, not an independent review.
Not an approval.** It approves nothing, changes no owner decision and does not
authorize implementation. Prepared 2026-12-10 against `a006d4d` with the T2
draft and `docs/analysis/matrix4/` uncommitted.

Statuses that remain unchanged: OB-5 NOT PASSED; T2 NOT APPROVED; Matrix4
implementation NOT AUTHORIZED; Single-stored-N OPEN; K21 CONDITIONAL; K22
CONDITIONAL; K23 PARTIAL; K27 OPEN. (K21, K22, K23, K27 and Single-stored-N are
labels from the session handoff; none occurs in any repository file.)

## 1. Repository state

| | Before | After |
|---|---|---|
| Branch / HEAD | `main` / `a006d4d0e7b643c50e88b0673bd5671d99389e04` | same |
| Upstream | 1 ahead, 0 behind `origin/main` | same |
| Stash | empty | empty |
| Modified, uncommitted | `docs/DECISIONS.md`, `docs/ROADMAP.md`, `docs/TECHNICAL_SPECIFICATION.md` (owner work, untouched by this task) | same three, byte-identical |
| Untracked | `docs/analysis/matrix4/` (closure record, draft, 4 scripts) | adds this report; the draft is edited (section 2) |
| Porcelain md5 (default `git status --porcelain`, which shows the untracked directory as one entry) | `972b788f6e615639080bbed7b54f9e5a` | same value: the new and edited files sit inside an already-untracked directory. With `-uall` the list grows from 9 to 10 files. |
| SHA-256 of dirty files | recorded | only `RESIDUAL_CERTIFICATE_DRAFT.md` changed and `V30_FINAL_BLOCKER_RESOLUTION.md` was added; the other eight are identical |

Nothing was staged or committed. No C++, CMake or test file was touched. The
only files written by this task are `RESIDUAL_CERTIFICATE_DRAFT.md` (edited) and
this report (new). `docs/ROADMAP.md` "Resume here" is now stale; it was not
edited, because this task did not authorize it (see section 5).

## 2. B1: certificate text corrections (done)

Each correction was re-derived against the draft's own symbols before editing.

1. **Final scaling (§4.4).** The draft said underflow occurs only for `e > 0`.
   Re-derivation: per element, DAZ zeroes a subnormal `N` entry (loss at most
   `λ·2⁻ᵉ`) and FTZ flushes a tiny scaled result (loss at most `λ`); one element
   suffers at most one of the two. So `‖Ξ‖∞ ≤ 4λ·max(1, 2⁻ᵉ)` and
   `‖m·Ξ‖∞ < 32λ·max(1, 2ᵉ)`. For `e ≥ 0` this equals the draft's `2^(e+3)·4λ`;
   for `e < 0` it adds `32λ ≈ 2⁻¹²¹` (`float`). **Applied.**
2. **Condition bound (§4.1, §4.5).** `κ ≤ κ̂/((1−u)(1−γ₃)²)` is false under DAZ
   (all `N` elements subnormal: `κ̂ = 0`, `κ > 0`). The corrected inequality is
   `κ < [(κ̂+λ)/(1−u) + 5λβ̂ + 4λν̂ + 20λ²]/(1−γ₃)²`, where the extra `λ` bounds a
   flush of the product, `β̂ ≥ 1` (largest element of `B` is normal), and the
   part beyond `κ̂/((1−u)(1−γ₃)²)` is below `2²²λ`. **Applied.**
3. **Residual norm (§4.1, §4.5).** `‖R̂‖∞ ≤ ρ̂/(1−γ₃)` becomes
   `‖R̂‖∞ < (ρ̂+5λ)/(1−γ₃)`. The `5λ` comes from a lemma now proved in §4.5:
   lost elements are `< λ` each (monotone rounding), at most four of them, and
   the maximum stage adds at most one more `λ` only when every row sum is below
   `λ`. **Applied.**

Also applied: the `96λ` allowance is now stated as a conservative bound with
about `69.63λ` itemized and about `26λ` an unitemized reserve (the multiplier on
the `4λ‖N‖∞` term alone is `0.625λ`); a new §7 item 9 records Single stored `N`
as open; a revision note in §9 says this is a same-author correction.

**Effect on endpoints: none.** Exact-rational recomputation (two independent
code paths in the scratchpad, `…\scratchpad\review\endpoints_fresh.py` and
`…\audit3d\endpoints3d.py`) with these terms included gives, for both
`T < 1` and `K‖ΔB‖∞ < 1`: `float` M1/M2 `−103 … 119`, `double` M1/M2
`−970 … 1015`, the draft's OB-3 ranges. No digit of §5 or §6 changes.

**Assumptions the corrections depend on (stated in the edited text):** round to
nearest; per-event flush (each operand read and each result flushed
independently, only if subnormal); `scalbn` exact for normal operand and
result, otherwise error at most `λ·max(1, 2ⁿ)`. None of these is verified
against a standard, a manual or a compiler (K23, K27). The norm inequalities
bound the `N` the norm read, which is the certificate's `N` only under
Single-stored-N.

**Unresolved in B1:** nothing. Directed rounding (M3) was deliberately not added
to the draft; it stays outside the guarantee (draft §2, spec line 872).

## 3. B2: Single-stored-N, owner decision proposal

### 3.1 The property the certificate needs

Write `N₀(k,j)` for the value stored for each element. The certificate needs:

- **P1 (core).** Every consumer (norm of `N`, residual products, final rescale,
  finiteness tests) is handed the same IEEE value for each element, before any
  DAZ/FTZ is applied. One bit pattern per element (`+0`/`−0` may differ).
- **P2.** The same for `B`: norm and residual read the one stored `B`. (Earlier
  phases analysed `N` only. A recomputed `scalbn(m, −e)` under a different DAZ
  state could differ from the stored `B` by up to `‖ΔB‖`-sized flush terms.)

Not required: equal effective operands (consumers may flush differently; the
flush terms of §4.5 cover that for a fixed bit pattern), equal DAZ/FTZ state, or
one allocated object. Reassociation or FMA contraction in a consumer is covered
by M2. **What is not covered is re-evaluation of `N`** (recomputing
`adj/d`, possibly with different contraction) or any copy of `N` that was not
produced by the one evaluation.

### 3.2 Strategies

| Strategy | Guarantees | Does not guarantee | Portable? | Compiler-dependent? | Evidence needed |
|---|---|---|---|---|---|
| S1: store `N` in a local object and read it | The abstract machine has one stored value per element | A compiler may still rematerialize; no standard text read in this task forbids it | Source yes | Yes | Generated-code inspection per configuration |
| S2: `volatile`-qualified storage of `N` (and `B`) | Accesses are observable behaviour, so each consumer must read memory, and every read returns the stored pattern | What counts as an access is implementation-defined; says nothing about flush differences (not needed) | Source yes (`tryInverse` is `noexcept` and not `constexpr`, spec lines 620–621) | Yes, for what an access is | Generated-code inspection plus a behavioural test |
| S3: compiler barrier (`asm volatile`, `std::atomic_signal_fence`) | Orders memory operations | Does not forbid recomputing a register value; GNU `asm` is not available on MSVC | No | Yes | Same as S2, per compiler |
| S4: non-inlined boundary | Forces one materialization at the call boundary | Defeated by LTO or `/GL`; attributes differ per compiler | No | Yes | Codegen under LTO and non-LTO |
| S5: single pass over `N` | Fewer consumers | Impossible: the guard (norm) must pass before the residual | Not applicable | | |
| S6: prove a bound for discrepant `N` | Would remove the need for P1 | Discrepancy in an adjugate entry is cancellation-sized, not a few ulp; no bound exists | Not applicable | | Research, not a task |

I make no claim about the C++23 text for S1 or S2: the standard was not inspected
in this task (K23), and the second-hand summary from an earlier phase is not
evidence.

### 3.3 Proposal

- **Minimum semantic guarantee:** P1 and P2 above, stated as a normative
  requirement of §8.4.4 together with the observation that it is a requirement
  on the implementation, not something the header can prove.
- **Most defensible candidate: S2**, applied to the stored `N` and `B`, because
  it ties the requirement to observable behaviour. This is a candidate, not a
  solution. It is portable in source and compiler-dependent in effect.
- **Limits that remain:** no portable proof; the guarantee holds only per
  configuration actually inspected (README lines 92–103: GCC 14.2.0, Clang
  19.1.1 with libstdc++ and with libc++, MSVC 19.52 and 19.51); a new compiler
  version or LTO configuration needs re-inspection; `volatile` costs
  performance and blocks vectorization of those reads.
- **If the owner will not accept an evidence-based, per-compiler guarantee, no
  defensible strategy exists today** and the certificate cannot be approved as
  written.
- **Tests that would validate it** (all compiled C++, none run in this task):
  1. Disassembly or IR check, per CI toolchain and preset (debug, release,
     relwithdebinfo, checked), that every consumer of `N` loads from the stored
     object and that the division sequence appears once.
  2. The same with `-ffp-contract=fast` (GCC GNU mode default) and MSVC
     contraction enabled, on inputs whose adjugate entries differ with and
     without contraction.
  3. A test-only hook, outside the shipped API, recording the bit pattern each
     consumer read; assert equality across consumers.
  4. LTO (`-flto`, `/GL`) variants of 1 and 3.
  5. The same suite with DAZ/FTZ enabled at runtime, to confirm that flush
     differences do not change the read patterns.

## 4. B3: OB-5 approval checklist

OB-5 (spec line 1211): separate proof review, compiled-C++ tests on supported
configurations, platform checks. Nothing below is complete.

**A. Independent mathematical review**
- A1. Reviewer named, not the author of the derivation; a person or a tool that
  shares no derivation with it. *This same-model review does not count.*
- A2. Scope fixed: `RESIDUAL_CERTIFICATE_DRAFT.md` §§2–7 at a recorded
  commit or hash, after the B1 corrections.
- A3. Written review file with every finding dispositioned (accepted, rejected
  with reason, deferred with owner approval).
- A4. The reviewer independently recomputes the constants of §5 and the ranges
  of §6 (both `T < 1` and `K‖ΔB‖∞ < 1`).

**B. Compiled C++ tests** (on the CI toolchains of README lines 99–103)
- B1. Known accept and reject cases, including the F1 singular matrix.
- B2. Exponent boundaries `e = −103, 119` (`float`), `−970, 1015` (`double`) and
  one step outside each.
- B3. Guard boundary `κ̂ = 2¹⁹`, `2⁴⁸`; a saturated or huge `N` entry is rejected.
- B4. Subnormal-heavy inputs; runtime DAZ/FTZ enabled and disabled.
- B5. The residual and norm checked against an exact rational oracle (the
  repository already has an exact oracle in its tests).
- B6. Contraction on and off.
- B7. Compile-fail tests for the `#error` and `static_assert` checks.
- B8. The Single-stored-N tests of section 3.3.
- Completion evidence: green CI runs naming each test and preset.

**C. Platform and compiler evidence**
- C1. Per-instruction DAZ/FTZ semantics (SSE comparisons, `MAXSS`, FMA; Intel
  SDM Vol. 2 not read) and AArch64 FPCR behaviour (not read).
- C2. `scalbn` in each supported library: exactness, DAZ/FTZ, overflow.
- C3. C++23 and IEC 60559 text for the statements used (K23).
- C4. Compiler documentation for contraction and rematerialization.
- C5. The runtime rounding-mode precondition (K27): whether it is documented as
  a consumer responsibility only.
- Completion evidence: a table naming document, version and section, or a test
  that demonstrates the behaviour on the actual hardware.

**D. Owner approval**
- D1. Accept the B1 corrections.
- D2. Decide the Single-stored-N requirement (section 3).
- D3. Accept or reject the round-to-nearest-only guarantee as a documented
  consumer precondition.
- D4. Clarify whether OB-1 … OB-4 are final (section 5).
- D5. Decide whether OB-1 … OB-5 need an ADR (already an open question).
- D6. Approve T2 only after A, B and C are complete.

## 5. Consistency findings

| Topic | Finding | Smallest correction |
|---|---|---|
| RN/M1/M2 guarantee | Draft §2 and spec lines 869–875 agree | none |
| M3 | Draft lines 53–55 and 236 and spec line 872 agree: outside the guarantee | none |
| OB-3 ranges | Draft §6 and spec lines 839 and 1209 agree with the recomputation | none |
| 96λ | Now described in the draft as a conservative bound. Spec text does not mention 96λ. | none |
| 5λ norm loss | Only in the draft (§4.5), consistent with its own text | none |
| `scalbn` | Spec lines 914–916 say exact except subnormal rounding. The draft now also uses the bound `λ·max(1, 2ⁿ)`. | Optional: mirror the form in the spec's platform assumptions |
| **OB status wording** | Spec lines 592–600 say the owner approved OB-1 … OB-5, while the table at lines 1207–1210 marks OB-1 … OB-4 "(draft)". The draft's header also says "owner-approved". | Owner states whether "(draft)" means "subject to the proof review" or "not yet decided" |
| **Roadmap** | "Resume here" (line 28 onwards) does not mention the B1 corrections, this report or the open Single-stored-N point | Replace "Resume here" at the next write task; proposed text is in section 7 |
| Single-stored-N in the spec | Step 16 (spec line 855) says "using the stored `B` and `N`" with no requirement or mechanism | Add the requirement once the owner decides D2 |
| `DECISIONS.md` | ADR-036 selects the method only and defers operation order; consistent | none |

## 6. Matrix4 readiness

1. **Sufficiently established to stop investigating** (given the stated
   assumptions): the norm lemma and the `5λ` loss; the residual event counts and
   the constants; the corrected condition bound; the final-scaling term; the
   M1/M2 endpoint ranges; the saturation rejection for round-to-nearest. These
   have been derived and recomputed more than once by the same author; that is
   all they have.
2. **Documentation-only:** the B1 corrections (done), the `96λ` wording (done),
   the OB wording conflict, the stale roadmap, mirroring the `scalbn` form in
   the spec.
3. **Owner decisions:** D1–D5 above, and whether to accept a guarantee that
   rests on per-configuration compiler evidence (section 3.3) and on a
   round-to-nearest precondition the header cannot enforce.
4. **Independent reviewer:** checklist A.
5. **Compiled implementation evidence:** checklist B, and the compiler part of C
   and of Single-stored-N.
6. **A limited task before OB-5 approval?** Nothing currently authorizes any
   Matrix4 implementation: ROADMAP says implementation stays unauthorized, and
   the project rules forbid starting it without an explicit owner request.
   *Production implementation:* not possible before OB-5 and T2 approval.
   *Implementation authorized by existing decisions:* none.
   *Experimental prototype:* possible only if the owner authorizes it
   explicitly. Proposed scope, for the owner to accept or refuse: a standalone
   evidence harness, outside `libs/` and outside the default CMake targets,
   containing only the certificate evaluation (norms, residual, `ρ̂`, guard,
   rescale) over caller-supplied `B` and `N`, with no inverse algorithm and no
   public API; its purpose is to produce checklist items B and C. It does not
   disturb the approval boundary because it would be non-normative, unshipped
   and deletable, and approval of T2 would still require checklist A and a
   production implementation reviewed under OB-5. This task did not create it.

## 7. Next action for the project owner

Decide, in this order: (1) D4, the OB wording; (2) D2, whether the
Single-stored-N requirement is acceptable as an evidence-based per-compiler
guarantee (candidate S2); (3) D3, the round-to-nearest precondition; (4) who
performs the independent review (checklist A); (5) whether to authorize the
evidence harness of section 6.

Proposed "Resume here" replacement, for the next write task (not applied):
repository state as in section 1; B1 corrections applied to the draft;
blockers remaining are Single-stored-N, the independent review, compiled tests
and platform evidence; next task is the owner decision list above; implementation
stays unauthorized.
