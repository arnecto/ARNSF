# Single-stored-N: algorithm traceability and owner decision brief

**Nature of this document.** A same-agent analysis and decision brief. It is **not**
independent validation, not an approved specification and not normative. It changes no
project status and authorizes no implementation. Everything in it is derived from the
documents listed in §2, which were read as they stood on disk when this task began.

Labels: **CONFIRMED** (stated in a named document line or follows directly from it),
**PARTIALLY CONFIRMED**, **AMBIGUOUS** (the documents do not settle it), **NOT ESTABLISHED**
(not derived, not tested or not inspected), **RECOMMENDATION** (my proposal; the owner decides).
Line numbers refer to `docs/TECHNICAL_SPECIFICATION.md` unless another file is named.

**Revision 2 (corrections C1–C4).** This revision corrects four internal inconsistencies of the first version:
(C1) the candidate's retention clause said `N̂` is held "to the end of step 19", which contradicted decision D9 (in-place
rescale); retention is now defined **per element, up to its last required read**, with D9's alternatives shown as
bracketed alternatives (§6); (C2) the `B` retention was too broad (through step 19); it is now tied to the required reads
at steps 12 and 16 only, and one point the sources do not settle is reported as **U-B** (§6); (C3) D7's prerequisite now
covers every decision that changes the candidate text (§7); (C4) D8 is split into three separately scoped questions
D8.1–D8.3 (§7). The 21-step *draft* sequence (spec lines 836–862) remains distinct from the 16-step *historical reference*
sequence (lines 761–809), and neither is normative. No decision was made and no status changed.

---

## 1. Executive Summary

1. **There is no normative 21-step algorithm yet. CONFIRMED.** Spec lines 594–606 mark §8.4.1
   "DRAFT (task T2) … Not approved and not implemented … T2 stays a draft and non-normative";
   lines 827–833 call the sequence of lines 836–862 a *draft sequence* under a heading
   "Residual certificate (Option B) — DRAFT, not normative", backed by a proof that "has **not**
   been independently reviewed". "Traceable to the normative specification" therefore means
   traceable to this **draft**; it is the strongest source that exists.
2. **Direct reads of `N` are exactly four steps: 11, 12, 16, 19. CONFIRMED** (§3). `N` is produced
   at step 10. Steps 13, 15, 17, 18 work on derived scalars; steps 20–21 work on `R`, which is
   derived from `N`. This matches the consumer list of SSN-2 in `AUDIT.md` §7.2.
3. **How `N` was produced does not matter to soundness. CONFIRMED** (draft §4.2: "The result
   does not depend on how `N` was computed … can be wrong in any way … Only the stored `B`, `N` and
   the evaluation of §3 matter"; draft §4.5, last paragraph before the table). What matters is that
   the consumers use *one* `N`. Consequently "compute `N` once" and a blanket prohibition on
   re-evaluation are **stronger than the current contract needs** (§5). The needed property is
   agreement of what the consumers read.
4. **`B` is named "stored" by the specification itself, but the open point names `N` only.
   AMBIGUOUS.** Spec lines 854, 880 and 1207 and draft §2, §3 and §4.2 speak of the *stored* `B`
   and `N`; draft §7 item 9 (the open point) lists only `N`. `B` has the same dependency structure
   as `N` (residual, norm, and `ΔB = m·2⁻ᵉ − B`). Direct reads of `B` that matter: steps 12 and 16;
   its production (step 5) matters through `ΔB`. This is the decision that separates the two
   candidate wordings in §6.
5. **Effective operands after DAZ/FTZ are already outside the guarantee. CONFIRMED.** The draft's
   premise states that each operand read and each result is flushed independently and that "the
   DAZ/FTZ state may differ between instructions" (draft §4.5), and the exponent restriction is
   applied "regardless of the hardware mode" (lines 889–897). Requiring equal effective operands
   would **strengthen** the contract and cannot be guaranteed by code.
6. **Gaps not covered by SSN-1…SSN-5 as written** (§4, G1–G5): whether the tested `R` is the returned
   `R`; the single exponent `e`; in-place rescaling versus "never rewritten"; the `inverse(m)`
   assertions; bit identity versus value identity of `±0`.
7. **Audit ambiguities A1–A9 (§4):** none needs a change to *existing* specification text to be
   resolved in the documents. Adopting any SSN rule as normative would add **new** specification
   text (and, for the conformance assumption, a new line in the platform-assumption paragraph).
8. **Candidate wording (§6):** one wording stated in terms of the **value each consumer
   receives**, with retention defined per element up to its last required read. Bracketed alternatives are
   selected by decision D1 (`N` only, or `N` and `B`) and decision D9 (reuse of storage after the last required read).
   One point (U-B, the required relationship between the `B` read by the norm and the `B` read by the residual and
   the `B` written at step 5) is not settled by the sources and is left open.
9. **No status changes** (§9). Nothing was run, built or edited outside this report.

---

## 2. Source Documents and Revision Identifiers

Repository: branch `main`, HEAD `a006d4d0e7b643c50e88b0673bd5671d99389e04`, one commit ahead of
`origin/main`. Working tree at the start of this task: ` M docs/DECISIONS.md`,
` M docs/ROADMAP.md`, ` M docs/TECHNICAL_SPECIFICATION.md`, `?? docs/analysis/`,
`?? experiments/`; `git status --porcelain | md5sum` = `beaa949f457ec2ca9219e9321facaf76`.
61 modified or untracked files were hashed (SHA-256, kept outside the repository).

| Document | Revision identifier |
|---|---|
| `docs/TECHNICAL_SPECIFICATION.md` | Modified relative to HEAD (+626/−3 lines, uncommitted); last commit touching it `ce0a4fd`; SHA-256 `e410523bb844b9fc…` |
| `docs/analysis/matrix4/RESIDUAL_CERTIFICATE_DRAFT.md` | Untracked; revision note "2026-12-10, same-author self-review"; SHA-256 `2d789c322b68428e…` |
| `docs/analysis/matrix4/V30_FINAL_BLOCKER_RESOLUTION.md` | Untracked; SHA-256 `2d90b11ba588655c…` (defines P1 and P2, §3.1) |
| `experiments/matrix4_evidence/AUDIT.md` | Untracked; SHA-256 `ae86458a9f503d05…` |
| `experiments/matrix4_evidence/RESULTS.md` | Untracked; revision 2; SHA-256 `4e2c28bb05d92337…` |
| `experiments/matrix4_evidence/SINGLE_STORED_N_PROPOSAL.md` | Untracked; SHA-256 `8d5bfa4ef212c2c9…` |

**Reading performed.** Specification: §8.4.1 (lines 592–635), §8.4.4 (lines 680–1036, entire),
§8.4.7 (lines 1178–1262). Draft certificate: lines 1–420 (entire). V30 report §3. `AUDIT.md`: entire.
`RESULTS.md` and the proposal: authored earlier in this working session; hashes above are those on disk now.
**Not read in full:** the remaining ~2,700 lines of the specification (other modules), by scope.

**Two sequences exist in the specification.** The *reference sequence* of 16 steps (lines 761–809) is
"historical draft material" retained "unchanged and … not renumbered". The *draft sequence* of 21 steps
(lines 836–862) adds exponent check, guard and residual. This report traces the 21-step draft
sequence, as `AUDIT.md` does. The two use different numbers for the same operation (for example `N`
is old step 9 and draft step 10; the norms are old step 11 and draft step 12).

---

## 3. 21-Step Algorithm Traceability

Vocabulary. **N role:** *produced*, *read* (the step reads elements of `N`), *derived* (works only on
a value computed from `N`), *—* (not involved). **B role** likewise. **Cert** = relevance to the
certificate's *soundness* argument: **S** soundness-relevant; **A** acceptance only (decides which
matrices are accepted, not whether an accepted one is certified); **P** production of `N` (irrelevant to
soundness by draft §4.2, but it determines the value of `N`); **E** error exit / parameter check.
"Guarantee" is the representation or operand guarantee the step needs, as the documents state it; where the
documents do not state a dependency the row says AMBIGUOUS.

| Step | Operation (spec line) | Reads → writes | N | B | Cert | SSN rule | Guarantee needed / note |
|---|---|---|---|---|---|---|---|
| 1 | Return `nullopt` unless `maxCondition` finite and `> 0` (836) | `maxCondition` → exit | — | — | E | none | None. Parameter validity only (see also the parameter-validity paragraph, lines 734–742) |
| 2 | `nullopt` if `m` has a non-finite element or is zero (837) | `m` → exit | — | — | E | none | None for SSN. (Finiteness of `m` is a precondition; `B` finite follows from step 5 since `|B| < 2`, draft §4.3; not a stored-value requirement) |
| 3 | `e = ilogb(max |m(r,c)|)` (838) | `m` → `e` (int) | — | — | S | none (see G2) | `e` is used by steps 4, 5, 19 and in `ΔB = m·2⁻ᵉ − B` and `R̃ = scalbn(N, −e)` (draft §4.3–4.4). The proof needs the **same** `e` in steps 5 and 19. SSN-1…5 say nothing about `e`: AMBIGUOUS |
| 4 | `nullopt` unless `e_lo ≤ e ≤ e_hi` (839–840) | `e` → exit | — | — | S | none | The exponent range (OB-3) is what makes the DAZ/FTZ flush terms small; applies "regardless of the hardware mode" (889–897) |
| 5 | `B = scalbn(m, −e)` (841) | `m`, `e` → **`B`** | — | **produced** | S | SSN-5 (open) | Production of `B` matters: `ΔB = m·2⁻ᵉ − B` bounds the transition from `B` to `m` (draft §4.3). The "stored scaled matrix `B`" is the object certified (lines 880, 1207). Needs: `B` held as a stored representation that steps 12 and 16 read |
| 6 | Twelve minors of `B` (842) | `B` → `s0..s5, c0..c5` | — | read (production of `N`) | P | none | **Not soundness-relevant**: minors, determinant, adjugate and division "can be wrong in any way" without affecting soundness (draft §4.2; §4.5 last paragraph). They affect only `N`'s value and acceptance |
| 7 | `d` from the minors (843) | `s,c` → `d` | — | — | P | none | As step 6 |
| 8 | `nullopt` if `d == 0` (844) | `d` → exit | — | — | A | none | A subnormal `d` read as zero yields ∞/NaN, which step 11 rejects (draft §4.5): not soundness |
| 9 | Sixteen adjugate numerators (845) | `B`, `s`, `c` → `adj` | — | read (production of `N`) | P | none | As step 6. SSN-1 as written ("`d`, `adj` … of step 10") mentions these values; the contract does not require their retention (A1) |
| 10 | `N(i,j) = adj(i,j)/d` (846) | `adj`, `d` → **`N`** (16 elements) | **produced** | — | S (the point where the stored `N` is created) | SSN-1 | The bit pattern written here is *the* `N` of the proof (draft §2: "Exact quantities refer to the stored operands `B` and `N`") |
| 11 | `nullopt` if any element of `N` non-finite (847) | `N` → exit | **read** (finiteness) | — | S | SSN-2, SSN-3 | "With `B` and `N` finite, no overflow and no NaN occurs" (draft §4.1) and "`N` (finite)" (draft §3): finiteness is a **hypothesis about the `N` the later steps read**. The documents do not say what happens if the test inspects a different `N`: AMBIGUOUS in detail, CONFIRMED in that the test is about the consumed `N` |
| 12 | Norms `‖B‖∞`, `‖N‖∞` (848) | `B`, `N` → `β̂`, `ν̂` (scalars) | **read** | **read** | S | SSN-2 (`N`), SSN-5 (`B`) | Draft §4.5: "The norm in these inequalities is that of the matrix the norm computation read; it is the `N` of the certificate only if all consumers read the same stored `N`." Same structure for `B` (the residual error bound uses `κ = ‖B‖‖N‖` of the operands of step 16, draft §4.1) |
| 13 | `κ̂ = ‖B‖∞·‖N‖∞` (849) | `β̂`, `ν̂` → `κ̂` | derived | derived | S (value) | none | A scalar computed from step 12's results. Whether `κ̂` of steps 14 and 15 is one retained value: not addressed: AMBIGUOUS (low risk, not shown) |
| 14 | `nullopt` unless `κ̂` finite and `κ̂ ≤ maxCondition` (850) | `κ̂`, `maxCondition` → exit | derived | derived | A | none | Acceptance limit only; the soundness step is 15 |
| 15 | `nullopt` unless `κ̂ ≤ 1/(16·ε_T)` (851) | `κ̂` → exit | derived | derived | S | none | The guard is "needed for this argument" (draft §4.2); written "unless `κ̂ ≤ …`", so a NaN `κ̂` is rejected if the test is implemented as that positive comparison; NaN rejection is stated explicitly only for step 18 (858–859) |
| 16 | Residual `R̂(i,j)` (852–855) | `B`, `N` → `R̂` (16 values) | **read** | **read** | S | SSN-2 (`N`), SSN-5 (`B`) | Spec: "using the stored `B` and `N`" (854). Each element of `N` is read by four rows; the draft's flush terms are **per row** (draft §4.5), i.e. each read may be flushed independently |
| 17 | `ρ̂`: row sums of `|R̂|`, max by sequential comparison (856–857) | `R̂` → `ρ̂` | derived | derived | S | none | Works on `R̂`; no read of `N` or `B` |
| 18 | `nullopt` unless `ρ̂ ≤ 1/2`, NaN rejects (858–859) | `ρ̂` → exit | derived | derived | S | none | NaN handling stated here |
| 19 | `R = scalbn(N, −e)` (860) | `N`, `e` → **`R`** | **read** | — | S | SSN-2 | Draft §4.4: `R̃ = N·2⁻ᵉ + Ξ`; needs the **same** `N` as step 16 for "`m·R̃ − I = (BN − I) + ΔB·N + m·Ξ`" (the `BN − I` term is step 16's residual) |
| 20 | `nullopt` if any element of `R` non-finite (861) | `R` → exit | derived | — | S | SSN-3 | "Overflow in `scalbn` gives ∞ and is rejected by the finite test" (draft §4.4). The test must be of the `R` returned at step 21; the documents do not say so explicitly: AMBIGUOUS (G1) |
| 21 | Return `R` (862) | `R` → result | derived (copy of the stored `R`) | — | S | none | The returned object is the certified one (G1). Level-2 assertions of `inverse(m)` (lines 940–948) test "every rejection test … passes": if implemented by recomputation they would be an extra producer/consumer: AMBIGUOUS (G4) |

**Totals (CONFIRMED against the table).** `N`: produced at step 10; **read directly** at steps 11, 12, 16, 19;
derived-from-`N` at 13, 14, 15, 17, 18, 20, 21; not involved at 1–9. `B`: produced at step 5; read at
6 and 9 (production of `N`, soundness-irrelevant) and at **12 and 16** (soundness-relevant); derived at 13–15, 17–18.

**What the table does not claim.** It does not claim that steps after step 10 consume `N` merely because they
occur after it: steps 13–15, 17–18 and 20–21 read none of its elements. "Effective arithmetic operand" is a
property of each arithmetic instruction at run time and is not a step-level fact; the draft handles it by the
flush premise, not by a rule on steps.

---

## 4. A1–A9 Ambiguity Analysis

All ambiguity labels A1–A9 are those of `SINGLE_STORED_N_PROPOSAL.md` §5; the quoted wording is in
`AUDIT.md` §7.2. "Contract" below means the draft sequence and the draft certificate analysis as they stand.

**A1 — SSN-1 names `d`, `adj` and `N` but cites only step 10.**
- *Statements.* AUDIT SSN-1: "The `d`, `adj` and `N = adj/d` evaluations of step 10 are performed once per
  element." Spec: `d` is step 7 (843), the adjugate numerators step 9 (845), `N` step 10 (846); `d` is one value.
- *Affected.* Steps 7, 9, 10; SSN-1.
- *Narrowest interpretation consistent with the contract.* The certificate needs the retention of **`N`**
  (draft §3, §4.2). The retention of `d` and `adj` is not needed: how `N` was computed "does not affect
  soundness" (draft §4.2). (The reference sequence's "once" for the minors, item 5 of the 16-step list, fixes *what is
  computed*, not a certificate property; the spec says the sequence "fixes what is computed" and "establishes no accuracy guarantee".)
- *Strengthen/weaken.* Reading SSN-1 as covering `d` and `adj` **strengthens** the contract. Reading it as
  covering only `N` leaves the contract unchanged.
- *RECOMMENDATION.* Restrict the retention requirement to `N` (and, per D1, `B`).
- *Resolvable by documentation alone?* Yes, in the proposal text. No change to existing specification text.

**A2 — "binary32/binary64 bit patterns of the type `T`".**
- *Statements.* SSN-1 quoted above; spec 8.4.1: templates "constrained by `std::floating_point`; tested for
  `float` and `double`"; compile-time checks (905–911) admit `digits` 24 or 53, `is_iec559`, `radix == 2`.
- *Affected.* SSN-1; all steps.
- *Narrowest interpretation.* `T ∈ {float, double}` satisfying the compile-time checks; "bit pattern" means
  the IEEE interchange encoding of that type. This is not an ambiguity in the contract. The **evidence** covers
  `float` only (`RESULTS.md` §0).
- *Strengthen/weaken.* Neither.
- *RECOMMENDATION.* Say "the stored representation of a `T` satisfying the compile-time checks of lines 905–911".
- *Resolvable by documentation alone?* Yes.

**A3 — SSN-2's consumer list.**
- *Statements.* SSN-2 lists steps 11, 12, 16, 19; step 20 appears only in SSN-3; steps 13–15, 17–18 and 21
  are not mentioned.
- *Affected.* Steps 11–21; SSN-2, SSN-3.
- *Narrowest interpretation.* By §3, the steps that **read elements** of `N` are exactly 11, 12, 16, 19, so SSN-2's
  list is complete for `N` in the draft sequence (CONFIRMED). The remaining steps use derived scalars or `R`.
  Whether derived scalars (`κ̂`, `ρ̂`) must each be a single retained value is **not stated** in the contract
  (AMBIGUOUS).
- *Strengthen/weaken.* Extending SSN to derived scalars would **strengthen** the contract; omitting them
  leaves it as written. Omitting `B` (step 12, 16) while listing `N` is the unresolved part: see D1.
- *RECOMMENDATION.* Keep SSN-2 as the list of direct reads of the stored object; treat derived scalars as outside SSN
  unless the owner decides otherwise (D8.3). The relationship between the tested and the returned `R` is a separate question already addressed by clause (3) of the candidate (D8.2).
- *Resolvable by documentation alone?* Yes for the list; the derived-scalar question is an owner decision.

**A4 — Strength of the ban on re-evaluation.**
- *Statements.* AUDIT §7.1: "prohibit re-evaluation …" is "a *sufficient* obligation … **stronger** than the
  certificate needs (a recomputation that happens to give the same bits is harmless)"; "every consumer uses the
  same stored representation: **this is the requirement**". SSN-2: "No consumer evaluates `adj/d`, nor any
  expression derived from `A`, `B`, `adj` or `d`, in place of reading `N̂`."
- *Affected.* Steps 11, 12, 16, 19; SSN-2.
- *Narrowest interpretation.* The audit's two statements are consistent only if SSN-2's second sentence is read
  as a *means* to the first; as written the rule text states the means **as a requirement**. The contract needs the
  value-level property (what each consumer receives); nothing in the draft makes recomputation harmful except that
  it may deliver a different bit pattern.
- *Strengthen/weaken.* An unconditional ban **strengthens** the contract (it also forbids harmless recomputation
  and cannot be checked at the language level). A value-level formulation leaves the contract unchanged.
- *RECOMMENDATION.* State the requirement at value level; keep the ban as an implementation obligation (D3).
- *Resolvable by documentation alone?* Yes for the proposal; if the owner wants the ban to be normative that is new specification text.

**A5 — Step numbering.**
- *Statements.* SSN-1…SSN-3 cite draft-sequence numbers; the specification retains an older 16-step numbering with
  different numbers for the same operations (lines 761–809), and the draft sequence is itself non-normative.
- *Affected.* All SSN rules.
- *Narrowest interpretation.* The numbers in the SSN text are those of lines 836–862 (verified: step 5 `B`, 10 `N`, 11 finite
  test, 12 norms, 16 residual, 19 rescale, 20 finite test of `R` all match). They will change if the sequence is renumbered.
- *Strengthen/weaken.* Neither.
- *RECOMMENDATION.* Cite each operation by name and "draft step *n*" so that a renumbering does not alter the meaning.
- *Resolvable by documentation alone?* Yes.

**A6 — Effective operands versus the flush premise.**
- *Statements.* SSN-4: "does not require equality of effective operands after DAZ, FTZ …". Draft §4.5:
  "each operand read and each arithmetic result is flushed independently … the DAZ/FTZ state may differ between
  instructions"; per-row flush terms for `N` and `B` reads in the residual; lines 889–897 (exponent restriction
  regardless of mode).
- *Affected.* Steps 11, 12, 16, 19; SSN-4.
- *Narrowest interpretation.* CONFIRMED consistent: the contract already allows each read of the same stored element to
  be flushed differently, so equality of effective operands is **not** part of it.
  **NOT ESTABLISHED:** whether the draft's norm lemma counts a flush *inside* `fabs` (the compiled `std::fabs`
  flushed under FTZ/DAZ in the `/fp:strict` and `/Od` builds, not at `/O2 /fp:precise`; `RESULTS.md` obs. 7). My
  reading is that a flushed `|x|` is one more element "lost to a flush" and each element can be lost only once, so
  the lemma's count `< 4λ` would stand, but this is not derived and belongs to proof review.
- *Strengthen/weaken.* Requiring equal effective operands would **strengthen** the contract; leaving it out
  changes nothing.
- *RECOMMENDATION.* Confirm that effective operands are out of scope (D4); send the `fabs` question to the proof reviewer.
- *Resolvable by documentation alone?* Yes for scope; the `fabs` question may require a revision of the draft analysis (not of the specification text).

**A7 — Labels versus decision list; "draft P2".**
- *Statements.* The rule block presents SSN-1…SSN-5 as one rule with SSN-5 "open"; `AUDIT.md` §8 item 8 says "Adopt, amend
  or reject SSN-1…SSN-4" and item 9 "Include `B` (P2) in SSN?". SSN-5 says "(draft P2)".
- *Finding.* **The audit wording is inconsistent here.** "P2" is not defined in the draft certificate or in the specification
  (searched: no match for `P1`/`P2` in the draft; the other `P1`/`P2` in the specification are unrelated geometry items). It is
  defined in `V30_FINAL_BLOCKER_RESOLUTION.md` §3.1: "P2. The same for `B`: norm and residual read the one stored `B`. (Earlier
  phases analysed `N` only.)" The same report's P1 allows "`+0`/`−0` may differ", unlike "bit-identical" in SSN.
- *Affected.* SSN-5; decision D1.
- *Narrowest interpretation.* SSN-5 is the question "does the rule extend to `B`?". It is a scope decision, not a fifth independent rule.
- *Strengthen/weaken.* Including `B` strengthens the *explicit* open point; it does not strengthen the contract if the contract already names the stored `B` (see D1).
- *RECOMMENDATION.* Treat SSN-5 as the content of decision D1 and cite the V30 report for P2.
- *Resolvable by documentation alone?* Yes.

**A8 — The conformance assumption is in prose, not in the rule.**
- *Statements.* Proposal §4 / AUDIT §7.2: "the toolchain compiling a consumer preserves SSN-2". Draft §7 item 9: "Nothing in the
  specification enforces this; a compiler may re-evaluate an expression instead of reading a stored value. No mechanism is
  established." The platform-assumption paragraph (lines 913–919) and draft §8 "Not enforceable by a header" list do **not** list it.
- *Affected.* Steps 11, 12, 16, 19; the platform assumptions; OB-5.
- *Narrowest interpretation.* The present documents record it as an **open limitation**, not as a stated premise of the
  certificate. A "successful certificate" statement (lines 877–887) is therefore currently unconditional on it in the text, while the
  draft analysis says it is assumed (draft §7.9: "all assume that … consume the same stored values").
- *Strengthen/weaken.* Listing it as an assumption **weakens** the textual guarantee to what the proof actually proves; it adds no mathematics.
- *RECOMMENDATION.* List it as a platform/conformance assumption if the certificate is kept.
- *Resolvable by documentation alone?* **No.** Adding it to the platform-assumption paragraph (lines 913–919) is a change to the draft specification text.

**A9 — Dangling "F-13" in `AUDIT.md`.**
- *Statement.* `AUDIT.md` §5 table, row `/O2 /fp:strict`: "`fabs` is a call (F-13)". The findings in §3.4/§4 are numbered F-01 … F-12, F-14, F-15
  (F-13 does not exist; F-12 appears before F-10, F-11 in §4's order). `E-02` is the `fabs` finding.
- *Narrowest interpretation.* The reference is to E-02 (not certain).
- *Strengthen/weaken.* Neither.
- *RECOMMENDATION.* Owner may correct the audit; I did not edit it.
- *Resolvable by documentation alone?* Yes.

**Additional gaps found while tracing (not in A1–A9).**

- **G1 — tested `R` versus returned `R`.** Steps 20–21 say "any element of `R`" then "Return `R`". The draft's reliance on the finite test
  ("Overflow in `scalbn` gives ∞ and is rejected", §4.4) presupposes that the tested elements are the returned ones. Not stated. AMBIGUOUS.
- **G2 — the exponent `e`.** Steps 5 and 19 and the proof's `ΔB` and `R̃` use one `e`; an `int`, with no representation issue, but `ilogb`'s behaviour under
  DAZ is "implementation-specific" (draft §2). Not covered by SSN. AMBIGUOUS.
- **G3 — in-place rescale versus "never rewritten".** AUDIT SSN-1 says `N̂` is "never recomputed or rewritten for the remainder of the call". If step 19 scales into the same
  array, element `N̂(i,j)` is overwritten by `R(i,j)` immediately after its own step-19 read, which is its **last required read** (steps 11, 12 and 16 precede step 19). As written SSN-1 would forbid this; the draft analysis does not need it forbidden (it needs only that each required read presents the produced value). Whether it is permitted is decision D9.
- **G4 — `inverse(m)` assertions.** Lines 940–948: level 2 "asserts that every rejection test of the draft sequence passes". The text also says `inverse` uses "one shared
  computation". An implementation that re-derived `N`, `ρ̂` or `κ̂` for the assertions would add a producer. AMBIGUOUS.
- **G5 — bit identity versus value identity.** SSN says "bit patterns"; V30's P1 allowed `+0`/`−0` to differ. For a *finite* `N` (step 11), only `±0` can differ without changing a value;
  nothing in the draft uses the sign of a zero element. "Bit-identical" is therefore stronger than the draft needs by exactly the sign of zero. NaN payloads are irrelevant once step 11 has rejected non-finite `N`.

---

## 5. Competing Formulations

Classification is relative to the **current contract** (draft sequence + draft certificate analysis), not to a contract I would prefer.

| # | Formulation | Classification | Justification |
|---|---|---|---|
| **A** | Compute `N` once and retain its stored representation | **NECESSARY** (retention part, CONFIRMED); **WEAKER THAN REQUIRED** (alone); **STRONGER THAN REQUIRED** ("once" part) | Draft §3: "Given the stored `B` … and `N`"; some retained `N` is needed for steps 11, 12, 16, 19 to share. It says nothing about the consumers: a producer could store `N` while a consumer re-derives it. "Once" is not needed: draft §4.2 says soundness does not depend on how `N` was computed, and a second evaluation with identical bits is harmless |
| **B** | Every certificate-relevant consumer reads the same stored representation | **NECESSARY** (CONFIRMED: draft §4.5 last sentence of the norm lemma, §7 item 9); **SUFFICIENT** for the *`N`-agreement hypothesis* of the draft proof (PARTIALLY CONFIRMED: the proof also needs the same `B` (D1), the same `e` (G2) and the tested `R` to be the returned `R` (G1), and the proof is not independently reviewed) | It is exactly the sentence the draft says its inequalities "assume". It is value-level: how the consumer obtains the value is unconstrained |
| **C** | Re-evaluation of the expression defining `N` is forbidden | **STRONGER THAN REQUIRED** (not shown necessary); **UNRESOLVED** whether to keep it as an implementation obligation | Re-evaluation matters only if it delivers a different bit pattern to some consumer. The specification shows no step that requires `N` to be produced by one evaluation. The ban is a sufficient *means* for B when `N` is stored once; a language-level ban cannot be enforced (as-if), so it depends on the toolchain (E). I adopt no blanket prohibition |
| **D** | Every consumer observes the same effective arithmetic operand after DAZ/FTZ and other FP-environment effects | **OUTSIDE THE CURRENT CONTRACT**; **STRONGER THAN REQUIRED** | Draft §4.5 premise: independent per-read flushing and a DAZ/FTZ state that "may differ between instructions"; lines 889–897: the library "cannot portably determine whether DAZ or FTZ is enabled". Adopting D would add an unprovable guarantee (and would conflict with the premise) |
| **E** | Compiler- and target-specific evidence must establish conformance to the chosen representation requirement | **UNRESOLVED**; partly **WITHIN** the contract through OB-5 | OB-5 / lines 602–606 already require "implementation … tested as compiled C++ on supported configurations" and "platform and floating-point assumptions … checked". Whether *SSN conformance* is among those assumptions, and what evidence suffices, is undecided (A8, D5). E is a conformance mechanism, not a property of the algorithm |

**Not assumed:** `volatile` is not assumed necessary or sufficient (it makes reads observable; it says nothing about the value's production, about DAZ/FTZ, and the MSVC listing shows an ordinary load: `RESULTS.md` §2). No formulation above is treated as equivalent to another.
**Relations (deductions):** B ⇒ the draft's `N`-agreement hypothesis; A and C are neither necessary nor sufficient for B on their own; D is not implied by B; E is how B is made checkable, not what B says.

---

## 6. Minimal Normative Wording Candidate

Stated in terms of the **value each consumer receives**, using step numbers of the 21-step *draft* sequence (spec lines
836–862; A5). That sequence is not normative and is distinct from the 16-step historical reference sequence (lines 761–809).
Text in `[square brackets]` is conditional on an owner decision named in the bracket; **no bracket is resolved here**.

> **Candidate SSN (for owner review; not approved; revision 2).**
> Let `N̂(i,j)` be the element of type `T` written at step 10. `[Y: Let B̂(i,j) be the element written at step 5.]`
>
> **(1) Agreement.** The *required reads* of `N̂(i,j)` are its reads by steps 11, 12, 16 and 19. Every required read
> presents the bit pattern written for that element at step 10. This is a property of the value each consumer receives:
> the rule does not prescribe how that value is obtained, and does not by itself forbid obtaining it by any means that
> yields the same bit pattern.
> `[Y (D1): The required reads of B̂(i,j) are its reads by steps 12 and 16; each presents the bit pattern written for that
> element at step 5. Reads of B̂ by steps 6 and 9, which only produce N, are not required reads, and this rule places no
> requirement on them. Consequently the reads of one element of B̂ by step 12 (norm) and by step 16 (residual) present one
> and the same bit pattern. Open point U-B: see below.]`
>
> **(2) Retention.** For each element, the bit pattern written for it must remain what its required reads present until
> its **last required read** has completed. Steps 11, 12 and 16 precede step 19 in the draft sequence, so the last required
> read of `N̂(i,j)` is its read by step 19. `[Y (D1): the last required read of B̂(i,j) is its read by step 16 (step 12
> precedes it); B̂ need not be retained after that read.]` The rule neither requires retention of any element after its last
> required read nor, by itself, constrains what its storage holds afterwards, except as selected here:
> `[D9-a (reuse permitted): After the last required read of an element, its storage may hold another value, including
> R(i,j) written by step 19 in place of N̂(i,j). For each element (i,j) separately, the read of N̂(i,j) by step 19 must have
> completed before R(i,j) is written into the storage of N̂(i,j); and the reads of N̂(i,j) by steps 11, 12 and 16 must have
> completed before that write as well. This ordering is stated for one element at a time. This clause imposes no ordering
> between different elements: it neither requires nor forbids that the elements be rescaled in any particular order or as one
> operation. It does not authorize writing into the storage of N̂(i,j) before its own step-19 read has completed.]`
> `[D9-b (reuse forbidden): N̂ is not modified before the end of step 19; R is stored in separate storage.]`
>
> **(3) Finiteness.** The finiteness test of step 11 is applied to the values specified in (1). The finiteness test of step 20
> is applied to the elements of the matrix `R` produced at step 19, and the matrix returned at step 21 is that matrix.
>
> **(4) Scope.** This rule concerns stored bit patterns only. It states nothing about the effective operand an arithmetic
> instruction uses after DAZ, FTZ or rounding-mode effects, and it leaves the models M1, M2, the exclusion of M3 and the
> flush premise of the draft analysis (§4.5) unchanged.
>
> **(5) Conformance.** That a given implementation satisfies (1) under a consumer's compiler and flags is **not guaranteed
> by C++** as far as this analysis can establish (the standard text has not been inspected, K23). It is an
> implementation-conformance assumption which the owner decides how to evidence (D5).

**C1 — how the revised clauses answer the retention question.** (a) *Period:* clause (2) fixes it per element: from its
production until its last required read. (b) *Last required read:* defined in the clause as the step-19 read for `N̂` (because
steps 11, 12, 16 precede step 19) and the step-16 read for `B̂`. (c) *Overwriting:* under D9-a an element may be overwritten
only after **all** of its own required reads; the rule does not allow the matrix to be overwritten before all required reads of
*that element* have completed, and states no ordering between elements. The draft sequence's step 19 reads "`R = scalbn(N, −e)`"
and says nothing about the order of elements or about storage; the only sentence on element order is in the historical reference
sequence (line 811: elementwise steps "prescribe no order among those elements"), which is not the draft sequence and is cited only as
consistent with an elementwise condition. **AMBIGUOUS:** the draft sequence does not state whether step 19 completes for all elements
before step 20 begins at element level, nor how reads and writes of different elements may interleave; D9-a therefore states a
per-element read-before-write condition and no more. It introduces no implementation mechanism. A reviewer can decide whether an in-place rescale is permitted by
checking, for each element, that the write to its storage is sequenced after its reads by steps 11, 12, 16 and 19. Under D9-b
the same implementation is not permitted. D9 stays open.

**C2 — how the `B` clauses are narrowed.** The retention period for `B̂` ends at its step-16 read; the earlier version
required retention through step 19, which no source requires (step 19 reads `N` and `e`, not `B`). Reads of `B` at steps 6 and 9
are excluded because they only produce `N`, whose production the draft says does not affect soundness (draft §4.2; §4.5, last
paragraph before the table). The norm (step 12) and residual (step 16) reads are the soundness-relevant ones (draft §4.1: the
residual bound uses `κ = ‖B‖∞‖N‖∞` of the operands of the residual; §4.5: the norm "is the `N` of the certificate only if all
consumers read the same stored `N`", stated for `N`, by analogy for `B`).

**U-B (unresolved; not settled by the sources).** The sources require, at least, that the `B` read by step 12 and the `B`
read by step 16 be one matrix (by analogy with the sentence above, which is written for `N` only). They do not settle whether
that matrix must also be **the one written at step 5**. Reasons for requiring it: draft §3 "the stored `B` (from
`scalbn(m, −e)`)"; spec lines 854, 880, 1207; V30 P2 (recomputing `scalbn(m, −e)` under a different DAZ state "could differ
from the stored `B` by up to `‖ΔB‖`-sized flush terms"). Reason it might be weaker: draft §4.3 and §4.5 bound `ΔB` per element
for gradual underflow, FTZ and DAZ, so a matrix read at steps 12 and 16 that is merely within that per-element bound of
`m·2⁻ᵉ` might suffice.

*Status of the candidate's choice.* Requiring the step-12 and step-16 reads of each `B` element to present the exact bit pattern
written at step 5 is a **conservative candidate interpretation**, not a requirement established by the sources. The source
material reviewed here **does not establish that this exact identity is necessary** for the draft proof. The stricter reading
may **restrict the set of conforming implementations** (an implementation that satisfies a within-`ΔB` condition but not bit
identity with step 5 would be excluded), even though it weakens no mathematical assumption of the draft. The bracketed `Y` clause in (1)
therefore carries this interpretation provisionally; it must not be read as something the existing proof already requires.
**Whether the exact identity is required, or a weaker relationship suffices, is an owner decision under D1, and U-B remains
unresolved until the owner or the proof reviewer addresses it.** This report does not decide D1 or U-B.

**What this candidate does not do.** It does not constrain how `N` is computed (draft §4.2); it does not forbid re-evaluation
as such (D3); it does not cover the exponent `e` (D8.1) or the derived scalars `κ̂`, `ρ̂` (D8.3); it covers the tested/returned `R`
in clause (3) (D8.2); it says "bit pattern", which is stricter than the draft needs by the sign of zero (G5; D2).

**Why bracketed variants and not one wording.** The documents support both and do not choose:
- *Variant X (`N` only; omit every `Y` bracket).* Matches the open point of draft §7 item 9, which names `N` only.
- *Variant Y (`N` and `B`; keep the `Y` brackets).* Matches the specification's own words ("the stored scaled matrix `B`", line 880;
  "on the stored scaled matrix", line 1207; "using the stored `B` and `N`", line 854), draft §2, §3, §4.2, and P2 of the V30 report.
  `B` has the same dependency structure as `N`: its norm (step 12) and its use in the residual (step 16) must refer to one `B`,
  and `ΔB` is defined against the stored `B`.
- **RECOMMENDATION:** Variant Y, because Variant X leaves the certificate's stated object ("the stored `B`") without the premise
  that the proof uses for it. This is a recommendation about consistency of the text, not an owner decision.
- **The decision that separates X from Y is D1; the decision that selects between D9-a and D9-b is D9.**

---

## 7. Owner Decision Table

None of these is decided here. "Approval before implementation" = whether the decision must be made before any implementation task may rely on it (the production implementation remains NOT AUTHORIZED regardless).

| ID | Exact question | Alternatives | Recommended | Consequence for the mathematical contract | Affected steps | Approval before implementation |
|---|---|---|---|---|---|---|
| **D1** | Does the single-stored property apply to `N` only, or to `N` and `B`? | (a) `N` only (Variant X); (b) `N` and `B` (Variant Y): required reads of `B` at steps 12 and 16 only, retention to the step-16 read, reads at steps 6 and 9 excluded; open point U-B (§6) carried | (b) | (a) leaves a premise unstated for `B` that the draft's proof uses at the same places as for `N` (steps 12, 16); (b) makes the text consistent with "stored `B` and `N`" and adds no mathematics. U-B decides whether (b) may later be relaxed | 5, 12, 16 (steps 6 and 9 read `B` only to produce `N`, not required reads) | Yes |
| **D2** | Is identity of the **stored representation** the required guarantee, and is it bit-identity or value-identity? | (a) bit pattern (as in the audit); (b) value (allows `±0` to differ, as V30 P1) | Stored representation, as bit pattern (a), unless the owner prefers the weaker (b) | Both satisfy the draft proof (G5); (a) is stricter by the sign of zero only | 10, 11, 12, 16, 19 | Yes |
| **D3** | Is re-evaluation of the defining expression explicitly forbidden? | (a) normative ban; (b) value-level rule only, ban as implementation obligation; (c) no mention | (b) | (a) strengthens the contract beyond what the proof needs and cannot be enforced in the language; (b) and (c) leave the mathematics unchanged. (c) leaves the risk invisible | 9, 10, 11, 12, 16, 19 | Yes |
| **D4** | Are effective operands after DAZ/FTZ in scope? | (a) in scope (equal effective operands required); (b) out of scope (flush premise governs) | (b) | (a) would contradict the draft's premise ("state may differ between instructions") and cannot be guaranteed; (b) is the current contract | 11, 12, 16, 19 | Yes |
| **D5** | Is toolchain-specific code-generation evidence an acceptable basis for conformance to the chosen rule? | (a) yes, per supported compiler and flag set, as OB-5 compiled tests and assumption checks; (b) no: require a mechanism independent of the toolchain; (c) list it as an unverified platform assumption without evidence | (a), with the assumption listed (A8) | Adds a conformance assumption to the platform assumptions; no numerical change. (b) requires a mechanism not yet identified or costed | 11, 12, 16, 19; lines 913–919 | Yes (the assumption must be listed before the guarantee is stated as unconditional) |
| **D6** | Which steps must perform finiteness checks that the SSN rule governs? | (a) 11 and 20 only (SSN-3); (b) also the NaN-rejecting comparisons of 14, 15, 18; (c) also finiteness of `m` (2) and `maxCondition` (1) as parameter checks | (a); the comparisons at 14, 15, 18 are scalar checks written "unless … ≤ …" (NaN rejected if implemented as the positive comparison; stated explicitly at step 18 only, 858–859) | Steps 11 and 20 are the ones the proof relies on (draft §4.1 "With `B` and `N` finite"; §4.4 "rejected by the finite test"); fast-math must be rejected for these tests to exist (lines 905–912) | 1, 2, 11, 14, 15, 18, 20 | Yes |
| **D7** | Can the proposed wording proceed to independent review, and which decisions must precede it? | (a) yes, as drafted (§6, with brackets unresolved); (b) after **every decision that changes the candidate text** is made: D1, D2, D3, D4, D5, D6, D8.1–D8.3 and D9 (classes in the list below this table); (c) no | (b) | Independent review of a text with unresolved brackets would review ambiguity; OB-5 already requires separate proof review before T2 approval (lines 602–606). The prerequisite concerns the candidate **wording** only | all | Yes (before any normative adoption) |
| **D8** | Three separate questions, each decided separately (D8.1–D8.3): see the sub-table below | see sub-table | see sub-table | none of the three changes the numerical contract | 3, 5, 13–15, 17–21 | Yes |
| **D9** | May an element's storage be reused (for example for `R(i,j)`) after that element's last required read? (G3; §6 clause 2) | (a) permitted, under the per-element condition of D9-a (the write of `R(i,j)` into the storage of `N̂(i,j)` completes after that element's own reads by steps 11, 12, 16 and 19; no ordering between elements); (b) forbidden, `N̂` unmodified before the end of step 19 (D9-b) | (a) | None numerically: the draft analysis needs only that each required read presents the produced value; (b) would force a second array | 19 (last required read of `N̂`); 11, 12, 16 (earlier reads) | Yes (if the rule includes clause 2) |

**D8 — three separately scoped questions.** "Candidate" = §6 as revised.

| ID | Scope (one relationship only) | Already addressed by the candidate? | Alternatives | Recommended | Consequence | Steps |
|---|---|---|---|---|---|---|
| **D8.1** | The **same exponent**: the integer `e` computed at step 3 and used at step 5 is the integer used (as `−e`) at step 19 | **No**; the candidate is silent (G2). The draft analysis uses one `e` in `ΔB = m·2⁻ᵉ − B` and `R̃ = scalbn(N, −e)` (§4.3–4.4) but does not list it among its open points | (a) leave outside the rule (candidate unchanged); (b) add a new clause: "the exponent applied at step 19 is the value computed at step 3 and applied at step 5" | (b) | (b) adds a requirement to the candidate, not to the mathematics; (a) leaves a premise of the proof unstated | 3, 5, 19 |
| **D8.2** | The **tested `R` is the returned `R`**: the matrix whose elements step 20 tests is the matrix produced at step 19 and the matrix returned at step 21 | **Yes**, in clause (3), second sentence | (a) keep clause (3) as written; (b) delete that sentence (the rule then says nothing about which `R` is tested or returned) | (a) | (a) is already in the candidate and adds nothing; (b) reopens G1 | 19, 20, 21 |
| **D8.3** | **Derived scalars**: the `κ̂` tested at steps 14 and 15 is the single value computed at step 13; the `ρ̂` tested at step 18 is the single value computed at step 17 | **No**; the candidate is silent. Neither scalar is listed as open in draft §7 | (a) leave outside the rule (candidate unchanged); (b) add a new clause requiring each scalar to be one retained value | (a) for the **candidate text only** (no new identity requirement without evidence that the proof needs one). This is not a finding that re-evaluation is harmless: that is **not established** either way, and the proof-review obligation below applies | (b) adds a requirement beyond the candidate and beyond the draft's open points; (a) changes nothing in the numerical contract | 13–15, 17–18 |

**D8.3 — three distinct questions and the proof-review obligation.**
1. *Does the candidate contract require identity of the scalar values?* Not under alternative (a): the candidate is silent. Under (b)
   it would, by a new clause. Choosing (a) or (b) is the owner's decision and is open.
2. *Does the mathematical proof depend on such identity?* **Not established.** The draft analysis does not list the scalars among
   its open points (§7), but it also does not argue that tests of `κ̂` and `ρ̂` are insensitive to re-evaluation. Silence is not a
   finding that re-evaluation is harmless, and this report does not infer harmlessness. Equally, there is no evidence in the reviewed
   sources that the proof needs identity, so no identity requirement is added to the candidate.
3. *Must the proof reviewer investigate this?* **Yes.** Before accepting the proof, the reviewer must either (i) establish that
   identity of `κ̂` (steps 13 to 15) and of `ρ̂` (steps 17 to 18) is unnecessary for the proof, or (ii) identify the condition that is
   required and explain its basis. Until then D8.3 is open and the candidate neither assumes nor requires scalar identity.
This changes neither the numerical contract nor its assumptions.

**D7 — classification of what precedes review.**

| Class | Items | Why |
|---|---|---|
| **Decisions needed before the candidate wording is ready for independent review** (each changes candidate text under at least one alternative) | D1 (`Y` brackets), D2 (bit pattern versus value in clause 1), D3 (whether clause 1 keeps "does not by itself forbid" or a ban is added), D4 (clause 4), D5 (clause 5), D6 (clause 3), D8.1–D8.3 (new clauses or none), D9 (clause 2 alternatives) | Without them the reviewer receives bracketed alternatives rather than a text. If the owner confirms the recommended option for each, the candidate stands as written with the brackets resolved |
| **Technical evidence that can be collected during or after review** (not prerequisites) | §8 items 1–5; the `fabs` question (A6); the D8.3 proof-review obligation; whether the proof tolerates a `±0` difference (G5); U-B (the candidate carries the stricter reading provisionally, so review need not wait; the reviewer may be asked whether it can be relaxed, and the owner decides under D1) | None of these alters the wording the reviewer receives, unless it later shows that a clause can be relaxed |
| **Owner responsibility regardless** | D7 itself; any normative adoption of the rule; whether the evidence is sufficient (D5); T2 and OB-5 gating | These are not review inputs; they are decisions that follow it |

D7, D8 and D9 are **open**.

---

## 8. Remaining Technical Evidence

Not done in this task; each item is **NOT ESTABLISHED** today.

1. **Specification text:** the C++ wording on a compiler's freedom to re-derive a stored value (K23); not inspected.
2. **Proof review:** the draft's flush premise versus `fabs` (A6); the derived-scalar risk (D8.3); whether the proof tolerates `±0` difference (G5); whether U-B can be relaxed; independent review (OB-5).
3. **Compiled evidence (supported configurations, OB-5):** GCC 14.2 and Clang 19.1 (NOT TESTED; no compiler available in the earlier session); MSVC 19.52.37029; `double`; directed rounding in the storage tests. The existing harness results are narrow (`RESULTS.md` §6) and its flush-mode subnormal cases and finiteness consumer had no power.
4. **A producer ending in a multiplication feeding a consumer multiply-add** (the one fuse-across-the-store case the harness could not exercise).
5. **Platform documentation:** Intel SDM Vol. 2 on DAZ with comparison and `maxss` operands; AArch64 FPCR.FZ.

Nothing in this report is evidence that any toolchain satisfies the candidate wording.

---

## 9. Exact Status Recommendation

**All statuses unchanged.** This report passes, approves, closes and advances nothing.

| Item | Status |
|---|---|
| OB-5 | NOT PASSED |
| T2 | NOT APPROVED |
| Matrix4 production implementation | NOT AUTHORIZED |
| Single-stored-N | **OPEN** |
| K21 | CONDITIONAL |
| K22 | CONDITIONAL |
| K23 | PARTIAL |
| K27 | OPEN |

**RECOMMENDATION.** The owner decides D1–D9 (§7). Until the decisions listed as the first class under D7 (D1, D2, D3, D4, D5, D6, D8.1–D8.3, D9) are made, the candidate wording is not ready for independent review (D7 option b). Technical evidence (§8) can be collected during or after review. D1 and D7–D9 remain open. This is a same-agent analysis; no independent reviewer was involved.
