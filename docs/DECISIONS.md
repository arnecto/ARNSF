# ARNSF Architecture Decision Records

Version 0.4 — 2026-11-21 (owner dispositions recorded; M0 ADRs complete).

Each record states the context, the decision, the alternatives considered, and
the consequences. **Status values:**

- **Proposed** — recommended by this specification, awaiting owner disposition.
- **Open** — no decision yet; needs data, a prototype, or an owner choice.
- **Accepted** / **Rejected** / **Superseded** — set by the owner.

Strategic stages are defined in [MASTER_ROADMAP.md](MASTER_ROADMAP.md); technical
phases and status in [ROADMAP.md](ROADMAP.md). This document records decisions only.

**Revision policy.** Proposed ADRs may be revised before disposition; each
revision is noted in the record and **does not change its status**. Accepted
ADRs are never rewritten; they are superseded by new ADRs.

Accepted on 2026-11-21: ADR-001, 002, 003, 005, 008, 009, 010, 011, 012,
013, 014, 015, 017, 018, 022, 023, 025, 026, 027, 028. Accepted on 2026-11-22:
ADR-029, 030, 031, 032, 033. Accepted on 2026-11-24: ADR-034, 035. Accepted on
2026-12-08: ADR-036. Accepted on 2026-12-11: ADR-037. Accepted on
2026-12-13: ADR-038, 039, 040. Accepted on 2026-12-14: ADR-041. Every other
ADR keeps its status. The
disposition record is in [Owner disposition record](#owner-disposition-record).

**Decision history**

| Date | Event |
|---|---|
| 2026-11-21 | v0.1: ADR-001 … ADR-024 proposed |
| 2026-11-21 | ADR-022 (Apache-2.0) accepted by the owner |
| 2026-11-21 | v0.2: post-audit revisions of ADR-003, 007, 008, 010, 011, 012, 014, 015, 017 (statuses unchanged); root namespace `arnsf` confirmed by the owner; ADR-025 (GitHub Actions, Clang + libc++ required) accepted by the owner |
| 2026-11-21 | v0.3: ADR-001, 002, 009, 010, 011, 014 (Catch2 v3), 015, 018, 023 accepted by the owner, including their v0.2 clarifications |
| 2026-11-21 | v0.4: ADR-003, 005, 008, 012, 013 accepted by the owner (previously Proposed), including their v0.2 clarifications; ADR-017 accepted with owner constraints (Google Benchmark optional, build-time only) |
| 2026-11-21 | ADR-026 (stage 2 geometry primitives, decisions G-1 … G-5) accepted by the owner |
| 2026-11-21 | ADR-027 (validated construction for Plane, Sphere, Box, Capsule, decision G-13) accepted by the owner |
| 2026-11-21 | ADR-028 (typed intersection results, decision G-6) accepted by the owner |
| 2026-11-22 | ADR-029 (stage 2 geometry numerical-accuracy specification, decision G-7 Revision 9) accepted by the owner; not implemented |
| 2026-11-22 | ADR-030 (geometry module form: hybrid static library, decision G-9) accepted by the owner; not implemented |
| 2026-11-22 | ADR-031 (G-9 clarifications: procedure placement, scalar types, FP2) accepted by the owner; supplements ADR-030, which is unchanged; not implemented |
| 2026-11-22 | ADR-032 (geometry public API shape, decision G-11) accepted by the owner; not implemented |
| 2026-11-22 | ADR-033 (boundary inclusion semantics: closed sets, decision G-8) accepted by the owner; G-7 unchanged; not implemented |
| 2026-11-24 | ADR-034 (closest points for segment and line pairs, decision G-10; D1/D2 evaluation clarification supplementing ADR-029) accepted by the owner; ADR-029 unchanged; not implemented |
| 2026-11-24 | ADR-035 (Stage 2 scope closure: G-12 not in Stage 2, Math Core scope, `tryClosestPoints(Line, Line)` deferred, sign-off policy for UNVERIFIED accuracy items) accepted by the owner; ADR-034 unchanged; not an implementation record |
| 2026-12-08 | ADR-036 (`Matrix4` inversion method, decision MC-3: cofactor / adjugate) accepted by the owner; ADR-035 unchanged; T2 not approved; not implemented |
| 2026-12-11 | ADR-037 proposed (fidelity target and simplified `Matrix4` inversion certificate); two Opus review rounds, revised twice; corrections after Round 2 not reviewed; accepted by the owner; specification not yet rewritten; not implemented |
| 2026-12-11 | ADR-037 accepted by the owner as revised; ADR-029, ADR-035, ADR-036 unchanged; specification text to be rewritten; not implemented |
| 2026-12-12 | `Matrix4` inversion part of T2 (spec §8.4.4, §8.4.7) approved by the owner, including the documented `tryAffineInverse` limit for singular `A`; implementation not authorized; not implemented |
| 2026-12-12 | `Matrix4` inversion implementation authorized and then accepted by the owner (commit `c1f6885`, CI run `48979356799` passed; ADR-037 item 9); accuracy UNVERIFIED |
| 2026-12-12 | Specification §8.5 (`geometry`, stage 2) approved by the owner for implementation after review, including the `transformed` precondition and silent default-value fallback; the open items of §8.5.9 stay open; implementation not authorized; not implemented |
| 2026-12-13 | Open §8.5.9 item `closestPoint(Triangle)` decided by the owner (edge and face candidates, tie order, no exact barycentric sum, compiled and explicitly instantiated, no G-7 guarantee; spec §8.5.5.1, §8.5.6.6); no ADR changed; accuracy UNVERIFIED |
| 2026-12-13 | Geometry part 4 accepted by the owner, with two clarifications of spec §8.5.6.6 (exactly-0 opposite weight for edge candidates only; `tryBarycentric` halves the point with the vertices); no ADR changed; accuracy UNVERIFIED |
| 2026-12-13 | Open §8.5.9 item on the Plane–Plane line origin decided by the owner and recorded in ADR-038, accepted by the owner; supplements ADR-029, which is unchanged; accuracy UNVERIFIED |
| 2026-12-13 | Open §8.5.9 item on the zero-length segment against a triangle decided by the owner and recorded in ADR-039, accepted by the owner; supplements ADR-029, which is unchanged; not implemented |
| 2026-12-13 | ADR-040 proposed (side certificates under underflow: one exponent per segment endpoint, underflow term for planes) and accepted by the owner the same day, with guarantee rows 13, 27, 29 and 39 CONDITIONAL; ADR-029 unchanged; not implemented |
| 2026-12-13 | Geometry part 6 (ray and segment against triangle, with ADR-039) and the ADR-040 implementation accepted by the owner; guarantee rows and UNVERIFIED items unchanged; not run in CI at acceptance |
| 2026-12-14 | Implementation status: ADR-039 (commit `5e71aa8`, geometry part 6) and ADR-040 (same commit) are implemented. The "not implemented" wording inside those two records describes the state at their acceptance and is left unchanged; no decision or guarantee row changes |
| 2026-12-14 | ADR-041 proposed (evaluation order of the T6 edge allowance and its underflow count) and accepted by the owner the same day, in the variant that keeps guarantee row 29 CONDITIONAL (the draft proposed PROVEN); ADR-029 and ADR-040 unchanged; specification updated; no code change |

| ADR | Title | Status |
|---|---|---|
| 001 | C++23 and CMake ≥ 3.28 | **Accepted** (2026-11-21) |
| 002 | Root namespace `arnsf` and naming conventions | **Accepted** (2026-11-21) |
| 003 | Module set and downward dependency graph | **Accepted** (2026-11-21, incl. v0.2 revision) |
| 004 | Rendering and platform independence | Proposed |
| 005 | Header files, not C++20 modules | **Accepted** (2026-11-21) |
| 006 | No ECS inside ARNSF | Proposed |
| 007 | Data-oriented design chosen per subsystem, by measurement | Proposed (revised v0.2) |
| 008 | Generational handles for simulation objects | **Accepted** (2026-11-21, incl. v0.2 revision) |
| 009 | `double` as simulation scalar in v0.x | **Accepted** (2026-11-21) |
| 010 | Math and physical conventions | **Accepted** (2026-11-21, incl. v0.2 revision) |
| 011 | Errors, assertions, `noexcept`, no exceptions | **Accepted** (2026-11-21, incl. v0.2 revision) |
| 012 | Logging through a minimal sink interface | **Accepted** (2026-11-21, incl. v0.2 revision) |
| 013 | No third-party runtime dependencies in library targets | **Accepted** (2026-11-21) |
| 014 | Catch2 v3 as test framework | **Accepted** (2026-11-21, Catch2 v3, incl. v0.2 revision) |
| 015 | Determinism scope and floating-point flags | **Accepted** (2026-11-21, incl. v0.2 revision) |
| 016 | Threading via host-supplied task interface | Proposed |
| 017 | Google Benchmark + custom scenario harness | **Accepted** (2026-11-21, with owner constraints, incl. v0.2 revision) |
| 018 | Static libraries only in v0.x | **Accepted** (2026-11-21) |
| 019 | Node-beam time integration scheme | **Open** |
| 020 | Rigid-body integrator and constraint solver | Proposed (position correction Open) |
| 021 | Location of vehicle-specific models | **Open** |
| 022 | Project license: Apache-2.0 | **Accepted** (2026-11-21) |
| 023 | Dependency acquisition: `find_package` → pinned `FetchContent` | **Accepted** (2026-11-21) |
| 024 | Configuration as validated plain structs | Proposed |
| 025 | CI on GitHub Actions; Clang + libc++ required | **Accepted** (owner, 2026-11-21) |
| 026 | Stage 2 geometry primitives: representation and construction (G-1 … G-5) | **Accepted** (owner, 2026-11-21) |
| 027 | Validated construction for Plane, Sphere, Box, Capsule; no silent normalization (G-13) | **Accepted** (owner, 2026-11-21) |
| 028 | Typed, operation-specific intersection results with `std::variant` (G-6) | **Accepted** (owner, 2026-11-21) |
| 029 | Numerical accuracy of stage 2 geometry: tolerances, scaling, certificates and uncertainty bands (G-7 Revision 9) | **Accepted** (owner, 2026-11-22) — not implemented |
| 030 | Geometry module form: hybrid static library (G-9) | **Accepted** (owner, 2026-11-22) — not implemented |
| 031 | G-9 clarifications: procedure placement, scalar types and FP2 (supplements ADR-030) | **Accepted** (owner, 2026-11-22) — not implemented |
| 032 | Geometry public API shape (G-11) | **Accepted** (owner, 2026-11-22) — not implemented |
| 033 | Boundary inclusion semantics: closed sets (G-8) | **Accepted** (owner, 2026-11-22) — not implemented |
| 034 | Closest points for segment and line pairs (G-10); D1/D2 evaluation clarification (supplements ADR-029) | **Accepted** (owner, 2026-11-24) — not implemented |
| 035 | Stage 2 scope closure (G-12, Math Core scope, line-pair deferral, UNVERIFIED sign-off policy) | **Accepted** (owner, 2026-11-24) |
| 036 | `Matrix4` inversion method: cofactor / adjugate (MC-3) | **Accepted** (owner, 2026-12-08) — not implemented |
| 037 | Fidelity target (physically plausible, not engineering-grade) and a simplified `Matrix4` inversion certificate (if accepted: supersedes D2, amends OB-3 and OB-4, replaces OB-5 for inversion; revised after review) | **Accepted** (owner, 2026-12-11) — not implemented |
| 038 | Plane–Plane line origin: operation order, scaling group and `std::fma` differences of products (supplements ADR-029) | **Accepted** (owner, 2026-12-13) — implemented |
| 039 | Zero-length segment against a triangle: own scaling exponent for the inside test | **Accepted** (owner, 2026-12-13) — implemented |
| 040 | Side certificates under underflow: one exponent per segment endpoint and an underflow term for planes (supplements ADR-029) | **Accepted** (owner, 2026-12-13) — implemented |
| 041 | Triangle T6 edge certificate: evaluation order of `E_T` and its underflow count (supplements ADR-029 and ADR-040) | **Accepted** (owner, 2026-12-14) — applied to the specification; no code change |
| 042 | Assumption FA5 (subnormal `scalbn` rounding) and the length of ray and line directions: preconditions P-norm and P-dir (supplements ADR-029, ADR-040 and ADR-041) | **Proposed** (2026-12-14, rewritten 2026-12-15) — not applied |

---

## Owner disposition record

### M0 entry-gate ADRs (ROADMAP, M0-AC-01)

**Disposition: all nine Accepted by the owner on 2026-11-21** (ADR-014 with
Catch2 v3). The table below is kept as the record of what was approved.

| ADR | What it commits the project to | Relevant consequences | Recommendation (v0.2) → disposition |
|---|---|---|---|
| **001** C++23 / CMake ≥ 3.28 | C++23 without extensions; CMake ≥ 3.28; C++23 library features only from a CI-verified allowlist | Excludes older toolchains; `std::expected` and `std::format_to_n` must work on all Tier-1 toolchains including libc++ (A-2), verified in M0 | **Accept** — required by the project brief; the allowlist contains the risk |
| **002** naming conventions (namespace already confirmed) | `arnsf::<module>` namespaces, root holds only module namespaces; PascalCase types, camelCase functions, `m_` members, snake_case files, `ARNSF_` macros, `#pragma once`, SPDX header | Every file follows it; changing after M0 means mass renames | **Accept** — conventional, tool-enforceable, consistent with the confirmed namespace |
| **009** `double` | `arnsf::core::Real = double`; math types templated with `f`/`d` aliases; no build-time switch | 2× memory/bandwidth vs. float for state; renderers need float conversion (copy-out APIs, spec §4.3); a future GPU backend would need float and separate validation, since FP64 throughput on consumer GPUs is low | **Accept** — correctness first while models are developed; float storage remains a measured Phase 5/7 option |
| **010** conventions | SI, radians, right-handed, no up axis, column vectors, column-major storage, Hamilton quaternions, rigid transforms without scale, frame notation `X_AB` (B → A), `T_AC = T_AB * T_BC`, body-to-world poses, world-frame ω, aggregate policy, comparison and threshold rules (spec §8.2, §8.4) | Fixes the meaning of every math API and test; renderer adapters convert axis/layout conventions | **Accept** — the v0.2 revision removes the competing interpretations found by the audit |
| **011** errors & assertions | Common `Error` (generic categories + slotted module code + context + static message); `Result<T> = std::expected<T, Error>`; assertions abort after the handler; level 0 never evaluates; `noexcept` only for wide contracts; no throw/try/catch in `libs/`; no-exceptions verification on Linux GCC/Clang only | Errors carry no dynamic text; 15 module slots × 4095 codes; accessors with stale handles are programming errors (assert); MSVC not verified without exceptions (A-6) | **Accept** — allocation-free, layered (core knows no module enums), testable without exceptions |
| **014** Catch2 v3 | Catch2 for unit/property tests; termination tests and the no-exceptions smoke test use no framework | Catch2's lack of death tests is irrelevant because assertion tests are separate executables with `WILL_FAIL`; GoogleTest remains equally viable | **Accept** Catch2 — unless the owner prefers to share GoogleTest with ARNgine; either choice works with the v0.2 test design |
| **015** determinism | D1 = same simulation, same API call sequence, same configuration, same binary, same machine, single thread; tested by double-run in one process; reference data compared with tolerances; no fast-math; contraction off; D3 not a goal | No cross-machine hash comparisons; parallel stages (Phase 7) must preserve D2 by design | **Accept** — achievable, useful for debugging, avoids flaky CI |
| **018** static only | Static libraries in v0.x; no export macros or ABI policy | Consumers cannot use ARNSF as a shared library until revisited | **Accept** — simplest; no consumer needs shared libraries yet |
| **023** dependency acquisition | `find_package` first, then `FetchContent` pinned to a release archive with hash; no submodules; vcpkg optional and post-M0 | Reproducible, works offline with system packages; requires maintaining pins | **Accept** — matches ADR-013 (no runtime deps) and keeps dev deps reproducible |

All nine rows: **→ Accepted, 2026-11-21.**

### Further ADRs implemented by M0

The v0.2 entry gate listed nine ADRs; M0 code also embodies the six below. In
v0.3 they were recorded here as Proposed (an open owner question).
**Disposition: all six Accepted by the owner on 2026-11-21** (ADR-017 with the
constraints recorded in ADR-017).

| ADR | What M0 implements from it | Recommendation (v0.3) → disposition |
|---|---|---|
| **003** module set and graph | The `core` and `math` targets, their allowed edges, the include-rule check | Accept — M0 creates the first two modules of this graph |
| **005** headers, not C++20 modules | All M0 code is header/source based | Accept — no M0 consumer uses C++20 modules |
| **008** generational handles | `Handle<Tag>`, `HandleTable<Tag>`, generation and retirement rules | Accept — implemented in `core` (M0-AC-15) |
| **012** logging sink | Log levels, sink type, `format_to_n` buffer, thread-safety contract | Accept — implemented in `core` (M0-AC-14) |
| **013** no runtime dependencies | `libs/` depends only on the standard library | Accept — M0 constraint checked by include rules |
| **017** Google Benchmark | Google Benchmark as an optional, build-time-only development dependency; metadata fields | Accept — M0 adds this dependency (M0-AC-22) |

All six rows: **→ Accepted, 2026-11-21.** Every ADR implemented by M0 is now
Accepted.

---

## ADR-001 — C++23 and CMake ≥ 3.28

**Status.** Accepted by the project owner, 2026-11-21.

**Context.** The project brief mandates C++23 and CMake. Useful C++23 additions
are `std::expected`, deducing `this`, `std::unreachable`, `if consteval`, and
improved `constexpr`. Library support differs across standard libraries.

**Decision.** C++23 with extensions off. CMake ≥ 3.28. C++23 library features
are used only from an allowlist confirmed on every Tier-1 CI configuration,
including Clang + libc++ (TECHNICAL_SPECIFICATION §2).

**Alternatives.** C++20 (lacks `std::expected`); Bazel/Meson (CMake is the
de-facto interchange format for consumers like ARNgine).

**Consequences.** Older toolchains cannot build. macOS/AppleClang is Tier 2.

## ADR-002 — Root namespace `arnsf` and naming conventions

**Status.** Accepted by the project owner, 2026-11-21 (namespace confirmed in
v0.2; the whole ADR, including naming conventions, accepted in v0.3).

**Owner confirmation (2026-11-21):** the root namespace is `arnsf`; public
targets and namespaces are `arnsf::core` and `arnsf::math` (and `arnsf::<module>`
for later modules). `arn::` is not used for ARNSF.

**Decision.** Root namespace `arnsf` containing only module namespaces
`arnsf::<module>`. Namespace, include prefix (`<arnsf/...>`), CMake alias
(`arnsf::math`) and project name are identical. Naming conventions:
TECHNICAL_SPECIFICATION §3.

**Alternatives.** `arn::simulation` / `arn::sim` (rejected by the owner);
flat `arnsf::` without module namespaces (loses the module ↔ namespace mapping
that keeps dependency rules checkable).

**Consequences.** Core types are spelled `arnsf::core::Error`,
`arnsf::core::Result<T>`, `arnsf::core::Real`.

## ADR-003 — Module set and downward dependency graph

**Status.** Accepted by the project owner, 2026-11-21, including the v0.2
revision below.

**Decision.** Modules `core`, `math`, `geometry`, `numerics`, `collision`,
`dynamics`, `materials`, `deformation`, `world`, with the graph in
ARCHITECTURE §3. Changes vs. the original proposal: "Physics" → `dynamics`;
`geometry` split from `math`; no "Solvers" or "Performance" modules; `world`
added as the only module connecting collision and dynamics.

**Revision v0.2 (made while Proposed; accepted with the ADR).**
- The graph lists **allowed** edges, not mandatory ones; an edge is used only
  when code needs it. `dynamics → geometry` is expected to stay unused if
  `RigidBodyDesc` takes mass properties as math types (Phase 2 decision).
- Ownership boundaries: `geometry` = single shapes and pairwise algorithms
  (including GJK/EPA/SAT); `collision` = broad-phase, pair management,
  narrow-phase dispatch, manifolds with feature-id persistence, scene-level
  queries; `world` = warm-start impulse cache and event buffers; `collision`
  never stores impulses.

**Consequences.** Nine eventual targets; only `core` and `math` exist in M0.

## ADR-004 — Rendering and platform independence

**Decision.** No ARNSF target may link or include any graphics, windowing,
GPU, input or audio API. All examples and tests run headless. Visualization is
done by external adapters through public bulk views or copy-out APIs.

**Consequences.** Debug visualization needs a separate tool or a later optional
adapter that emits plain geometric data.

## ADR-005 — Header files, not C++20 modules

**Status.** Accepted by the project owner, 2026-11-21.

**Decision.** Headers in v0.x; self-contained headers, no macros in the API
beyond configuration and assertion macros. **Revisit** when all Tier-1
toolchains, clang-tidy and consumers handle modules reliably.

## ADR-006 — No ECS inside ARNSF

**Decision.** ARNSF neither contains nor depends on an ECS. Each subsystem
owns its data in layouts suited to its algorithms. Hosts that use an ECS store
ARNSF handles in components and synchronize through bulk views or copy-out
APIs.

**Reasons.** Physics access patterns are not "iterate entities with components
X and Y"; ownership is simpler when the subsystem owns its storage; an ECS
would be forced on non-game consumers; wrapping ARNSF in an ECS is easy,
removing an ECS from a framework is hard.

## ADR-007 — Data-oriented design chosen per subsystem, by measurement

**Decision.** Performance-critical subsystems are designed data-first; AoS vs.
SoA vs. hybrid is chosen per subsystem and revised by benchmark.

**Revision v0.2 (status unchanged).** "SoA" in ARNSF means one contiguous array
per field with complete math values as elements (TECHNICAL_SPECIFICATION
§4.3). Component-split storage is a separate future decision and would be
exposed only through copy-out APIs.

## ADR-008 — Generational handles for simulation objects

**Status.** Accepted by the project owner, 2026-11-21, including the v0.2
revision below.

**Decision.** Objects are referenced by `Handle<Tag>{index, generation}`;
internal arrays may be reordered; stale handles are detected.

**Revision v0.2 (made while Proposed; accepted with the ADR).** Default handle invalid; generation 0
never issued; slots retired at generation overflow; `isValid` (wide contract);
accessors assert validity; lifetime mutators return `Result` with
`StaleHandle` (TECHNICAL_SPECIFICATION §4.2). `HandleTable` lives in `core`
(M0).

**Alternatives.** Raw pointers, `shared_ptr`, plain indices — rejected
(invalidation, allocation per object, no stale detection).

## ADR-009 — `double` as simulation scalar in v0.x

**Status.** Accepted by the project owner, 2026-11-21.

**Decision.** Math types are templates; simulation state uses
`arnsf::core::Real = double`. Selective `float` storage for bulk arrays is an
optimization evaluated with accuracy and stability data in Phase 5/7.

**Alternatives.** `float` everywhere; a compile-time `Real` switch.

**Consequences.** See [Owner disposition record](#owner-disposition-record)
(memory/bandwidth, float conversion for renderers, GPU implications).

## ADR-010 — Math and physical conventions

**Status.** Accepted by the project owner, 2026-11-21, including the v0.2
revision below.

**Decision.** SI units, radians, right-handed coordinates, no implied up axis,
column vectors, column-major storage, Hamilton unit quaternions, rigid
transforms without scale, no global epsilon.

**Revision v0.2 (made while Proposed; accepted with the ADR).** Added, so
that no competing interpretation remains (TECHNICAL_SPECIFICATION §8.2, §8.4):

- `X_AB` transforms coordinates from frame B into frame A;
  `T_AC = T_AB * T_BC`; `apply(p) = R * p + t`; body pose is body-to-world
  (`T_WB`).
- Angular velocity is stored and integrated in the **world frame**:
  `q_WB ← normalize(q_WB + (dt/2)·(0, ω_W) ⊗ q_WB)`.
- Quaternion rotation equality via `angularDistance` / `sameRotation`
  (sign-invariant); `operator==` is exact representation equality; no automatic
  sign canonicalization.
- `slerp`/`nlerp` take the shortest path; small-angle fallback to normalized
  lerp.
- Aggregate policy: `Vector3` and `Transform` are aggregates (`x, y, z`;
  `rotation, translation`); `Quaternion` and `Matrix3` are not and are built
  through named factories.
- Matrix access `m(row, col)`, `column(i)`, `row(i)`, `data()` column-major.
- Thresholds: `tryNormalize` fails only for zero/non-finite input (scaled
  computation), with an optional caller-supplied absolute `minLength`;
  `tryInverse` uses a relative condition-number limit (default `1/√ε`);
  `isUnit` tolerance `√ε`.
- Mandatory convention test: rotating +X by +π/2 about +Z gives +Y.

**Unit libraries** (e.g. mp-units) rejected for the API (compile time, API
weight); may be used in tests or tools later.

## ADR-011 — Errors, assertions, `noexcept`, no exceptions

**Status.** Accepted by the project owner, 2026-11-21, including the v0.2
revision below.

**Decision.** Contract violations → assertions. Recoverable API errors →
`Result<T> = std::expected<T, Error>`. Numerical failures → optional post-step
diagnostics. Library code does not throw.

**Revision v0.2 (made while Proposed; accepted with the ADR).** Details in
TECHNICAL_SPECIFICATION §6:

- **Error model.** `arnsf::core::Error` = generic `ErrorCode` category (defined
  in `core`) + `std::uint16_t` module code (high 4 bits = module slot, low 12
  bits = module-local code) + `std::uint32_t` context + static `const char*`
  message. Trivially copyable, allocation-free. Each module owns its own error
  enum; **`core` never knows module enums.** Limitations: no dynamic text, no
  cause chain, 32-bit context.
- **Assertions.** Handler receives expression, file and line; after it returns
  the library always calls `std::abort()`. Handler type is a `noexcept`
  function pointer; throwing from handlers is not supported. Level 0 never
  evaluates the condition.
- **Testing assertions.** Separate executables registered with CTest
  `WILL_FAIL`; Windows abort/CRT dialogs suppressed by test-support code.
- **`noexcept`** only for wide-contract functions; functions with
  preconditions are not `noexcept`.
- **No-exceptions verification** on Linux GCC and Clang: `libs/*` plus a
  framework-free smoke executable built with `-fno-exceptions` and run; static
  check forbids `throw`/`try`/`catch`/`.value()` in `libs/` on all platforms.
  Not required on MSVC (A-6). Unit tests run with exceptions enabled.

## ADR-012 — Logging through a minimal sink interface

**Status.** Accepted by the project owner, 2026-11-21, including the v0.2
revision below.

**Decision.** `core` provides levels, a function-pointer sink and a default
`stderr` sink. No logging library. No logging in hot paths.

**Revision v0.2 (made while Proposed; accepted with the ADR).** Formatting with `std::format_to_n` into a
fixed stack buffer with truncation — no heap allocation; disabled levels do not
evaluate arguments; custom sinks must be thread-safe; the default sink writes
each line with one `fwrite` (TECHNICAL_SPECIFICATION §7.1).

## ADR-013 — No third-party runtime dependencies in library targets

**Status.** Accepted by the project owner, 2026-11-21.

**Decision.** Library targets depend only on the C++ standard library.
Third-party code is allowed in tests, benchmarks, tools and optional adapters,
each with license review. **Possible exception:** Eigen (MPL-2.0) as an optional
dependency if Phase 5 selects an implicit integrator; requires a new ADR.

## ADR-014 — Catch2 v3 as test framework

**Status.** Accepted by the project owner, 2026-11-21 — **Catch2 v3**.

**Decision.** Catch2 v3 for unit and property tests: floating-point
matchers (`WithinAbs`, `WithinRel`, `WithinULP`), sections, generators,
BSL-1.0, active maintenance.

**Revision v0.2 (made while Proposed; accepted with the ADR).** Assertion-termination tests are separate
executables registered with CTest `WILL_FAIL` and use no framework, and the
no-exceptions smoke test uses no framework either. Built-in death-test support
is therefore **not** a selection criterion: neither Catch2's lack of it nor
GoogleTest's presence of it decides the choice.

**Alternative (not selected).** GoogleTest (BSD-3-Clause) was equally viable;
the owner selected Catch2 v3.

**Rejected.** doctest (MIT): irregular release cadence; re-evaluate only if
compile time becomes a measured problem.

## ADR-015 — Determinism scope and floating-point flags

**Status.** Accepted by the project owner, 2026-11-21, including the v0.2
revision below.

**Decision.** Guarantee D1 in v0.x; design parallel stages for D2; do not
pursue D3. No fast-math; FP contraction disabled explicitly; no unordered
iteration or address-based ordering in simulation paths.

**Revision v0.2 (made while Proposed; accepted with the ADR).** D1 = same simulation, same API call
sequence, same configuration, same binary, same machine, single thread. Tested
by running the same simulation twice in one process and comparing state
hashes. Committed reference data is compared with justified tolerances, never
with hashes that must match across machines (CPU-dependent math-library code
paths can change bits). TECHNICAL_SPECIFICATION §10.9.

## ADR-016 — Threading via host-supplied task interface

**Decision.** ARNSF owns no threads by default. Parallel stages (Phase 7) call
a small host-supplied `parallelFor`-style interface with a serial default.

**Alternatives.** Internal thread pool; `std::execution`; oneTBB — rejected
(oversubscription, inconsistent support, heavy dependency).

**Note.** Audit note (spec §14, O-12): to keep D2, chunk boundaries should be
chosen by ARNSF, not by the host scheduler. To be resolved before Phase 7.

## ADR-017 — Google Benchmark + custom scenario harness

**Status.** Accepted by the project owner, 2026-11-21, subject to the owner
constraints below, including the v0.2 revision.

**Decision.** Micro-benchmarks with Google Benchmark (Apache-2.0); scenario
benchmarks with a small in-repo harness emitting JSON.

**Owner constraints (mandatory, 2026-11-21).**
- Google Benchmark is an **optional build-time / development dependency
  only**.
- It is enabled and disabled through the CMake option
  `ARNSF_BUILD_BENCHMARKS` (default `OFF`; TECHNICAL_SPECIFICATION §11.2).
  When `OFF`, it is neither searched for nor fetched.
- It is **never a runtime dependency**: no `libs/*` target links it; only
  targets under `benchmarks/` do (consistent with ADR-013).
- It **never appears in the public API**: no public header includes it.
- Normal library consumers are never required to install or use it.
- With benchmarks disabled, building and using the ARNSF libraries and running
  the ordinary tests work unchanged.

**Revision v0.2 (made while Proposed; accepted with the ADR).** Required metadata: commit, dirty flag,
compiler and version, build type, preset, flags, hardware and repetition
statistics, via `benchmark::AddCustomContext` and a custom p95 statistic
(TECHNICAL_SPECIFICATION §9.8).

## ADR-018 — Static libraries only in v0.x

**Status.** Accepted by the project owner, 2026-11-21.

**Decision.** Static libraries only (`arnsf_math` is header-only/INTERFACE).
Shared-library support is deferred until a consumer needs it.

## ADR-019 — Node-beam time integration scheme — **Open**

**Context.** Stiffness and node masses determine the stable explicit time step.
Candidates: explicit symplectic Euler with sub-steps, XPBD, implicit Euler
(TECHNICAL_SPECIFICATION §8.9).

**Decision.** Not yet. Phase 5 prototypes at least two schemes on the same test
structures and compares stability limit, energy behavior, static accuracy and
CPU cost per simulated second.

## ADR-020 — Rigid-body integrator and constraint solver

**Decision.** Semi-implicit Euler with world-frame angular velocity
and implicit gyroscopic handling; PGS/sequential impulses with warm starting
and persistent manifolds (impulse cache owned by `world`).

**Open part.** Position-drift correction — decided by Phase 4 benchmarks.
Physical-invariant tests use measured bounds (TECHNICAL_SPECIFICATION §10.8),
because position correction and warm starting can change energy.

**Note on prior art.** Open-source engines are studied as references, not
copied; adapted code keeps its license notice (DEPENDENCIES §3).

## ADR-021 — Location of vehicle-specific models — **Open**

Options: (1) ARNgine only; (2) optional `arnsf::vehicle` module in this
repository; (3) separate repository. Leaning: option 2 once the generic
primitives are stable. Owner decision.

## ADR-022 — Project license — Apache-2.0

**Status.** Accepted by the project owner, 2026-11-21.

**Decision.** ARNSF is licensed under the Apache License, Version 2.0.

**Reasons.** Permissive (usable in open-source and commercial products,
including ARNgine under any license the owner later picks); an explicit
patent grant and patent-retaliation clause, relevant for algorithmic
simulation work; contribution terms built into the license (§5), so no
separate CLA is required by the license itself.

**Consequences.**
- `LICENSE` holds the unmodified official Apache-2.0 text, added 2026-11-21
  from `https://www.apache.org/licenses/LICENSE-2.0.txt` (11 358 bytes,
  SHA-256 `cfc7749b96f63bd31c3c42b5c471bf756814053e847c10f3eb003417bc523d30`).
  It is never edited: the appendix line `Copyright [yyyy] [name of copyright
  owner]` is part of the official template and stays as is. The project's
  own copyright line goes into source-file headers and/or a `NOTICE` file.
- Source files start with `// SPDX-License-Identifier: Apache-2.0`.
- A `NOTICE` file is optional under Apache-2.0; if one is added, it must stay
  short and contain only attribution notices. The copyright holder line
  ("Copyright <year> <holder>") is still to be decided (O-10, not an M0
  prerequisite); no `NOTICE` file exists until then.
- No CLA or DCO for now: contributions fall under Apache-2.0 §5 ("Submission
  of Contributions"). Revisiting this is open item O-10.
- Not combinable with GPLv2-only code; compatible with GPLv3 (in one
  direction: Apache-2.0 code may be included in GPLv3 works).
- All proposed dependencies (BSL-1.0, Apache-2.0, BSD-3, MIT, unmodified
  MPL-2.0) are compatible. See DEPENDENCIES.md §5.

## ADR-023 — Dependency acquisition

**Status.** Accepted by the project owner, 2026-11-21.

**Decision.** For development dependencies: `find_package` first; fall back to
`FetchContent` pinned to an exact release archive with hash. No git submodules.
A vcpkg manifest may be added later as an optional convenience (not in M0).

## ADR-024 — Configuration as validated plain structs

**Decision.** All configuration is C++ structs with documented defaults and
`validate()`. No file-format parser in the library.

## ADR-025 — CI on GitHub Actions; Clang + libc++ required

**Status.** Accepted by the project owner, 2026-11-21 (provider and the libc++
requirement).

**Decision.** Continuous integration runs on GitHub Actions. Linux Clang with
**libc++** is a required configuration alongside MSVC, GCC/libstdc++ and
Clang/libstdc++. The job list is specified in TECHNICAL_SPECIFICATION §11.6
(spec-level detail; it can be refined without a new ADR as long as every
Tier-1 configuration stays required).

**Consequences.** C++23 library features must work with libc++ before use
(ADR-001 allowlist). Workflows live in `.github/workflows/`. Third-party actions
are pinned by commit SHA (DEPENDENCIES §2.4).

## ADR-026 — Stage 2 geometry primitives: representation and construction

**Status.** Accepted by the project owner, 2026-11-21 (decisions G-1 … G-5 of
TECHNICAL_SPECIFICATION §8.5.9).

**Context.** Stage 2 adds general-purpose geometry (owner decisions D3, D5 in
ROADMAP.md). The representation of its primitives fixes API conventions that
later stages (mass properties, collision) build on, and one choice (G-2)
refines the aggregate policy of ADR-010 for types with invariants.

**Decision.**
- **G-1:** points and directions are `math::Vector3<T>`; roles come from
  contracts and parameter names. No `Point3`/`Direction3` wrapper types.
- **G-2:** `Line` and `Ray` have unit directions guaranteed by construction.
  Construction never normalizes silently: explicit factories (`tryNormalizing`,
  `tryFromPoints`) validate finite, non-zero input, normalize explicitly and
  report failure with `std::optional`. The types are non-aggregates with private
  members (the `Matrix3` form of ADR-010), so no invalid instance can be created
  through the public API.
- **G-3:** one general-purpose oriented `Box` (OBB): `Transform` pose plus
  finite, non-negative half-extents. No stage 2 AABB; axis-aligned and other
  collision bounds belong to stage 4.
- **G-4:** `Capsule` = `Segment` + finite, non-negative radius; no redundant
  endpoint or orientation state.
- **G-5:** zero radius and zero half-extents are valid degenerate forms
  (point, segment, rectangle); negative dimensions are invalid; behaviour is
  specified per operation (TECHNICAL_SPECIFICATION §8.5.4).

**Consequences.** ADR-010 is unchanged: its aggregate policy for `Vector3` and
`Transform` and the non-aggregate form of `Matrix3`/`Quaternion` remain;
ADR-026 chooses the non-aggregate form for `Line` and `Ray`. The construction
form of `Plane`, `Sphere`, `Box` and `Capsule` is not decided here (open G-13);
the remaining geometry choices G-6 … G-12 stay open.

## ADR-027 — Validated construction for Plane, Sphere, Box, Capsule; no silent normalization

**Status.** Accepted by the project owner, 2026-11-21 (decision G-13 of
TECHNICAL_SPECIFICATION §8.5.9, approved with refinement).

**Context.** ADR-026 (G-2) made `Line` and `Ray` guarantee their unit direction
by construction. Applying it showed that `Plane`, `Sphere`, `Box` and `Capsule`
carry invariants too, and that the draft `Plane::tryFromPointNormal` would have
normalized its input silently. ADR-026 is left unchanged; this record extends
its construction policy.

**Decision.**
- `Plane` (finite unit normal, finite signed distance), `Sphere` (finite
  center, finite radius `≥ 0`), `Box` (valid `Transform`: finite translation
  and finite unit rotation quaternion; finite half-extents `≥ 0`) and `Capsule`
  (valid `Segment`, finite radius `≥ 0`) guarantee their invariants at
  construction: private data members, read-only accessors, no public setters,
  factories that fail through `std::optional`, and a valid default state.
- `Segment` and `Triangle` remain aggregates.
- No factory normalizes silently. A factory taking a direction or normal
  validates unit length with the existing `isUnit` rule (`|‖v‖² − 1| ≤ √ε`);
  normalization is offered only through separately and explicitly named
  factories (for example `Plane::tryNormalizingFromPointNormal`), the same
  principle ADR-026 applies to `Line` and `Ray`. No new global epsilon.

**Consequences.** Every stage 2 primitive except `Segment` and `Triangle` is
valid by construction, so operations need no validity preconditions for them.
Factory details are specified in TECHNICAL_SPECIFICATION §8.5.4. Geometry
decisions G-6 … G-12 remain open.

## ADR-028 — Typed, operation-specific intersection results with `std::variant`

**Status.** Accepted by the project owner, 2026-11-21 (decision G-6 of
TECHNICAL_SPECIFICATION §8.5.9).

**Context.** Stage 2 geometry intersections can have geometrically distinct
outcomes (no intersection, a point, a line, containment, coincidence).
`std::optional` alone would merge them, and a universal result structure with
optional fields would allow meaningless combinations.

**Decision.**
- Each intersection operation returns its own `std::variant` alias whose
  alternatives are exactly the outcomes mathematically possible for that pair
  of primitives; outcomes such as "contained" or "coincident" are defined per
  operation and appear only where they can occur.
- Payloads are small named structures (for example a parameter and point, or
  barycentric coordinates); a line result is the validated `Line` type itself.
- `std::optional` remains the convention for construction and validation
  failures (ADR-026, ADR-027); intersection results never encode them.
- Library code reads variants with `std::visit`, `std::holds_alternative` or
  `std::get_if`, never `std::get` (which throws; ADR-011).

**Consequences.** The concrete result types are specified in
TECHNICAL_SPECIFICATION §8.5.5.4. Thresholds, boundary handling, triangle
sidedness and coplanar overlap remain with the open decisions G-7 and G-8; if
G-7 decides to report coplanar overlap, the affected result types gain a
named alternative. ADR-026 and ADR-027 are unchanged.

## ADR-029 — Numerical accuracy of stage 2 geometry: tolerances, scaling, certificates and uncertainty bands

**Status.** Accepted by the project owner, 2026-11-22 (decision G-7 of
TECHNICAL_SPECIFICATION §8.5.9, Revision 9, including the clarification of
regression tests Z-2 and E-1). **Not implemented**: no geometry code exists and
none of the specified regression tests has been executed.

**Context.** Stage 2 geometry decides questions such as "parallel", "in the
plane", "degenerate" and "inside the triangle" with floating-point arithmetic.
The earlier draft of G-7 used built-in `√ε` defaults and reported coplanar
overlap and degenerate triangles as no hit. Review showed that such fixed
thresholds have no rounding-error justification, that a computed result could
claim disjointness for primitives that intersect, and that formulas assuming
exactly unit normals were wrong for normals accepted by the `isUnit` rule
(ADR-027). G-7 went through nine revisions; Revision 9 is the approved result.

**Decision.** [TECHNICAL_SPECIFICATION §8.5.6](TECHNICAL_SPECIFICATION.md#856-numerical-model-and-guarantees-g-7-approved-adr-029)
(numerical model and guarantees),
§8.5.5 (operations and result types) and §8.5.7 (regression tests) are the
binding numerical-accuracy specification for stage 2 geometry. In summary:

- **Floating-point model.** IEEE binary32/binary64, round-to-nearest,
  `FLT_EVAL_METHOD == 0`, no reassociation or finite-math modes, correctly
  rounded basic operations and square root; FMA contraction may or may not
  occur and every bound holds either way. Public geometry headers reject
  fast-math modes at compile time.
- **Tolerances.** Three separate classes — angular, degeneracy, distance — in
  `IntersectionTolerances<T>`, all defaulting to 0. Each decision adds a
  rounding allowance derived for that criterion; there is no global epsilon
  (ADR-010).
- **Scaling.** A power-of-two scaling procedure (S1–S7) with an explicit zero
  branch keeps intermediates in range; public lengths and positions are
  returned in world units.
- **Planes.** `Plane` caches a private derived factor `k̂ = 1/‖normal‖`,
  computed from the stored normal by every factory, so signed distances,
  closest points and parallel tests are Euclidean without normalizing or
  mutating the stored normal. This extends ADR-027 (private members) without
  changing it.
- **Certificates and bands.** Every decision that returns `NoIntersection` or
  `TriangleHit` has a branch condition and a certificate. A result is either
  certified or lies in a quantified uncertainty band (Lemma BC). Ray/segment–
  triangle side certificates follow Lemma SC; an exact zero height is
  certified only by vertex coincidence.
- **Results.** Triangles are double-sided. The result lists of ADR-028 are
  amended: `ParallelWithinTolerance` replaces `NoIntersection` wherever the
  primitives are only classified parallel (so `NoIntersection` is removed from
  Line–Plane and Plane–Plane, where disjointness cannot be certified), and
  Ray/Segment–Triangle gain `CoplanarIntersection` and `DegenerateTriangle`.
  ADR-028's principle — alternatives are exactly the possible outcomes — is
  unchanged; ADR-028 anticipated these named alternatives. The first variant
  alternative is an empty tag (`NoIntersection` where possible, otherwise
  `ParallelWithinTolerance`).
- **Input range.** Intersection queries require coordinates and plane
  distances within `B_T = 2^(emax−p)`; other operations state their conditional
  ranges.

**Why these procedures are required.** Ordinary textbook formulas give no
statement about what a computed answer means near the decision boundaries:
they can report disjointness for intersecting primitives, divide by quantities
that are zero only after rounding, overflow inside the supported range, or
mix scaled and world units. The specified procedures make every reported
outcome either provably correct or provably within a stated distance of the
true configuration, under the stated floating-point model.

**Relationship to the implementation.** The geometry implementation must
follow the mandatory procedures of §8.5.6 (operation order, scaling groups,
branch conditions); the allowance constants are tied to that order, and a
different formula requires a new derivation and an ADR. The module form
(G-9), API shape (G-11), boundary inclusion (G-8), the segment-pair rule
(G-10) and surface variants (G-12) are **not** decided by this ADR and remain
open.

**Specification approval is not implementation verification.** This ADR
approves the mathematics. The status labels in §8.5.6 (PROVEN, CONDITIONAL,
UNVERIFIED, NOT APPLICABLE) describe derivations, not code. The regression
tests of §8.5.7 are specified but have **not** been executed against any
geometry implementation; G-7 counts as implemented only when code following
§8.5.6 exists and those tests pass in CI. The exact-arithmetic test oracle
(§10.6a) is test infrastructure for that verification, not part of the
decision.

**Remaining limitations (recorded in §8.5.6.12).**
- Bands are forward and per decision; no backward-error guarantee is given.
- Band growth with sliver triangles, distant origins and grazing angles; the
  coplanar band is a posteriori only.
- **UNVERIFIED:** the accuracy of the Plane–Plane `Line`, the accuracy and
  representable range of `closestPoint(Triangle)`, the accuracy of individual
  `TriangleHit` weights, an a-priori coplanar band, and any backward-error
  band; certifying an exact zero height other than by vertex coincidence is not
  claimed.
- The `B_T` precondition is not checked in release builds.
- Bit-identical results across call sites need uniform FP contraction
  (depends on G-9).

**Consequences.** TECHNICAL_SPECIFICATION §8.5.5.4 lists the amended result
types, §8.5.6 the procedures and guarantees, and §8.5.7 the regression test
catalogue. ROADMAP records G-7 as approved and not implemented. ADR-026,
ADR-027 and ADR-028 are not rewritten; this record extends them as described.

## ADR-030 — Geometry module form: hybrid static library

**Status.** Accepted by the project owner, 2026-11-22 (decision G-9 of
TECHNICAL_SPECIFICATION §8.5.9). **Not implemented**: no `arnsf_geometry`
target, header or source exists yet.

**Context.** ARNSF applies its compiler flags `PRIVATE` to its own targets;
consumers keep their own flags (`cmake/ArnsfCompilerFlags.cmake`). Code in a
header-only module such as `arnsf::math` is therefore compiled with the
consumer's flags, while compiled ARNSF sources are built with ARNSF's
floating-point flags (`-ffp-contract=off`, MSVC `/fp:precise`; §10.9, checked
by `test_fp_contraction`). The approved numerical specification of geometry
(ADR-029, TECHNICAL_SPECIFICATION §8.5.6) states its bounds under the
floating-point model FA, allows FMA contraction (every bound holds either way),
and leaves bit-identity of the cached `Plane` factor `k̂` and of `Plane`
`operator==` across call sites CONDITIONAL on uniform contraction. With a
header-only form, the G-7 procedures, including the computation of `k̂`, would
be compiled into each consumer translation unit under that consumer's flags.

**Decision.** `arnsf_geometry` is a **static library** (ADR-018) with public
headers and compiled sources (TECHNICAL_SPECIFICATION §8.5.2):

- **Public headers** contain class templates and their data layouts, trivial
  accessors and default states, tolerance types, result tags, payloads and
  variant aliases, declarations of the numerical procedures, and the
  floating-point model guards required by G-7.
- **Compiled `.cpp` sources** contain every procedure governed by G-7 and all
  associated numerical calculations — scaling, degeneracy checks, distances,
  parallelism, in-plane tests, intersections and certificates — and the
  computation of the private `Plane` factor `k̂`. Public headers contain no
  definition of these procedures.
- **Scalar types.** All G-7 numerical procedures are explicitly instantiated
  for `float` and `double` only. Other scalar types are rejected with a
  `static_assert` (consistent with FA1 of ADR-029: IEEE binary32/binary64).
- **`k̂`.** Computed through a single out-of-line function in the compiled
  sources, used by every `Plane` factory, and stored as a private member. The
  helper may be marked non-inlinable if implementation-level verification
  justifies it; no other numerical procedure is required to be non-inlinable.
- **Floating-point flags.** The geometry component is built with ARNSF's
  floating-point compiler flags.

**Numerical guarantees are not strengthened.** This ADR makes the G-7
computations use ARNSF's compiled implementation; it changes no guarantee of
ADR-029. Bit-identity of `k̂` and of `Plane` `operator==` across call sites
remains **CONDITIONAL on uniform contraction** (§8.5.6.11). No bit-identity
across compilers or platforms is introduced (determinism level D3 is not a
goal, ADR-015). Regression tests K2 and PF-1 state the uniform-contraction
condition they assume.

**IPO/LTO.** Geometry builds currently use no interprocedural or link-time
optimization. Enabling it in the future requires a separate verification of
the floating-point guarantees, because it can move compiled code across the
boundary at which ARNSF's flags apply.

**Test FP2.** The G-7 bounds must be tested with floating-point contraction
enabled. Because the geometry sources are compiled with ARNSF's flags, this
must be implemented later as an isolated test configuration/build of ARNSF
itself; it must not change the normal production floating-point
configuration. It is not implemented by this ADR.

**Alternatives considered.**
- *Header-only templates, like `arnsf::math`* (the earlier G-9 draft): maximal
  inlining and the simplest build, but the G-7 procedures and `k̂` would be
  compiled with each consumer's flags, possibly differently in different
  translation units; ARNSF cannot portably force its floating-point flags onto
  consumer code without changing the consumers' flags; and every consumer
  translation unit would compile the full procedures.
- *Fully compiled, every member out of line*: the same flag control as the
  hybrid, but trivial accessors and default states, which involve no
  floating-point computation, would lose inlining for no benefit.

**Consequences and trade-offs.**
- The G-7 procedures are not inlined across the library boundary; calls to
  small queries cost a function call. Performance is measured with the stage 2
  micro-benchmarks; batched interfaces, if needed, are a later decision.
- The G-7 procedures cannot be instantiated for scalar types other than
  `float` and `double`.
- Both instantiations are compiled in every build and CI configuration of the
  library, including warnings-as-errors, no-exceptions and sanitizer jobs.
- The header/source split must be maintained when operations are added: a
  procedure governed by G-7 belongs in the compiled sources.
- Tests and benchmarks link `arnsf::geometry`; the consumer project links it
  once it exists.
- **Not decided here:** API shape (G-11), boundary inclusion (G-8), parallel
  segment pairs (G-10), surface variants and measures (G-12), shared libraries
  (ADR-018) and C++20 modules (ADR-005). `arnsf::math` stays header-only
  (ADR-018).
- ADR-005, ADR-015, ADR-018 and ADR-029 are unchanged; ADR-029's reference to
  G-9 as open is resolved by this record.

## ADR-031 — G-9 clarifications: procedure placement, scalar types and FP2

**Status.** Accepted by the project owner, 2026-11-22. Supplements ADR-030
(decision G-9), which remains accepted and unchanged. **Not implemented.**

**Context.** An independent review of ADR-030 found three points that its text
leaves open: where numerical procedures outside G-7 belong, whether the
`float`/`double` restriction applies to every geometry template, and how the
contraction-enabled test FP2 relates to ADR-015. Accepted ADRs are never
rewritten, so the owner's clarifications are recorded here. They do not
change the hybrid architecture of ADR-030, any guarantee of ADR-029 (G-7), or
ADR-015.

**Decision.**

- **A. Numerical procedures not governed by G-7.** Every procedure governed
  by G-7 has its implementation in the compiled sources (ADR-030). Numerical
  procedures **not** governed by G-7 may reside in public headers or in
  compiled sources. Their placement is decided individually when an operation
  is implemented, considering API requirements, performance, implementation
  dependencies and template-instantiation requirements. There is no blanket
  requirement that every numerical procedure is compiled. G-9 does not
  prescribe the placement of individual operations such as `closestPoint` or
  `transformed`; the API shape remains with G-11.
- **B. Scalar types.** All public `arnsf::geometry` templates support only
  `float` and `double`; any other scalar type is rejected at compile time with
  an appropriate `static_assert`, so no geometry type is partially supported.
  This restriction applies only to `arnsf::geometry`; `arnsf::math` retains
  its broader `std::floating_point` template support. It is consistent with
  FA1 of ADR-029 (IEEE binary32/binary64).
- **C. FP2 and ADR-015.** Production builds keep floating-point contraction
  disabled under ADR-015, with ARNSF's normal compiler flags unchanged. Test
  FP2 may use a dedicated, isolated test build of ARNSF with contraction
  enabled. This is a narrowly scoped testing exception to verify the G-7
  bounds under contraction; it must not alter the production configuration or
  weaken production guarantees. The exact FP2 configuration is reviewed when
  FP2 is implemented.

**Consequences.** TECHNICAL_SPECIFICATION §8.5.2 and the FP2 entry of §8.5.7
state these rules and reference this ADR. ADR-015, ADR-029 and ADR-030 are
unchanged; the bit-identity of `k̂` and of `Plane` `operator==` across call
sites remains CONDITIONAL on uniform contraction. G-8, G-10, G-11 and G-12
remain open.

## ADR-032 — Geometry public API shape (G-11)

**Status.** Accepted by the project owner, 2026-11-22 (decision G-11 of
TECHNICAL_SPECIFICATION §8.5.9). **Not implemented**: no geometry code exists.

**Context.** `arnsf::math` uses free functions for operations and static
member factories. G-2 and G-13 (ADR-026, ADR-027) fix static factories,
read-only accessors and validated construction. G-6 (ADR-028) establishes
operation-specific `std::variant` results for intersections; construction and
validation failures use `std::optional` according to the approved
conventions; G-7 (ADR-029) separately specifies `std::optional` results for
certain numerical operations, including `tryNormal` and `tryBarycentric`,
leaves the signatures to G-11, and gives the cached `Plane` factor `k̂` no
public accessor. G-9 (ADR-030, ADR-031) places the G-7 procedures in compiled
sources and restricts geometry templates to `float` and `double`.

**Decision.** TECHNICAL_SPECIFICATION §8.5.5 ("API shape") records the
decision in full. In summary:

- **Free functions.** Every geometry operation is a free function template in
  `arnsf::geometry`; factories remain static member functions and accessors
  remain member functions; no geometry operation is a member function.
- **Scalar type.** Function templates support `float` and `double`, with the
  scalar type deduced from the arguments (ADR-031); G-7-governed procedures
  follow the compiled-source and explicit-instantiation architecture of
  ADR-030 and ADR-031.
- **Argument order.** Point queries take (primitive, point). Pair operations
  take first the primitive whose parameter the result reports, following the
  order of §8.5.4 (line, ray, segment, plane, triangle). Same-type pairs keep
  the caller's order; the payload's "first" and "second" fields refer to
  argument positions. `transformed(T_AB, primitive)` takes the transform
  first. There are no reversed-order overloads.
- **Tolerances.** Tolerance parameters come last. Every intersection
  operation has a separate overload taking `IntersectionTolerances<T>`, as G-7
  requires; other operations take their trailing tolerance parameters as
  specified in §8.5.5.
- **Naming.** Every function that returns `std::optional` is named `try…`;
  predicates are named `is…`; `transformed` and `flipped` keep their names.
  The function `barycentric` is renamed `tryBarycentric` — a naming change
  only; its return type and the G-7 mathematics are unchanged. The line-pair
  closest-points operation is named `tryClosestPoints` only if it returns
  `std::optional`; its return type and parallel-pair semantics remain
  undecided. Struct fields named `barycentric` are unchanged. The `try` rule is
  a naming convention, not permission to introduce new operations that
  return `std::optional`.
- **Internal access to private state.** The public `Plane` header contains
  only a forward declaration of `detail::PlaneAccess` and a friend
  declaration; its definition exists only in a private header under
  `libs/geometry/src/`. It provides read-only access to the private state that
  compiled procedures need, such as `k̂`; it exposes no mutation, no
  construction and no public accessor, does not bypass validated construction,
  and is an internal implementation mechanism, not supported public API.

**Alternatives considered.**
- *Member functions for every operation:* asymmetric for pairs, class headers
  grow with every new pair, and unlike `arnsf::math`.
- *A mixed member/free style:* two conventions to learn and maintain.
- *Reversed-order overloads:* duplicated API surface and explicit
  instantiations, and ambiguous references to "first" and "second" in
  payloads.
- *A public or `detail/` header accessor for `k̂`:* visible to consumers,
  contrary to ADR-029's "no public accessor".

**Consequences.**
- IDE discovery is weaker than with member functions; documentation uses
  qualified calls (`geometry::intersect(…)`) to avoid argument-dependent
  lookup clashes with user templates.
- One friend declaration per type whose private state compiled procedures
  need (today only `Plane`).
- The function name `barycentric` is updated to `tryBarycentric` in the G-7
  text of TECHNICAL_SPECIFICATION (wording only).
- ADR-026 … ADR-031 are unchanged; this record supplements them. G-2, G-6,
  G-7, G-9 and G-13 are unchanged.
- **Not decided here:** boundary inclusion (G-8); parallel segment-pair and
  line-pair behaviour, including the return type of the line-pair
  closest-points operation (G-10 or a separate owner decision); surface
  variants and measures (G-12).

## ADR-033 — Boundary inclusion semantics: closed sets (G-8)

**Status.** Accepted by the project owner, 2026-11-22 (decision G-8 of
TECHNICAL_SPECIFICATION §8.5.9, Approach A). **Not implemented**: no geometry
code exists.

**Context.** §8.5.4 already describes every stage 2 primitive as a closed set,
and G-7 (ADR-029) specifies how the procedures of §8.5.6 treat a computed
zero: it counts as included, and each procedure states its branch conditions,
certificates and uncertainty bands. The specification marked boundary
inclusion as open (G-8) and noted that G-8 might change how ties within the
uncertainty bands are resolved. The draft text also described `contains` as
using "exact comparisons", which mixed its mathematical meaning with a
floating-point implementation that has not been analysed.

**Decision.** TECHNICAL_SPECIFICATION §8.5.4, §8.5.5.3 and §8.5.6.0 record the
decision in full. In summary:

- **Closed sets.** Every stage 2 primitive is a closed set: the origin of a
  ray, both endpoints of a segment, the edges and vertices of a triangle and
  the surface of a sphere, box or capsule belong to it. Degenerate shapes of
  G-5 are closed lower-dimensional sets without interior. Boundary contact
  counts as intersection and is reported through the result alternatives
  already defined by G-6 and G-7.
- **G-7 is unchanged.** The G-7 tie rule is kept exactly: a computed zero
  counts as included. The procedures of §8.5.6 keep their branch conditions,
  certificates, uncertainty bands and guarantees. G-8 does not change how ties
  within the uncertainty bands are resolved, and changes nothing in G-7.
- **`contains`: contract and implementation are separate.**
  `contains(Sphere | Box | Capsule, p)` is true if and only if `p` belongs to
  the closed set of §8.5.4 (boundary included); the implementation evaluates
  the defining inequality on floating-point values with zero tolerance, and
  zero tolerance does not mean exact arithmetic.
  `contains(Sphere | Box | Capsule, p, tolerance)` is true if and only if the
  mathematical signed distance of `p` is `≤ tolerance` (inclusive);
  `tolerance` is absolute, in length units, and may be negative, which shrinks
  the set; the implementation evaluates with floating-point values.
  Containment for lines, rays, segments, planes and triangles remains
  "distance ≤ caller tolerance", with no dedicated predicate.
- **Numerical status of `contains`: UNVERIFIED.** The mathematical contract is
  the definition of `contains` and is not weakened or made approximate. How
  closely the floating-point result follows it has not been analysed: near the
  boundary, for degenerate shapes (G-5) and for extreme magnitudes the
  computed result may differ from the mathematical one, and no bound is
  given.
- **G-7 guarantees do not apply to `contains`.** `contains` is not a procedure
  of §8.5.6; none of the G-7 certificates, uncertainty bands, rounding
  allowances or tolerance classes applies to it, and no G-7 guarantee may be
  inferred for it.
- **No new API.** No new operation, overload, result alternative, three-way
  (inside/on/outside) classification, certification flag, tolerance class or
  epsilon is introduced.
- **Deferred to stage 4.** Watertight rules for triangle meshes (shared edges
  and vertices counted once) and solid–solid tangency semantics.

**Alternatives considered.**
- *A — closed sets, G-7 tie rule unchanged (chosen):* matches §8.5.4 and the
  approved G-7 procedures; no change to proven or conditional guarantees.
- *B — open sets:* boundary contact would not be intersection; contradicts the
  approved primitive definitions and G-5 degenerate shapes (which would
  become empty), and would require new G-7 branches.
- *C — half-open or tie-breaking conventions (for example, watertight edge
  ownership):* useful for meshes, but requires an exact or certified
  orientation scheme that stage 2 does not have; deferred to stage 4.
- *D — three-way classification or a certification flag on `contains`:* new
  API surface and new numerical analysis; not needed for stage 2.

**Consequences.**
- TECHNICAL_SPECIFICATION §8.5.4 states the closed-set rule; §8.5.5.3 gives
  each `contains` overload a mathematical contract and an implementation
  note and marks its numerical status UNVERIFIED; §8.5.6.0 no longer says that
  G-8 may change tie resolution. The §8.5.6 procedures are unchanged.
- Callers that need robust containment near a boundary or for degenerate
  shapes use the tolerance overload, as G-5 already advises; its result is
  likewise not covered by a G-7 guarantee.
- Any future numerical analysis of `contains` requires a separate owner
  decision.
- ADR-026 … ADR-032 are unchanged; this record supplements them. G-5, G-6,
  G-7, G-11 and G-13 are unchanged.
- **Not decided here:** parallel segment-pair and line-pair behaviour (G-10);
  surface variants and measures (G-12).

## ADR-034 — Closest points for segment and line pairs (G-10); D1/D2 evaluation clarification

**Status.** Accepted by the project owner, 2026-11-24 (decision G-10 of
TECHNICAL_SPECIFICATION §8.5.9, at the specification and design level).
**Not implemented**: no geometry code exists, and no test of this record has
been written or executed. This record supplements ADR-029 for the evaluation
of tests D1 and D2; ADR-029 is unchanged.

**Context.** The specification drafted `closestPoints(Segment, Segment)` with
an unresolved rule for pairs classified parallel by test D2, and a draft
line-pair operation whose return type and parallel semantics G-11 (ADR-032)
left undecided. ADR-029 records the D1/D2 formulas and their cross-product
rounding bounds, but not their scaling groups, norm evaluation, underflow
treatment or range, and no soundness or certification statement for them.
Notation: first segment P₀ → P₁, second Q₀ → Q₁; D* the exact minimum distance;
σ the sine of the angle between the directions; u = P₁ − P₀, v = Q₁ − Q₀,
r = P₀ − Q₀.

**Decision.** TECHNICAL_SPECIFICATION §8.5.5.2 ("Segment and line pairs"),
§8.5.6.4 (S5 rows for D1 and D2), §8.5.6.5 (D1/D2 evaluation clarification),
§8.5.6.12 (guarantee rows 47–63), §8.5.6.13 (procedures and proofs) and §8.5.7
(G-10 test requirements) record the decision in full. In summary:

- **`closestPoints(Segment, Segment)`** returns
  `ClosestPointPair<T>{pointOnFirst, pointOnSecond, s, t}`, s, t ∈ [0, 1].
  - *Mathematical minimum.* D* always exists. The minimizing pair is unique
    except when the segments are exactly parallel and their projections
    overlap with positive length; the parameter on a zero-length segment is
    never unique.
  - *Numerical classification.* Test D2 with τa = 0. D2 is a numerical
    classification, not an exact-parallelism test. An exactly parallel pair
    is always classified as parallel. The guarantees are one-way: a `parallel`
    result implies σ ≤ 6.8285ε; a `non-parallel` result implies σ > 1.1715ε.
    Between these bounds, no classification outcome is guaranteed by the
    derived bounds alone. "Non-parallel" certifies σ > 0, so the pair is
    unique.
  - *Non-parallel branch.* Procedure SS-A yields, in exact arithmetic, the
    unique minimizing pair.
  - *Parallel branch.* For exactly parallel segments, R2 attains D*. For
    non-parallel segments routed to R2, R2 returns a representative pair and
    does not guarantee that it is the minimizing pair; it may coincide with
    the minimizer in particular configurations. In exact arithmetic its
    distance satisfies D* ≤ d_R2 ≤ D* + 2σ‖Q₁ − Q₀‖. When the minimizing set is
    not unique, R2 returns the midpoint of the overlap.
  - Zero-length segments get parameter 0 (G-5).
  - Results are finite when every input coordinate satisfies abs ≤ Ω/4
    (CONDITIONAL); this is not an asserted precondition. Floating-point
    accuracy: UNVERIFIED.
- **`distance(Segment, Segment)`** is the length of the returned pair,
  computed with the S5 scaled norm, never from unscaled squares. When D2
  returns `non-parallel` it equals D* in exact arithmetic; when D2 returns
  `parallel` it is at least D* and exceeds it by at most 2σ‖Q₁ − Q₀‖ in exact
  arithmetic. It can be > 0 for segments that touch. Rounding: UNVERIFIED.
- **`tryClosestPoints(Line, Line)`** returns
  `std::optional<ClosestPointPair<T>>` (s, t signed lengths in world units).
  `nullopt` is returned exactly when test D1 classifies the directions as
  parallel. This is a numerical classification, not an exact-parallelism
  test; an exactly parallel pair is always classified as parallel. The one-way
  guarantees are: a `parallel` result implies σ ≤ 3.4159ε; a `non-parallel`
  result implies ‖d₁ × d₂‖ ≥ 0.5852ε. These are separate bounds on different
  quantities. They do not define a single interval for σ or fully
  characterize the classification in terms of σ alone. A value means the
  lines are certified non-parallel, so the pair is unique.
  - *Precondition:* every coordinate of both origins satisfies abs ≤ B_T/2,
    checked by `ARNSF_ASSERT`, not in release builds. Under it the exact
    result is representable (PROVEN).
  - Finiteness of the computed result and accuracy: UNVERIFIED. The formula
    and its bound on computed magnitudes are a separate pre-implementation
    item; the operation is not implemented before it is recorded.
- **`distance(Line, Line)`** is deferred from stage 2.
- **No caller-configurable angular tolerance** (τa = 0); the derived rounding
  allowances still apply. Both operations are G-7-governed procedures in the
  compiled sources, explicitly instantiated for `float` and `double`
  (ADR-030, ADR-031). `closestPoint(Segment, p)` is not modified; R2's c₀ and
  c₁ equal its results mathematically, with no bitwise relation claimed.
- **F9** is a design criterion, not a uniqueness theorem: a rule that returns
  a pair from the minimizing set M, depends only on M and commutes with proper
  rigid motions must return the midpoint pair; without the second assumption,
  other rules exist.

**D1/D2 evaluation clarification (supplements ADR-029).** The D1/D2 formulas,
thresholds and rounding bounds are unchanged.

- K1: D1 does not scale the unit directions. D2 and the segment-pair procedure
  scale û = P₁ ⊖ P₀, v̂ = Q₁ ⊖ Q₀ and r̂ = P₀ ⊖ Q₀ each as its own group (e_u,
  e_v, e_r); in a mixed pair only the segment direction is scaled. Zero
  branch: û = 0 ⇔ P₀ = P₁ (zero-length segment, handled before D2; likewise
  v̂); r̂ = 0 ⇒ r_s = 0, e_r := 0.
- K2: fl‖Ĉ‖ and N̂(·) use the S5 row "Norm of a non-unit vector".
- K3: the D1/D2 cross products carry the η underflow allowance (S2).
- K4: segment pairs abs ≤ Ω/4 (conditional); line pairs abs ≤ B_T/2
  (asserted); intersection queries B_T (unchanged).
- K5 (τa = 0; conservative constants for binary32 and binary64): D2 `parallel`
  ⇒ σ ≤ 6.8285ε, `non-parallel` ⇒ σ > 1.1715ε; D1 `parallel` ⇒ σ ≤ 3.4159ε,
  `non-parallel` ⇒ ‖d₁ × d₂‖ ≥ 0.5852ε. The D1 lower bound is on ‖d₁ × d₂‖,
  not on σ. None of these guarantees is bidirectional. G1 holds for both
  tests. Exact derived values (binary64 / binary32): 6.8284271ε / 6.8284303ε,
  1.1715729ε / 1.1715697ε, 3.4142136ε / 3.4158828ε, 0.5857864ε / 0.5852973ε;
  the recorded constants are rounded outward.

**Procedures (§8.5.6.13).**

- *Scaled quantities:* a_s = u_s·u_s, b_s = u_s·v_s, c_s = v_s·v_s,
  d_s = u_s·r_s, e_s = v_s·r_s; Δ̂_s = N̂_C ⊗ N̂_C from D2's own N̂_C;
  num_s = Ĉ·(v_s × r_s).
- *Conversions:* s_world = 2^(e_r−e_u)·s_scaled, t_world = 2^(e_r−e_v)·t_scaled;
  scaled clamp intervals s_scaled ∈ [0, 2^(e_u−e_r)], t_scaled ∈ [0, 2^(e_v−e_r)].
  All clamps are performed in world parameters through QC/CQ; neither
  2^(e_u−e_r) nor an unclamped world parameter is ever formed.
- *MS(x, p, y, q)* represents 2^p·x + 2^q·y as 2^m·N, scaling each term by its
  actual magnitude: zero terms are handled explicitly (a single nonzero term
  is normalized exactly); otherwise m = max(p + ilogb(x), q + ilogb(y)) and
  N = scalbn(x, p − m) ⊕ scalbn(y, q − m).
- *QC(n, d, k)* (d > 0 normal) classifies 2^k·n/d as BELOW (n < 0), ABOVE or a
  value, from E = ilogb(n) − ilogb(d) + k and the mantissa ratio ρ̂ (E ≥ 1 →
  ABOVE; E ≤ −1 → value scalbn(ρ̂, E); E = 0 → ABOVE if ρ̂ > 1, else ρ̂).
  CQ clamps it: BELOW → 0, ABOVE → 1.
- *Procedure SP:* Z (zero-length segments: (0, 0) when both are points;
  otherwise the free parameter is 0 and the other is the clamped projection
  CQ(e_s, c_s, e_r − e_v) or CQ(−d_s, a_s, e_r − e_u)); D (D2: `non-parallel` →
  SS-A, `parallel` → R2); SS-A (s₁ = CQ(num_s, Δ̂_s, e_r − e_u); t₁ classified
  by QC on MS(b_s ⊗ s₁, e_u, e_s, e_r); BELOW → (CQ(−d_s, a_s, e_r − e_u), 0);
  ABOVE → (CQ(M, a_s, m′ − e_u), 1) with (M, m′) = MS(b_s, e_v, −d_s, e_r));
  R2 (c₀ = CQ(−d_s, a_s, e_r − e_u), c₁ = CQ(M, a_s, m′ − e_u),
  s_R = (c₀ ⊕ c₁) ⊗ ½, t_R = CQ on MS(b_s ⊗ s_R, e_u, e_s, e_r)); points
  P̂ = P₀ ⊕ (s ⊗ û), Q̂ = Q₀ ⊕ (t ⊗ v̂); distance by the S5 scaled norm.
- *Branch boundaries:* when a mathematical decision value lies within the
  accumulated rounding of 0 or 1 the computed branch may differ from the
  exact one; no band is derived (UNVERIFIED). Both branches give the same pair
  at a boundary in exact arithmetic.

**Proof status (§8.5.6.12, rows 48–63).** PROVEN: the R2 lemma, scoped to
u, v ≠ 0 (zero-length segments are handled by the Z branch, not by R2);
SS-A in exact arithmetic, conditional on D2 certifying Δ > 0, by KKT with the
interval argument for t₁ < 0 covering b > 0, b < 0 and b = 0; MS (no
overflow, exact zero and sign, relative error ≤ u + 2λ); QC/CQ; branch
agreement at boundaries; the conversions; Δ̂_s ≥ 16ε² for separate groups
only; the K5 constants under K1–K4; exact representability of the line-pair
result under B_T/2; reversal invariance in exact arithmetic. CONDITIONAL:
finiteness of segment-pair outputs (abs ≤ Ω/4); bit-identical results across
call sites (uniform contraction). UNVERIFIED: the branch for decision values
within accumulated rounding of 0 or 1; floating-point accuracy of
segment-pair parameters, points and distance; finiteness and accuracy of the
computed line-pair result. Bitwise reversal invariance is not guaranteed in
general.

**Tests (§8.5.7).** R2-LEM, SB-1, SSA-EX and BND-1 against the exact oracle
(§10.6a); MS-1, MS-2, QC-1; D2-G1, D2-SB, D2-CERT, NP-4, LR-3; SS-1 to SS-12
and SS-16 against the oracle; SS-8 with a bitwise assertion only for cases
mechanically verified to be exact in every operation; CE-1, CE-1×2⁶⁰, CE-2;
RG-1; LR-1, LR-2 (after the pre-implementation item), LL-1 to LL-6;
observation-only accuracy tests; DC-1, DET-1. None is written or executed.

**Alternatives considered.**
- *The draft rule* (s from the second segment's start only): depends on the
  labelling of the second segment.
- *Renaming the operation or a tagged result:* renaming misdescribes the normal
  case; a tag distinguishing exact parallelism from the D2 band cannot be
  computed without exact predicates.
- *Better-of-candidates* (R2 or the best endpoint pair): no worst-case
  improvement, and rounding-driven selection between tied candidates.
- *A common scaling group for u, v, r:* simpler conversions, but a_s, c_s or
  Δ_s can underflow to zero after a certified `non-parallel` result.
- *`distance(Line, Line)` via the distance from `second.origin()`:*
  representation-dependent inside the D1 band, with an unbounded error.
- *A mixed sum scaled by max(p, q):* a dominant term can underflow.

**Consequences.**
- TECHNICAL_SPECIFICATION records the decision in the sections listed above,
  marks G-10 APPROVED in §8.5.9 and O-15, and updates guarantee row 47 and
  limitation 6 of §8.5.6.12 to reference this record.
- Implementation of segment pairs may start once code follows §8.5.6.13; the
  numerical properties marked UNVERIFIED remain to be established.
  `tryClosestPoints(Line, Line)` is not implemented before its formula and
  computed-magnitude bound are recorded.
- ADR-015 and ADR-026 … ADR-033 are unchanged; this record supplements ADR-029
  and ADR-032. G-2, G-5, G-6, G-7, G-8, G-9, G-11 and G-13 are unchanged.
- **Not decided here:** surface variants and measures (G-12).

## ADR-035 — Stage 2 scope closure

**Status.** Accepted by the project owner, 2026-11-24. This record closes the
scope of Stage 2 (Math Core); it is **not** an implementation record. Nothing
it covers is implemented. Previously accepted ADRs, including ADR-034, are
unchanged.

**Context.** A read-only Definition of Done audit of Stage 2 (2026-11-24)
found four open scope questions: decision G-12 (surface variants and measures,
TECHNICAL_SPECIFICATION §8.5.9, O-15); the scope of `Vector2`, `Vector4`,
`Matrix4` and Euler-angle conversions, which the Master Roadmap lists for
Stage 2 but the specification only mentions (§8.1, §8.4); the line-pair
operation `tryClosestPoints(Line, Line)`, whose contract ADR-034 records but
whose formula and computed-magnitude bound are not derived; and whether Stage 2
can be signed off while numerical accuracy items marked UNVERIFIED in the
specification remain unresolved.

**Decision.**

1. **G-12 — surface variants and measures: not in Stage 2.** Stage 2
   closest-point and distance operations remain solid-only, with their
   existing contracts and semantics. Surface-only closest-point and distance
   variants are outside Stage 2. Volume and area measurements are deferred to
   Stage 3, alongside the mass properties. G-12 is closed with this scope; the
   decision adds no Stage 2 implementation work.
2. **Math Core scope.** The Stage 2 specification scope includes `Vector2` and
   `Vector4` as aggregates following the established `Vector3` design rules;
   `Matrix4` as a general column-major 4×4 matrix, including `tryInverse` and
   affine helpers; and Euler-angle conversions through one generic algorithm
   covering all 12 axis sequences, every sequence explicitly identified as
   intrinsic or extrinsic. This record decides the scope only. The complete
   APIs, algorithms, naming scheme, numerical behaviour, singularity handling
   and test cases are not defined here; they belong to the separate
   specification task T2 (TECHNICAL_SPECIFICATION §8.4) and require owner
   approval before implementation.
3. **`tryClosestPoints(Line, Line)` — deferred from Stage 2.** Its approved
   contract (ADR-034) remains on record unchanged. Its formula and
   computed-magnitude bound have not been derived. No further derivation or
   implementation is required for Stage 2; the operation is implemented in a
   later stage or a separately approved task. It is not part of the Stage 2
   component list of ROADMAP. The deferral does not apply to the segment-pair
   operations `closestPoints(Segment, Segment)` and `distance(Segment,
   Segment)`, which remain in Stage 2 under ADR-034.
4. **Sign-off policy for UNVERIFIED numerical accuracy.** Stage 2 may be
   declared complete when all in-scope functionality is implemented and its
   specified mandatory tests pass. Numerical accuracy items explicitly marked
   UNVERIFIED in TECHNICAL_SPECIFICATION may remain unresolved at Stage 2
   sign-off. Every such item must remain clearly documented as UNVERIFIED, and
   no unverified numerical accuracy property may be presented as mathematically
   established or guaranteed. Further derivations, error bounds and accuracy
   validation remain future work. This policy does not waive implementation
   correctness, the required tests, or compliance with approved contracts.
   (It concerns the numerical status label UNVERIFIED of the specification,
   not the ROADMAP status value of the same name.)

**Alternatives considered.**
- *G-12:* add surface-only closest-point and distance variants in Stage 2; or
  add them together with volume and area as general geometry.
- *Math Core:* the same types with Euler conversions limited to the ZYX and XYZ
  sequences; or deferring `Matrix4` and Euler conversions, which would deviate
  from the Master Roadmap's Stage 2 list.
- *Line pairs:* derive the formula and computed-magnitude bound and implement
  the operation in Stage 2.
- *UNVERIFIED items:* require a derivation and tests for every UNVERIFIED
  accuracy item before Stage 2 can close.

**Consequences.**
- TECHNICAL_SPECIFICATION: §8.4 records the Stage 2 math scope; the §8.5 status
  note, §8.5.5.1, §8.5.5.7, §8.5.9 (G-12 APPROVED) and O-15 (RESOLVED) record
  G-12; §8.5.5.2, §8.5.6.13 and the G-10 test requirements of §8.5.7 mark
  `tryClosestPoints(Line, Line)` as deferred; limitation 6 of §8.5.6.12 is a
  status reference only.
- ROADMAP records the Stage 2 scope, the deferral and the sign-off policy.
- Scope closure is not implementation completion. Stage 2 remains IN PROGRESS
  until all in-scope functionality is implemented, its mandatory tests pass and
  the owner confirms the stage.
- ADR-015 and ADR-026 … ADR-034 are unchanged; this record supplements ADR-034
  only by moving the line-pair operation out of Stage 2, without changing its
  contract.

---

## ADR-036 — `Matrix4` inversion method (MC-3): cofactor / adjugate

**Status.** Accepted by the project owner, 2026-12-08. Not implemented.
Relates to ADR-035, which is unchanged.

**Context.** ADR-035 places `Matrix4` with `tryInverse` in Stage 2 and leaves
the algorithm to specification task T2. The T2 draft lists the method as MC-3.

**Decision.**

1. MC-3 is cofactor / adjugate on a power-of-two scaled copy `B` of the input.
2. The earlier provisional preference for scaled LU is superseded. The LU
   analysis is historical research and does not apply to this algorithm.
3. The [Stages 1–2 analysis record](analysis/matrix4/CLOSURE_STAGES_1_2.md)
   describes the algorithm analysed. Its operation sequence is an analysed
   reference, not a normative specification: no operation order becomes
   normative until T2 is approved. This decision does not depend on the content
   or status of that record.

**Scope of the supporting analysis.** The minor and determinant results hold
only under the IEEE baseline stated in that record and only relative to the
computed matrix `B`. They do not establish inverse accuracy,
condition-estimation accuracy or any general `tryInverse` acceptance guarantee.

**Not decided.** Approval of T2; MC-1, MC-2 and MC-4 … MC-7; the operation
order.

**Alternatives considered.** Unscaled cofactors; scaled LU with pivoting.

**Consequences.**
- The Stages 1–2 analysis record documents the supporting analysis. Owner
  sign-off on that record closes only Matrix4 Numerical Analysis Stages 1–2. It
  does not approve T2, implement `Matrix4` or complete ARNSF Stage 2: Math Core.
- At the date of this record, T2 is a separate specification that is neither
  approved nor implemented. No operation order becomes normative until T2 is
  approved.

---

## ADR-037 — Fidelity target and a simplified `Matrix4` inversion certificate

**Status.** Accepted by the project owner, 2026-12-11, as revised below. Not implemented. Revised twice on 2026-12-11 after the two
rounds of an independent Opus review (Round 1: 0 blocker, 4 major, 6 minor;
Round 2: 0 blocker, 2 major, 5 minor); the revisions do not change the status,
and the corrections made after Round 2 were not reviewed (the gate's two Opus
rounds are used up). The effects below took effect on acceptance in this
record; the specification text is rewritten afterwards (Consequences). It supersedes owner decision D2
(`volatile` storage of `N` and `B`, supported configurations) of the T2 draft;
it amends OB-3 (the exponent range stays as a cheap check without a flush-mode
guarantee) and OB-4 (assertion level and precondition of `inverse(m)`); it
replaces OB-5 for the inversion part; OB-1, OB-2 and the T2 round-to-nearest
consumer precondition (D3 of the T2 draft, not the determinism level D3 of
ADR-015) stay recorded in the specification. ADR-036 (MC-3), ADR-029 and
ADR-035 are unchanged.

**Context.**
- The T2 draft (spec §8.4.4) protects `Matrix4::tryInverse` from the audit
  finding F1 (the reference sequence can accept an exactly singular matrix)
  with a residual nonsingularity certificate and a written proof meant to hold
  for every supported configuration, including FTZ and DAZ.
- Two independent Opus rounds re-derived the proof on paper. Each round had one
  MAJOR finding about specification wording; the corrections made after Round 2
  were not reviewed. Compiled evidence exists for one toolchain (MSVC 19.51,
  `experiments/matrix4_evidence/RESULTS_B_C.md`): all four MXCSR modes ran and
  no check failed, but the platform `scalbn` never flushed, so the mechanism
  that makes flush modes dangerous was not exercised, and several tests could
  not have failed. It also showed that two compiled copies of the certificate
  can disagree on `ρ̂` under contraction, and that contraction takes effect on
  x86-64 only with an FMA-capable instruction-set flag. Reaching the draft's
  guarantee for every configuration would need more compilers, CI work and
  stronger tests.
- On 2026-12-11 the owner stated that the project's goal is a physically
  plausible, interesting simulation with realistic destruction, not an
  engineering-grade simulator, and that the resources and mathematical
  background for the latter are not available.
  [MASTER_ROADMAP §8](MASTER_ROADMAP.md) makes verification and validation
  against experiments mandatory only for engineering use; §1, §2 and the core
  principles speak of "high physical fidelity" and "verifiable results" and are
  not changed by this ADR.

**Decision.**
1. **Fidelity target.** ARNSF targets physically plausible, stable simulation.
   This item records the target and its consequence for `Matrix4` inversion
   only. It does not change ADR-029 (certificates labelled PROVEN for geometry
   stay as accepted) or ADR-035, whose distinction stays: a property supported
   only by tests is documented as *tested*, not as *guaranteed*, and accuracy
   marked UNVERIFIED stays UNVERIFIED. Whether MASTER_ROADMAP §1, §2 and §8
   are reworded is an owner decision outside this ADR.
2. **`Matrix4::tryInverse` keeps** MC-3 (ADR-036), the power-of-two scaling,
   the finiteness and zero tests, the exponent-range check of OB-3 (draft
   ranges; a cheap integer comparison kept as defence in depth, with no
   guarantee under FTZ or DAZ), the condition guard, the **residual check**
   (`ρ̂ ≤ 1/2` on the scaled copy, in ordinary arithmetic), the compile-time
   `static_assert`s of the draft (`is_iec559`, `radix == 2`, `digits` 24 or 53,
   `FLT_EVAL_METHOD == 0`) and the `#error` on fast-math for the whole of
   `matrix4.hpp`. The residual check remains the defence against F1.
3. **Integer safety.** The exponent `e` is compared with its range before it is
   negated or used as a `scalbn` argument (draft steps 3 and 4). `FP_ILOGB0`,
   `FP_ILOGBNAN` and `INT_MAX` fall outside the range, so no signed-integer
   overflow and no out-of-domain integer argument can occur, given a conforming
   `ilogb`. This is the only freedom from undefined behaviour the ADR claims.
4. **One evaluation (source level).** `B` and `N` are each computed once into
   local storage and every consumer (finiteness tests, norms, guard, residual,
   rescale) reads that storage; `N` is not recomputed per consumer. This is a
   normative implementation rule. It is not enforced by `volatile` and not
   inspected per compiler; rematerialization or different contraction of a
   stored value by a compiler is not covered, and the compiled evidence
   (MSVC 19.51 only) did not establish how often it occurs.
5. **Retired:** the `volatile` mechanism and per-configuration inspection (D2),
   the *supported configuration* concept, the statement that the certificate
   is guaranteed under FTZ and DAZ (including the draft's per-event flush
   premise as a requirement), and OB-5 (see item 9).
6. **Environment: two separate statements.**
   - *To return at all:* FP exceptions are masked. The procedure rejects by
     design through non-stop IEEE overflow (for example `adj/d`, `κ̂`, the
     rescale), so a host that enables overflow, divide-by-zero or invalid traps
     (for example some debug builds) can terminate on ordinary rejected inputs
     instead of receiving `nullopt`. Such hosts are not supported. `tryInverse`
     stays `noexcept`; this is a condition of use stated in the public
     documentation, not a call precondition checked by the library.
   - *For the tested nonsingularity property:* round-to-nearest, gradual
     underflow (no FTZ or DAZ), a conforming `ilogb` and `scalbn`, the
     one-evaluation rule holding in the compiled code, and contraction only of
     the kind the draft model M2 allows. No excess precision and the other
     compile-time conditions are checked by the header. In another environment
     the result is unspecified: a wrong accept, including of a singular matrix,
     or a reject. Consumers that enable FTZ or DAZ (for example some rendering
     code) are not a supported use for nonsingularity. Whether the language
     standard makes non-default FP modes undefined behaviour was not checked.
7. **Statement of the property.** The residual check is described as a *tested*
   property (including the F1 cases, by injection of `B` and `N`; the F1
   phenomenon itself has not been reproduced in compiled code) and, in the
   default environment, supported by the non-normative draft analysis; it is
   not promised as a proven property. This covers nonsingularity and
   `‖m·R − I‖∞ < 1` for an accepted `R`. Accuracy of `R` stays UNVERIFIED.
8. **`inverse(m)`.** `inverse` and `tryInverse` use one shared procedure.
   `inverse` returns the value it computes and asserts at level 1 that the
   procedure accepted `m` (this amends OB-4, which said level 2). The
   acceptance decision may be unused when assertions are off (level 0), and the
   specification does not say whether the residual steps are then evaluated.
   Its precondition is stated as: the shared procedure accepts `m` at that
   call. Under FP contraction two separate calls, even with the same flags,
   may differ in value for any input and in decision near any rejection
   threshold (`ρ̂`, `κ̂`, `maxCondition`, the guard, `d`, the finiteness tests);
   this is a documented limit.
9. **Replacement of OB-5 (an acceptance criterion, not an approval
   condition).** The specification of the inversion part is approved first;
   implementation is then authorized by the owner as CLAUDE.md requires. The
   inversion part is accepted when its tests of spec §8.4.7 (the "Inversion"
   and "Inversion certificate" rows and the `tryAffineInverse` tests of the
   "Affine helpers" row) pass on the CI toolchains of ADR-025 and the README
   with contraction **effective** and with contraction off. Effective means,
   on x86-64, `/fp:contract /arch:AVX2` or `-ffp-contract=fast -mfma` (or
   `-march=x86-64-v3`); the run must include a probe test that fails if no
   fusion occurred. At least one test shows that the residual check (not an
   earlier rejection) rejects an F1-type matrix by injection of `B` and `N`;
   it tests the wiring, not that the compiled adjugate reproduces F1. The
   contraction-effective test target is an explicit exception, for tests only,
   to the contraction-off rule of spec §10.9 and ROADMAP M0-AC-07. The
   condition of a separate review of the written proof is dropped.
10. **T2 may be approved in parts.** Separable parts: `Vector2`, `Vector4`,
    Euler angles and, optionally, `Matrix4` structure and algebra and the
    affine helpers other than `tryAffineInverse` (`fromAffine`, `fromTranslation`,
    `fromScale`, `fromRotation`, `fromTransform`, `isAffine`, `linearPart`,
    `translationPart`, `transformPoint`, `transformDirection`). The inversion
    part is `tryInverse`, `inverse` and `tryAffineInverse`. This ADR approves
    no part.
11. **Authority and records.** Spec §8.4.7 marks D2 "superseded
    by ADR-037", OB-3 "amended by ADR-037", OB-4 "amended by ADR-037" and OB-5
    "replaced by ADR-037 for inversion". OB-1, OB-2 and the T2 round-to-nearest
    consumer precondition stay recorded in the specification (the last one
    reworded by item 6). The ROADMAP plan "one ADR for MC and OB decisions at
    T2 approval" is replaced by this ADR for the items it covers; the owner
    decides about the rest.
12. **Existing analysis.** `docs/analysis/matrix4/` and
    `experiments/matrix4_evidence/` stay as historical reference, not normative.

**Not decided.** Approval of any part of T2; exact test tolerances; when a
stronger guarantee would be adopted; rewording of MASTER_ROADMAP; whether a
future target needs engineering-grade verification; whether the language
standard makes non-default FP modes undefined behaviour.

**Alternatives considered.**
- Keep the proof-based guarantee for every configuration: the strongest, but
  needs several compilers, CI, stronger tests and a compiler-dependent
  mechanism; weeks of work for a goal the owner does not have.
- Drop `volatile` and also the one-evaluation rule: rejected, because the
  draft analysis depends on the checks reading the same `N`.
- Drop the exponent-range check as well: rejected; it costs two integer
  comparisons, keeps the integer path safe and protects hosts that run with
  FTZ or DAZ, which game engines may do; the draft's FTZ/DAZ analysis stays
  unverified.
- Remove the residual check: simplest, but leaves F1 open in the default
  environment.
- Replace the cofactor method: out of scope; ADR-036 is unchanged.

**Consequences.**
- F1 is addressed in practice in the default environment with a weaker,
  honestly labelled property. Outside the default environment a singular matrix
  may be accepted, and with unmasked FP traps the call may not return.
- Because the exponent range is kept, the ranges and boundary tests of the T2
  draft remain valid.
- Specification text that must be rewritten after acceptance: §8.4.1 (OB-5,
  supported configurations, "draft proof-based statement"); §8.4.4 (the Option B
  header that cites OB-5 and the written proof; the wording of M2 as "the
  stated guarantee"; the meaning of a successful certificate; the *Runtime and
  platform assumptions* paragraph, whose FTZ/DAZ sentence relies on the
  exponent restriction; the *Further premises* and *Supported configuration*
  paragraphs; the `inverse(m)` assertion levels and precondition; the API
  contract wording); §8.4.7 (the OB table rows for OB-3, OB-4 and OB-5, the
  `inverse(m)` "level 2" test row, the FTZ/DAZ run wording, and the sentence
  "whether any of them needs an ADR is an open owner question"); ROADMAP
  "Resume here".
- `tryAffineInverse` delegates to `Matrix3::tryInverse`, which has no residual
  check and two open suspicions (ROADMAP); it belongs to the inversion part
  (item 10) and is not made safer by this ADR.
- Item 9 needs a contraction-effective test target and a fusion probe; the
  exception to the contraction-off rule is limited to tests.
- The work on the proof and the evidence harness is kept as a basis if a
  stronger guarantee is wanted for an engineering application.

## ADR-038 — Plane–Plane line origin: operation order, scaling and `std::fma`

**Status.** **Accepted** (owner, 2026-12-13; proposed the same day). The owner
decided the computation below for the implementation of geometry part 5; this
record supplements ADR-029, which is unchanged. The acceptance includes the
finiteness derivation below, whose underflow step is a crude estimate.

**Context.** ADR-029 and TECHNICAL_SPECIFICATION §8.5.6.5 give the origin of
the Plane–Plane line as `p₀ = (d₁(n₂ × C) − d₂(n₁ × C))/‖C‖²` with
`C = n₁ × n₂`. §8.5.9 left its operation order and scaling open. For nearly
parallel planes `C`, and the difference that determines `p₀`, cancel.

**Decision.**

1. **Formula.** `p₀ = (C × V)/‖C‖²` with `V = d₂n₁ − d₁n₂`. It is the same
   rational expression: `C × V = d₂(C × n₁) − d₁(C × n₂) =
   d₁(n₂ × C) − d₂(n₁ × C)`, so it holds for non-unit normals.
2. **Scaling.** `d₁` and `d₂` form one group (as for coincidence, S5), scaled
   by one power of two. Zero branch `d₁ = d₂ = 0`: `p₀ = 0`. The normals are
   not scaled. The result is returned with `scalbn`.
3. **Operation order.** Each component of the `C` and `V` used for `p₀` is a
   difference of two products `ab − cd` computed with Kahan's algorithm:
   `w = c ⊗ d`, `e = fma(−c, d, w)`, `f = fma(a, b, −w)`, result `f ⊕ e`.
   Then `C × V` (ordinary arithmetic, component formula of L-cross),
   `‖C‖² = (Cx² + Cy²) + Cz²`, and each component of `p₀` is one quotient.
4. **Arithmetic assumption added to the model of ADR-029 (FA3).**
   `std::fma` is correctly rounded. It is used by this computation only.
5. **Unchanged.** The direction is `normalize(Ĉ)` with the ordinary `Ĉ` of
   PAR. PAR, ORIENT and COIN are unchanged, as are all guarantees of ADR-029
   about classification.

**Known limitation.** The direction of the line comes from the ordinary `Ĉ`,
whose relative error grows as the planes approach parallel: roughly
`ε/angle` (an analytic estimate, not measured). Changing it would change the
approved procedure and needs a further ADR.

**Accuracy: UNVERIFIED** (ADR-035). No error bound for `p₀` is derived or
claimed. The choice rested on a float32 simulation in Python (not compiled
C++; 1500 random plane pairs per angle) whose script and output are not
recorded in the repository, so the figures cannot be reproduced from it. Its worst error of `p₀`
relative to `‖p₀‖`, in units of float ε, at angles 1 / 10⁻² / 10⁻⁴ / 10⁻⁶ rad:

| Computation | 1 | 10⁻² | 10⁻⁴ | 10⁻⁶ |
|---|---|---|---|---|
| ADR-029 formula | 1.8 | 170 | 1.5·10⁴ | 1.7·10⁶ |
| `C × V`, ordinary `C` and `V` | 2.2 | 82 | 8.1·10³ | 6.9·10⁵ |
| `C × V`, Kahan `C` and `V` | 1.7 | 1.9 | 1.9 | 2.1 |

**Finiteness of the computed origin inside B_T.** A derivation of an upper
bound on the magnitude only; it is not an accuracy statement. Scaled units,
u = ε/2, mᵢ = ‖nᵢ‖.

1. When not PAR, σ > 0.58ε (P-G2), that is `‖C‖ > 0.58ε·m₁m₂`.
2. Absent underflow, Kahan's algorithm gives each difference of products a
   relative error of at most 2u (Jeannerod, Louvet and Muller, 2013). So the
   computed `Ĉ`, `V̂` satisfy `‖Ĉ‖ ≤ (1 + 2u)‖C‖`, `‖Ĉ‖ ≥ (1 − 2u)‖C‖` and
   `‖V̂‖ ≤ (1 + 2u)‖V‖`.
3. By L-cross, `‖fl(Ĉ × V̂)‖ ≤ (1 + √2·γ₂)‖Ĉ‖‖V̂‖`; the computed `‖Ĉ‖²` is at
   least `(1 − γ₃)‖Ĉ‖²`; each quotient adds one factor `(1 + u)`. Together
   `‖p̂₀‖ ≤ (1 + 16u)·‖V‖/‖C‖`.
4. `V` is a combination of `n₁` and `n₂`, so `C ⊥ V` and
   `‖V‖/‖C‖ = ‖p₀‖ ≤ (|δ₁| + |δ₂|)/σ`. With `|dᵢ| ≤ B_T`, the `isUnit` rule
   for mᵢ and point 1, this is below `0.87Ω` in world units, so
   `‖p̂₀‖ < Ω` and `scalbn` does not overflow.
5. Underflow (of a product, or of the smaller `d′ᵢ`), by a crude estimate
   rather than an underflow-aware analysis of Kahan's algorithm: it adds
   absolute errors of the order of `2^(emin−p)` per component in scaled units.
   Divided by `‖C‖² > (0.5ε)²` and returned with `2^e ≤ B_T`, they stay of the
   order of `2⁸` or less in world units, far below `Ω`.

Under FMA contraction no term has more roundings (L0). Guarantee row 24 and
§8.5.6.3 (finiteness inside B_T) cover the computed origin only through this
derivation, which belongs to this record.

**Alternatives considered.**
- *The ADR-029 formula as written:* loses accuracy as the planes approach
  parallel (table above).
- *`C × V` with ordinary arithmetic:* a modest gain only.
- *`C` from Kahan differences for the direction too:* changes PAR or computes
  two different directions; not proposed here.

**Consequences.**
- TECHNICAL_SPECIFICATION §8.5.6.1 (FA3), §8.5.6.5, §8.5.6.12 and §8.5.9
  record the decision and refer to this record.
- The `Line` accuracy stays UNVERIFIED (guarantee row 42); a test with
  small-angle planes checks an estimated tolerance, not a bound.
- The cost of `std::fma` on targets without a hardware instruction is not
  measured.

## ADR-039 — Zero-length segment against a triangle: own scaling exponent for the inside test

**Status.** **Accepted** (owner, 2026-12-13; proposed the same day). Not
implemented. It supplements ADR-029, which is unchanged. It is accepted as
written: the certificate and band are CONDITIONAL. The last changes before
acceptance (the specification edit list, the note on the two readings of the
current text and tests ZT3 to ZT5) had no independent review.

**Context.** TECHNICAL_SPECIFICATION §8.5.6.8 treats a zero-length segment
(`start == end`, here `x`) as a point: after DEG and the in-plane test T4, it is
inside the triangle when all `f̂ᵢ ≥ 0`, with `f̂ᵢ` as in step 3 of
`tryBarycentric` (§8.5.6.6). There `rᵢ = x − vᵢ` is scaled by the exponent `k`
of the **edges**, so a far point and a tiny triangle can overflow inside B_T.
By hand (not run): double, legs `2⁻⁵⁰⁰` in the plane `z = 0`,
`x = (2⁹⁰⁰, 2⁹⁰⁰, 0)`. The point is in the plane and inside B_T = 2⁹⁷⁰, but
`rᵢ·2⁵⁰⁰` is about `2¹⁴⁰⁰`. This contradicts the finiteness of every
intersection query inside B_T (§8.5.6.3, guarantee row 24). §8.5.9 holds it as
an open item.

**Decision.** For the zero-length segment only:

1. `rᵢ = x − vᵢ` (i = a, b, c) form one S5 group with exponent `j_r`, taken
   from the largest absolute component of the three differences:
   `r_{i,s} = 2^(−j_r)·rᵢ`. The edges keep the DEG exponent `k`. This is the
   grouping of the edge tests T6 (`wᵢ = −rᵢ`, `j_r = j_w`). The group cannot be
   all zero, because the triangle is not degenerate. Inside B_T, DEG halves
   nothing and `x` is not halved; outside B_T the result is unspecified.
2. `f̂ᵢ = fl(n̂ · fl(ĝ_{i,s} × r_{i,s}))`, edges as in `tryBarycentric`.
3. Inside ⇔ all `f̂ᵢ ≥ 0` (unchanged rule) → `CoplanarIntersection{0, 1}`,
   otherwise `NoIntersection`.
4. Certificate (unchanged form): `f̂ᵢ < −E_f,i` for some edge i, with
   `E_f,i = (δ̂_n + 5ε)·‖ĝ_{i,s}‖·‖r_{i,s}‖·(1 + 8u) + η`, both norms computed
   from the values of points 1 and 2 with the scaled norm (L-norm, as N̂ of
   Lemma B), so a tiny `r_{i,s}` does not underflow to a zero norm.
5. Band when no certificate holds: for every edge with `f̂ᵢ < 0`, the
   projection of `x` on the plane is within the world distance
   `2^(j_r)·2E_f,i/‖g_{i,s}‖` of that edge line.

`tryBarycentric`, T1–T7, non-zero segments, rays and every tolerance are
unchanged.

**Derivation.**

- *Finiteness.* Inside B_T the differences `x − vᵢ` are finite. After scaling,
  every component of `r_{i,s}` and of `ĝ_{i,s}` is at most 2 in magnitude, so
  the cross products, the dot product with the computed unit normal, the two
  norms and `E_f,i` are all bounded by small constants. No NaN or infinity can
  arise.
- *Meaning of `f̂ᵢ`.* With `F_i = ν·(g_{i,s} × r_{i,s}) = 2^(−(k+j_r))·fᵢ(x)`
  and `fᵢ` of L-identity, `F_i` has the sign of `fᵢ(x)`, and the signed in-plane
  distance to edge line i is `2^(j_r)·F_i/‖g_{i,s}‖`. `fᵢ` ignores the component of
  `x` along the normal.
- *Error.* The bound `abs(f̂ᵢ − F_i) ≤ E_f,i` of Lemma B is homogeneous in
  `rᵢ`, so it carries over to any common power-of-two scaling without overflow.
  The additive `η` is absolute in scaled units. Components of `r_{i,s}` lost to
  underflow contribute at most a few times `2^(emin−p)`, below
  `η = 2^(emin−p+5)`. This underflow step is a count of terms, not a full
  underflow analysis. The relative part of the certificate and band rests on
  Lemma B, whose proof is not written down in the repository.
- *Status of the certificate and band.* **CONDITIONAL** (owner, 2026-12-13):
  the underflow step is a term count, and the proof of Lemma B is not written
  down in the repository. §8.5.6 defines CONDITIONAL as proven under a stated
  precondition, which is not exactly this case.
- *Certified case.* `f̂ᵢ < −E_f,i` gives `F_i < 0`: the projection of `x` is
  outside, so `x` is not a point of the triangle.
- *Uncertified case.* `f̂ᵢ < 0` without a certificate gives
  `abs(F_i) ≤ 2E_f,i`, hence the band of point 5.

**Relation to the current text.** Where neither the exponent `k` nor the
exponent `j_r` evaluation overflows or underflows, and contraction is applied
alike, the two `f̂ᵢ` differ by the factor `2^(k−j_r) > 0`, so the classification
is the same.

**Limitations.**

- The inside verdict (`CoplanarIntersection{0, 1}`) has no certificate and no
  band, as before.
- The rounding allowance grows with `‖x − vᵢ‖`, which includes the height of
  `x` above the plane. With a large caller `τd`, a point far above a small
  triangle can therefore be reported inside although its projection is outside:
  `f̂ᵢ` is then dominated by rounding (exactly 0 for a plane aligned with the
  coordinate axes once the in-plane components underflow). On a tilted plane
  the same rounding can also report "outside" for a point whose projection is
  inside; that verdict is uncertified and covered by the band of point 5.
- Nothing here has been compiled or tested.

**Alternatives considered.**

- *Treat a non-finite `f̂ᵢ` as outside:* wrong for a large `τd`. With the point
  high above the interior, `n̂ = (0, 0, 1)` and overflowing horizontal
  components of the cross product give `0·∞ = NaN` although the projection is
  inside.
- *Narrow the supported range of Segment–Triangle:* changes a public
  precondition for one degenerate case.
- *One exponent per vertex:* also finite; it needs three conversion factors and
  differs from T6.
- *Change `tryBarycentric`:* not needed; it reports "not representable" with
  `std::nullopt` by contract.

**Changes to the specification** (made with the acceptance). The spec carries
the text itself, not only a reference to this record:

- §8.5.6 status note (Revision 9, the sentence on exceptions): also names
  ADR-039, for the zero-length segment against a triangle.
- §8.5.6.3 and guarantee row 24: finiteness of the zero-length case is by the
  derivation in ADR-039; the finiteness argument above is copied into
  §8.5.6.8.
- §8.5.6.6 at Lemma B, or §8.5.6.8: one sentence that the bound on
  `abs(f̂ᵢ − F_i)` also holds for the `j_r`-scaled `f̂ᵢ` of the zero-length
  segment. Lemma B otherwise still applies only to `tryBarycentric`.
- §8.5.6.12, guarantee table: a row for the certificate and band of the
  zero-length segment, with the status above (CONDITIONAL). The PROVEN label
  of Lemma BC (§8.5.6.9) does not cover this decision, and the text there says
  so.
- §8.5.6.4, S5 table: a row "Segment–Triangle, zero length | `x − a`, `x − b`,
  `x − c` (exponent j_r); edges use the DEG exponent k | not reachable".
- §8.5.6.8, Segment–Triangle: the zero-length bullet states points 1–3.
- §8.5.6.9, row "Zero-length segment, in plane, outside", rewritten as: branch
  "some `f̂ᵢ < 0`"; certificate "`f̂ᵢ < −E_f,i` for some edge i, `E_f,i` with
  `‖r_{i,s}‖` scaled by `2^(−j_r)`"; meaning "point outside the triangle"; band
  "for every i with `f̂ᵢ < 0`: within `2^(j_r)·2E_f,i/‖g_{i,s}‖` of edge line i
  (underflow step: a term count)".
- §8.5.6.12, limitations: a zero-length segment far above the plane, accepted by
  a large `τd`, can be reported inside although its projection is outside.
- §8.5.7, next to ZT1, with a triangle `a = 0`, `b = (L, 0, 0)`,
  `c = (0, L, 0)`, `L = 2⁻⁵⁰⁰` (double) or `2⁻⁶⁰` (float). Expected values are
  by hand, assume gradual underflow and have not been run.
  - ZT2: `x = (H, H, 0)`, `H = 2⁹⁰⁰` or `2⁹⁰`, `τd = 0` → `NoIntersection`.
  - ZT3: `x = (L/4, L/4, H)`, the same `H`, `τd = 2H` →
    `CoplanarIntersection{0, 1}`. The in-plane components of `r_{i,s}`
    underflow and every `f̂ᵢ` is exactly zero, so ZT3 checks finiteness only.
  - ZT4: `x = (L/4, L/4, H)`, `H = 2⁵³⁰` (double) or `2⁷⁰` (float), `τd = 2H`
    → `CoplanarIntersection{0, 1}`. The in-plane components survive as
    subnormals and every `f̂ᵢ` is positive.
  - ZT5: as ZT4 with `x = (L, L, H)` → `NoIntersection`, uncertified: `f̂ᵢ` is
    negative for the edge `b → c` only, far below `E_f,i`.

  Under the current text every `f̂ᵢ` in ZT2 to ZT5 is NaN (`r_{i,s}` overflows).
  The answer then depends on the reading, because NaN compares false: "inside ⇔
  all `f̂ᵢ ≥ 0`" (§8.5.6.8) gives `NoIntersection`, while the branch "some
  `f̂ᵢ < 0`" (§8.5.6.9) does not fire and the point counts as inside. So ZT2
  alone tells the current and proposed texts apart only under the second
  reading, ZT3 only under the first, and ZT4 with ZT5 under either.
- §8.5.9: the open item is closed.

## ADR-040 — Side certificates under underflow: one exponent per segment endpoint and an underflow term for planes

**Status.** **Accepted** (owner, 2026-12-13; proposed the same day). Not
implemented. It supplements ADR-029, which is unchanged. Accepted: the proposed
decision as drafted, point 3 included, with guarantee rows 13, 27, 29 and 39
**CONDITIONAL**. For row 29 this differs from the reviewed draft, which left it
PROVEN, because the T6 underflow count is open. The answer was relayed by the
coordinating session. The corrections made after the second review round had no
independent review.

**Context.** TECHNICAL_SPECIFICATION §8.5.6 gives a side certificate to the
sign of a computed signed height. Where it holds, the decision is PROVEN
correct; where it does not, the configuration lies in a stated band. Both can
fail by underflow. Part 5 (accepted) and part 6 (not accepted) follow the
specification.

Notation: p, emin, ε, η as in §8.5.6.1; μ = 2^(emin−p), half the smallest
subnormal, so η = 32μ.

### The defect

**Mechanism.** §8.5.6.4 (S5) scales the two endpoint offsets of a segment by
one exponent `j`, taken from the largest component `m` of the whole group:
`q_s = 2^(−j)·q`. A component of `q_s` below 2^emin is rounded (error ≤ μ, S2),
and so is a product `n̂ᵢ·q_s,i` below 2^emin (error ≤ μ); sums of subnormals
are exact. With h_s = 2^(−j)·h,

    abs(ĥ_s − h_s) ≤ (rounding, relative to ‖q_s‖) + (‖n̂‖₁ + 3)·μ ,

where (‖n̂‖₁ + 3)·μ < 5μ. Lemma L-plane (§8.5.6.7) states
abs(ĥ_s − h_s) ≤ A_E·‖q_s‖, with no absolute term. That is harmless when the
group is `{x − a}` alone: then ‖q_s‖ ≥ 1, A_E > 4ε, and 5μ is negligible. In a
segment group the smaller offset has ‖q_s‖ of the order of 1/ρ, where
ρ = m / ‖q‖, and nothing bounds ρ from below the input range.

**When a certificate becomes false.** The test is abs(ĥ_s) > E, E = A_E·N̂(q_s).
There are two thresholds, depending on how N̂ is evaluated.

- **N̂ as the scaled norm of S5** ("Norm of a non-unit vector"). The relative
  part of the error stays covered, so the absolute part must exceed the unused
  part of A_E·‖q_s‖. That slack is of the order of ε·‖q_s‖ (an estimate from
  Lemma U; the derivation of L-plane is not written down in the repository), so
  a false certificate needs ‖q_s‖ of the order of μ/ε = 2^(emin−1) or less:
  **ρ of the order of 2^1020 (double) or 2^124 (float)**. Also E itself is then
  subnormal and can be computed as 0.
- **N̂ as `sqrt(dot(q_s, q_s))` without its own scaling.** A square is computed
  as 0 once abs(q_s,i) ≤ 2^((emin−p)/2), so N̂ = 0 and E = 0 and the certificate
  reduces to ĥ_s ≠ 0. Rounding noise alone then certifies a wrong side:
  **ρ ≳ 2^537 (double) or 2^75 (float)**, with relative precision already lost
  from about 2^511 or 2^63. The reviewer's estimate "2^500 and 2^70"
  corresponds to this evaluation. §8.5.6.7 does not say which norm Lemma SC
  uses; the test helper `Trace` uses this one.

A computed sign can be wrong at any magnitude for a point near the plane; the
side bands exist for that. What underflow adds is a wrong sign **outside** the
band, a band violation. It does not depend on N̂ and needs ‖q_s‖ of the order
of 2^emin or less (the first threshold).

Both types can reach these ratios inside B_T: it allows about 2^2044 (double)
and 2^252 (float).

**Plane queries are affected for a single point as well.** The plane
certificate is abs(ŝd_s) > 2ε·Σ̂_s·k̂ with Σ = Σ abs(nᵢxᵢ). Σ is componentwise:
a large component along a direction where nᵢ = 0 sets the exponent and adds
nothing to Σ. The same holds for criterion P, which allows the same quantity.
No second endpoint is needed. The triangle allowance is normwise (‖q‖), so a
single triangle offset cannot fail in this way.

**Demonstrations** (scratch programs, not in the repository, so not
reproducible from it: WSL, GCC 15.2.0, x86-64, `-O2 -DNDEBUG
-ffp-contract=off`, the library sources of the uncommitted tree). `u` stands for
2^−114 (double); the float analogues use 2^−49, with 2^99 and 2^100 for 2^959
and 2^960. T1 = (0,0,0), (5,0,3), (0,1,0); T2 = (0,0,0), (5,1,3), (−5,1,−3);
N = the plane through the origin with normal (−3, 0, 5) normalized;
E2 = (0, 2^959, −2^960).

| Query | Exact answer | Returned | What is false |
|---|---|---|---|
| Segment (500.6u, 0, 300.4u) → E2, T1 | crosses | `NoIntersection` | T5 certificate and band |
| The same segment, plane N | crosses | `NoIntersection` | endpoint certificate (the band holds through its η·2^e) |
| Segment (0, 0, −2^−1000) → (−2^960)³, unit triangle | disjoint | `TriangleHit`, t = 0 | side band of the uncertified hit |
| Segment (109.45u, 0.25, 65.55u) → E2, T2 | disjoint | `TriangleHit` | certificate S holds if N̂ is the unscaled root; with the scaled norm the hit is uncertified and its band holds |
| Ray from (500.6u, 2^960, 300.4u), direction (1, 0, −1) normalized, plane N | crosses | `NoIntersection` | plane side certificate |
| Zero-length segment at (601u, 2^960, 300.5u), on the plane with normal (−1, 0, 2) normalized | on the plane | `NoIntersection` | "always certified by G2 of P" |

The first three reproduce the earlier MSVC 19.51 reports. All six results were
obtained for `double` and `float`. The certificate evaluations were inspected
in both types, except certificate S of the fourth row (`double` only). A
separate check confirmed the second threshold for the **triangle** allowance
with the unscaled root, on the plane of (0,0,0), (3,0,1), (0,7,1): exactly
on-plane **scaled** offsets q_s = (3, 21, 4)·2^−542 (double) and
(15, 7, 6)·2^−79 (float), all of whose squares are computed as 0, were certified
off the plane. This is the situation of the smaller endpoint of a segment whose
group exponent is set by the other one; as a group `{x − a}` of their own they
would be scaled up and nothing would underflow. The check evaluated the
allowance on q_s directly, not through a library query.

### Candidate directions

**A. An underflow term in the bounds.** The side certificate becomes
abs(ĥ_s) > A_E·N̂ + η with N̂ the scaled norm, and the side band
2.01·A_E·‖x − a‖ + 2η·2^j; likewise η is added to the plane certificate.

- The library evaluates no certificate, so the side certificates and bands
  change in the specification and tests only. Criterion P is different: the
  library computes it. A must either change it as in point 3 below (a code
  change) or leave G1 and G2 of P CONDITIONAL.
- With that choice made, the guarantees become true, but the wrong side results
  in the table remain: they are only no longer certified.
- The added width 2η·2^j is set by the **other** endpoint. It is tiny in world
  units (at most about 2^−99 for double), but it has no relation to the size of
  the small offset or of the triangle.

**B. One exponent per endpoint** (as ADR-039 gave `x − vᵢ` its own exponent).
Each `{x_j − a}` is its own S5 group, so ‖q_j,s‖ ≥ 1 and the segment has the
premise of the ray.

- The triangle certificates and bands hold again as written, with no new term,
  and the results of the triangle rows become correct or certified correct.
- Where the common exponent caused no underflow, results are bitwise identical.
- It does **not** repair the plane: the loss there is between components of one
  point.

**C. B for both segment procedures, plus an η term for planes (recommended).**

B is preferred to A for segments because it removes wrong answers instead of
relabelling them, at the cost of one more `ilogb`, one more `scalbn` group and
a rescaled quotient. A term is still needed for planes, where no choice of
group exponent helps.

**Also considered.**

- *State a precondition* (bound ρ, or require no underflow) and mark the rows
  CONDITIONAL: changes no computation, but narrows the public contract in a way
  a caller cannot reasonably check, and leaves the wrong answers.
- *Exact predicates*: outside stage 2 (§8.5.6.12).

### Proposed decision

1. **Segment–Triangle, T5.** `q₀ = start − a` and `q₁ = end − a` are separate S5
   groups with exponents j₀, j₁; ĥ_j,s = n̂·q_j,s. `q_j = 0` gives ĥ_j,s = 0
   (the endpoint is the vertex `a`). The branch condition is unchanged.
   t̂ = 0 if ĥ₀,s = 0; else 1 if ĥ₁,s = 0; otherwise both q_j are nonzero and,
   with J = max(j₀, j₁) and H_j = scalbn(ĥ_j,s, j_j − J),
   t̂ = H₀ ⊘ (H₀ ⊖ H₁).
2. **Segment–Plane, step 3.** Each endpoint uses its own group `{x_j, dist}`
   with exponent e_j (the group of criterion P). The branch condition is
   unchanged and t̂ is formed as in point 1.
3. **Criterion P.** In the plane ⇔ abs(ŝd_s) ≤ τd_s ⊕ ((2ε ⊗ (Σ̂_s ⊗ k̂)) ⊕ η).
4. **Plane side certificates** (Ray–Plane, Segment–Plane):
   abs(ŝd_s) > ((2ε ⊗ (Σ̂_s ⊗ k̂)) ⊕ η), the order of point 3. Band: abs(h_E) ≤ 3.6ε·Σ/m + 2η·2^e. The soundness
   of P becomes abs(h_E) ≤ τd(1 + 12u) + 3.6ε·Σ/m + 2η·2^e.
5. **Allowances.** Every N̂ in a certificate or allowance is the scaled norm of
   S5. Lemma SC and L-plane apply to the group `{x − a}` alone.
6. **Rule for later procedures.** A certificate must either carry an underflow
   term shown to cover the whole count, the evaluation of the allowance
   included, or have an allowance bounded below, for example by a norm of the very
   vector whose value it certifies, scaled by that vector's own exponent.

The triangle ray side test (T5 for rays), T4, T6, T7, criteria A and B,
Plane–Plane, ADR-039 and every tolerance are unchanged.

### Derivation

**Segment–Triangle (points 1 and 5).** For a nonzero `q_j` the group exponent
gives max abs(q_j,s) ∈ [1, 2). Components lost by S2 and underflowed products
then add less than 5μ to the error, against A_E·‖q_j,s‖ > 4ε. This is the
situation of the ray side test, so Lemma SC applies to each endpoint as it is
approved. That L-plane has unused slack of at least 5μ is part of its approved
status; its derivation was not re-checked here.

**Quotient.** The branch is passed only with ĥ₀,s, ĥ₁,s of opposite sign or
with one of them zero. When neither is zero, the endpoint with j_j = J has
H_j = ĥ_j,s ≠ 0, so the denominator is not zero and abs(H₀) ≤ abs(H₀ ⊖ H₁):
t̂ ∈ [0, 1], never NaN. The rescaled smaller value can underflow; this changes
t̂ by rounding it, not the branch. Where the common exponent caused no
underflow, H_j is bit for bit the old value scaled by one power of two, so t̂
and p̂ are unchanged.

**Plane (points 3 and 4).** In scaled units the underflow error of ŝd_s is at
most 8μ: the components of x_s (‖n‖₁·μ), three products, dist_s and the
product with k̂ (one μ each). §8.5.6.5 already states this bound. The
approved relative bound is
abs(ŝd_s − h_E,s) ≤ 6u·abs(h_E,s) + 1.51ε·Σ_s/m + 8μ.

- *Certified.* If the sign of ŝd_s were wrong, then
  abs(ŝd_s) + abs(h_E,s) = abs(ŝd_s − h_E,s), so
  abs(ŝd_s) ≤ 1.51ε·Σ_s/m + 8μ, which is below the computed threshold.
- *Underflow of the threshold itself.* Σ̂_s can lose at most (‖n‖₁ + 3)·μ and
  the product with k̂ at most μ, both then multiplied by 2ε; the product with 2ε
  loses at most μ. The total is at most μ·(1 + 6·2^(1−p)), against the margin
  η − 8μ = 24μ. A subnormal sum with η is exact; if 2ε ⊗ (Σ̂_s ⊗ k̂) is normal,
  the rounding of the sum is covered by the relative slack between 2ε·Σ̂_s·k̂ and
  1.51ε·Σ_s/m instead. This is a term count.
- *Uncertified or "in plane".* abs(ŝd_s) ≤ τd_s + 2ε·Σ̂_s·k̂ + η together with
  the bound above gives point 4 and the soundness statement.
- *Completeness (G1).* For abs(h_E) ≤ τd(1 − 12u) the computed abs(ŝd_s) is at
  most (1 + 6u)·τd_s + 1.51ε·Σ_s/m + 8μ, within the new threshold, also when
  τd_s underflows. An exactly on-plane point is "in plane".
- *Finiteness* is as before: η is a subnormal constant.

The η term changes a classification only when abs(ŝd_s) is within about η of
the old threshold.

**Verification of the proposal.** Scratch copies of the two source files with
points 1–3 were run on the six queries of the table, `double` and `float`. Five
returned the exact answer (`TriangleHit` with t̂ = 0 in the first row,
`ParametricPoint` for the plane segment and the zero-length segment,
`NoIntersection` for the two disjoint triangle rows). The ray still returns
`NoIntersection`: points 1–3 do not change its path. Only its certificate
(point 4) changes, so the claim becomes "uncertified, within the band". No test
suite was run with the change.

### Reach of the defect in other procedures

Found by reading the specification and sources; not an exhaustive proof.

| Procedure | Reached | Why |
|---|---|---|
| Segment–Triangle, endpoint sides | yes | two offsets in one group |
| Segment–Plane, endpoint sides | yes | two endpoints in one group, and componentwise Σ |
| Ray–Plane side; criterion P (all plane queries, zero-length segment) | yes | componentwise Σ, also for one point |
| Line–Plane | only through criterion P | no side certificate |
| Ray–Triangle side and in-plane test; Segment–Triangle T3 and T4 | no | one vector per group, normwise allowance |
| Triangle T6 (rays and segments) | not found; **not established** | E_T carries η. With one tiny factor vector the underflow error in T̂ is at most 31μ against η = 32μ, but the count leaves out the underflow in computing E_T itself, which can exceed the remaining μ. Needs a full count; not changed here |
| Coplanar clipping (T7, Lemma CL) | no | E_num, E_den carry η; not re-derived |
| Zero-length segment against a triangle, inside test (ADR-039) | no | scaled norms and η; its CONDITIONAL status is unchanged |
| Criteria A, B; DEG; Plane–Plane | no | unit or own-exponent vectors |
| Segment pairs and line pairs (§8.5.6.13, not implemented) | no false claim found | D2 scales û, v̂, r̂ separately; they have no side certificate or band; MS/QC track exponents. Accuracy there is already UNVERIFIED (rows 56, 58) |

### Status of the affected guarantee rows after acceptance

PROVEN below means: the existing approved derivation applies again, or the
addition is derived above. It says nothing about an implementation, and the
underlying proofs of L-plane and Lemma U, which the repository does not write
out, were not re-checked.

| Row | Content | Before this record | Status now |
|---|---|---|---|
| 6 | S1–S3, "underflow within η" | PROVEN; the S2 words "below every allowance" are false | PROVEN with those words corrected: negligible only against an allowance that carries η or is bounded below |
| 13 | Criteria A, B, P | PROVEN; G1 and G2 of P are false under underflow | CONDITIONAL (the underflow step of P, with point 3, is a term count; A and B are unaffected) |
| 22 | L-plane, L-scale, L-identity, L-triple | PROVEN; L-plane is false for a group holding another point | PROVEN, L-plane restricted to the group `{x − a}` |
| 26 | Zero-length conventions | PROVEN | PROVEN (unchanged; its certification rests on row 13) |
| 27 | Lemma BC for Ray–Plane and Segment–Plane | PROVEN; false | CONDITIONAL (points 2 and 4; term count) |
| 28 | Lemma BC for triangle T5 | PROVEN; false for segments | PROVEN |
| 29 | Lemma BC for triangle T6 | PROVEN; the underflow count is open | CONDITIONAL (T6 underflow count open) |
| 32 | `TriangleHit` certificates V/R, V/S | PROVEN; the premise of S can be false | PROVEN |
| 32a | Lemma SC | PROVEN; false for a segment group | PROVEN, for `{x − a}` with the scaled norm |
| 32b | Bands of an uncertified hit | PROVEN; false for segments | PROVEN |
| 39 | Meaning of `ContainedInPlane` and others | PROVEN; the radius has no underflow term | CONDITIONAL (with 2η·2^e added; term count) |

Rows 30 and 64 keep their status (PROVEN, CONDITIONAL). Until this record is
implemented the code does not follow it, and the failures described above remain
in the code.

### Changes on acceptance

The specification edits were made with the acceptance. No code or test code was
changed.

*Specification:*

- §8.5.6 status note: name this record.
- §8.5.6.4: the S2 sentence; S5 rows "Segment–Plane endpoint sides" and
  "Segment–Triangle endpoint sides" (two groups, zero branches).
- §8.5.6.5: the criterion P row and its soundness; the derivation paragraph.
- §8.5.6.7: L-plane and Lemma SC (group `{x − a}`, scaled norm).
- §8.5.6.8: Segment–Plane step 3; Segment–Triangle T5; Ray–Plane note.
- §8.5.6.9: rows "Ray–Plane side", "Segment–Plane sides", "Segment–Plane, zero
  length", "Triangle T5 (segment)"; certificate S.
- §8.5.6.10: `ContainedInPlane` radius.
- §8.5.6.12: the guarantee table as above, and a limitation item: a ray against
  a plane with one very large origin component stays uncertified near the
  plane.
- §8.5.7: row BC-1, which quotes the old Ray–Plane certificate; new regression
  tests for the six queries of the table in `double` and
  `float`, with expected values as under "Verification of the proposal", and a
  certificate check for the ray and for an exactly on-plane point at the
  second threshold.

*Code:*

- `libs/geometry/src/intersect_triangle.cpp`: the T5 block and its quotient.
- `libs/geometry/src/intersect_plane.cpp`: `isInPlane`; the endpoint-side block
  of `intersect(Segment, Plane)`.
- `libs/geometry/include/arnsf/geometry/intersection.hpp`: remove or reword the
  "Known limitation" text and the two references to it.
- `libs/geometry/tests/test_intersect_triangle.cpp`: `Trace` (own exponents,
  scaled norm, rescaled quotient).
- `libs/geometry/tests/test_intersect_plane.cpp`: the recomputed certificate and
  band (η terms); new regression cases in both files.

**Limitations and UNVERIFIED.**

- Flush-to-zero and denormals-are-zero modes, and AArch64, are not covered.
- The demonstrations and the trial change ran with GCC only; MSVC and Clang,
  contraction on, and assertions on were not run for them.
- A ray against a plane with one very large component stays uncertified near the
  plane: its band has the term 2η·2^e, which no certificate removes.
- Under the scaled-norm reading a false certificate S, as opposed to a false
  side premise, is not demonstrated; it is not ruled out.
- The thresholds are orders of magnitude, not sharp bounds.

**Owner decisions at acceptance.** Point 3 is taken, so G1 and G2 of P are not
given up. Rows 13, 27 and 39, whose underflow step is a term count, and row 29,
whose count is open, are CONDITIONAL.

## ADR-041 — Triangle T6 edge certificate: evaluation order of `E_T` and its underflow count

**Status.** **Accepted** (owner, 2026-12-14; proposed the same day). It
supplements ADR-029 and ADR-040, which are unchanged. The owner accepted the
variant that fixes the evaluation order and keeps guarantee row 29
**CONDITIONAL**; the reviewed draft proposed PROVEN. The answer was relayed by
the coordinating session. The decision section, the alternatives, the list of
changes and the specification edits were rewritten for that variant after the
last independent critical review; so were the draft's last two corrections (the
ray-direction dependency and the list of alternatives).

**Context.** Guarantee row 29 is CONDITIONAL because "the T6 underflow count,
including the evaluation of E_T, is open" (ADR-040). The allowance is

    E_T,i := 6ε·N̂_{d,s}·N̂_{w_i,s}·N̂_{g_i,s} + η      (§8.5.6.7, L-triple).

The certificates that use it are the certified `NoIntersection` of T6 (row 29)
and certificates R and S of `TriangleHit` (row 32, marked PROVEN). The bands of
an uncertified decision (rows 29 and 32b) start from the failed certificate.
The library evaluates no certificate; the test helper does.

Notation: μ = 2^(emin−p), so η = 32μ; ν = 2μ is the smallest subnormal. Ê is
the computed value of E_T, and P := 6ε·N̂_d·N̂_w·N̂_g as a real number.

### What is and is not wrong

- The bound of L-triple, abs(T̂ − T_s) ≤ E_T with E_T as a real number, holds.
- The specification does not say how E_T is evaluated. In the left-to-right
  order Ê can be below E_T by up to about 4.47μ (two products can lose μ each
  in the subnormal range, and the first loss is multiplied by N̂_g ≤ 2√3),
  while, when one wᵢ is tiny, the underflow error of T̂ can reach about 31μ and
  leaves only about μ of η. The two underflow counts therefore do not add up to
  η, and ADR-040 point 6 ("an underflow term
  shown to cover the whole count, the evaluation of the allowance included") is
  not met by that addition.
- With the left-to-right order no certificate can nevertheless be false
  (derivation below): the comparison is strict between floating-point numbers,
  and the relative part has slack. So the gap is in the derivation; no wrong
  certificate is known or possible in that order.
- For other evaluation orders nothing is claimed; neither a proof nor a
  counterexample was sought.
- The step "abs(T̂ᵢ) ≤ E_T,i ⇒ abs(T_{i,s}) ≤ 2E_T,i" of §8.5.6.9 is not
  literally true for a computed Ê, which can also exceed E_T by a few μ. The
  stated band still holds.

### Decision

1. The T6 allowance is the computed value
   **Ê_T,i = (((6ε ⊗ N̂_{d,s}) ⊗ N̂_{w_i,s}) ⊗ N̂_{g_i,s}) ⊕ η**, where the N̂
   are the S5 scaled norms (ADR-040 point 5) of the computed scaled vectors
   d̂_s, ŵ_{i,s}, ĝ_{i,s}, and N̂_{d,s} := 1 for a ray; 6ε is exact. A
   certificate compares T̂ᵢ with Ê_T,i strictly. (A comparison with the real
   number E_T is also valid, by L-triple.)
2. Guarantee row 29 stays **CONDITIONAL**, for three reasons: its underflow
   step is a count of terms (as for rows 13, 27 and 39); it needs `scalbn` to
   round to nearest into the subnormal range, checked on MSVC only; and no test
   reaches the worst case of the count. Row 32 stays PROVEN, its derivation
   completed by this record. Row 32b stays PROVEN.
3. No code change. No tolerance, constant, branch condition, result type or
   band changes. The test helper already uses this order.

### Derivation

Assumptions: §8.5.6.1, gradual underflow included (no flush-to-zero), inputs
inside B_T, the triangle not degenerate by DEG. A product satisfies
fl(x·y) = x·y·(1 + δ) + e with abs(δ) ≤ u, abs(e) ≤ μ and δ·e = 0; sums and
differences have no term e. Scaling by a power of two adds an error only when
scaling down, at most μ (S2): `scalbn` into the subnormal range must round to
nearest; an implementation that truncated would double these terms and the
count would not close. FMA contraction removes roundings (L0); a fused product
and sum with a subnormal result has one error of at most μ in place of the
product's, so the counts below are unchanged. ŵ, ĝ, d̂ are the computed scaled
vectors, every component below 2 in magnitude. A ray direction is unit within
the `isUnit` bound, abs(‖d‖ − 1) ≤ √ε/2 + ε.

**Norms.** N̂_d is 1 for a ray and lies in [1 − 3u, 2√3(1 + 3u)] for a segment.
N̂_g ≤ 2√3(1 + 3u). Also N̂_g ≥ ε: a non-degenerate triangle has
N̂ > 4ε(1 − 2u)·L̂s² (§8.5.6.6), so ‖C_s‖ ≥ N̂(1 − 2.6u) − √2·γ₄·‖e₁s‖‖e₂s‖ − η
> ε·L_s², where L_s ≥ 1 is the longest scaled edge; and ‖C_s‖ ≤ ‖g_i‖·L_s for
every edge gᵢ.

**Error of T̂.** abs(T̂ − T_s) ≤ R + U.

- R, relative roundings: one rounding in each difference w, g and, for a
  segment, d (at most u each, relative to the product of the norms), the cross
  product (√2·γ₂, L-cross) and the dot product (γ₃): together
  (3 + 2√2 + 3)·u = 4.42ε for a segment and 3.92ε for a ray (no difference for
  d), below 4.43ε and 3.93ε with the second-order terms, times ‖d‖‖w‖‖g‖.
  A computed norm is within a factor 1 ± 2.6u of the true one (L-norm), and
  for a ray ‖d‖ ≤ 1.0002 (the `float` value of the bound above). Hence
  R ≤ c·P with c = 4.83/6 = 0.805; 4.83ε (and 4.33ε for a ray) are the
  constants of L-triple. A subnormal N̂_w is off by up to μ, which adds less
  than 0.001μ.
- U, underflow. Scaling w: abs(δw·(ĝ × d̂)) ≤ μ·‖ĝ × d̂‖₁ ≤ 16μ (the 1-norm of
  the cross product of two vectors of [−2, 2]³ is convex in each, and at most
  16 at the vertices). Six cross products: at most 2μ in each component, times
  abs(d̂ᵢ) < 2, together 12μ. Three products of the dot product: 3μ. Scaling g
  and d: at most μ·‖d̂ × ŵ‖₁ and μ·‖ŵ × ĝ‖₁, each at most 16μ and at most
  12μ·max abs(ŵᵢ) (ŵ is the one of the three vectors whose size is not bounded
  below).

**Two cases.**

- **A. max abs(ŵᵢ) > 2^−30.** Then N̂_w ≥ 2^−31 and P ≥ 6ε²·2^−31 > 2^70·μ in
  both types, every value in Ê is normal, and Ê ≥ P(1 − 4u). abs(U) ≤ 64μ, so
  abs(T̂ − T_s) ≤ 0.805·P + 64μ < Ê.
- **B. max abs(ŵᵢ) ≤ 2^−30.** The terms of g and d are below 0.01μ, so
  abs(T̂ − T_s) ≤ c·P + 31.02μ (the factors (1 + u) on the underflow terms and
  the subnormal norm included).

**L-triple** follows in both cases: the error is at most P + η.

**Certified decisions.** T̂ and Ê are floating-point numbers, so
abs(T̂) > Ê implies abs(T̂) ≥ Ê + ν. It is therefore enough that
abs(T̂ − T_s) < Ê + ν: then T_s ≠ 0 and has the sign of T̂. Case A is done.
In case B let a = fl(6ε·N̂_d), t = a·N̂_w (a real number), t̂ = fl(t),
P̂ = fl(t̂·N̂_g), Ê = fl(P̂ + η); t·N̂_g ≥ P(1 − u).

- **P ≥ 100μ.** P̂ ≥ P(1 − 3u) − 4.5μ, so Ê ≥ (P̂ + η)(1 − u) > 0.805·P +
  31.02μ.
- **P < 100μ.** P̂ + η is below 2^(emin+1), where the spacing is ν, so the last
  sum is exact and Ê + ν = P̂ + 34μ. It remains to show c·P < P̂ + 2.98μ.
  - t ≤ μ: then P ≤ 3.47μ and c·P < 2.80μ.
  - t > μ: then t̂ ≥ (2/3)·t (the nearest multiple of ν; for t ≥ 3μ because the
    error is at most μ, and above the subnormal range because it is relative),
    hence P̂ ≥ (2/3)·P(1 − 3u) − μ. For P ≤ 14μ this gives
    P̂ + 2.98μ ≥ (2/3)·P(1 − 3u) + 1.98μ > 0.805·P. For P > 14μ use
    P̂ ≥ P(1 − 3u) − 4.5μ: P̂ + 2.98μ ≥ P(1 − 3u) − 1.52μ > 0.805·P.

With contraction the last product and sum of Ê may be fused. For P < 100μ the
value is the same (η is an even multiple of ν, so rounding to nearest even
commutes with adding it). For P ≥ 100μ a normal result has the relative bound
used above; a subnormal one has an error of at most μ instead, and then
Ê ≥ P(1 − 2u) − 4.47μ + η, still above 0.805·P + 31.02μ.

**Consequences for the certificates.** σ_e·T̂ⱼ < −Ê_T,j gives σ_e·T_{j,s} < 0,
and σ_e·T̂ᵢ > Ê_T,i gives σ_e·T_{i,s} > 0: the two T6 proofs of §8.5.6.9 and
certificates R and S hold with the computed allowance.

**Uncertified decisions.** An edge that a band speaks about has abs(T̂) ≤ Ê,
with Ê ≤ P(1 + 5u) + η + 5μ. Then
abs(T_s) ≤ Ê + abs(T̂ − T_s) ≤ 1.81·P + 101μ, which is below
12ε(1 + 12u)·‖d_s‖‖w_s‖‖g_s‖ + 4η (4η = 128μ), the band of §8.5.6.9 in scaled
units. The fallback band of Lemma W uses only T̂ = 0 and L-triple, so its
scaled form follows. For a ray, the world-unit 6ε forms of L-triple (row 22)
and of that fallback band (row 34) also need ‖d‖ ≥ 1 − 6u: every ray is
normalized by `tryNormalizing`, but no accuracy bound for it is stated (§8.4),
and this record does not establish one. The certificates and the 12ε band do
not depend on it.

### Alternatives considered

- **A larger η for E_T** (for example 2^(emin−p+6)): covers both counts by
  addition and depends less on the order, but changes an approved constant and
  makes the band term larger.
- **Make row 29 PROVEN** (the reviewed draft): the count below lists every
  rounded operation of T̂ and of Ê and closes the inequality by cases. Not
  taken, for the reasons of point 2.
- **Change nothing:** row 29 stays as it is, and row 32 stays PROVEN on a
  derivation that does not mention how E_T is evaluated.

### Changes made with the acceptance

- §8.5.6.7, L-triple: the evaluation of point 1, with a reference here.
- §8.5.6.9: the two T6 proofs; the bullet "Edge i with failed certificate" of
  the uncertified `TriangleHit`, which stated the same intermediate step (row
  32b), now gives the final band. The sentence that names the T6 row
  CONDITIONAL stays and also names this record.
- §8.5.6.12: row 29 stays CONDITIONAL, with the reason of point 2.
- §8.5.6 status note: names this record.

### Not verified

The derivation itself was not tested: no test reaches the worst case of the
underflow count. The bounds of DEG (§8.5.6.6), L-cross and L-norm are used as
approved and were not re-derived. That `scalbn` rounds to nearest, ties to
even, into the subnormal range was checked with a scratch program (not in the
repository) on MSVC 19.51, x64, `/fp:precise`, `float` and `double`; GCC,
Clang and their libraries were not checked. FA3 calls `scalbn` exact; in the
subnormal range this record relies on the rounding bound of S2 instead. The certificate of the
zero-length segment (row 64), which has a similar allowance, is not covered.

## ADR-042 — Assumption FA5 (subnormal `scalbn` rounding) and the length of ray and line directions

**Status.** **Proposed** (2026-12-14; rewritten 2026-12-15). It supplements
ADR-029, ADR-040 and ADR-041; their texts are unchanged. It supersedes in
part one figure of ADR-041 (decision point 4) and one reason of the status text
of row 29 (section "Row 29"). **Not accepted, not applied.**

History of this record:

- 2026-12-14: the owner decided that rows 22, 32 and 34 become CONDITIONAL and
  authorized this record, to be accepted only after a critical review without
  an open BLOCKER or MAJOR finding (relayed by the coordinating session). The
  first critical review of that draft (`arnsf-reviewer-opus`, round 1) left one
  MAJOR finding open: L-plane, and with it Lemma SC, rows 28 and 32a and the
  side certificates of row 32, and also row 32b rest on the same `scalbn`
  bound of S2 as the parts the draft made CONDITIONAL, so the draft could not
  say that they do not depend on it.
- 2026-12-15: at the owner's request the sufficient bound on ‖d‖ was corrected
  from 1 − 4.8u to 1 − 4.7u (a MINOR finding of that review).
- 2026-12-15: the owner decided the MAJOR finding by option 1: state the
  subnormal behaviour of `scalbn`, with gradual underflow, as an assumption of
  §8.5.6.1; the rows keep PROVEN under it; row 29 is to be re-examined; a
  regression test of this behaviour is to be added to the repository. This
  decision replaces the decision of 2026-12-14 on rows 22, 32 and 34 as far as
  `scalbn` rounding is concerned, and the text below is rewritten for it. The
  decision does not mention the ray direction norm (P-norm), which the draft of
  2026-12-14 named as a precondition of rows 22 and 34 for a ray. Option 1
  neither confirms nor withdraws that part; it is left to the owner (decision
  point 3). The two other MINOR findings of the first
  review are applied: this record supplements ADR-029 too (it adds an
  assumption to §8.5.6.1, which ADR-029 approved), and the list of changes now
  states the assumption it adds.
- 2026-12-15: the owner decided decision point 3 and the proposal on row 29.
  For a ray, the world-unit forms of rows 22 and 34 become CONDITIONAL, with
  precondition P-norm (‖d‖ ≥ 1 − 4.7u), because the specification states no
  accuracy bound of `tryNormalizing`; the other parts of rows 22 and 34 keep
  PROVEN under FA5. Row 29: option A, CONDITIONAL with a new reason text. The
  text below is updated for both decisions.
- 2026-12-15: the formal critical review, round 2 (`arnsf-reviewer-opus`)
  found one MAJOR finding: P-norm covered only rows 22 and 34, but the same
  unstated premise (no accuracy bound of `tryNormalizing`) reaches the clamp
  T_max of the coplanar clip (rows 30 and 36, for a ray) and criterion A (row
  13, used by rows 38 and 39; lines too, and with an upper bound). It also
  found four MINOR ones. The owner decided: widen the precondition to every row
  that depends on it (not a two-sided accuracy bound of `tryNormalizing`, which
  stays a possible later task), complete the list of rows that depend on FA5,
  name rows 22 and 34 in the row 29 comparison, bring the title and the index
  entry up to date, and authorized round 3. The text below is rewritten for
  that decision (point 3, the new sections "The bounds for T_max and for
  criterion A" and "Where the length of d enters"). **The rewritten text has
  had no formal critical review** until round 3 reports.
- 2026-12-15: round 3 (`arnsf-reviewer-opus`, the last permitted round) found
  one MAJOR finding (the T_max count left out the rounding of the differences,
  so "1 − 11u" was false; P-norm still suffices) and five MINOR ones. The coder
  then corrected the text. **The corrected text has had no review.** All three
  Opus rounds of this gate are used up; an owner-directed Sonnet review of the
  corrections was blocked by the model-router hook and skipped at the owner's
  decision. T3 is not derived, so the triangle forms of rows 38 and 39 are
  UNVERIFIED. The record stays Proposed.
- Note: the specification at HEAD already carries the figure 1 − 4.7u in row 22
  (written with the qualifiers of 2026-12-14 and attributed there to ADR-041,
  which states 1 − 6u). This record does not change that text; on acceptance
  the cell is replaced (section "Changes on acceptance").

**Context.** In §8.5.6, PROVEN is a complete derivation under the assumptions of
§8.5.6.1, and CONDITIONAL is a derivation under an additional, stated
precondition. FA3 calls `scalbn` exact, which it cannot be when the exact
result lies in the subnormal range and is not representable, and FA1 does not
name gradual underflow. The derivations use instead the bound of S2 (§8.5.6.4):
scaling down adds an error of at most 2^(emin−p) in scaled units. That bound
holds only if `scalbn` rounds to nearest there and subnormal values are kept;
with a `scalbn` that truncated, the underflow terms of the T6 count would double
and the count would not close (ADR-041, "Derivation"). The S2 bound is used,
among other places, by L-plane and so by Lemma SC (rows 22, 28, 32a and the
side certificates of row 32), by L-triple and certificates R and S (rows 22, 29
and 32), by the bands of rows 29, 32b and 34, by the plane side certificates
(ADR-040; rows 13, 27 and 39), and by S7 and rows 6, 9, 10, 12 and 43. It is
also used by the DEG and Lemma B bounds (rows 14 to 16 and 19, "+ η" over
scaled edges), by Lemma W (row 33, exact subnormal additions), by COIN and S3
(an overflowing `scalbn` gives +∞; row 40), by K3 (rows 47, 50 and 51, which
cite S2) and by the η count of row 64 (ADR-039). ADR-040
(row-status table) records rows 22 and 32 as PROVEN; ADR-041 (decision point
2) keeps rows 32 and 32b PROVEN and row 29 CONDITIONAL.

### Decision

1. **New assumption FA5** in §8.5.6.1, with the text given below, and FA3
   corrected so that it no longer calls `scalbn` exact into the subnormal
   range or on overflow. The library does not detect or enforce FA5.
2. **Rows that keep PROVEN under FA5.** With FA5 the bound of S2 follows from
   the assumptions of §8.5.6.1, so the derivations that use it need no further
   precondition for it. These rows keep PROVEN: row 22 (L-plane, L-scale,
   L-identity, L-triple), row 28 (Lemma BC for T5), row 32 (certificates V, R
   and S, their side parts and the edge certificates of R and S included), row
   32a (Lemma SC), row 32b and row 34, except, for a ray, the world-unit forms
   of rows 22 and 34 (point 3). The rows 6, 9,
   10, 12 and 43, which rest on the same bound or on S7, keep their status
   too. Their reliance on `scalbn` rounding
   is no longer a qualifier of these rows: it is FA5. Rows 13, 27 and 39,
   which are CONDITIONAL for the term count of their underflow step (ADR-040),
   keep that status and reason; FA5 supplies only their `scalbn` premise. The
   same holds for the other derivations named in "Context" (rows 14 to 16, 19,
   33, 40, 47, 50, 51 and 64, and S3): their `scalbn` or gradual-underflow
   premise is FA5, and their status does not change. The list is the result of
   a search, not a proof of completeness: FA5 is an assumption of §8.5.6.1 and
   so applies to every derivation of §8.5.6.
3. **A length precondition on the direction d of a ray or line** (owner's
   decisions, 2026-12-15). FA5 does not settle the length of a direction.
   Part (a) is the owner's decision on rows 22 and 34 (the third history entry
   of 2026-12-15), parts (b) and (c) widen it (the fourth). The specification states no accuracy bound of `tryNormalizing`
   (§8.4); the `isUnit` invariant gives only abs(‖d‖ − 1) ≤ √ε/2 + ε (about
   1.7·10⁻⁴ for `float`). Two preconditions are stated, and the library checks
   neither: **P-norm: ‖d‖ ≥ 1 − 4.7u** for the direction d of a ray, and
   **P-dir: abs(‖d‖ − 1) ≤ 4.7u** for the direction d of a line or a ray (it
   implies P-norm). A row below that needs one of them is CONDITIONAL for the
   form named, and keeps its status for every other form.
   - **(a) World-unit forms of rows 22 and 34, for a ray: CONDITIONAL on
     P-norm.** For a ray, the world-unit form of L-triple (row 22) needs
     condition P-norm: the computed direction d is long enough for the middle
     inequality of its world-unit chain,
     2^J·E_T,i ≤ 6ε(1 + 12u)·‖d‖·‖wᵢ‖·‖gᵢ‖ + 2^(J+1)·η;
     ‖d‖ ≥ 1 − 4.7u is enough (section "The bound of P-norm"). The world-unit
     fallback band of Lemma W (row 34) is derived through it. The other parts
     of rows 22 and 34 keep PROVEN under FA5: L-plane, L-scale, L-identity, the
     scaled form of L-triple (and of the Lemma W band, which ADR-041 derives),
     and the world-unit forms for a segment. The certificates and the 12ε edge
     bands do not depend on P-norm (ADR-041).
   - **(b) Rows 30 and 36, for a ray: CONDITIONAL on P-norm.** The clamp T_max
     of the coplanar clip (§8.5.6.8, T7) bounds the ray parameter by
     ‖x − o‖/‖d‖ ≤ (‖q‖ + max‖eᵢ‖)/‖d‖ and so needs ‖d‖ ≥ 1 − 10u (section
     "The bounds for T_max and for criterion A"); P-norm is stronger, so it is
     the stated precondition. Without it a certified `NoIntersection` of Lemma
     CL can be false (the reviewer's float example: ‖d‖ = 1 − 2⁻¹³, which
     passes `isUnit`). A segment has no clamp (domain [0, 1]).
   - **(c) Criterion A, for a line or a ray (row 13, and so rows 38 and 39 for
     them): CONDITIONAL on P-dir.** The
     soundness bound σ ≤ τa(1 + 12u) + 3.6ε needs ‖d‖ ≥ 1 − 6.3u (first
     order), and G1 and G2 need ‖d‖ ≤ 1 + 6.3u (the τa parts of G1 and G2 are one inequality): a bound on
     both sides, so P-norm is not enough. Criterion B (segments) divides by the
     computed norm N̂(d̂_s) and is not affected; criterion P has no direction.
     For the Ray–Triangle parallel test T3 the same structure holds
     (ŝ = n̂·d against τa ⊕ A_E with N̂_{d,s} := 1); that P-dir suffices there
     is **not derived**, so the triangle forms of rows 38 and 39 are
     UNVERIFIED, not CONDITIONAL (section "Where the length of d enters").
4. **The figure of ADR-041.** "‖d‖ ≥ 1 − 6u" in its derivation is superseded
   by the sufficient bound of P-norm, 1 − 4.7u; the text of ADR-041 stays
   unchanged. ADR-041 is thus partly superseded by this record (that figure and
   one reason of row 29), and otherwise supplemented.
5. **Row 29** keeps its status, CONDITIONAL, with the reason text of
   option A below (owner's decision, 2026-12-15).
6. No code, tolerance, constant, branch condition, result type or band changes.
   The regression test of FA5 that the owner decided on
   (`libs/geometry/tests/test_scalbn_subnormal.cpp`) is a separate change, not
   part of this record; it tests the platform's `scalbn` and the thread's
   floating-point state, and changes no library code.

### Proposed text of FA5

For §8.5.6.1, after FA4:

> **FA5. Subnormal range.** Underflow is gradual: subnormal results are not
> flushed to zero and subnormal operands are not treated as zero (no FTZ or DAZ
> mode). `scalbn(x, n)` returns x·2ⁿ rounded to nearest, ties to even, as
> IEEE 754 `scaleB` under round-to-nearest, and ±∞ when that rounds beyond Ω.
> So it is exact whenever x·2ⁿ is representable, a subnormal operand scaled
> into the normal range included, and when abs(x·2ⁿ) < 2^emin its error is at
> most 2^(emin−p), also where the result rounds to zero or up to 2^emin.
> FA5 must hold in the thread that runs the code and for the platform's
> `scalbn`; the library does not detect or enforce it
> ([ADR-042](DECISIONS.md#adr-042--assumption-fa5-subnormal-scalbn-rounding-and-the-length-of-ray-and-line-directions)).

FA3 becomes: "`+ − × / sqrt` are correctly rounded; `ilogb` is exact; `scalbn`
is exact except into the subnormal range or on overflow (FA5). `std::fma` is
correctly rounded; …" (the rest unchanged).

The wording follows the environment statement of the `Matrix4` inversion
(§8.4), which already names a conforming `scalbn` and gradual underflow. FA1
already requires round-to-nearest-even, so FA5 adds no rounding mode of its
own. S3 relies on the ±∞ of FA5 for an overflowing `scalbn(τd, −e)`. The first
sentence of FA5, gradual underflow, is also the premise of the underflow terms
that do not come from `scalbn`: the product model of the ADR-041 count
(an absolute error of at most 2^(emin−p) on a subnormal product), the exact
subnormal additions of Lemma W (row 33) and the underflow terms of §8.5.6.5.

### Where FA5 was checked

Evidence, not a proof. The first two bullets ran outside the repository and
outside ARNSF's CI. The third is the repository's regression test, which has
run only on the developer's machine so far (it has not run in CI).

- **MSVC 19.51** (x64, `/fp:precise`, `float` and `double`): a scratch program,
  not in the repository, found `scalbn` rounding to nearest, ties to even, into
  the subnormal range (ADR-041, "Not verified"). A spot check: no case count,
  file hashes or FTZ and DAZ state were recorded.
- **GCC 13.3.0 and Clang 18.1.3 (with libstdc++ 13), glibc 2.39 libm, x86-64,
  Linux** (2026-12-15, outside the repository): `-std=c++23`, `-O0` and `-O2`,
  `float` and `double`, four builds. 1,052,956 cases per build (242,300
  `float`, 810,656 `double`): ties to even in both directions, results rounded
  to zero, ties into the smallest normal, subnormal inputs and extreme
  exponents. 0 mismatches against two independent exact references, bit for
  bit, in all four builds. Checked at run time: round-to-nearest, FTZ and DAZ
  off. Checked at build time: no fast-math macros; every build calls the
  library `scalbn`/`scalbnf` (checked with `objdump`; nothing
  constant-folded). The files are outside the repository, in the hand-off
  folder that "Resume here" calls `ARNSF-handoff-scalbn` (named
  `scalbn-subnormal-check` in the cloud); the hashes below identify them.
  SHA-256 of the hand-off files (the downloaded copies carry the extensions
  `.txt` or `.bin` instead of `.cpp`, `.py`, `.sh`, `.gz`; the hashes of the
  renamed copies match, checked 2026-12-15):
  - `scalbn_check.cpp`
    `d1186d2c9700cf43f011c71742fe494d2788f6cc7c8379ddf711937e4faa0a5c`
  - `reference.py`
    `8c06bc8c1789cb00dfe44a62d37c2b505cab5667f694af90511024be22280e8b`
  - `run.sh` `77affab1facdf523ce57e205f73f28daaab9a5da85c5a45156eb4a026e90408d`
  - `run.log` `82cb07ce0512c2005622e912a065a3fb8975d37a833ec5a6acd722e87e37a869`
  - `cases.txt.gz`
    `12272adb013b539cfa3f90dc8338bbf88002db2b406464d4c616a23823998aeb`
    (uncompressed `cases.txt`:
    `b2a6dd6cb0ef7a59b8d960972c608f03d5b4eabd24c6a13a7f2ba308f40073db`)
- **The regression test** `libs/geometry/tests/test_scalbn_subnormal.cpp`
  (tests tagged `[fa5]`, in `arnsf_geometry_tests`), written for this record
  with its own integer reference, not the probe's code: hand-computed ties,
  results rounding to zero, a tie into the smallest normal number, a systematic
  design (every count of dropped bits against tie, near-tie and carry patterns,
  at three exponents), every scaling of nine subnormal significands, and 20,000
  seeded random cases, for `float` and `double`; the reference for `float` is
  also checked against hardware double arithmetic. It checks at run time that
  the rounding mode is to nearest and, on x86-64, that MXCSR has neither FTZ nor
  DAZ, and that a subnormal product and quotient are kept. It runs in about
  0.02 s. Result (2026-12-15, uncommitted tree): passed with MSVC 19.51
  (Debug and Release), GCC 15.2.0 (Debug and Release) and Clang 21.1.8 with
  libstdc++ (Debug and Release) on WSL Ubuntu, and Clang 21.1.8 with libc++ 21
  (Release, WSL; glibc 2.43). Not run: GCC 14.2.0, Clang 19.1.1 and MSVC 19.52 (not
  installed on that machine). A test cannot cover constant evaluation by a
  compiler, a consumer's thread that turns on FTZ or DAZ, or a platform where
  the thread's flush mode is not readable (only x86-64 is read).

**Not checked:** of the project's minimum and CI toolchains (spec §14, A-1:
GCC 14.2.0, Clang 19.1.1 with libstdc++ 14 and libc++ 19, MSVC 19.51/19.52),
MSVC 19.51 had the spot check and the repository test; GCC 14.2.0, Clang 19.1.1
with either library and MSVC 19.52 were not checked (the repository test ran
only with the newer GCC 15.2.0 and Clang 21.1.8 named above). Also not checked: macOS and its libm; musl; MinGW-w64 and its C
runtime; libc++ by the exhaustive probe (the repository test used libc++ 21
once); glibc versions other than 2.39, apart from 2.43 under the repository
test (WSL Ubuntu 26.04); AArch64
and every other architecture, 32-bit x87 included; compile-time evaluation
(constant folding or `constexpr` paths of the compilers); rounding modes other
than round-to-nearest; FTZ or DAZ turned on; other flags (`-O3`,
`-march=native`, LTO); the floating-point exception flags; `ldexp`, `scalbln`
and `long double`. The cases are targeted and random, not exhaustive.

### The bound of P-norm

For a ray, 2^J·E_T,i = 6ε·(2^(j_w)·N̂_w)·(2^k·N̂_g) + 2^J·η. Each computed norm
is at most (1 + u)(1 + 2.6u) times the norm of the exact difference: one
rounding in the difference and the error of L-norm. The underflow parts of the
scaled vectors and of the norms are far below the spare 2^J·η of the right-hand
side. So the inequality holds if ‖d‖·(1 + 12u) ≥ (1 + u)²(1 + 2.6u)², that is
for ‖d‖ ≥ 1 − 4.8u + (75.76u² + 18.72u³ + 6.76u⁴)/(1 + 12u) exactly. The last
term is below 76u², far less than 0.1u, so ‖d‖ ≥ 1 − 4.7u is enough. At
‖d‖ = 1 − 6u this count does not close;
no counterexample is claimed, and the bound is not shown to be necessary.

### The bounds for T_max and for criterion A

Derived by the coder for this rewrite from the specification's own constants
(L-norm: 2.6u; Lemma K: abs(k̂·m − 1) ≤ 3.7u; the dot product: γ₃·m‖d‖); first
and second order counted, underflow terms left out as in the specification's
own statements. Not reviewed before round 3.

**T_max (rows 30 and 36, ray).** For a point x of the triangle and the ray
o + t·d with x = o + t·d, t = ‖x − o‖/‖d‖ ≤ S/‖d‖, where
S = ‖q‖ + max‖eᵢ‖ (q = o − a). The computed clamp is
T_max = (A ⊕ B) ⊗ (1 + 8ε), with A and B the scaled norms of the computed
differences q̂ = o ⊖ a and ê = b ⊖ a or c ⊖ a, brought back by the exact
`scalbn` (FA5 aside). Each is at least (1 − u)(1 − 2.6u) times the true norm
(one rounding in the difference, then L-norm; the maximum of the two computed
edge norms is at least that of the larger edge), the sum rounds by a factor of
at least (1 − u), and the product by (1 − u), while 1 + 8ε = 1 + 16u is exact.
So T_max ≥ S·(1 − u)³(1 − 2.6u)(1 + 16u) = S·(1 + 10.4u − 78.8u² + …). The
clamp holds (T_max ≥ S/‖d‖) if ‖d‖ ≥ 1/(1 + 10.4u − 78.8u²), and ‖d‖ ≥ 1 − 10u
is enough (the product (1 − 10u)(1 + 10.4u − 78.8u²) exceeds 1 for u below
about 0.002). P-norm (1 − 4.7u) implies it. (The first text of this section
left out the rounding of the differences and gave 11u; round 3 found it.) The
specification says T_max is valid because ‖x − o‖ ≤ S; that is a bound on a
length, and the parameter is the length divided by ‖d‖.

**Criterion A (row 13; lines and rays).** Let σ = abs(n·d)/(m‖d‖) be the sine
of the angle (m = ‖n‖). The computed value is
Q̂ = fl(abs(fl(n·d)) · k̂), with abs(fl(n·d) − n·d) ≤ γ₃·m‖d‖, k̂·m within
3.7u of 1, one product rounding (u) and a threshold fl(τa + 2ε) within u.
- *Soundness* (Q̂ ≤ threshold ⇒ σ ≤ τa(1 + 12u) + 3.6ε):
  σ ≤ (τa + 2ε)·F + γ₃ with F = (1 + u)/((1 − u)(1 − 3.7u)·‖d‖). For ‖d‖ ≥ 1 − 4.7u,
  F ≤ 1 + 10.4u + 72u² ≤ 1 + 12u (u below 0.02), and
  2ε·F + γ₃ ≤ 3.5ε + 25.3u·ε + … ≤ 3.6ε (u below about 0.004). At ‖d‖ = 1
  the same count gives F = 1 + 5.7u + …, so the statement of the specification
  has about 6u of slack in τa(1 + 12u); ‖d‖ ≥ 1 − 6.3u is the first-order
  limit.
- *G1* (σ ≤ τa(1 − 12u) ⇒ Q̂ ≤ threshold): Q̂ ≤ ‖d‖(σ + γ₃)(1 + 3.7u)(1 + u),
  and (1 − 12u)(1 + 4.7u)(1 + 3.7u)(1 + u) = 1 − 2.6u − 87u² ≤ 1 − u, so
  ‖d‖ ≤ 1 + 4.7u is enough for the τa part (first-order limit 1 + 6.3u); the ε
  part has a wide margin (γ₃ ≈ 1.5ε against 2ε).
- *G2* (Q̂ > threshold ⇒ σ > τa(1 − 12u), sign certified): needs
  (1 − u)/((1 + 3.7u)(1 + u)‖d‖) ≥ 1 − 12u, which holds for ‖d‖ ≤ 1 + 4.7u
  (first-order limit 1 + 6.3u); the ε part gives 2ε(1 − 10.4u) − γ₃ > 0.
So both sides are needed, and P-dir, abs(‖d‖ − 1) ≤ 4.7u, suffices for all three
statements. The 12u of the specification does not cover a direction that only
passes `isUnit`: for `float` and ‖d‖ = 1 − 2⁻¹³, F is about 1 + 2⁻¹³ and
soundness fails by a factor far above 12u.

### Where the length of d enters

A search of §8.5.6 for a use of ‖d‖ = 1 for a ray or line direction (the
output of `tryNormalizing`, which goes through `math::tryNormalize` of §8.4;
bounded only by `isUnit`):

- **Needs P-norm or P-dir (this record):** the world-unit chain of L-triple and
  the Lemma W band, ray (rows 22 and 34; P-norm); the clamp T_max, ray (rows 30
  and 36; P-norm); criterion A, line and ray (row 13, and rows 38 and 39 for
  them; P-dir).
- **Same structure, not derived:** the Ray–Triangle parallel test T3
  (ŝ = n̂·d compared with τa ⊕ A_E, with N̂_{d,s} := 1) and the radius
  statements that use it (rows 38 and 39 for a triangle). Soundness and G1/G2
  have the same factor ‖d‖ as criterion A; the constants of T3 (δ̂_n, A_E) were
  not counted for it. P-dir is stated as the precondition; whether it suffices
  is **UNVERIFIED**.
- **Uses `isUnit` explicitly or has slack, so no accuracy bound is needed
  (as found by the round 2 review, not re-derived here):** the scaled form of
  L-triple, certificate R and the edge bands (the actual ray error 4.33ε
  against the allowance 6ε covers ‖d‖ up to 1.0002 from `isUnit`); the sign
  certification of ŝ at T3 and T5 and the sign branch of Ray–Plane (rows 27,
  28, 29, 32 and 32b: the sign part needs only abs(ŝ) > γ₃·m‖d‖, which holds
  for ‖d‖ below about 1.33; row 33 has no sign step); the
  Line–Line tests D1/D2 and the constants of rows 47, 50 and 51, which carry the
  `isUnit` bound μ = √ε/2 + ε on the line directions; the segment forms (they
  divide by the computed norm N̂(d̂_s)).
- **Not affected:** `ParametricPoint` t of a ray or line (row 43: a ratio of
  computed heights, L-ratio, a posteriori), the plane criteria B and P, the
  Plane–Plane tests.
- **Noticed, not analyzed:** the ray point queries of part 2 (`closestPoint`,
  `contains`; header code, no row in the table), and S7, which calls the
  parameter t of a ray a length in world units; for a ray that is exact only if
  ‖d‖ = 1, otherwise the length is t·‖d‖.

### Row 29 (decided: option A)

ADR-041 (decision point 2) keeps row 29 CONDITIONAL for three reasons: its
underflow step is a count of terms (as for rows 13, 27 and 39); it needs
`scalbn` to round to nearest into the subnormal range, checked on MSVC only;
and no test reaches the worst case of the count. With FA5 the second reason is
an assumption of §8.5.6.1 and no longer a reason. The first and the third stay,
and neither is a stated precondition in the sense of the table: they describe
how the derivation was made and tested; so row 29's CONDITIONAL label has no
stated precondition in the sense of the table. Rows 32 and 32b (PROVEN) rest on
the same count of ADR-041 ("Certified decisions" and "Uncertified decisions"),
and so do L-triple's η coverage (row 22, ADR-041 "L-triple follows in both
cases") and the scaled Lemma W band (row 34, ADR-041). So the split between
row 29 and rows 22, 32, 32b and 34 does not come from FA5.

- **Option A (decided):** row 29 stays CONDITIONAL, and its reason reads
  "ADR-041: the underflow step is a term count; no test reaches the worst case;
  `scalbn` rounding into the subnormal range is assumption FA5 (ADR-042)".
  Consistent with rows 13, 27 and 39, which share the term-count reason; no
  status changes.
- **Option B:** row 29 becomes PROVEN, like rows 32 and 32b, on the reading
  that a complete count under §8.5.6.1 is a derivation. Then rows 13, 27 and 39
  would need the same re-examination. The count of ADR-041 had two critical
  review rounds as a draft that proposed row 29 PROVEN, but its later
  corrections were not reviewed; they would need a review, as would rows 32
  and 32b, which rest on it.

The owner chose option A (2026-12-15). It changes no status and leaves the
wider question (rows 13, 27, 29 and 39 against rows 22, 32, 32b and 34) to a
separate owner decision. Option B is not taken.

### Alternatives considered

- **Rows 22, 32 and 34 CONDITIONAL on `scalbn` rounding** (the first draft,
  the owner's decision of 2026-12-14): to be consistent it would also make
  L-plane, rows 28, 32a and 32b and the side certificates of row 32
  CONDITIONAL, and rows 6, 9, 10, 12 would need the same review. Replaced by
  option 1.
- **Record those parts as not assessed, with a visible limitation:** leaves
  PROVEN labels that rest on an unstated premise.
- **A larger η, or allowances that also cover a truncating `scalbn`:** changes
  approved constants and bands; the counts were not redone for it.
- **Scale by multiplying with exact powers of two instead of `scalbn`:** the
  rounding would then follow from FA3, but S and the code change, scaling up
  from deep in the subnormal range needs two multiplications, and gradual
  underflow is still an assumption. Not derived.
- **Keep the rows PROVEN with the present `scalbn` qualifiers:** contradicts
  the meaning of the label; replaced by FA5. The same objection applies to
  keeping PROVEN with a qualifier on ‖d‖ for a ray; replaced by decision
  point 3.
- **P-norm as an assumption of §8.5.6.1, or a stated accuracy bound of
  `tryNormalizing`:** would keep the ray forms PROVEN, but the bound is not
  derived for `tryNormalizing` and FA5 does not give it. Not taken.
- **A two-sided accuracy bound of `tryNormalizing`** (for example
  abs(‖d‖ − 1) ≤ c·u, derived from its scaled computation): would remove P-norm
  and P-dir and cover every row of "Where the length of d enters" at once. Not
  derived; a possible later task. The owner chose to state the preconditions
  (2026-12-15).
- **A world-unit form for a ray that needs no lower bound on ‖d‖:** for a ray
  N̂_d,s = 1, so the chain could be stated with that factor instead of ‖d‖, and
  the Lemma W band restated with ‖d‖·sin θ in its denominator. It changes the
  stated inequality and band and was not derived. Not taken: the owner chose
  CONDITIONAL (2026-12-15).
- **Row 29 PROVEN (option B above):** not taken.

### Changes on acceptance

- §8.5.6.1: FA5 added and FA3 corrected, as above. The enforcement paragraph
  says that FA5 is not checked at compile time or at run time.
- §8.5.6.4: S2 and S7 cite FA5 for the bound 2^(emin−p), and state when
  `scalbn` is inexact by the exact value, not the result: exact unless
  abs(x·2ⁿ) < 2^emin (then the error is at most 2^(emin−p), and the result may
  be 0 or 2^emin) or it overflows. In S2, "becomes zero only if
  abs(x) < m·2^(emin−p)" becomes "≤": under ties to even a component of
  exactly m·2^(emin−p) rounds to zero (for example {2, 2^−1074} in `double`);
  its contribution is still below η.
- §8.5.6.12, limitation 5: FA5 must also hold in the thread that runs the code
  (no FTZ or DAZ) and for the platform's `scalbn`.
- §8.5.6.12, row 32: the qualifiers on `scalbn` rounding and the MSVC spot
  check are removed; it keeps PROVEN.
- §8.5.6.12, rows 13, 22, 29, 30, 34, 36, 38 and 39: proposed status cells
  (the rest of each row unchanged):
  - Row 13: "CONDITIONAL (ADR-040: the underflow step of P is a term count; A
    and B are unaffected by it). For a line or ray, criterion A is also
    CONDITIONAL on P-dir, abs(‖d‖ − 1) ≤ 4.7u (ADR-042)".
  - Row 30: "PROVEN. For a ray, the clamp T_max of the clip is CONDITIONAL on
    P-norm, ‖d‖ ≥ 1 − 4.7u (it needs ‖d‖ ≥ 1 − 10u; ADR-042)".
  - Row 36: "CONDITIONAL (for a ray also on P-norm, through T_max; ADR-042)".
  - Row 38: "PROVEN. For a line or ray the radius statement is CONDITIONAL on
    P-dir (criterion A); for a triangle (T3) UNVERIFIED, not derived
    (ADR-042)".
  - Row 39: "CONDITIONAL (ADR-040: underflow step is a term count). For a line or
    ray also on P-dir (criterion A); for a triangle (T3) UNVERIFIED, not
    derived (ADR-042)".
  - Row 22: "PROVEN (L-plane for the group {x − a}, ADR-040). For a
    ray, the world-unit form of L-triple is CONDITIONAL on P-norm,
    ‖d‖ ≥ 1 − 4.7u, which the middle inequality of its world-unit chain
    (2^J·E_T,i ≤ 6ε(1 + 12u)·‖d‖·‖wᵢ‖·‖gᵢ‖ + 2^(J+1)·η) needs; no accuracy
    bound of `tryNormalizing` is stated (ADR-041, ADR-042)".
  - Row 29: "CONDITIONAL (ADR-041: the underflow step is a term count; no test
    reaches the worst case; `scalbn` rounding into the subnormal range is
    assumption FA5, ADR-042)".
  - Row 34: "PROVEN. For a ray, the world-unit band is CONDITIONAL on
    P-norm, ‖d‖ ≥ 1 − 4.7u, because it is derived through the world-unit form
    of L-triple (row 22; ADR-042)".
  The cells say "PROVEN", not "PROVEN under FA5": FA5 is part of §8.5.6.1,
  and in this table "PROVEN under X" marks an assumption outside it (rows 50
  and 51). Rows 32, 28, 32a and 32b, which also rest on FA5, say "PROVEN" too.
- §8.5.6.7 (L-triple) and §8.5.6.10 (Lemma W, item 3): their [PROVEN] tags
  name P-norm as the precondition of the world-unit form for a ray, with a
  reference to this record, so that the text agrees with rows 22 and 34.
- §8.5.6.8 (T7, T_max) and the tag of Lemma CL: P-norm for a ray; §8.5.6.5
  (criterion A) and §8.5.6.10 (`ParallelWithinTolerance`, `ContainedInPlane`):
  P-dir for a line or ray, with a reference to this record.
- §8.5.6.4, S3 and K3 (§8.5.6.5, line pairs): cite FA5 for the +∞ of an
  overflowing `scalbn` and for the bound of S2.
- §8.5.6.12, limitations: P-norm and P-dir are added as preconditions that the
  library does not check. It concerns the directions that `tryNormalizing` returns,
  which a caller can neither establish nor check, so it is not a caller
  obligation.
- §8.5.6 status note: names this record.
- DECISIONS index and decision history: the entry of this record, which also
  names ADR-029 among the records it supplements.
- §8.5.7: the regression test of FA5 (`test_scalbn_subnormal.cpp`), with its
  limits (below).

### Not covered

- The derivations that use the bound of S2 were not re-derived; this record
  supplies their premise only. The list in "Context" was not searched
  exhaustively; row 43 also rests on S7, and row 64 (ADR-039) and §8.4 were
  not checked for it.
- P-norm and P-dir are stated as preconditions, not derived: no accuracy bound
  of `tryNormalizing` is established, and the upper bound on ‖d‖ for a ray from
  the `isUnit` invariant is not revisited. The derivations of T_max and of
  criterion A (above) were made for this rewrite and checked by no one but the
  author before round 3; the original Revision 4 derivation of criterion A was
  not found in the repository. T3 is not derived (above). The search "Where the
  length of d enters" was made by reading §8.5.6, not by a mechanical check, and
  the ray point queries and S7's wording are not analyzed.
- Row 44 (PROVEN), which the first review found to have no written proof, is
  not addressed.
- FA5 holds only where it was checked (above). The regression test runs only
  on the platforms of the CI and of the developer's machines; a test cannot
  cover compile-time evaluation or a consumer's thread that turns on FTZ or
  DAZ.
- Nothing was tested for this record itself. L-norm was not re-derived.
