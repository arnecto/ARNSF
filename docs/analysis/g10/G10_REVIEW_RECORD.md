# G-10 supplementary analysis: review record

**Status: DRAFT. Non-normative analysis record. Two advisory independent
reviews of the analysis took place (section 9) and this record was itself
reviewed (section 14); none of them is an approval. Not a closure record.**

This record does not approve G-10, does not change any existing contract, and
does not authorize implementation. [ADR-034](../../DECISIONS.md) and
[ADR-035](../../DECISIONS.md) remain unchanged and in force. Floating-point
accuracy of the segment-pair operations remains **UNVERIFIED**. Nothing here
may be quoted as a guarantee.

Prepared 2026-12-10 against `a006d4d`, with the working-tree changes listed in
section 2 uncommitted. **This file and its script are untracked. They are not
committed and not pushed.**

## 1. Purpose and non-claims

Purpose: preserve, in one place, the outcome of a supplementary analysis of the
R2 branch of `closestPoints(Segment, Segment)` (decision G-10, ADR-034) and of
two independent reviews of it, so that the results and the rejected claims are
not lost between sessions.

This record:

- is **non-normative**. No sentence of it is a requirement, a contract or a
  guarantee;
- does **not** approve G-10, supersede or amend ADR-034 or ADR-035, change
  TECHNICAL_SPECIFICATION, change ROADMAP, or create a supplementary ADR;
- does **not** authorize implementation of geometry or any other code;
- does **not** present any exact-arithmetic result as a floating-point result;
- does **not** define any test. Missing test definitions are listed in section 11
  and are not invented here;
- does **not** touch `distance(Line, Line)` (deferred from Stage 2 by ADR-034)
  or `tryClosestPoints(Line, Line)` (deferred by ADR-035).

## 2. Repository state and provenance of this record

Observed in this session, immediately before this record was written
(2026-12-10):

| | Observed |
|---|---|
| Branch / HEAD | `main` / `a006d4d0e7b643c50e88b0673bd5671d99389e04` |
| Upstream | `origin/main` at `31e2ab0`; 0 behind, 1 ahead (HEAD is not pushed) |
| Stash | empty |
| Tracked, modified, uncommitted (4) | `CLAUDE.md`, `docs/DECISIONS.md`, `docs/ROADMAP.md`, `docs/TECHNICAL_SPECIFICATION.md` |
| Untracked | `.claude/`, `docs/analysis/matrix4/`, `experiments/`; this task adds `docs/analysis/g10/` |
| `git status --porcelain=v1 -uall` before this task | 65 entries |

SHA-256 of the four tracked-and-modified files at that time:

| File | SHA-256 |
|---|---|
| `CLAUDE.md` | `f9de005f84d46f4f9dde5931259cf93b5488d21b033e3384b8119f16baa8f1b7` |
| `docs/DECISIONS.md` | `fca5804b08c80574d5aa58a50974a18546e18eed3c4f138162796ed5bc39db28` |
| `docs/ROADMAP.md` | `4631317cdf382aedf449db6558e92953f3c910d8410cacadd032a000dd823497` |
| `docs/TECHNICAL_SPECIFICATION.md` | `e410523bb844b9fc2aa610862c3f2c9a3d0a47a49e63725dfa46fd34c3a103d6` |

How the cited text relates to HEAD. Both `docs/DECISIONS.md` and
`docs/TECHNICAL_SPECIFICATION.md` are modified in the working tree, so every
quotation below is **working-tree text**. A pattern search of the uncommitted
diff (`G-10`, `ADR-034`, `R2`) found no changed line in the specification that
mentions them; in `docs/DECISIONS.md` one changed line (a summary sentence
about the date of accepted ADRs) mentions ADR-034. That search is not a full
diff review. Citations use section names and quoted text; line numbers are
given only as "working tree, at preparation" and will drift.

**Source of information.** Two kinds of source are distinguished throughout:

- *Observed here*: read or measured directly in this session from repository
  files, the router log and subagent transcripts under `~/.claude/`.
- *Owner-supplied*: stated by the project owner in the task messages. Where the
  owner's statement could be checked, the check is stated; where it could not,
  the item is marked "owner-supplied, not independently observed".

## 3. Statuses that remain unchanged

OB-5 NOT PASSED. T2 NOT APPROVED. Matrix4 production implementation NOT
AUTHORIZED. Single-stored-N OPEN. K21 CONDITIONAL. K22 CONDITIONAL. K23
PARTIAL. K27 OPEN. (These statuses are owner-supplied. K21, K22, K23, K27 and
Single-stored-N are labels from the session handoff; in the repository they
occur only in Matrix4 material, under `docs/analysis/matrix4/` and
`experiments/matrix4_evidence/`.) ADR-034
Accepted, not implemented. ADR-035 Accepted. Stage 2 IN PROGRESS.

## 4. The approved contract (recorded, not changed)

Quoted from the working tree. Nothing in sections 6 to 11 replaces or weakens
any of it.

**ADR-034, Decision, `closestPoints(Segment, Segment)`:**

> For exactly parallel segments, R2 attains D\*. For non-parallel segments
> routed to R2, R2 returns a representative pair and does not guarantee that it
> is the minimizing pair; it may coincide with the minimizer in particular
> configurations. In exact arithmetic its distance satisfies
> D\* ≤ d_R2 ≤ D\* + 2σ‖Q₁ − Q₀‖. When the minimizing set is not unique, R2
> returns the midpoint of the overlap.

The same content is in TECHNICAL_SPECIFICATION §8.5.5.2, "Contract of
`closestPoints(Segment, Segment)`", "Parallel branch: a representative"
(working tree, line ~1583–1591). Its proof is **P1** of §8.5.6.13: "Hence
D\* ≤ d_R2 ≤ D\* + 2σ‖v‖ for u, v ≠ 0, with or without overlap and with either
endpoint order" (line ~2593). The approved bound uses ‖Q₁ − Q₀‖ = ‖v‖, the
length of the **second** segment.

**`distance(Segment, Segment)`** (ADR-034 wording; the §8.5.5.2 table states the
same content in other words): the length of the returned pair. "When D2 returns `non-parallel` it equals D\* in exact
arithmetic; when D2 returns `parallel` it is at least D\* and exceeds it by at
most 2σ‖Q₁ − Q₀‖ in exact arithmetic. It can be > 0 for segments that touch.
Rounding: UNVERIFIED."

**Classification (D2, τa = 0).** "D2 is a numerical classification, not an
exact-parallelism test. An exactly parallel pair is always classified as
parallel." One-way guarantees: `parallel` implies σ ≤ 6.8285ε; `non-parallel`
implies σ > 1.1715ε. "Between these bounds, no classification outcome is
guaranteed by the derived bounds alone." The gray zone 1.1715ε < σ ≤ 6.8285ε
may take either branch (no outcome is guaranteed in that band).

**R2 (§8.5.6.13)**, exact-arithmetic form: c₀ = clamp(−d/a); c₁ = clamp((b−d)/a);
s_R = (c₀ + c₁)/2; t_R = clamp((b·s_R + e)/c), with u = P₁−P₀, v = Q₁−Q₀,
r = P₀−Q₀, a = u·u, b = u·v, c = v·v, d = u·r, e = v·r, Δ = ac − b² = ‖u × v‖².

**F9** (ADR-034; the specification states it in §8.5.5.2 in other words):
"**F9** is a design criterion, not a uniqueness theorem: a rule that returns a
pair from the minimizing set M, depends only on M and commutes with proper
rigid motions must return the midpoint pair; without the second assumption,
other rules exist."

**Guarantee rows (§8.5.6.12).** Row 48 (R2 lemma, u, v ≠ 0) PROVEN. Row 49
(SS-A yields the minimizer in exact arithmetic) PROVEN, conditional on row 50.
Row 54 (both branches agree at every branch boundary, exact arithmetic)
PROVEN. Row 56 (correct branch for mathematical values within accumulated
rounding of 0 or 1) **UNVERIFIED (no band)**. Row 58 (floating-point accuracy
of segment-pair parameters, points and distance) **UNVERIFIED**.

**ADR-035.** Item 3 defers `tryClosestPoints(Line, Line)` only; the segment-pair
operations remain in Stage 2. (ADR-034 itself states that `distance(Line, Line)`
"is deferred from stage 2".) Item 4: Stage 2 sign-off may leave items marked
UNVERIFIED unresolved; "Every such item must remain clearly documented as
UNVERIFIED, and no unverified numerical accuracy property may be presented as
mathematically established or guaranteed." The policy "does not waive
implementation correctness, the required tests, or compliance with approved
contracts".

## 5. Notation and the claims A–F

σ is the sine of the angle between the exact directions u and v; θ ∈ [0, π/2]
is the acute angle between the two lines, so σ = sin θ and |b| = ‖u‖‖v‖cos θ.
D\* is the exact minimum distance; (s\*, t\*) is a minimizing pair (unique when
σ > 0). I is the interval between c₀ and c₁ (in s-units), |I| = |c₁ − c₀|, and
ℓ_ov = ‖u‖·|I| is the axial overlap length on the first segment's line.

The labels A–F are those of the owner's task messages and of the Round 2
brief, which was written in a different session and is described in section 9.
The wording of D and E below follows that brief. Round 1 used its own numbering
(items 1–8, findings F1–F10), so the two do not map one to one.

- **A.** In exact arithmetic R2 is inexact exactly when σ > 0, |I| > 0 and s_R
  is not a minimizing s. Endpoint labels do not decide it.
- **B.** d_R2 − D\* ≤ (tan θ / 2)·ℓ_ov ≤ σ‖v‖/2.
- **C.** |s_R − s\*| ≤ |I|/2 ≤ ½ and |t_R − t\*| ≤ cos²θ/2 ≤ ½.
- **D.** From d² = h_L² + (Δ/c)(s − s₀)², an exact-evaluation excess bound of
  σ‖v‖ for an arbitrary s₁ ∈ [0, 1] (SS-A, D2 `non-parallel` near-parallel
  pairs); in the pair (s₁, h(s₁)) the excess is the distance minus D\*.
- **E.** A normwise mixed-stability interpretation: the computed result is the
  exact result for Q₁ perturbed by at most 6.83ε‖v‖ under the actual D2
  semantics (brief wording). The main session's earlier form: R2's pair is
  within σ‖v‖ ≤ 6.83ε‖v‖ of a minimizer of an input in which Q₁ is moved by that
  amount.
- **F.** Observations on F9, the collinear wording, the symmetry property, the
  test IDs and the CE values (section 11).

## 6. Confirmed in exact arithmetic: A, B, C

**These are exact-arithmetic results. They are not floating-point guarantees
and are not promoted to normative requirements.** Round 2 confirmed each "with
qualifications". The main session has not re-derived B and C by hand for this
record. The support is: for B, Round 1 finding F7 and Round 2's own derivation;
for C, Round 1 finding F2 (which stated the ½ bounds; the sharper cos²θ/2 form
is Round 2's) and Round 2's own derivation (Round 2 derived them
without seeing Round 1); the review of this record (section 14), whose reviewer
reports having re-derived A, B and C by hand and found them correct; and the
seeded exact checks of section 12, which are spot checks and not proofs.

### A. Failure set of R2

R2's pair is a minimizer if and only if |I| = 0 (the two projections are
disjoint or touch in one point) or s_R lies in the set of minimizing s. Equivalently, R2
is inexact exactly when σ > 0, |I| > 0 and s_R ≠ s\*. Exactly parallel pairs are
always exact (checked on seeded integer instances by the script). Qualifications:

- The condition is about the projection overlap, not about which endpoints
  coincide. With u = (1,0,0) and δ small (the script uses 2⁻⁴⁰; all five cases
  have D\* = 0):

  | Configuration | R2 pair exact? |
  |---|---|
  | P₀ = Q₀, b > 0 (the CE-1 family) | no |
  | P₀ = Q₀, b < 0 | yes (|I| = 0) |
  | P₁ = Q₀, b > 0 | yes (|I| = 0) |
  | P₁ = Q₀, b < 0, σ > 0 | no (the second segment folds back over the first) |
  | P₁ = Q₀, b < 0, collinear | yes |

- Shared endpoints are not the only failure: CE-2 is a crossing near-parallel
  pair with D\* = 0 at s\* = t\* = ¼ where R2 returns s_R = ½.
- Degenerate segments never reach R2 (the Z branch). Perpendicular pairs
  (σ = 1) are never D2-`parallel`, and would be exact anyway (|I| = 0).
- Exact-arithmetic statement only. Which pairs D2 routes to R2 is a rounding
  question (rows 56 and 58).

### B. Tighter distance bound (derived, **not adopted**)

0 ≤ d_R2 − D\* ≤ (tan θ / 2)·ℓ_ov ≤ σ‖v‖ / 2, and more sharply
≤ ½·min(σ‖v‖, tan θ·‖u‖).

- It implies the approved bound D\* ≤ d_R2 ≤ D\* + 2σ‖Q₁ − Q₀‖ and is a factor of
  4 tighter. **The approved bound is unchanged and remains the contract.**
  Whether to record the tighter form normatively needs a separate owner
  decision, which has not been made.
- θ must be the acute line angle, tan θ = σ/√(1−σ²); ℓ_ov is a length on the
  first segment's line. For |I| = 0 the excess is 0.
- The constant ½ is asymptotically sharp (Round 2). For P₁ = Q₀, b < 0, with
  u = (A,0,0) and v = (−B, Bδ, 0) (so D\* = 0), the excess is
  (σ‖v‖/2)·cos θ **when B ≤ A** (that is, ‖v‖ cos θ ≤ ‖u‖), and σ‖u‖/2 otherwise,
  which is smaller by the factor A/B (derived in the review of this record).
  The sharpness conclusion rests on the sub-family B ≤ A. The script asserts the
  closed form d_R2 = min(A, B)·δ/(2√(1+δ²)) for four instances, (A, B) in
  {(1,1), (2,1), (1,2), (1,3)} with δ = 2⁻²⁰; that is not a general proof.
- Derivation outline (Round 2, one reviewer's derivation, as stated by that
  reviewer): with |I| > 0, let (s\*, t\*) be a minimizer; s\* ∈ I because
  s\* = clamp(k(t\*)) and clamping is monotone. Put δt = (s_R − s\*)·a/b. Then
  t\* + δt ∈ [0, 1] by a case analysis on k(t\*), the axial parts of
  P(s_R) − Q(t\* + δt) cancel, and only the perpendicular part of δt·v, of norm
  |δt|·σ‖v‖, remains. Hence d_R2 ≤ D\* + ‖u‖ tan θ·|s_R − s\*| and
  |s_R − s\*| ≤ |I|/2.

### C. Parameter bounds

|s_R − s\*| ≤ |I|/2 ≤ ½ and |t_R − t\*| ≤ cos²θ/2 ≤ ½, for any minimizer
(including the non-unique case); exact when |I| = 0.

- Derivation outline (Round 2): s_R and s\* both lie in I. t\* = clamp(h(s\*)),
  t_R = clamp(h(s_R)); clamping is 1-Lipschitz, h has slope b/c, and
  |I| ≤ |b|/a, so |t_R − t\*| ≤ b²/(2ac) = cos²θ/2.
- **No floating-point version has been derived.** Round 2 argued that rounding
  of d (its effect on c₀, in s-units, is of order ε‖r‖/‖u‖, which is not small
  when ‖r‖ ≫ ‖u‖) prevents a non-trivial uniform bound, so that only the
  trivial bound from clamping would hold in floating point. That is an
  argument, not a demonstrated counterexample, and floating-point accuracy
  remains UNVERIFIED.
- s\* is ill-conditioned for near-parallel pairs: in CE-2, moving Q₁ by 2⁻⁵⁴
  moves s\* from ¼ to ½. A forward-error argument "condition × backward error"
  would need a proven backward error, and E does not supply one.

## 7. Rejected claims: D and E

**Do not use D or E as proved results.**

### D. Rejected: the σ‖v‖ bound for an arbitrary s₁

The claim is false even in exact arithmetic.

**Counterexample (exact rationals).** P₀ = Q₀ = (0,0,0), P₁ = (2,0,0),
Q₁ = (1, 3/4, 0). Then D\* = 0 and σ‖v‖ = ‖u × v‖/‖u‖ = 3/2 ÷ 2 = 3/4. Take
s₁ = 45/64. Then t₁ = h(s₁) = (b·s₁ + e)/c = 9/10 ∈ (0, 1), so the pair lies in
the value branch, and the distance of the pair is 27/32, which exceeds
σ‖v‖ = 3/4. (The script asserts every number.)

**Scope.** This counterexample has σ = 3/5; it is not a near-parallel pair. A
near-parallel instance (found in the review of this record; the script asserts
it): u = (2,0,0), v = (1,δ,0), P₀ = Q₀, s₁ = (1+δ²)/2, which gives t₁ = 1 (a
value-branch boundary) and d² = δ²(1+δ²) > δ² = (σ‖v‖)², with D\* = 0 and
δ = 2⁻²⁰ in the script. There the violation is only the factor sec θ = 1 + O(σ²).
With D\* = 0 the excess is at most ‖v‖ tan θ; large violations need large D\*
(Round 2's family below, not re-checked here). So what is rejected is the bound
as stated, for arbitrary s₁; the near-parallel instance is not evidence of gross
excess unless D\* is large.

**Why it was rejected.** The identity
d²(s) = h_L² + (Δ/c)(s − s₀)² is correct, but h_L is the line–line distance, not
D\*, and |s − s₀| is not bounded by anything small, so the identity does not give
σ‖v‖; the function is only σ‖u‖-Lipschitz in s. The claim traces to a "corrected sketch" in the
Round 1 review of an exact-evaluation value-branch bound (that review said the
floating-point claim remained unproven and that it had found no counterexample)
and was carried forward in the wording of the Round 2 brief; Round 2 refuted it.

**What Round 2 derived instead** (not re-derived here; in the counterexample
above both hold: σ‖u‖ = 6/5 and ‖v‖ tan θ = 15/16 against 27/32): for the value
branch, excess ≤ σ‖u‖·|s₁ − clamp(s₀)| ≤ σ‖u‖, and also
excess ≤ ‖v‖ tan θ + D\*(sec θ − 1). The endpoint branches (BELOW and ABOVE) need
their own proof for arbitrary s₁ (proof P2 covers the exact s₁ = clamp(s₀) in
exact arithmetic), which has not been done. **None of this is a floating-point
bound:** t₁, its branch decision (row 56) and the rest of SS-A are rounded
quantities. Round 2 also stated that the violation grows with D\* for a family
with Q₀ = (Y, Yδ, 0); that family was not re-checked here.

### E. Rejected: the 6.83ε stability statement

The claim as worded in the Round 2 brief: "a normwise mixed-stability
interpretation holds, i.e. the computed result is the exact result for Q1
perturbed by at most 6.83*eps*||v|| under the ACTUAL D2 semantics". The main
session's earlier form is in section 5. Neither survives as stated for the
exact-arithmetic R2 map, where "the exact result for the perturbed input" means
a minimizing pair of the perturbed problem (the contract minimizer). Counterexamples
(i) and (ii) below concern that map; no rounding is involved in them. If "exact
result" instead meant the exact-arithmetic output of procedure SP on the
perturbed input, exact R2 would satisfy E trivially (zero perturbation), and E
would be a pure rounding claim: not refuted here, but unproven (UNVERIFIED). The
counterexamples show E false for the computed output only if the computed
output is much closer than 0.125 to exact R2 on (ii); that is a floating-point
fact this record does not establish. Four notions must be kept apart:

- **Method error of exact R2 (not a forward error of a computation).**
  d_R2 − D\* ≤ σ‖v‖/2 (B) holds in exact arithmetic. It says how far the
  representative pair is from the minimum when every operation is exact; it is
  not a bound on the error of a rounded computation.
- **Backward error** (is the output exact for an input in which Q₁ is moved by at
  most 6.83ε‖v‖?). The answer depends on what "output" means. Take (i):
  P = (0,0,0)–(1,0,0), Q = (1,0,0)–(0,2⁻⁵³,0), h = 2⁻⁵³.
  - The parameter pair (s_R, t_R) **is** backward-exact for a small
    perturbation: Q₁″ = (−h²,0,0) is collinear with u,
    ‖Q₁ − Q₁″‖ = h√(1+h²) ≈ 2⁻⁵³ (well inside 6.83ε‖v‖), and exact R2 of the
    perturbed pair returns exactly s = ½ and t = ½/(1+h²), which are R2's
    values on the original input. The script asserts this.
  - The returned **points and distance** are not backward-exact for any
    Q₁-perturbed problem. Q₀ = P₁ stays fixed, so every Q₁-perturbed problem has
    D\* = 0, yet exact R2 on the original returns
    d_R2 = 2⁻⁵⁴/√(1 + 2⁻¹⁰⁶) > 0, with pointOnSecond computed from the original v.
    So (i) refutes the pure backward reading for the full `ClosestPointPair`, not
    for (s, t). The script asserts the exact values.
  - (i) does not refute the mixed reading below: the review of this record
    observed that pointOnSecond is within about h/2 ≤ σ‖v‖ of the minimizer of
    the straightened problem (not separately computed here).
- **Mixed (forward–backward) reading, normalised by ‖v‖.** It fails for
  `pointOnSecond` and t. Counterexample (ii): P = (0,0,0)–(1,2⁻⁶⁰,0),
  Q = (0,2⁵⁸,0)–(1,2⁵⁸,0). All coordinates are binary64-representable and
  σ ≈ 2⁻⁶⁰, so D2 `parallel` is guaranteed. Exact R2 gives s_R = t_R ≈ 0.625.
  An output with interior s = s_R can be a minimizer only if the connector is
  perpendicular to u (KKT); that requires t ≈ 0.375, so, with s held at s_R,
  `pointOnSecond` would have to move by about 0.25 with ‖v‖ = 1, far more than
  6.83ε. (If s may also move, the required displacement splits to about 0.125
  each; the conclusion is unchanged.) The script asserts the exact gap of the
  unperturbed configuration (0.25); the step from there to "no small
  perturbation works" is Round 2's argument and is not separately computed.
  Relative to coordinates of magnitude 2⁵⁸ the gap is about 2⁻⁶⁰, so (ii)
  refutes only the ‖v‖-normalised statement, and it says nothing about
  floating-point stability.
- **Floating-point stability** (is the *rounded* implementation stable?). No
  rounding analysis of R2's operations exists; rows 56 and 58 are UNVERIFIED.
  The constant 6.83ε comes from the D2 one-way bound σ ≤ 6.8285ε, which is a
  statement about the exact directions.

**What survives, in exact arithmetic only** (Round 2): the distance bound of B,
and "s_R equals the contract s of the straightened problem
Q₁′ = Q₀ + (b/a)u", where ‖Q₁ − Q₁′‖ = σ‖v‖ ≤ 6.8285ε‖v‖ under a D2 `parallel`
result. **These observations do not establish implementation stability.**

## 8. Kinds of evidence

| Kind | Used for | Strength |
|---|---|---|
| Exact-arithmetic derivations | B, C, A's characterisation, the D identity and corrected forms, the F9 argument | By hand, by reviewers; the main session has not re-derived B and C by hand. Not independently verified beyond the review rounds named in section 9 and section 14 |
| Rational-arithmetic spot checks | The counterexamples of D and E, the endpoint examples, CE-1 and CE-2 exact values, the symmetry example, seeded random checks of B, C and the approved bound | Exact `Fraction` equalities, except the square-root comparisons, which are high-precision (section 12). A passing seeded sample is not a proof |
| Unpreserved, non-adversarial floating-point experiments | An earlier plain-binary64 emulation (below) | **None. Not reproducible, not evidence** |
| Reviewer judgments | Round 1 and Round 2 verdicts | Advisory; the reviewers could not run code |
| Facts verified against repository files | The quotations of section 4; the test-ID survey of section 11; section 2 | Read directly in this session |

**Unpreserved experiments.** During the analysis the main session ran a
plain-binary64 Python emulation of D2, SS-A and R2, without the S5 scaling
groups, MS/QC/CQ or the real D2 norm procedure, on random, non-adversarial
samples. No result of it is recorded here: the scripts were not preserved, no
output was kept, the samples were not adversarial, and Round 1 found
limitations in them (rotations were applied in floating point, so the nominal
tilt was not the actual σ; the normalisation was not σ‖v‖). The main session's
recollection that it saw no large excess is not evidence. **They establish
nothing and must not be cited as evidence of any bound.**

**Authorship.** This record and its script were written by the main session
(Claude Sonnet 5.5, as stated by the session environment), the same agent that
produced the analysis. As in the Matrix4 records, nothing here is independent
verification by its author. The script was created after both review rounds of
the analysis and was first examined in the review of this record (section 14).

## 9. Review provenance

Round 1 and Round 2 were both run through `arnsf-reviewer-opus`
(CLAUDE.md, "Independent review gates"). Reviewer output is advisory and is not
owner approval. No third round was run.

| | Round 1 | Round 2 |
|---|---|---|
| What was reviewed | A main-session analysis (implementing agent: Claude Sonnet 5.5, as stated by the session environment) of items 1–8: failure set, tighter bound, parameter bounds, SS-A gray zone, F9, an unsound "noise floor" argument, options | Claims A–F as worded in its brief (written in a different session) |
| Reviewer's inputs | A brief that listed the main session's conclusions as claims to attack; the repository; scratch scripts. Observed here: the brief exists only in the session transcript | Its brief, read from the first user record of its transcript (about 8.7 KB). It says the Round 1 findings ("6 major, 4 minor") and the main session's corrected analysis "are NOT available as repository files", tells the reviewer not to look for them in session logs, gives A–F as "the only statement of that analysis", and calls this the final permitted round. The reviewer's 40 tool calls (20 Read, 20 Grep) were on CLAUDE.md, ROADMAP.md, DECISIONS.md and TECHNICAL_SPECIFICATION.md plus two directory searches; none targeted `~/.claude`, the router log or a transcript |
| Independence | Examined the main session's claims | **Independent re-derivation of A–F**, as stated by the brief and by the reviewer's report, and consistent with its tool calls. It did **not** review or approve the Round 1 corrections; it states it "could not assess" them |
| Result | 0 blocker, 6 major, 4 minor | A, B, C: CONFIRMED WITH QUALIFICATIONS. D: identity CONFIRMED, bound REJECTED. E: REJECTED as stated. Plus the findings of section 11 |
| Reviewer's stated limits | Could not run code. Did not verify floating-point behaviour, the S5 groups, the real D2 norm, the K5 constants, or git history. Found no counterexample to the floating-point claim for SS-A and stated that it "remains unproven" | Could not run anything or `git diff`; read working-tree text; no floating-point analysis; found no counterexample to the approved bound or to proofs P1 and P2 |

**Round 1 findings, in brief (reviewer's words condensed):** the shared-endpoint
case is the specification's own CE-1 and contradicts no contract sentence (F1
wrong failure set stated; F2 parameter-bound claim wrong, with the ½ bounds stated; F3 SS-A heuristic
wrong as written; F4 noise-floor argument unsound; F5 options partly unsound;
F6 undefined test IDs; F7 tighter bound provable; F8 P1 terse but sound; F9 F9
plane wording; F10 limits of the scratch evidence).

**Model verification evidence.** A reviewer's statement about its own model is
not evidence. For both rounds the following was observed in this session:

| | Round 1 | Round 2 |
|---|---|---|
| Router log entry (`~/.claude/model-router/decisions.jsonl`) | 2026-12-10T19:14:06Z, session `df87cc4e-8757-4e0b-aad3-e801d3431cc1`, `subagent_type` `arnsf-reviewer-opus`, description "Critical review G-10 R2 analysis", allow, reason "opus meets critical floor opus" | 2026-12-10T19:34:39Z, session `f2f21512-91e2-4406-adb6-b2d7415c1c47`, `subagent_type` `arnsf-reviewer-opus`, description "G-10 Round 2 math review", allow, reason "no risk floor (none)" |
| Subagent metadata | `agentType` `arnsf-reviewer-opus`, `model` `claude-opus-5-5` | same |
| Subagent transcript | `projects/C--Claude-Code-Projects-ARNSF/df87cc4e-…/subagents/agent-a2eb32d1cd22e44af.jsonl`; 29 records carry a `message.model` field, all `claude-opus-5-5`; SHA-256 `9854ffeba5622531b44643f32088451e605dd710625ec87d0241044c3bb6b288` | `…/f2f21512-…/subagents/agent-a3bd5161b1b31fb25.jsonl`; 35 records, all `claude-opus-5-5`; SHA-256 `27e2f2b4b02eedfca4887404667f4ff04a8ad98909e3ae598782340ddbc6cfc6` |
| Verified as Opus | Yes | Yes |

Notes. The router's Round 2 decision reason ("no risk floor (none)") shows that
its heuristic did not classify that request as critical; the review was Opus
because the agent type is `arnsf-reviewer-opus`, and the model is verified from
the transcript and metadata, not from the router decision. The transcripts
live under `~/.claude/`, outside the repository: they are not durable and not
portable, and the hashes above are of the files as observed on 2026-12-10.
Records counted are those that parse as JSON with a `message.model` value.

**Round 2: owner-supplied versus observed here.**

- *Owner-supplied:* the outcome summary (A–C confirmed with qualifications, D
  and E rejected, F9 findings, test-ID findings, "no third round"), and the
  statement that the Opus model was verified from transcript and metadata.
- *Observed in this session, independently of the owner's summary:* the router
  entry; the transcript and metadata of the Round 2 agent (table above); its
  brief; its tool calls; and its final hand-back report, all read from the
  transcript. The report matches the owner's summary and also contains items
  the summary did not list (the symmetry property, the CE-value interpretation,
  SS-13…SS-15 and NP-3 being neither referenced nor defined, the sharper form of
  B, and the exact counterexamples used in section 7).
- *Not observed here:* the launch event itself, and how claims A–F were
  produced in the session that wrote the brief. This session did not orchestrate
  Round 2.

## 10. UNVERIFIED and not established by this analysis

Every item not marked † either carries the specification's own UNVERIFIED label
(rows 56 and 58) or is not established by this analysis; the item marked † is
**not** UNVERIFIED in the specification and this record does not change its
status.

- Floating-point accuracy of R2 and of SS-A: parameters, points and distance
  (row 58, UNVERIFIED).
- Gray-zone behaviour, 1.1715ε < σ ≤ 6.8285ε, where either branch may run, and
  the correct branch for values within accumulated rounding of 0 or 1
  (row 56, UNVERIFIED, "no band").
- Any compiled C++ behaviour. No geometry code exists.
- A quantified bound on the excess of the pair SS-A returns when s₁ differs from
  its exact value clamp(s₀), including when the difference selects a different
  branch (value, BELOW or ABOVE) from the exact one: the kind of bound claim D
  asserted for the value branch. Proof P2 establishes the minimizer property in
  exact arithmetic, for s₁ = clamp(s₀); this is a different, open obligation.
- Whether the tighter bound B, the parameter bounds C and the failure set A have
  any floating-point counterpart.
- The Round 1 conjecture that the SS-A computed excess is O(σ‖v‖) in the gray
  zone: no counterexample was found by either review, and no proof exists. The
  rejection of claim D (section 7) shows that an excess bound normalised only by
  σ‖v‖ is false for arbitrary s₁ in exact arithmetic, so "no counterexample
  found" for this conjecture is not support for it.
- † The K5 constants and proof P7. Specification status: PROVEN under K1–K4
  (rows 50 and 51), unchanged by this record. They were not re-derived or
  re-checked for it.

## 11. Open documentation issues

None of these is decided here. Each needs an owner decision, and normative
changes would need a new ADR (the revision policy forbids rewriting accepted
ADRs).

1. **F9 scope.** F9 applies only when M is not a singleton (exactly parallel,
   positive-length overlap). It says nothing about R2 on non-parallel pairs,
   where M is a singleton, and no sentence of the specification or ADR-034
   claims otherwise. "Centre of M" is undefined. Round 2 judged this a scope
   clarification, not a substantive correction; Round 1 judged a scope sentence
   optional.
2. **Collinear wording.** §8.5.5.2 (line ~1638–1640): "the axis that lies in the
   plane of the lines". For coincident lines the plane is not unique. The
   argument survives with any axis perpendicular to the common line through the
   centre of the overlap (Round 1 and Round 2).
3. **Symmetry property.** §8.5.7 lists "symmetry where it holds
   (`distance(s1, s2) == distance(s2, s1)`)" among the Stage 2 geometry property
   tests (working tree, line ~2659); the item is not specific to segment pairs.
   For R2-routed pairs symmetry can fail in exact arithmetic (exactly parallel
   pairs are symmetric: both distances equal D\*). Example of the exact R2
   procedure, asserted by the script: P = (0,0,0)–(2,0,0),
   Q = (2,0,0)–(1,δ,0): distance(P, Q) = (δ/2)/√(1+δ²) and
   distance(Q, P) = δ/2. The script's δ = 2⁻²⁰ is not an R2-routed pair (its σ
   exceeds 6.8285ε in both binary64 and binary32, so D2 would classify it
   `non-parallel`); the example shows a property of the exact R2 map only. For δ
   small enough to be routed to R2 the relative asymmetry is O(δ²), far below one
   rounding, so whether a floating-point `==` assertion could fail has not been
   established. The words "where it holds" leave the exclusion to the test
   author.
4. **Undefined test IDs and missing test cases.** Verified here by searching
   the repository (excluding `experiments/`, `.claude/` and this directory):
   the IDs occur only in `docs/DECISIONS.md` (ADR-034, Tests) and
   `docs/TECHNICAL_SPECIFICATION.md` §8.5.7. SS-8 is defined (line ~2805).
   CE-1, CE-1×2⁶⁰ and CE-2 are defined (line ~2806). SS-1 to SS-12 and SS-16
   are referenced only by range ("SS-1 to SS-12, SS-16", line ~2804); SS-17,
   NP-1(b) and NP-2(c) only in the "Accuracy" row (line ~2809); LL-1 to LL-6
   only in the deferred row and in the ADR-034 test list. Other than
   SS-8, none of these is defined individually. NP-4 has only a parenthetical. SS-13, SS-14, SS-15 and
   NP-3 do not occur at all. Cases Round 2 found missing (not defined here):
   P₁ = Q₀ with b < 0 (inexact when σ > 0) and with b > 0 (exact); an exact
   symmetric non-parallel crossing; an antiparallel overlap; ‖u‖ ≪ ‖v‖ and the
   swapped-argument case; a large-separation case from E (observation only);
   gray-zone tests that recompute D2 in the specified order, accept either
   branch and check that branch's exact-arithmetic property. **Do not invent
   missing definitions.** ADR-035 item 4 requires the "specified mandatory
   tests" to pass at sign-off, and tests whose definitions do not exist cannot
   be implemented as written.
5. **CE-1 and CE-2 expected values.** The §8.5.7 values are CE-1: s = t = 0.5,
   distance 2⁻⁵⁴ (and 2⁻²⁵ for the binary32 analogue); CE-1×2⁶⁰: distance 64;
   CE-2: R2 distance 2⁻⁵⁵ with D\* = 0 at s\* = t\* = ¼ (the CE-2 row does not
   state the s and t of R2's pair). For the values the script
   asserts (CE-1 in binary64, and CE-2) they are the binary64 roundings of the
   exact-arithmetic R2 values: CE-1 gives t_R = 0.5/(1 + 2⁻¹⁰⁶) and
   d_R2² = 2⁻¹⁰⁸/(1 + 2⁻¹⁰⁶) (rounding to 0.5 and 2⁻⁵⁴), and CE-2 gives
   d_R2 = 2⁻⁵⁵·cos θ (rounding to 2⁻⁵⁵). The script does not assert CE-1×2⁶⁰
   (distance 64) or the binary32 analogue (2⁻²⁵). That the specified
   floating-point evaluation (MS, QC, CQ) produces the stated values rests on
   the reviewers' hand traces and has not been machine-checked; floating-point
   behaviour is UNVERIFIED. They are therefore not exact-oracle values. Open
   question (Round 2): should the test row say that the expected values are
   hand-verified floating-point results, not oracle values?
6. **NP-4 and LR-3.** *Recommendations only; not approved decisions.*
   - **LR-3** ("D1 `nullopt` for directions that are not exactly parallel").
     `nullopt` is a return value only of `tryClosestPoints(Line, Line)`, which
     ADR-035 defers. The prefix matches LR-1 and LR-2, which sit in the
     explicitly deferred "Line pairs" row. LR-3 appears to concern deferred
     functionality exclusively and should be explicitly marked deferred,
     **subject to owner confirmation**.
   - **NP-4** ("D1 recomputed in the specified order"). It is mixed or unclear;
     **no definition is invented here.**
     - On the reading that D1 is the Line–Line parallel test: its only named
       consumer is `tryClosestPoints(Line, Line)` (the contract in
       §8.5.5.2: "`nullopt` is returned exactly when test D1 classifies the
       directions as parallel"; §8.5.6.13 "Line pairs": "uses D1 (τa = 0) for
       classification"; no other operation is documented as using D1; the test
       itself is the "D1: Line–Line" row of §8.5.6.5); segment pairs use D2. ADR-035 item 3
       defers the operation and does not mention D1 or tests (its item 4 refers
       only generally to "specified mandatory tests"); its Consequences say the
       specification marks "the G-10 test requirements of §8.5.7" as deferring
       that operation, whereas the specification marks only the "Line pairs"
       row. NP-4 and LR-3 sit in the unmarked "Classification" row. The D1
       bound of row 51 is recorded as PROVEN independently of any operation.
     - "The specified order" is not defined by the test row. A plausible
       antecedent is the §8.5.7 preamble: "A test that recomputes a decision
       must use the specified operation order of §8.5.6 to identify which branch
       fired". That is a general rule, not a definition of NP-4.
     - "D1" is also the name of the determinism level D1 (§10.9; row 45 "D1
       determinism"; the PC-9 test). NP-4 could be read that way. This second
       reading weakens the recommendation below, which rests on the first.
     - NP-1, NP-2 and NP-3 are undefined or absent, so the meaning of the `NP`
       prefix cannot be checked.
     - Recommendation, conditional on the first reading: defer NP-4 with D1
       unless the owner decides that D1 exists as a Stage 2 internal helper. The
       owner should first say what NP-4 is meant to test.

## 12. Script

[`scripts/exact_checks.py`](scripts/exact_checks.py) was created for this
record because each counterexample then becomes a re-runnable assertion. It
models the exact-arithmetic R2 of §8.5.6.13 and does **not** model rounding, D2,
SS-A, the S5 groups, MS, QC or CQ; it is not C++. It starts with the SPDX line
required by `tools/check_sources.py` and uses only the standard library.

**What "exact" means here.** Every geometric quantity is a Python `Fraction`.
The examples are built from `Fraction` values with integer or power-of-two
arguments; floating-point numbers appear only as sampler inputs (`random.uniform`
and float literals such as `1e-3`) and are converted exactly by
`Fraction(float)`. No floating-point arithmetic enters a computation.
Equalities are exact `Fraction` equalities. Comparisons that involve a square
root are made in `Decimal` at 80 digits: the approved bound and bound B with a
10⁻⁶⁰ absolute slack, and the root comparison in E(i) without slack. They are
high-precision comparisons, not exact ones.

**What it asserts.**

- The five endpoint cases of A.
- The D counterexample (27/32 > 3/4) and a near-parallel instance of D
  (δ = 2⁻²⁰).
- E counterexamples (i), including the Q₁″ backward observation, and (ii).
- The closed form of the sharpness family for four (A, B) pairs.
- The symmetry example, and the exact CE-1 (binary64) and CE-2 values. It does
  not assert CE-1×2⁶⁰ or the binary32 analogue.
- On 553 seeded exactly parallel pairs (seed 20261211; integer or
  quarter-integer coordinates; 389 with a positive-length minimizing set, 31
  collinear, 305 antiparallel): R2 attains D\*; the minimizing set M is
  determined by evaluating the distance (its ends and midpoint are minimizing,
  points just outside it are strictly worse); R2 returns the midpoint of M;
  and the bounds of C hold at the ends and middle of M.
- On 3000 seeded random pairs (seed 20261210): the approved bound, B, C and the
  characterisation of A. The sampler skips pairs with Δ = 0 (covered by the
  exactly-parallel check) and with b = 0; about a fifth of its near-parallel
  draws have b < 0.

**A passing sample is not a proof of B, C or A.**

Invocation, from this directory (do not use `-O`, which disables `assert`):

    python -I -B scripts/exact_checks.py

Result observed 2026-12-10, Python 3.14.7, Windows 11: 14 result lines and
`ALL PASSED`, exit status 0; a few seconds. One printed line reads
"max (d_R2 − D\*)/(σ|v|) observed = 0.500000 (bound 0.5)" over the seeded
sample; that is the sample maximum printed to six decimals, and no claim is
made about whether the supremum is attained.

SHA-256 of the script: `a00b80ffafe8e13a775f29d76a3fd613d5a78b8d85b7fb1bde601381cdb9bb11`.
SHA-256 of the captured output: `9993d5390d14c8ef1643ae958d68129a97c999f18bc03168192ed980ff37a814`
(15 lines, LF). The repository's `tools/check_sources.py --root .` reported
`OK (156 files)` with the script present.

The earlier floating-point emulation scripts are **not** preserved here and are
not presented as reproducible (section 8). The script is same-author work, was
created after both review rounds of the analysis (section 8, "Authorship"), and
its **final version was not reviewed after its last edit** (section 14).

## 13. What this record does not decide

Whether to record B, C or A normatively; whether to supplement ADR-034; how F9
and the collinear wording should read; which tests to define, defer or mark
deferred, including NP-4 and LR-3; whether D1 exists as a Stage 2 helper;
anything about floating-point accuracy. Those are owner decisions. The owner
has deferred the remaining normative G-10 documentation work until after the
OB-5 task (owner-supplied; no repository text ties G-10 decisions to OB-5, which
is the Matrix4 / T2 gate).

## 14. Review of this record

This record and its script were themselves reviewed by `arnsf-reviewer-opus`
(CRITICAL; two rounds, the permitted maximum; no third round). Reviewer output is
advisory and not owner approval.

| | Round 1 | Round 2 |
|---|---|---|
| Router log (observed here) | 2026-12-10T20:04:46Z, session `df87cc4e-8757-4e0b-aad3-e801d3431cc1`, `arnsf-reviewer-opus`, allow, reason "no risk floor (none)" | 2026-12-10T20:19:37Z, same session, `arnsf-reviewer-opus`, allow, reason "no risk floor (none)" |
| Subagent metadata | `agentType` `arnsf-reviewer-opus`, `model` `claude-opus-5-5` | same |
| Subagent transcript | `…/df87cc4e-…/subagents/agent-a2b4784fc1c79ba9c.jsonl`; 32 records with a `message.model` field, all `claude-opus-5-5`; SHA-256 `65c9b623bc3cf91e6b78494d138d2474d97926b9374f19713fa30aa2bceffb14` | `…/agent-ab90c52a20c4cc84e.jsonl`; 33 records, all `claude-opus-5-5`; SHA-256 `bbb79d67742a5cb02306e86aca67754694c63369f2e2a511feff1e1188c32c5d` |
| Verified as Opus | Yes | Yes |
| Result | 0 blocker, 3 major, 13 minor, 1 question | 0 blocker, 1 major, 10 minor, 2 questions |

Reviewer limits: neither could read `~/.claude`, run the script, or check git
state; those items are "observed here by the main session" only.

**Round 1** reported re-deriving A, B and C, the D and E counterexamples, the CE
values and the symmetry example by hand and finding the mathematics correct. Its
findings concerned the scope of E counterexample (i), the Round 2 brief (which
had not yet been read; it has now been, section 9), the "UNVERIFIED" label on K5
and P7 (now marked †, section 10), and a set of quotation, attribution, wording
and coverage slips.

**Round 2** (changed parts) found one major error introduced or left in
section 6 (the sharpness formula held only for B ≤ A) and minor issues: the
unstated reference map in E, the scope of the D counterexample (not
near-parallel), a tautological midpoint assertion and overclaiming docstrings in
the script, imprecise descriptions of the script's exactness and coverage, the
CE-value attribution, an SS-8 self-contradiction, a miscounted preamble in
section 10, the endpoint-branch wording, the header and this section
overstating closure, and the NP-4 citation. Its questions asked whether
Round 1 finding F2 stated claim C's bound (it stated the ½ bounds; section 6)
and whether section 10 should cross-reference the rejection of D (it now does).

**Disposition.** The Round 1 findings and the Round 2 findings and questions
were addressed in this version; the one Round 1 suggestion not taken is an
explicit assertion that the sharp family attains (σ‖v‖/2)·cos θ in general
(instead the record states the instances asserted, and now the B ≤ A condition).
**The edits made in response to Round 2 were not reviewed**: the maximum of two
review rounds had been used. In particular the final script
(sha256 above), the added sharpness-family, near-parallel-D and rewritten
exactly-parallel checks, and the rewritten sections 6, 7, 10, 11, 12 and 14 have
had no independent review. They were verified only by running the script and by
the main session's own re-reading.

The record has not been staged, committed or pushed.
