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
Recorded 2026-12-13; verify against Git before relying on it.

**Repository state**
- Branch `main`. ADR-040 (Accepted) with its specification edits, its
  implementation and geometry part 6 are committed, together with this section,
  in one commit on top of `f6134ef`. The owner asked for the commit, **not for a
  push**: `origin/main` was `f6134ef` when it was made.
- Untracked and unrelated: the generated `experiments/matrix4_evidence/output*`
  directories.
- **CI:** run `49135006071` on `f6134ef` passed, all 17 jobs (`gh run view`,
  2026-12-13). Neither part 6 nor ADR-040 has **run in CI**.

**Status**
- ARNSF Stage 2 (Math Core) is **IN PROGRESS** (see Stage 2 below).
- Geometry parts 1 to 6 are **implemented, reviewed and accepted by the owner**.
  Part 6 is `intersect(Ray, Triangle)` and `intersect(Segment, Triangle)`,
  including ADR-039.
- **ADR-040 is implemented, reviewed and accepted by the owner** (2026-12-13).
  It changes part 5 code (`intersect_plane.cpp`) as well as part 6, and
  addresses the defect of the part 6 round 2 review. Acceptance does not change
  the guarantee rows or the UNVERIFIED items.
- `flipped(Plane)` (§8.5.5.5) and segment pairs do not exist.
- **UNVERIFIED:** accuracy of the Plane–Plane `Line`; accuracy and range of
  `closestPoint`/`distance` of `Triangle`, `transformed` and the point queries;
  accuracy of the individual barycentric weights of a hit (§8.5.6.12). The
  coplanar interval is CONDITIONAL (§8.5.6.10). Known limitation: the `Line`
  direction error grows roughly as ε/angle (analytic estimate, not measured).

**ADR-040 implementation**
- Each segment endpoint has its own group (triangle and plane);
  `detail::segmentParameter` in `scaling.hpp` rescales the two heights for t̂;
  criterion P adds η (`16·denorm_min`). The "Known limitation" text of
  `intersection.hpp` is removed. Tests SU-1 to SU-7, and the certificate and
  band helpers of both test files.
- Guarantee rows are unchanged from ADR-040: **13, 27, 29 and 39 CONDITIONAL**.
  A ray against a plane with one very large origin component stays uncertified
  near the plane and can be answered `NoIntersection` although it crosses
  (§8.5.6.12, item 9; test SU-5 asserts this).
- With the two source files put back as before ADR-040 (GCC Release), the new
  test cases for SU-1 to SU-6 fail for both types, each at its first failing
  check, so SU-3 to SU-6 were not seen to fail individually; SU-7 passes there
  too (it guards the per-endpoint grouping of the test helper).
- **Open:** the underflow count of the T6 edge certificate (row 29). The same
  `E_T` is used by the `TriangleHit` certificates and bands (rows 32, 32b),
  which are still marked PROVEN.

**Review of the ADR-040 implementation** (a new gate; `arnsf-reviewer-opus`,
model `claude-opus-5-5` checked in the router log and the transcript)
- The gate includes the fix of the part 6 round 2 major and was counted apart
  from the part 6 gate (both of whose rounds were used). The owner was told this
  before accepting.
- Round 1 of 2 (interrupted by the account usage limit and resumed): 0 blocker,
  0 major, 2 minor. Applied as text only, **not re-reviewed**: a sentence in the
  §8.5.6 status note and a comment in test SU-7.
- Left to the owner: the §8.5.7 SU-7 "Checks" entry says "scaled norm in Lemma
  SC", but with one group per endpoint the scaled and unscaled norms coincide,
  so the test cannot tell them apart (it guards the per-endpoint group);
  whether the public header should mention that the Segment–Plane and Ray–Plane
  bands are CONDITIONAL.
- **Not reviewed:** this "Resume here" text.

**Earlier reviews**
- ADR-040 itself: two Opus rounds, 0 blocker, 0 major; the round 2 corrections
  and the specification edits made on acceptance had no independent review of
  their own (the implementation review read the resulting sections).
- Part 6: two Opus rounds used; round 1 one major (Segment–Triangle), round 2
  one major (Segment–Plane), both the defect ADR-040 addresses. The round 2
  comment edits were not reviewed then.

**Specification points found in part 6** (no specification change was made)
- §8.5.6.8 T7: `Ĝ1`, `Ĝ2` in `T_max` is ambiguous. The code uses `b − a` and
  `c − a`; the edge-test edges `b − a`, `c − b` would give a bound that is too
  small. The clamp by `T_max` also needs reconciling with the §8.5.5.4 wording
  about the projected set.
- §8.5.7: row Z-4 ("h<0 and s>0") should say `h·s > 0`; row E-3 contradicts
  itself ("+10⁻²⁰" against "same sign"). The tests implement the intended setups.
- Declared test deviations: RT1, RT2 and ST1 run in `double` only; ET-band uses
  sin θ = 1e-4 for `float`; E-4 is not far from `a`; Z-5 requires a hit; Z-2 and
  E-1 do not require the miss branch; several random sample counts are lower
  than specified (CTest timeout).
- Not updated: the catalogue's implemented-test status (except the SU rows), the
  part list of the §8.5.6 status note and of §8.5.5 (they still call the triangle
  intersections not implemented) and ADR-039's "not implemented" wording.
- The hand-derived expected values of ZT2 to ZT5 agree with the code.

**Checks** (2026-12-13, before the commit, part 6 with ADR-040)
- MSVC 19.51, warnings as errors, 0 warnings: Debug 49/49, Release 50/50,
  consumer 2/2 in both.
- WSL, GCC and Clang, warnings as errors, 0 warnings: Debug and Release 51/51,
  no-exceptions 1/1, consumer 2/2 in both; GCC `checked` 51/51 and the x87
  build 51/51; Clang ASan/UBSan 50/50; Clang release with UBSan 50/50.
- Consumer-like `-funsafe-math-optimizations -mno-daz-ftz` (release): GCC
  50/51, the accepted determinant test of `test_matrix4.cpp`; Clang 51/51.
- clang-format 22.1.8 and clang-tidy 22.1.8 (CI scope) clean;
  `tools/check_sources.py` passed. A comment in
  `test_intersect_triangle.cpp` changed after the build matrix; only format and
  source checks were rerun for it.
- Longest geometry test binary: 180 s (Clang Debug, contraction build) against
  the 300 s CTest timeout.

**Behaviour to know**
- With a tolerance, a ray accepted as parallel or in the plane can have its
  coplanar interval cut short by `T_max`, or get none.
- The direction of the Plane–Plane `Line` goes through the inline
  `math::tryNormalize`, as the normalizing `Plane` factories do.
- Inherited from part 4: for a point very far from a triangle the computed
  distances of the candidates can round to one value, and the order face, `ab`,
  `bc`, `ca` then decides; a subnormal edge with a unit-size point raises the
  IEEE overflow flag.
- Older specification text noticed in review and left unchanged: the range
  constant 0.86Ω of §8.5.6.5 is about 0.862Ω under the stated bounds (still
  below Ω); §8.5.6.8 says `t̂ ∈ (0, 1)` for a segment, while the computed
  quotient can round to 0 or 1.

**Compiler flags against consumer `-funsafe-math-optimizations`** (part 3, owner
decisions of 2026-12-13)
- `-fno-associative-math -fno-reciprocal-math -fsigned-zeros` (GCC/Clang) and
  `-ftrapping-math` (GCC only). The one remaining GCC test failure in that
  unsupported build is an accepted limitation. The `-ftrapping-math` change had
  no Opus review, nor did the last part 3 test-comment and FP2-gating edits.
- Such a consumer's link step enables flush-to-zero (subnormal tests fail
  without `-mno-daz-ftz`); Clang with `-DARNSF_WARNINGS_AS_ERRORS=ON` does not
  build there (`-Woverriding-option`).

**Carried over**
- ADR-038 (Plane–Plane line origin) and ADR-039 are accepted. The ADR-039
  specification edits made on acceptance were not reviewed.
- Accepted with part 5: the changes made after its Opus round 2 without a
  review; guarantee row 24 as PROVEN with its qualifier; the declared test
  deviations of §8.5.7. Correcting those rows is still open (PC-2 and PC-5
  values beyond B_T or not representable; PP2 "≈ 1e6" where the inputs give 1e9).
- Flags that permit reassociation do not reach code a consumer compiles,
  including inline ARNSF functions the linker may select; the normalizing
  `Plane` factories still call inline `math::tryNormalize`, and the triangle
  procedures call inline `isValid` in assertions. Raw `-flto`/`/GL` and
  custom-configuration IPO variables are not overridden.
- Point queries of `Line`, `Ray`, `Segment`, `Sphere`, `Box`, `Capsule` are
  header code; their `contains` caveats of part 2 stand.
- Test tolerances of parts 2 to 4 marked as estimates in the tests are not
  proven bounds. The last test-tolerance correction of part 1 is unreviewed;
  the owner accepted it.
- No recorded derivation says that Lemma B (§8.5.6.6) covers the case where
  `tryBarycentric` halves the vertices and the point.

**Implementation split (parts 0 to 6 authorized)**
0 module skeleton; 1 primitive types and `transformed`; 2 point queries of line,
ray, segment, sphere, box, capsule; 3 scaling procedure, `Plane` (with the
degeneracy test and `tryNormal` that its factory needs, and `transformed` of a
`Plane`) and the contraction test build; 4 triangle operations; 5 intersections
with planes; 6 ray and segment against triangle; 7 segment pairs; 8 test
comparison, benchmarks, sign-off.

**Open limitations (no decision recorded)**
- Exact or computed condition number: with contraction, a `float` matrix with
  three equal columns `(1, 0.1f, 0.3f)` is still accepted.
- With contraction, `inverse(m)` and `*tryInverse(m)` can differ in the last
  bits. The existing test of bit equality therefore runs with contraction off
  only.
- With assertions off and a degeneracy tolerance outside [0, 1], `tryNormal`
  can return NaN components (unspecified result).

**Not covered / UNVERIFIED**
- Inverse and condition-estimate accuracy (ADR-035); AArch64; flush-to-zero
  modes (η then acts as 0); header code compiled with FMA contraction by a
  consumer.
- Parts 3 to 6 and ADR-040 with GCC 14 or Clang 19 locally; part 6 and ADR-040
  on macOS or in CI.
- No preset or CI job runs UBSan with assertions off (run locally).
- Correct rounding of the platform `std::fma` beyond the random test inputs.
- Micro-benchmarks of the queries (part 8).
- `tryAffineInverse` may accept an exactly singular `A` (documented limit).
- The `Matrix4` F1 case has not been reproduced in compiled code; the residual
  check is tested by injection.
- The micro-benchmark baseline covers one machine that was not idle.

**Next task:** none is authorized. Pushing the accepted work (and checking its
CI run) comes first. Part 7 (segment pairs) would follow and is
**not authorized**.

**Waiting on owner**
- Whether to push the commit with part 6 and ADR-040.
- The status of rows 32 and 32b while the T6 underflow count is open, and
  whether to authorize that count.
- Whether to correct the §8.5.7 rows (Z-4, E-3, PC-2, PC-5, PP2, SU-7), clarify
  `T_max` and update the status wording listed above (the DECISIONS history row
  of ADR-040 still says "not implemented" and was left as a dated event).
- Whether PS-6 as implemented (scaled against unscaled operations; there is no
  fast path) and S-sub in part are acceptable.
- Whether the `transformed` property test may keep an empirical tolerance,
  labelled as a sanity check.
- Whether to add a UBSan configuration with assertions off.
- Whether the DECISIONS index may say "partly implemented" for ADR-029 to
  ADR-033; it still says "not implemented" and was not changed.
- A GCC or Clang consumer that compiles everything with `-ffast-math` cannot
  build ARNSF, even without using geometry. Accept and document this, keep
  `arnsf_geometry` out of such a consumer's default build, or override the
  flags on ARNSF targets (changes the §10.9 flag set).
- Whether "no IPO/LTO" (§8.5.2) also binds consumer-built geometry.
- Whether Line–Triangle intersection (roadmap D3) is in stage 2.
- Whether the §8.4 `Matrix3` rule should promise anything about the exact
  condition number.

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
| Vector2 | COMPLETE | Spec §8.4.2; tests and CI passed (commit `561301c`) |
| Vector3 | COMPLETE | `vector3.hpp`, `test_vector3.cpp`; M0-AC-16, -17 |
| Vector4 | COMPLETE | Spec §8.4.3; tests and CI passed (commit `561301c`) |
| Matrix3 | COMPLETE | `matrix3.hpp`, `test_matrix3.cpp`, `test_matrix3_inverse.cpp`; M0-AC-16, -17; inversion rejections fixed in `a0a86fb` (CI run `48987451691`) |
| Matrix4 | COMPLETE | Spec §8.4.4, including the inversion; CI passed (commit `c1f6885`, run `48979356799`); accepted 2026-12-12. Accuracy UNVERIFIED (ADR-035) |
| Quaternion | COMPLETE | `quaternion.hpp`, `test_quaternion.cpp`; M0-AC-16, -17 |
| Transform | COMPLETE | `transform.hpp`, `test_transform.cpp`; M0-AC-16, -17 |
| Coordinate systems | COMPLETE | Frames, notation and composition (spec §8.1–8.2) with the five convention tests; Euler-angle conversions for the 24 named orders (spec §8.4.5, §8.4.6; `euler.hpp`, `test_euler.cpp`; commit `561301c`, CI run `48874994267`) |
| Geometric operations | **PARTIAL** (scope per D3, D5) | Algebraic operations exist (dot, cross, rotate, apply, compose, inverse). The stage 2 general-purpose geometry of D3 and D5 (primitives including sphere, box and capsule; distances, projections, closest points, containment, basic intersections) is drafted in spec §8.5 — decisions G-1 … G-6 (ADR-026, ADR-028) and G-13 (ADR-027) approved; G-7 (numerical accuracy, ADR-029) **APPROVED — PARTLY IMPLEMENTED**; G-9 (module form: hybrid static library, ADR-030, clarified by ADR-031) approved; G-11 (public API shape, ADR-032) approved; G-8 (boundary inclusion: closed sets, ADR-033) approved; G-10 (segment and line pair closest points, ADR-034) approved; G-12 closed — not in Stage 2 (ADR-035); `tryClosestPoints(Line, Line)` deferred from Stage 2 (ADR-035). Implemented: the primitive types, their `transformed`, the point queries of line, ray, segment, sphere, box and capsule (accuracy and range UNVERIFIED), and of G-7 the scaling procedure, DEG, `tryNormal`, the `Plane` factories and point queries with their regression tests (S-zero, S-sub and PS-6 in part, spec §8.5.7) and FP1, FP2; `closestPoint`, `distance`, `tryBarycentric` and `flipped` of `Triangle` (accuracy of `closestPoint` and `distance` UNVERIFIED); `intersect` of line, ray, segment and plane with a plane (accuracy of the Plane–Plane line UNVERIFIED); no segment pair or triangle intersection is implemented. Mass properties belong to stage 3, collision-specific geometry to stage 4 |
| Numerical accuracy | COMPLETE (ADR-035 sign-off policy) | Rules of spec §8.4 (no global epsilon, scaled normalization, relative condition limit, justified tolerances) implemented and tested. Accuracy items marked UNVERIFIED in the specification stay UNVERIFIED and are not guarantees |
| Tests of math operations | COMPLETE | Unit, property, convention, termination and configure-time tests pass in CI, including the x87 check (commit `c8f2891`, run `48994882900`). A §8.4.7 comparison found 141 of 149 cases covered; the gaps it listed are closed, and the comparison was not repeated. Owner decision 2026-12-12: for the Integration row, a representative set of the new APIs in smoke and consumer is enough. Micro-benchmark baselines: see remaining work 2 |

**Stage 2 remaining work:**
1. General-purpose geometry per D3 and D5: the specification is drafted in
   spec §8.5; G-1 … G-6 (ADR-026, ADR-028) and G-13 (ADR-027) are approved;
   G-7 (ADR-029) is **APPROVED — PARTLY IMPLEMENTED** (spec §8.5.6); G-9
   (ADR-030) is approved: `arnsf_geometry` is a hybrid static library
   (spec §8.5.2); the target, floating-point guards, primitive types, their
   `transformed`, the point queries of line, ray, segment, plane, sphere, box
   and capsule, triangle degeneracy, normal and point queries, and intersections with
   planes and triangles exist (parts 1 to 6 of the split in Resume here);
   G-11 (ADR-032) is approved: free function templates for every operation
   (spec §8.5.5). Segment pairs are not
   implemented. G-8 (ADR-033) is approved: closed sets, G-7 unchanged, `contains`
   numerically UNVERIFIED (spec §8.5.5.3). G-10 (ADR-034) is approved:
   segment-pair closest points (spec §8.5.5.2, §8.5.6.13); floating-point
   accuracy UNVERIFIED; `tryClosestPoints(Line, Line)` is deferred from
   Stage 2 (ADR-035; its ADR-034 contract stays on record), while
   `closestPoints(Segment, Segment)` and `distance(Segment, Segment)` remain
   in Stage 2; `distance(Line, Line)` is deferred. G-12 is closed: surface
   variants are not in Stage 2 and volume/area move to stage 3 (ADR-035).
   Next:
   the remaining parts with the tests of spec §8.5.7; test FP2 runs in a
   dedicated, isolated contraction-enabled test build of ARNSF (a testing
   exception; the production configuration keeps contraction disabled,
   ADR-015; ADR-031). Geometry templates support `float` and `double` only
   (spec §8.5.2, ADR-031).
2. Micro-benchmark baselines for the new types (Phase 1 exit criterion, spec
   §8.4.7 Integration row): **recorded** 2026-12-12 from commit `1da67e4`
   ([notes](../benchmarks/results/2026-12-12_stage2_msvc-19.51_win-x64.md)), on
   a machine that was not idle; no targets. The geometry baselines of spec
   §8.5.7 belong to item 1.
3. Full CI run on the final commit, then record stage 2 here.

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
  task T2, approved and implemented; accuracy UNVERIFIED).
- `geometry` (stage 2 part, owner decisions D3 and D5; specification draft
  in spec §8.5 — G-1 … G-6 and G-13 approved (ADR-026, ADR-027, ADR-028),
  G-7 approved — partly implemented (ADR-029), G-9 approved — partly implemented
  (ADR-030, ADR-031; hybrid static
  library `arnsf_geometry`), G-11 approved — partly implemented (ADR-032;
  free function templates; primitive types, `transformed`, the point queries
  of line, ray, segment, plane, sphere, box and capsule, and triangle
  degeneracy, normal and point queries implemented; intersections with planes
  implemented), G-8 approved — partly implemented (ADR-033; closed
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
