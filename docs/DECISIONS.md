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

Accepted (all on 2026-11-21): ADR-001, 002, 003, 005, 008, 009, 010, 011, 012,
013, 014, 015, 017, 018, 022, 023, 025. Every other ADR keeps its status. The
disposition record is in [Owner disposition record](#owner-disposition-record).

**Decision history**

| Date | Event |
|---|---|
| 2026-11-21 | v0.1: ADR-001 … ADR-024 proposed |
| 2026-11-21 | ADR-022 (Apache-2.0) accepted by the owner |
| 2026-11-21 | v0.2: post-audit revisions of ADR-003, 007, 008, 010, 011, 012, 014, 015, 017 (statuses unchanged); root namespace `arnsf` confirmed by the owner; ADR-025 (GitHub Actions, Clang + libc++ required) accepted by the owner |
| 2026-11-21 | v0.3: ADR-001, 002, 009, 010, 011, 014 (Catch2 v3), 015, 018, 023 accepted by the owner, including their v0.2 clarifications |
| 2026-11-21 | v0.4: ADR-003, 005, 008, 012, 013 accepted by the owner (previously Proposed), including their v0.2 clarifications; ADR-017 accepted with owner constraints (Google Benchmark optional, build-time only) |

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

**Decision (proposed).** Semi-implicit Euler with world-frame angular velocity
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
