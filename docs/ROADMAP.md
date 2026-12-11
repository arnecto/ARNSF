# ARNSF Roadmap

Version 0.17 — 2026-11-24 (Stage 2 scope closed, ADR-035: G-12 not in Stage 2, Math Core scope, `tryClosestPoints(Line, Line)` deferred, UNVERIFIED sign-off policy; geometry decision G-10 approved — not implemented, ADR-034; G-7, G-8, G-9 and G-11 approved 2026-11-22 — not implemented, ADR-029/030/031/032/033; G-1 … G-6 and G-13 approved 2026-11-21, ADR-026/027/028).

Phases are ordered by dependency, not by calendar. Each phase has **exit
criteria** that are checkable; a phase is done when they pass, not when a date
arrives. No phase promises performance numbers — performance *baselines* are
recorded, and targets are set only after baselines exist.

ARNgine integration can start against any finished phase; ARNSF does not wait
for ARNgine and never depends on it.

### Documentation hierarchy

1. [MASTER_ROADMAP.md](MASTER_ROADMAP.md) — strategic stages and the overall
   order of development (ARNSF → ARNgine → ARN Studio). It is the source of
   truth for *what* each stage covers and in which order stages are done.
2. **This document** — technical phases, milestones, sub-tasks, acceptance
   criteria and the current implementation status.
3. [DECISIONS.md](DECISIONS.md) — architecture decisions (ADRs).
4. [ARCHITECTURE.md](ARCHITECTURE.md),
   [TECHNICAL_SPECIFICATION.md](TECHNICAL_SPECIFICATION.md),
   [DEPENDENCIES.md](DEPENDENCIES.md) — specifications of the components.

The Master Roadmap is not copied here; the mapping below links its stages to
the technical phases.

## Resume here

Current handoff note, **replaced** (not appended to) at the end of each task.
Recorded 2026-12-11; verify against Git before relying on it.

**Repository state**
- `main` at `561301c`, pushed; equals `origin/main` (2026-12-11). Commits of
  2026-12-11: `cae3b87` (docs: ADR-037, approvals, spec, English MASTER_ROADMAP),
  `e7ea5a0` (Matrix4 analysis), `5b1d154` (Vector2, Vector4, Euler code and
  tests), `efffc21` (evidence harness), `061f431` (clang-format 22),
  `561301c` (clang-tidy `auto`).
- Not committed: `.claude/settings.local.json` (local settings) and the generated
  `experiments/matrix4_evidence/output/` and `output_B_C/` (about 14 MB; the
  scripts reproduce them). This `Resume here` update is committed separately.
- **CI:** run `48874994267` on `561301c` passed all jobs (MSVC, GCC, Clang with
  libstdc++ and libc++, no-exceptions, sanitizers, consumer, benchmarks-smoke,
  static-checks). The first run on `efffc21` failed only static-checks
  (clang-format, then clang-tidy `modernize-use-auto` in `euler.hpp`); both were
  fixed in `061f431` and `561301c`.

**Status**
- ARNSF Stage 2 (Math Core) is **IN PROGRESS** (see Stage 2 below).
- Matrix4 Numerical Analysis Stages 1 (2×2 minors) and 2 (determinant) are
  **CLOSED** by owner sign-off (2026-12-08):
  [closure record](analysis/matrix4/CLOSURE_STAGES_1_2.md). These are sub-stages
  of that analysis, not stages of this roadmap or the Master Roadmap. The
  sign-off is not independent verification; inverse and condition-estimation
  accuracy are not established.
- T2 specification (spec §8.4.1–§8.4.7): **partly approved** (`Vector2`,
  `Vector4`, Euler angles, 2026-12-11; **implemented, tested and passing CI**,
  see Implementation status below); `Matrix4` part 1 (without inversion) approved 2026-12-11, not implemented; the inversion stays a
  **DRAFT, not approved, not implemented, non-normative.** A pre-approval audit found that the reference
  inversion sequence can accept an exactly singular matrix (finding F1); the
  owner approved a residual nonsingularity certificate (Option B, OB-1 … OB-5)
  on 2026-12-09.
- **Proof review (2026-12-11).** The written proof
  ([analysis](analysis/matrix4/RESIDUAL_CERTIFICATE_DRAFT.md)) had two
  independent Opus rounds (hand derivation only): Round 1 0 BLOCKER / 1 MAJOR /
  6 MINOR, Round 2 0 / 1 / 5. The mathematics was re-derived and confirmed. The
  findings were corrected in the spec and the draft; **the last corrections
  were not reviewed**, and the gate's two Opus rounds are used up. The reviews
  are not owner approval.
- **Compiled evidence (2026-12-11, experimental, non-normative).** An evidence
  harness under `experiments/matrix4_evidence/` was built and run
  ([RESULTS_B_C.md](../experiments/matrix4_evidence/RESULTS_B_C.md)) on **MSVC
  19.51 x64 only**. Nine configurations finished with no failed check (about
  1.58 million assertions each): no exactly singular matrix accepted, exponent
  and guard boundaries as in the proof, FMA contraction took effect with all
  bounds held, and the single-stored-`N`/`B` hook found no consumer reading a
  bit pattern other than the stored one. The harness's own Opus review (a new
  evidence gate, Round 1, model verified): 0 BLOCKER / 1 MAJOR / 7 MINOR; the
  report text was corrected, the code was **not** changed and **not** rerun, and
  no second Opus round ran. The routine Sonnet review was **not run** (the
  router refused it).
- **Limits of that evidence.** GCC, Clang, MSVC 19.52 and AArch64 were not run
  (not installed); the two `/Od` runs did not finish and are not evidence;
  B7 and checklist C items C1, C3 … C5 were not run. Several tests are weak:
  the platform `scalbn` never honoured DAZ/FTZ on the probed inputs, so the
  mechanism that makes the exponent range necessary was never triggered; B4
  accepted every input. It does not satisfy OB-5 and no configuration is yet a
  "supported configuration" in the sense of spec §8.4.4.
- **Observation needing an owner decision.** Under `/fp:contract /arch:AVX2`
  two compiled copies of the certificate (the `volatile` and the plain
  instantiation) gave different `ρ̂` bits on identical stored `B` and `N` in
  about 10 000 evaluations. Model M2 allows this and the exact bounds held for
  both, but "single stored `N`/`B`" does not give a single `ρ̂`. A second
  evaluation (for example the level-2 assertion of `inverse(m)`) can therefore
  disagree with `tryInverse` near `ρ̂ = 1/2`, which bears on the contract
  "the result equals that value". How often this flips accept/reject was not
  measured.

**Owner decisions (details in spec §8.4.4 and §8.4.7)**
- MC-1 … MC-7 (2026-12-09; MC-3 in ADR-036): scalar `Vector2` `cross`, no
  vector-size conversions or swizzles, cofactor/adjugate on a power-of-two
  scaled copy, full affine helper set, 24 Euler orders in one enum without a
  default order, `τ = 64·ε`, `third = 0`, snapped `second`, no flag. The
  closure record's §2 sequence is the `Matrix4` inversion operation order,
  normative when T2 is approved (ADR-036); it carries no accuracy guarantee.
- OB-1 … OB-4 (2026-12-09, confirmed final 2026-12-11): residual certificate
  `B·N − I`, nonsingularity only; `ρ̂ ≤ 1/2` and guard `κ̂ ≤ 1/(16·ε_T)`;
  exponent check `float` `−103 ≤ e ≤ 119`, `double` `−970 ≤ e ≤ 1015`
  regardless of DAZ/FTZ; `inverse(m)` uses the same certified path. OB-5: T2
  stays a draft until separate proof review, compiled-C++ tests on supported
  configurations and platform checks.
- D2: single stored `N`/`B` through `volatile` storage (candidate S2) as an
  evidence-based, per-configuration guarantee. D3: round-to-nearest-only is a
  documented consumer precondition. A1: the Opus reviews count as the
  independent proof review, confirmed only by compiled tests. The
  `tryInverse(m)·m ≈ I` test is an empirical sanity check only;
  `#error`/`static_assert` checks apply to the whole of `matrix4.hpp`; the
  exponent check is asserted at level 1 of `inverse(m)`. One ADR will record
  MC and OB decisions together when T2 is approved, not before.
- The 16-step reference sequence is retained unchanged in the spec; the draft
  sequence has 21 steps. Not normative. `Matrix3::tryInverse` and
  `tryAffineInverse` are not covered by this analysis.

**ADR-037 (Accepted by the owner, 2026-12-11; not implemented).** Records the
fidelity target (physically plausible, game-grade, not engineering-grade) and a
simplified `Matrix4` inversion: it keeps the residual check, the exponent-range
check as defence in depth (no guarantee under FTZ/DAZ) and a source-level
one-evaluation rule; retires `volatile` (D2) and "supported configuration";
amends OB-3 and OB-4; replaces OB-5 for inversion by CI acceptance criteria
(contraction effective and off, fusion probe, injected F1 test); and allows T2
to be approved in parts (Vector2, Vector4, Euler and optional parts separately
from `tryInverse`, `inverse`, `tryAffineInverse`). Two Opus review rounds; all
findings were applied, and **the corrections after Round 2 were not reviewed**
(rounds used up). The specification (§8.4.1, §8.4.4, §8.4.7) was rewritten to
match.

**Implementation status (Vector2, Vector4, Euler; 2026-12-11).** Done: the three
headers as specified, unit tests (float and double), six assert-failure tests,
a configure-time test that `euler.hpp` rejects `/fp:fast`, smoke and consumer
additions. **Checks that ran (MSVC 19.51 x64, Ninja presets):** `debug` (assert
level 2), `release` (0), `checked` (1), `relwithdebinfo` (0): CTest 21/21 each,
math tests 585501 assertions in 130 test cases (134 at level 0, which adds the
level-0 tests); the consumer project built and passed in Debug and Release.
Mutation check: eight deliberate defects in `euler.hpp` (sign, sigma, tau,
intrinsic/extrinsic swap, wrap) each made a test fail.
**Also run (2026-12-11, by the chat session, in WSL Ubuntu on a clean copy of the
tree, build directories outside it):** GCC 15.2 and Clang 21.1 (libstdc++), Debug:
21 of 21 CTest tests pass, including `static_source_checks` (an earlier run on a
dirty copy had failed it because of build directories inside the copied tree).
Clang with libc++ (Debug): 21 of 21. The `no-exceptions` configuration (Release,
`ARNSF_DISABLE_EXCEPTIONS`) with GCC and Clang: 1 of 1. GCC and Clang with
`-fsanitize=address,undefined` (Debug): all tests pass on the earlier dirty copy
(GCC 19 of 19, static check excluded; Clang had no failure, its total was not
read); not rerun on the clean tree. Release for GCC and Clang was run on the
dirty copy only (termination tests skipped at level 0, as expected).
`FLT_EVAL_METHOD != 0`: a new configure-time probe (`x87_eval_method` in
`EulerConfigChecks.cmake`, with `config/eval_method_probe.cpp`) compiles
`euler.hpp` with `-m32 -mfpmath=387 -mno-sse` and requires the header's own
`#error`; it passed on GCC and Clang (it checks first that the flags really give
`FLT_EVAL_METHOD != 0`, otherwise it is skipped). By hand with MSVC 19.51 x86
(`/arch:IA32`): `euler.hpp` is rejected with the same `#error`, and compiles with
the default SSE2 x86 code generation; this is not an automated test. Toolchain
versions differ from the README's CI toolchains (GCC 14.2, Clang 19.1).
**Since then (CI):** all jobs of run `48874994267` passed on the README toolchains.
**Not run:** the full x86 (32-bit) test suite on any compiler, the `no-exceptions`
configuration with tests (the preset builds none), MSVC 19.52 (not installed; only 19.51);
micro-benchmark
baselines (§8.4.7 Integration row; benchmark preset not run);
the `-ffast-math` and `-ffinite-math-only` probes passed on GCC and
Clang (configure step), the `/fp:fast` probe on MSVC. Accuracy stays UNVERIFIED
(ADR-035); test tolerances are justified checks.
**Reviews.** `Vector2`/`Vector4`: ROUTINE, `arnsf-reviewer-sonnet` (model
`claude-sonnet-5-5` in the transcript): 0 BLOCKER / 0 MAJOR / 4 MINOR; the three
test-coverage and comment findings were applied, the fourth (spec wording of
"equal to `minLength`") left as the spec words it. Euler: CRITICAL,
`arnsf-reviewer-opus` Round 1 of 2 (model `claude-opus-5-5` in the transcript):
0 BLOCKER / 0 MAJOR / 2 MINOR, mathematics re-derived and confirmed; the
findings on the identity-test strictness, probe comment and diagnostic regex
were applied; the `FLT_EVAL_METHOD` probe was added later by the chat session (see above). The
post-review test edits were not re-reviewed (no second round used). Reviews are
not owner approval.
**Spec questions closed (owner, 2026-12-11):** `long double` follows the `digits`
rule (24 or 53); §8.4.4 and §8.4.7 were aligned. The `FLT_EVAL_METHOD` gap was
closed by a probe (GCC and Clang) and a manual MSVC x86 check.

**Next task:** implement `Matrix4` part 1 (approved 2026-12-11), through the
review gates; then the owner's decision on the inversion part. Nothing else is
authorized.

**Waiting on owner**
- Whether to reword MASTER_ROADMAP §1, §2 and §8 for the fidelity target; the
  approval of the `Matrix4` inversion later.
- Approval of the T2 specification as a whole, or of its parts separately. The
  `ρ̂` disagreement between certificate copies is recorded as a documented limit
  (ADR-037 item 8); the further evidence work is covered by the acceptance
  criteria of ADR-037 item 9 and the harness stays in `experiments/` as
  historical reference.

**Separate investigation (not part of T2; needs its own task)**
- `Matrix3::tryInverse`, hypothesis, not reproduced: a NaN in the computed
  inverse may go undetected and the matrix be accepted.
- `Matrix3::tryInverse`, observed in a Python emulation of `float` arithmetic
  (not preserved, not compiled C++): with a subnormal determinant,
  `s·I` for `s` near `2·10⁻¹⁵` was accepted with an inverse wrong by about 6%.

**Authorized (owner, 2026-12-11):** implementation of `Vector2`, `Vector4` and
the Euler angles as specified in §8.4.2, §8.4.3, §8.4.5 and §8.4.6; done as
described above, committed and pushed, CI green.
The approval preceded the independent review (Euler had one Opus round and
`Vector2`/`Vector4` one Sonnet review, see Reviews). **Also authorized (owner, 2026-12-11):** `Matrix4` part 1 (without inversion:
storage, algebra, determinant, affine helpers except `tryAffineInverse`, and the
header-wide compile-time checks), as specified in §8.4.4 and the matching §8.4.7
rows; not started. One Opus review round of that part on 2026-12-11 (model
verified; hand derivation only): 0 BLOCKER, 1 MAJOR (header-wide compile checks
were outside the part), 5 MINOR (weak determinant tests, no no-FMA rule,
overflow note, `transformDirection` reading, missing tests); all applied, plus
`isAffine` precondition at level 1; **the corrections were not re-reviewed**.
**Not authorized:** the inversion (`tryInverse`, `inverse`, `tryAffineInverse`)
and geometry. Next owner decisions: approval of the inversion part (with the
ADR-037 item 9 criteria); whether to reword MASTER_ROADMAP §1, §2 and §8.

**Boundaries**
- Preserve all accepted architectural and mathematical decisions.
- Proposed ADRs are not accepted decisions ([DECISIONS.md](DECISIONS.md)).
- Do not reopen Matrix4 Numerical Analysis Stages 1–2 unless a concrete
  contradiction is found.

---

## Master Roadmap ↔ technical roadmap

Status values: **COMPLETE**, **IN PROGRESS**, **NOT STARTED**, **PARTIAL**,
**UNVERIFIED**. A stage is COMPLETE only when every item of that stage in the
Master Roadmap is met; finishing M0 does not complete a stage by itself.
Status evidence: M0 and stage 1 — commit `0129dd5`, CI run `44941626503` (recorded 2026-11-21). Stage 2 is IN PROGRESS, with its scope closed by ADR-035. For the latest commit and CI state see [Resume here](#resume-here).

| Master Roadmap stage | Technical phases / milestones | Status |
|---|---|---|
| 1. Foundation | M0 (Phase 0 part) | **COMPLETE** — recorded 2026-11-21 on owner confirmation (see Stage 1 below) |
| 2. Math Core | M0 (math-core part of Phase 1) + Phase 1 (remainder, math part) | **IN PROGRESS** — see Stage 2 below |
| 3. Physics & Dynamics | Phase 2 (single rigid body, mass properties per D5); joints in Phase 4 | NOT STARTED |
| 4. Collision System | Phase 3 (detection); collision response in Phase 4 | NOT STARTED |
| 5. Materials & Structural Physics | Phase 4 (surface materials), Phase 5 (bulk materials, node-beam) | NOT STARTED |
| 6. Deformation System | Phase 5 (plasticity, damage, breakage), Phase 6 (rigid–deformable interaction) | NOT STARTED |
| 7. Numerical Solvers | `numerics` (Phase 2), constraint solver (Phase 4), node-beam integrator study (Phase 5, ADR-019) | NOT STARTED |
| 8. Performance & Optimization | Phase 7; M0 laid foundations (allocation counter, benchmark harness, profiling switch) | NOT STARTED |
| 9. ARNSF v1.0 | Future (install/export, API stability from 1.0, public release); license already decided (ADR-022) | NOT STARTED |

### Owner decisions on stage scope (2026-11-21)

These decisions interpret items of the Master Roadmap; the Master Roadmap
itself is unchanged.

**D1 — Configuration (stage 1).** Stage 1 "Configuration" covers CMake build
configuration, compile-time options and configuration flags, configuration
compatibility checks between ARNSF and its consumers, and the basic
library-level configuration mechanisms required for reliable builds and usage.
Runtime configuration structures and module-specific runtime settings
(including the proposed ADR-024 scope) are **not** stage 1 requirements; they
are introduced when the relevant modules and their configuration needs are
designed. ADR-024 keeps its status (Proposed).

**D2 — CD (stage 1).** Stage 1 "CD" means automated build validation and
preparation of verified build outputs for internal use: automated builds,
automated tests, validation of the supported build configurations, and
availability of verified CI build artifacts where appropriate. Public releases,
package distribution, installation infrastructure and publishing ARNSF for
external consumers are **not** stage 1 requirements; they belong to stage 9
(ARNSF v1.0).

**D3 — Geometry scope (stages 2 and 4).** General-purpose mathematical
geometry belongs to stage 2: geometric primitives and operations independent of
collision detection — distances and projections, closest-point operations,
basic geometric intersections, operations on points, directions, lines and
planes. Stage 4 owns collision-specific functionality: collision bounding
volumes, broad- and narrow-phase detection, contact generation, collision
response. The `geometry` module may be implemented in stage 2 and reused by
stage 4; functionality is not duplicated between stages. Module placement
(ARCHITECTURE §2) is unchanged: a stage decides *when* a capability is
delivered, the architecture decides *which module* holds it.

**D4 — CI build artifacts (stage 1; resolves O-14).** CI build artifacts are
**not** a stage 1 requirement. The existing automated builds, automated tests
and validation of the supported configurations are sufficient for stage 1, and
the absence of published artifacts does not block it. Storing or distributing
internal build artifacts may be revisited when a concrete need appears. Public
releases, packaging and installation remain in stage 9.

**D5 — Sphere, box, capsule and mass properties (stages 2–4; resolves O-13).**
- Stage 2 (Math Core): sphere, box and capsule as general geometric
  primitives — mathematical representation and basic geometric operations,
  independent of collision detection.
- Stage 3 (Physics & Dynamics): mass properties — mass, center of mass and
  inertia tensor — computed from the stage 2 primitives.
- Stage 4 (Collision System): sphere, box and capsule used as collision shapes —
  collision-specific representation and operations, integration with
  collision detection and collision queries.

Each primitive type is defined once (stage 2, module `geometry`); stage 3 and
stage 4 use it and add only their own functionality, without new copies of the
types.

**CI audit against D2** (`.github/workflows/ci.yml`, run `44919316266`):

| D2 element | Status | Evidence |
|---|---|---|
| Automated builds | COMPLETE | Workflow runs on every push to `main`, every pull request and on manual dispatch |
| Automated tests | COMPLETE | `ctest` in every build job; consumer, static-check and benchmark-smoke jobs |
| Validation of supported build configurations | COMPLETE | 16 required jobs: MSVC Debug/Release (multi-config), GCC debug/release/checked/relwithdebinfo, Clang and Clang + libc++ debug/release, ASan+UBSan, no-exceptions (GCC, Clang), consumer (Linux, Windows) |
| Verified CI build artifacts where appropriate | NOT REQUIRED (D4) | The workflow publishes no artifacts; per D4 this does not block stage 1 |

**Geometry component assignment under D3** (from TECHNICAL_SPECIFICATION §8.5
and the Master Roadmap):

| Component | Stage | Basis |
|---|---|---|
| Primitives for points, directions, lines, rays, segments, planes, triangles | 2 | D3: operations on points, directions, lines and planes; triangles are planar primitives used by closest-point and intersection operations |
| Distances and projections (point–line, point–segment, point–plane) | 2 | D3 |
| Closest points (point–segment, segment–segment, point–triangle) | 2 | D3; spec §8.5 "closest points" |
| Basic intersections (ray/segment/line vs. plane and triangle) | 2 | D3 |
| Bounding volumes (AABB, bounding sphere) | 4 | D3; Master Roadmap stage 4 "Bounding Volumes" |
| Support functions, GJK distance, EPA/SAT penetration, convex hull and triangle-mesh collision shapes | 4 | D3: narrow-phase detection |
| Ray/shape casts and overlap queries against collision shapes | 4 | D3: collision detection; spec §8.7 scene queries |
| Sphere, box and capsule as general primitives: representation and basic geometric operations | 2 | D5 |
| Mass properties of the stage 2 primitives (mass, center of mass, inertia tensor) | 3 | D5; Master Roadmap stage 3 "Mass", "Inertia Tensor" |
| Sphere, box and capsule as collision shapes: collision-specific representation and operations, collision queries | 4 | D5 |

Before any stage 2 geometry is implemented, the primitive types and their
conventions must be specified in TECHNICAL_SPECIFICATION §8.5.

### Stage 1 — Foundation: item by item

| Master Roadmap item | Status | Evidence / what is missing |
|---|---|---|
| GitHub repository setup | COMPLETE | Private repository `arnecto/ARNSF`, branch `main` |
| CMake and project structure | COMPLETE | `CMakeLists.txt`, `cmake/`, `CMakePresets.json`, `libs/` layout (ARCHITECTURE §4); M0-AC-02, -03 |
| C++23 | COMPLETE | ADR-001; CI on GCC 14.2, Clang 19.1 (libstdc++ and libc++), MSVC 19.51/19.52 |
| Basic logging | COMPLETE | `arnsf/core/log.hpp`; M0-AC-14 |
| Configuration | COMPLETE (scope per D1) | CMake options and presets (spec §11.2, M0-AC-02/-03); compile-time configuration `ARNSF_ASSERT_LEVEL` / `ARNSF_ENABLE_PROFILING` propagated as PUBLIC definitions (spec §11.3); consumer compatibility check: `config.hpp` `#error`s, MSVC `detect_mismatch`, link-time check symbol, `consumer.config_mismatch_fails_to_link` (M0-AC-08). Runtime configuration (ADR-024) is out of stage 1 scope per D1 |
| Error handling | COMPLETE | `arnsf/core/error.hpp`, `assert.hpp`; M0-AC-12, -13 |
| Unit testing | COMPLETE | Catch2 v3 (ADR-014), CTest, termination/smoke/consumer tests; M0-AC-05 |
| CI/CD | COMPLETE (scope per D2, D4) | Automated builds, automated tests and validation of supported configurations: COMPLETE (CI audit above, M0-AC-05). CI build artifacts are not required at stage 1 (D4). Releases, packaging and installation are stage 9 per D2 |
| Documentation | COMPLETE | README and `docs/` (see the hierarchy above) |
| M0 (implements stage 1) | COMPLETE | All 22 M0 acceptance criteria PASS, including the M0-AC-22 benchmark baseline (see M0 status) |

**Stage 1: COMPLETE** — recorded 2026-11-21 on owner confirmation. Every item
in the table above is met under owner decisions D1, D2 and D4; evidence: M0
(all 22 acceptance criteria PASS) at commit `0129dd5`, CI run `44941626503`.
The next stage is stage 2 (Math Core).

Decided (2026-11-21): "Configuration" scope (D1), "CD" scope (D2), CI build
artifacts not required (D4).

### Stage 2 — Math Core: item by item

| Master Roadmap item | Status | Evidence / what is missing |
|---|---|---|
| Vector2 | NOT STARTED | Planned in Phase 1 (remainder); scope per ADR-035, detailed specification (task T2, spec §8.4) drafted, awaiting owner approval |
| Vector3 | COMPLETE | `vector3.hpp`, `test_vector3.cpp`; M0-AC-16, -17 |
| Vector4 | NOT STARTED | Planned in Phase 1 (remainder); scope per ADR-035, detailed specification (task T2, spec §8.4) drafted, awaiting owner approval |
| Matrix3 | COMPLETE | `matrix3.hpp`, `test_matrix3.cpp`; M0-AC-16, -17 |
| Matrix4 | NOT STARTED | Planned in Phase 1 (remainder); scope per ADR-035 (general column-major 4×4 with `tryInverse` and affine helpers), detailed specification (task T2, spec §8.4) drafted, awaiting owner approval |
| Quaternion | COMPLETE | `quaternion.hpp`, `test_quaternion.cpp`; M0-AC-16, -17 |
| Transform | COMPLETE | `transform.hpp`, `test_transform.cpp`; M0-AC-16, -17 |
| Coordinate systems | **PARTIAL** | Frames, notation and composition (spec §8.1–8.2) implemented and covered by the five convention tests. Euler-angle conversions with named conventions (Phase 1 remainder) not implemented |
| Geometric operations | **PARTIAL** (scope per D3, D5) | Algebraic operations exist (dot, cross, rotate, apply, compose, inverse). The stage 2 general-purpose geometry of D3 and D5 (primitives including sphere, box and capsule; distances, projections, closest points, containment, basic intersections) is drafted in spec §8.5 — decisions G-1 … G-6 (ADR-026, ADR-028) and G-13 (ADR-027) approved; G-7 (numerical accuracy, ADR-029) **APPROVED — NOT IMPLEMENTED**; G-9 (module form: hybrid static library, ADR-030, clarified by ADR-031) approved; G-11 (public API shape, ADR-032) approved; G-8 (boundary inclusion: closed sets, ADR-033) approved; G-10 (segment and line pair closest points, ADR-034) approved; G-12 closed — not in Stage 2 (ADR-035); `tryClosestPoints(Line, Line)` deferred from Stage 2 (ADR-035) — and not implemented; no G-7 regression test has been executed. Mass properties belong to stage 3, collision-specific geometry to stage 4 |
| Numerical accuracy | **PARTIAL** | Rules of spec §8.4 (no global epsilon, scaled normalization, relative condition limit, justified tolerances) implemented and tested for the M0 types; still needed for Vector2, Vector4, Matrix4 |
| Tests of math operations | **PARTIAL** | Unit, property and convention tests pass in CI for the M0 types; tests for the remaining types are missing |

**Stage 2 remaining work:**
1. `Vector2`, `Vector4`, `Matrix4` with the conventions, comparison and
   threshold rules of spec §8.2/§8.4, with unit and property tests. Scope per
   ADR-035: `Vector2` and `Vector4` as aggregates following the `Vector3`
   rules; `Matrix4` general column-major 4×4 with `tryInverse` and affine
   helpers. Their detailed specification (task T2, spec §8.4) is drafted and
   must be approved first.
2. Euler-angle conversions: one generic algorithm covering all 12 axis
   sequences, each explicitly identified as intrinsic or extrinsic (ADR-035);
   specification drafted in task T2 (spec §8.4), awaiting approval.
3. General-purpose geometry per D3 and D5: the specification is drafted in
   spec §8.5; G-1 … G-6 (ADR-026, ADR-028) and G-13 (ADR-027) are approved;
   G-7 (ADR-029) is **APPROVED — NOT IMPLEMENTED** (spec §8.5.6); G-9
   (ADR-030) is approved: `arnsf_geometry` will be a hybrid static library
   (spec §8.5.2), not yet created; G-11 (ADR-032) is approved: free function
   templates for every operation (spec §8.5.5). Geometry implementation has
   not started. G-8 (ADR-033) is approved: closed sets, G-7 unchanged, `contains`
   numerically UNVERIFIED (spec §8.5.5.3). G-10 (ADR-034) is approved:
   segment-pair closest points (spec §8.5.5.2, §8.5.6.13); floating-point
   accuracy UNVERIFIED; `tryClosestPoints(Line, Line)` is deferred from
   Stage 2 (ADR-035; its ADR-034 contract stays on record), while
   `closestPoints(Segment, Segment)` and `distance(Segment, Segment)` remain
   in Stage 2; `distance(Line, Line)` is deferred. G-12 is closed: surface
   variants are not in Stage 2 and volume/area move to stage 3 (ADR-035).
   Next:
   implementation with the tests of spec §8.5.7, including test FP2 in a
   dedicated, isolated contraction-enabled test build of ARNSF (a testing
   exception; the production configuration keeps contraction disabled,
   ADR-015; ADR-031). Geometry templates support `float` and `double` only
   (spec §8.5.2, ADR-031).
4. Micro-benchmark baselines for the new types (Phase 1 exit criterion).
5. Full CI run on the final commit, then record stage 2 here.

**Stage 2 sign-off policy (ADR-035).** Stage 2 may be declared complete when
all in-scope functionality is implemented and its specified mandatory tests
pass. Numerical accuracy items marked UNVERIFIED in TECHNICAL_SPECIFICATION may
remain unresolved at sign-off, provided each stays documented as UNVERIFIED and
is never presented as mathematically established or guaranteed; their
derivations and accuracy validation are future work. The policy does not waive
implementation correctness, the required tests or compliance with approved
contracts. (This is the specification's numerical status label, not the
ROADMAP status value UNVERIFIED.)

**Dependencies:** stage 2 starts after stage 1 is confirmed. Specifying the
stage 2 geometry primitives (spec §8.5) precedes their implementation. Stage 3
(Physics & Dynamics) starts only after stage 2 is complete; its mass
properties build on the stage 2 primitives (D5).

**Recorded discrepancies between the two roadmaps** (not resolved here):
- ~~Geometric primitives/queries: technical Phase 1 vs. Master stage 4
  (Bounding Volumes).~~ Resolved by owner decisions D3 and D5 (2026-11-21).
- Collision response: Master stage 4; technically it needs the constraint
  solver of Phase 4, which the Master Roadmap lists under stage 7 (Constraint Solvers).
- Numerical solvers: Master stage 7 comes after deformation (stage 6); the
  technical plan builds the needed solvers inside Phases 2, 4 and 5.
- Node-beam models: Master stage 5; technically developed together with
  deformation in Phase 5.

---

## M0 — Foundation + Math core (first milestone)

M0 = Phase 0 (foundation) + the math-core part of Phase 1. It contains **no
physics code**. Section references (§) point to
[TECHNICAL_SPECIFICATION.md](TECHNICAL_SPECIFICATION.md).

### M0 entry gate (owner)

Implementation starts only after the owner has recorded a disposition for
ADR-001, ADR-002, ADR-009, ADR-010, ADR-011, ADR-014, ADR-015, ADR-018 and
ADR-023. **Recorded 2026-11-21: all nine Accepted** (ADR-014: Catch2 v3). See
[DECISIONS.md — Owner disposition record](DECISIONS.md#owner-disposition-record).

Also decided by the owner: namespace `arnsf`, targets and namespaces
`arnsf::core` and `arnsf::math`, GitHub Actions with Clang + libc++ as a
required CI configuration (ADR-025), Apache-2.0 (ADR-022). **Not** an M0
prerequisite: the copyright holder line (O-10).

M0 code also implements ADR-003, ADR-005, ADR-008, ADR-012, ADR-013 and
ADR-017. **Recorded 2026-11-21: all six Accepted** (ADR-017 with owner
constraints: Google Benchmark optional and build-time only). Every ADR that M0
implements is Accepted, so the entry gate is satisfied.

### M0 scope — included

| Area | Content | Spec |
|---|---|---|
| Build | Top-level CMake, `cmake/` helpers, `arnsf_add_module()`, presets, compiler flags, configuration propagation and mismatch detection | §11.1–§11.5 |
| CI | All required GitHub Actions jobs | §11.6 |
| `core` | `config.hpp`; assertions and handler; `Error`/`ErrorCode`/`Result<T>`; logging; `Handle<Tag>` and `HandleTable<Tag>`; `Real`; platform `static_assert`s; `ARNSF_ENABLE_PROFILING` value and its propagation only | §6, §7.1, §4.2, §11.3 |
| `math` | `Vector3`, `Quaternion`, `Matrix3`, `Transform` (float and double) and the scalar utilities they need | §8.2, §8.4 |
| Tests | Unit and property tests (Catch2), termination tests, no-exceptions smoke executable, consumer project, header self-containment, static source checks | §10.3–§10.6, §6.5, §11.5 |
| Test support | Approximate-comparison helpers, deterministic RNG, allocation counter, Windows dialog suppression | §10.4–§10.6 |
| Benchmarks | Optional Google Benchmark integration behind `ARNSF_BUILD_BENCHMARKS` (build-time only, ADR-017), micro-benchmarks of M0 math operations, metadata | §9.8, §11.2 |
| Docs | Minimum compiler versions in README; assumption and ADR updates | §14 |

### M0 scope — explicitly NOT included

- `Vector2`, `Vector4`, `Matrix4`, Euler-angle conversions (Phase 1, after M0).
- The `geometry` module and every other module besides `core` and `math`.
- Any physics: dynamics, collision, deformation, materials, world.
- **Install/export and package distribution** (`find_package` config, package
  config files, CPack, vcpkg manifest).
- Profiling scopes and profiler backends (Tracy).
- Examples beyond the smoke executable.
- Tier-2 CI jobs (macOS, Linux arm64) as acceptance criteria.
- Zero-allocation tests of simulation steps (Phase 2; only the counter is in M0).
- Coverage thresholds (coverage may be reported; a threshold is set only after
  a first measurement).

### M0 acceptance criteria

Every criterion is checked automatically in CI unless marked *(manual)*.

| Id | Criterion | Verification | Depends on |
|---|---|---|---|
| M0-AC-01 | Owner dispositions recorded for the ADRs in the entry gate *(manual)* | Status column in DECISIONS.md | — |
| M0-AC-02 | `cmake --preset <p>`, `cmake --build --preset <p>`, `ctest --preset <p>` succeed for every preset used in CI; targets `arnsf::core` and `arnsf::math` exist; no target outside `core`/`math` exists in `libs/` | CI jobs | AC-01 |
| M0-AC-03 | Presets exist: debug, checked, release, relwithdebinfo, asan-ubsan, no-exceptions, and a Visual Studio multi-config preset; each is used by at least one CI job | `cmake --list-presets`; CI workflow | AC-02 |
| M0-AC-04 | Zero compiler warnings with `ARNSF_WARNINGS_AS_ERRORS=ON` on every Tier-1 job | CI | AC-02 |
| M0-AC-05 | All required jobs of §11.6 pass, including `linux-clang-libcxx` | GitHub Actions | AC-02 |
| M0-AC-06 | `tests/consumer` (separate CMake project) adds ARNSF with `add_subdirectory`, links `arnsf::core` and `arnsf::math`, builds and runs on Linux and Windows, with the ARNSF source in a path containing a space | `consumer` job | AC-02 |
| M0-AC-07 | FP-contraction test: inputs held in `volatile` variables, chosen so that `fma(a, b, c) ≠ a*b + c`; the library's compile flags produce the unfused result on every Tier-1 job (resolves A-3) | Unit test | AC-02 |
| M0-AC-08 | Configuration propagation: consumer TUs see the same `ARNSF_ASSERT_LEVEL` as `arnsf_core`; the Visual Studio job shows level 2 in Debug and 0 in Release from the default; a deliberately mismatched consumer **fails to link** (expected-failure build) | Unit test + `consumer` job | AC-06, §11.3 |
| M0-AC-09 | `no-exceptions-gcc` and `no-exceptions-clang`: `libs/*` and `tests/smoke/no_exceptions` build with `-fno-exceptions` and without Catch2; the smoke executable exits with 0 | CI jobs | AC-02, §6.5 |
| M0-AC-10 | Static source checks pass: no `throw`/`try`/`catch`/`.value()`/`malloc`-family in `libs/`; include rules for `core` and `math` hold; each inline exception carries a reason | `static-checks` job + CTest | §11.5 |
| M0-AC-11 | All tests except label `alloc` pass under ASan + UBSan with `-fno-sanitize-recover=all` | `sanitizers` job | AC-02 |
| M0-AC-12 | Assertions: handler receives expression, file and line; library calls `std::abort()` after the handler returns; each termination test is a separate executable with `WILL_FAIL TRUE` and a `TIMEOUT`, and passes; the level-0 side-effect test passes in Release (0 evaluations), Checked and Debug (1 evaluation); no Windows dialog appears (job completes within its timeout) | Termination tests + unit test | §6.3, §10.4 |
| M0-AC-13 | `Error`: `static_assert`s for trivially copyable and standard layout; creating, copying and returning an `Error` through `Result<T>` performs 0 allocations; the `ErrorCode` categories of §6.2 exist; `core` headers contain no module-specific error enum | Unit tests + allocation counter + static include check | §6.2, AC-21 |
| M0-AC-14 | Logging: disabled levels do not evaluate arguments (side-effect counter = 0); enabled messages reach a custom sink with the correct level; an over-long message is truncated with the marker; logging performs 0 allocations; concurrent logging from two threads through the default sink produces whole, non-interleaved lines (resolves A-7) | Unit tests + allocation counter | §7.1, AC-21 |
| M0-AC-15 | Handles: `sizeof(Handle<T>) == 8`; trivially copyable; `std::hash` available; handles with different tags are not convertible (`static_assert`); default handle is invalid; `HandleTable`: release + reallocate increments the generation; a stale handle is reported by `isValid`; generation overflow retires the slot; exhausting the table's maximum index count returns `CapacityExceeded` (tested with a small maximum) | Unit tests | §4.2 |
| M0-AC-16 | Math types: `Vector3`, `Quaternion`, `Matrix3`, `Transform` for `float` and `double`; `static_assert`s for trivially copyable, standard layout and the sizes of §8.4; aggregate policy of §8.4 holds (`Quaternion{a, b, c, d}` does not compile: compile-failure test); `data()[col*3+row] == m(row, col)` | Unit tests + compile-failure test | §8.4 |
| M0-AC-17 | Math correctness: the five mandatory convention tests of §8.4 pass; property tests (seeded, §10.5) for rotation length preservation, `q ⊗ conj(q)`, `sameRotation(q, −q)`, transform composition and inverse, `tryInverse(m) * m ≈ I` for well-conditioned `m`; edge cases: `tryNormalize` of zero / non-finite / tiny (scaled) / huge vectors, `tryInverse` of singular and of scaled ill-conditioned matrices, slerp endpoints and shortest path, axis-angle near 0 and near π; every tolerance carries a justification comment *(manual review)* | Unit tests | §8.2, §8.4 |
| M0-AC-18 | Every public header of `core` and `math` compiles on its own (generated TUs) | Build of the generated targets | §11.1 |
| M0-AC-19 | README lists the minimum compiler versions observed in CI (resolves A-1); spec §14 updates A-1, A-2, A-3, A-7 with results *(manual)* | Review | AC-05, AC-07, AC-14 |
| M0-AC-20 | Deterministic RNG: the 10000th output of a default-constructed `std::mt19937_64` equals `9981545732273789042`; committed K = 16 reference values for the raw engine, uniform `double` and uniform integer (non-power-of-two range) match on every CI job | Unit tests | §10.5 |
| M0-AC-21 | Allocation counter: counts all replaceable `operator new` forms (scalar, array, aligned, nothrow); per-thread, scoped; self-tests (`new int` → 1, vector growth → ≥ 1, empty scope → 0, aligned new counted) pass; tests using it carry label `alloc` | Unit tests | §10.6 |
| M0-AC-22 | Micro-benchmarks for M0 math operations build with `ARNSF_BUILD_BENCHMARKS=ON` and run briefly in `benchmarks-smoke`; the JSON output contains the custom-context keys of §9.8 (commit, dirty flag, compiler and version, build type, preset, flags); no timing assertions in CI; all other jobs build with `ARNSF_BUILD_BENCHMARKS=OFF` and do not need Google Benchmark (ADR-017); a first local baseline is recorded with metadata *(manual)* | `benchmarks-smoke` job | §9.8 |

**Definition of done:** M0-AC-01 … M0-AC-22 satisfied; no code outside the
M0 scope exists in the repository.

### M0 status (2026-11-21)

**M0 complete.** Implementation and CI: commit `0adcd38`, GitHub Actions run
`44916170567` (all 16 required jobs pass); later documentation-only commits keep
CI green (latest `a69b6cd`, run `44936185384`). The M0-AC-22 benchmark baseline
was recorded on 2026-11-21 from commit `a69b6cd`.

| Criteria | Status | Evidence |
|---|---|---|
| M0-AC-01 … M0-AC-21 | PASS | CI run `44916170567`; DECISIONS.md statuses (AC-01); README compiler table and spec §14 (AC-19); tolerance comments in `libs/math/tests` (AC-17) |
| M0-AC-22 — automatic part | PASS | `benchmarks-smoke` job: `benchmarks.smoke` and `benchmarks.metadata` pass; every other job builds without Google Benchmark |
| M0-AC-22 — manual benchmark baseline | PASS | [`benchmarks/results/2026-11-21_m0_msvc-19.51_win-x64.json`](../benchmarks/results/2026-11-21_m0_msvc-19.51_win-x64.json) with [environment notes](../benchmarks/results/2026-11-21_m0_msvc-19.51_win-x64.md): commit `a69b6cd` (clean tree), preset `bench` (RelWithDebInfo, assert level 0), MSVC 19.51, 9 benchmarks × 5 repetitions with mean/median/stddev/p95; validated with `tools/check_benchmark_json.py` plus a commit/dirty/repetition check. Baseline only, not a target. (Before 2026-11-21 this item was PARTIAL: only a smoke-run JSON existed.) |
| **M0-AC-22 overall** | PASS | Automatic and manual parts pass |

---

## Phase 1 (remainder) — Math completion and geometric primitives

**Goal:** complete the math module and add geometric primitives.

Scope:
- `math`: `Vector2`, `Vector4`, `Matrix4`, Euler-angle conversions for all
  12 axis sequences, each named intrinsic or extrinsic (scope per ADR-035;
  specification drafted in task T2, awaiting approval).
- `geometry` (stage 2 part, owner decisions D3 and D5; specification draft
  in spec §8.5 — G-1 … G-6 and G-13 approved (ADR-026, ADR-027, ADR-028),
  G-7 and G-9 approved — not implemented (ADR-029, ADR-030, ADR-031; hybrid static
  library `arnsf_geometry`), G-11 approved — not implemented (ADR-032;
  free function templates), G-8 approved — not implemented (ADR-033; closed
  sets), G-10 approved — not implemented (ADR-034; segment and line pair
  closest points; `tryClosestPoints(Line, Line)` deferred from Stage 2 by
  ADR-035), G-12 closed — not in Stage 2 (ADR-035)):
  primitives for points,
  directions, lines, rays, segments, planes and triangles, and sphere, box and
  capsule as general primitives; distances and signed distances, projections,
  closest points, point containment for sphere/box/capsule, basic
  intersections (line/ray/segment vs. plane and triangle, plane vs. plane),
  rigid transformation of primitives. Ownership boundaries per ARCHITECTURE §2.
- Not in this phase: mass properties (stage 3 → Phase 2); bounding volumes,
  collision-specific shape representation and operations, support functions
  and ray/shape casts (stage 4 → Phase 3).

Exit criteria:
- [ ] Unit and property tests for the new math types, following the M0
      conventions and comparison rules.
- [ ] Query symmetry and rigid-motion invariance property tests.
- [ ] Micro-benchmark baselines recorded (no targets).

## Phase 2 — Single rigid-body dynamics (no collision)

**Entry prerequisites (decide before coding):**
- O-11: origin of the body frame.
- Whether `RigidBodyDesc` takes mass properties as math types, making the
  `dynamics → geometry` edge unnecessary (ARCHITECTURE §3).
- Owner policy for handles (spec §4.2) and bulk-view / copy-out API shape for
  bodies (spec §4.3).
- Audit notes in O-12 that concern Phase 2 (convergence-order test design).

Scope:
- `numerics`: reference steppers; compensated summation.
- `geometry` (stage 3 part, owner decision D5): mass properties — mass,
  center of mass and inertia tensor — of the stage 2 sphere, box and capsule
  for a given density, using those types without redefining them.
- `dynamics`: body storage with `HandleTable`, mass/inertia, forces/torques,
  gravity, semi-implicit integration with world-frame angular velocity
  (spec §8.2), implicit gyroscopic step.
- Verification tests (spec §10.7).

Exit criteria:
- [ ] Observed convergence order matches the theoretical order of each
      integrator (on reference solutions for which the integrator is not exact).
- [ ] Energy and angular-momentum **bounds** documented and tested for long
      runs (spec §10.8).
- [ ] D1 test: the same simulation run twice in one process yields identical
      state hashes (spec §10.9).
- [ ] Zero allocations per step within high-water marks (spec §5.1, §9.2).
- [ ] Mass properties match closed-form values; parallel-axis theorem test.
- [ ] Model card for the rigid-body model.

## Phase 3 — Collision detection

**Entry prerequisites:** ownership boundaries of ARCHITECTURE §2 (pairwise
algorithms in `geometry`; dispatch, manifolds and scene queries in
`collision`; no impulses in `collision`).

Scope:
- `geometry` (stage 4 part, owner decisions D3 and D5): bounding volumes
  (AABB, bounding sphere), convex hull, triangle mesh (static), support
  functions, GJK/EPA or SAT, ray/shape casts against collision shapes; sphere,
  box and capsule are used as collision shapes through the stage 2 types, with
  collision-specific representation and operations added here. Reuses the
  stage 2 primitives and queries without duplicating them.
- `collision`: brute-force reference broad-phase; production broad-phase chosen
  by benchmark; narrow-phase dispatch; manifolds with feature ids; scene-level
  raycast and overlap queries.

Exit criteria:
- [ ] Production broad-phase returns exactly the reference pair set on
      randomized scenes.
- [ ] Narrow-phase results checked against analytic cases and cross-checked
      between algorithms where two exist.
- [ ] Degenerate inputs covered.
- [ ] Broad-phase benchmark across object counts recorded as baseline.

## Phase 4 — Constrained rigid-body world

**Entry prerequisites:** event-buffer semantics (spec §4.4); hot-path rules
(spec §5.3); `WorldConfig` capacity hints (spec §5.1); warm-start cache in
`world` (spec §5.2).

Scope:
- `dynamics`: contact constraints, friction, restitution, PGS with warm
  starting, joints, islands and sleeping.
- `world`: the step pipeline (ARCHITECTURE §7), sub-stepping, event buffers,
  impulse cache.
- `materials`: surface materials and combination rules.
- Decide the position-correction method (O-2) with benchmark data; update
  ADR-020.
- Scenario benchmarks: pile of boxes, box stack, joint chain.
- A **headless example** in `examples/` that acts as a host: creates a world,
  steps it, reads bulk views / copy-out data and events through the public API
  only.

Exit criteria:
- [ ] Momentum tests pass with contacts; energy-change and angular-momentum
      tests pass within their documented bounds (spec §10.8).
- [ ] Stacks of documented height stay at rest within documented drift for
      N seconds (values set from measurements, then locked in regression).
- [ ] Pendulum period matches the reference within tolerance.
- [ ] Scenario baselines recorded with full metadata.
- [ ] The headless host example builds and runs in CI, demonstrating that the
      public API is sufficient for host integration. (It does not involve
      ARNgine; ARNSF never depends on ARNgine.)

## Phase 5 — Node-beam deformation prototype

**Entry prerequisites:** SoA meaning and node-position bulk view / copy-out
API (spec §4.3); audit notes in O-12 for Phase 5 (stability estimate,
calibration-vs-verification, plasticity definition).

Scope:
- `materials`: bulk materials with validation.
- `deformation`: nodes, beams, elastic + damping forces, plasticity, breakage,
  damage state, bulk views, events.
- Prototype at least two integration schemes (ADR-019); bending/torsion
  representation (O-4).
- Calibration procedure from material parameters to element parameters.

Exit criteria:
- [ ] Axial bar and cantilever tests vs. analytic results, with error vs.
      resolution documented.
- [ ] Yield-and-unload test shows correct residual deformation.
- [ ] Integrator comparison report → ADR-019 decided.
- [ ] Required step frequency for representative structures measured (A-4).
- [ ] Model card separating calibration and validation.

## Phase 6 — Deformable–rigid coupling and deformable collision

Scope: node-vs-rigid contacts, deformable surfaces vs. rigid shapes,
deformable–deformable contact, self-collision, structures attached to rigid
bodies. Exit criteria are defined at the end of Phase 5.

## Phase 7 — Performance work based on evidence

Scope: profile Phase 4–6 scenarios; host task interface (ADR-016) and parallel
stages with D2 determinism; layout changes (including component-split storage,
exposed only through copy-out APIs) and SIMD only where profiles justify them;
optional Tracy adapter.

Exit criteria: every optimization merged with a before/after measurement and
unchanged verification/regression results (or a documented, reviewed change).

## Future (unscheduled)

- Articulated bodies in reduced coordinates (robotics).
- Continuum soft bodies (corotational FEM).
- Fracture beyond beam breakage.
- Vehicle module (ADR-021).
- Install/export and packaging; serialization adapter; C API; Python bindings.
- Validation campaigns against experimental data (requires sourced datasets).
- Optional GPU backends (never required).
