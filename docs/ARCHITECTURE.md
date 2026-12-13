# ARNSF Architecture

Version 0.2 (post-audit) — 2026-11-21. Status: **specification draft.** Decision
statuses in [DECISIONS.md](DECISIONS.md) are authoritative.

This document describes *what* the parts of ARNSF are and *how they relate*.
Detailed rules (conventions, memory, errors, numerics, testing, build) are in
[TECHNICAL_SPECIFICATION.md](TECHNICAL_SPECIFICATION.md). Rationale for each
choice is in [DECISIONS.md](DECISIONS.md). Stage scope and order are defined by
[MASTER_ROADMAP.md](MASTER_ROADMAP.md); technical phases and status are in
[ROADMAP.md](ROADMAP.md).

---

## 1. Shape of the system

ARNSF is a **library of libraries**, not an engine. It has no main loop, no
clock, no threads of its own (by default), no global scene and no rendering.
The host application (ARNgine, a test, a benchmark, a robotics tool, a Python
binding later) owns the loop and calls into ARNSF:

```
 ┌──────────────────────────────────────────────────────────────┐
 │ Host application (ARNgine, examples, tests, benchmarks, ...) │
 │   owns: main loop, time accumulation, threads, rendering,    │
 │         entity system, asset loading, UI                     │
 └───────────────┬──────────────────────────────▲───────────────┘
                 │ create / step(dt) / query    │ bulk views (ids + values),
                 ▼                              │ copy-out APIs, event buffers
 ┌──────────────────────────────────────────────┴───────────────┐
 │ ARNSF                                                         │
 │   world ─┬─► dynamics ─┐                                      │
 │          ├─► collision ┼─► geometry ─► math ─► core           │
 │          └─► deformation ─► materials, numerics               │
 └──────────────────────────────────────────────────────────────┘
```

Visualization is always an **adapter outside ARNSF** that reads public state
— preferably through copy-out APIs that convert to the renderer's precision
(TECHNICAL_SPECIFICATION §4.3) — and converts it to whatever the renderer
needs. ARNSF never depends on ARNgine.

## 2. Modules

Each module is one CMake target (`arnsf_<module>`, alias `arnsf::<module>`),
one include directory (`<arnsf/<module>/...>`), and one namespace
(`arnsf::<module>`). The root namespace `arnsf` contains only module
namespaces.

| Module | Responsibility | Explicitly *not* responsible for |
|---|---|---|
| **core** | Configuration header and mismatch check (spec §11.3); assertions and handler (§6.3); `Error` with **generic** `ErrorCode` categories and `Result<T>` (§6.2); logging sink (§7.1); `Handle<Tag>` and `HandleTable<Tag>` (§4.2); `Real` alias; platform `static_assert`s; small utilities. | Module-specific error enums (each module owns its own, §6.2), config file parsing, asset loading, threading, memory pools. |
| **math** | `Vector3`, `Quaternion`, `Matrix3`, `Transform` (M0); later `Vector2`, `Vector4`, `Matrix4`, Euler conversions; scalar utilities. Header-only. Conventions in spec §8.2 and §8.4. | Shapes, intersection tests, solvers, SIMD batch types. |
| **geometry** | **Single shapes and pairwise shape algorithms:** shape definitions, local bounding volumes, support functions, closest points, GJK distance, EPA/SAT penetration, ray/shape casts against **one** shape, mass properties. | Pair management, scene-level queries over many shapes, manifolds, dynamics. |
| **numerics** | Generic, layout-agnostic numerical routines: reference ODE steppers for verification, small dense solves, root finding, compensated summation; sparse/iterative solvers later if needed. | Structure-exploiting integrators (they live with their data). |
| **collision** | Broad-phase (reference + production); pair management; narrow-phase **dispatch** invoking `geometry`'s pairwise algorithms; contact manifolds with **feature-id persistence**; **scene-level** queries (raycast, overlap) over many shapes using the broad-phase. | Impulses of any kind (including warm-start values), responses. |
| **dynamics** | Rigid-body state, mass/inertia, forces, integration on SE(3), constraint rows (contacts, joints) carrying warm-start input/output impulses, iterative velocity solver. | Finding contacts; storing the cross-step impulse cache. |
| **world** | The step pipeline: pair finding, manifold → constraint conversion, **warm-start impulse cache** keyed by (pair id, feature id), islands, sub-stepping, **event buffers** (cleared at the start of each step). The only module that knows all simulation modules. | Owning the clock or threads. |
| **materials** | Bulk and surface material parameters, validation, pair-combination rules. Plain data + functions. | Constitutive solvers. |
| **deformation** | Node-beam structural model: nodes, beams, (later) bending elements, plasticity, damage, breakage, its own integrator. Later: other deformable models. | Rendering meshes, skinning. |

### Not modules

- **Solvers** are split by ownership: generic routines in `numerics`;
  structure-exploiting solvers next to their data. Re-evaluate when two models
  need the same solver.
- **Performance** is a practice, not a library: configuration values in `core`,
  benchmarks in `benchmarks/`, allocation counting in test support code.

### Deferred (future extensions, no work planned before Phase 6+)

| Extension | Notes |
|---|---|
| Articulated bodies (reduced coordinates) | Robotics; maximal-coordinate joints first. |
| Continuum soft bodies (corotational FEM) | Possible second model inside `deformation`. |
| Fracture / mesh splitting | Beyond beam breakage. |
| Serialization | Adapter module; format TBD. |
| Vehicle models | Open decision (ADR-021). |
| Language bindings (Python, C API) | Separate targets on top of the public API. |
| Install/export and packaging | Post-M0 (spec §11.1). |
| GPU backends | Optional only; CPU path must always exist. |

## 3. Dependency direction

The graph lists **allowed** dependencies. It is **not** a list of mandatory
dependencies: an edge is used only when code actually needs it, and unused
edges stay unused. Dependencies point strictly downward; cycles are forbidden.

```
                    world
          ┌───────────┼──────────────┐
          ▼           ▼              ▼
      dynamics    collision     deformation
          │           │          │       │
          │           ▼          ▼       ▼
          └──────► geometry   materials numerics
                      │          │       │
                      ▼          ▼       ▼
                     math ◄──────┴───────┘
                      │
                      ▼
                     core
```

Allowed direct edges:

| Module | May depend on |
|---|---|
| core | C++ standard library only |
| math | core |
| geometry | math, core |
| numerics | math, core |
| materials | math, core |
| collision | geometry, math, core |
| dynamics | geometry, numerics, math, core |
| deformation | materials, numerics, geometry, math, core |
| world | everything above |

Notes on specific edges:

- **`dynamics → geometry`** is allowed for mass properties, but is **expected
  to stay unused**: if `RigidBodyDesc` takes mass, center of mass and inertia
  as math types (Phase 2 decision), hosts or `world` call `geometry` to compute
  them, and `dynamics` stays usable without shapes (e.g. robotics).
- **`dynamics → numerics`** is used only when runtime code needs it; reference
  steppers used only by tests do not justify a library dependency.
- **`dynamics` does not depend on `collision`**, and **`collision` does not
  depend on `dynamics`.** `world` converts manifolds into `dynamics` contact
  constraints and owns the warm-start impulse cache.
- Only `world` sees all subsystems. Applications that need a different
  pipeline can compose lower modules directly.

**Enforcement:** from M0, the static include-rule check (spec §11.5) plus the
CMake target graph. In M0 only `core` and `math` existed; `geometry` was added in Phase 1; it so far
holds the primitive types, their rigid transformation, the point queries of line, ray,
segment, plane, sphere, box and capsule, and triangle degeneracy and normal.

## 4. Repository layout

```
ARNSF/
├── CMakeLists.txt              # top-level project, options, add_subdirectory
├── CMakePresets.json           # debug, checked, release, relwithdebinfo, asan-ubsan,
│                               # no-exceptions, vs-multi-config (Windows)
├── README.md
├── LICENSE                     # Apache-2.0, official unmodified text (ADR-022)
├── .clang-format  .clang-tidy  .editorconfig  .gitignore
├── .github/
│   └── workflows/              # GitHub Actions CI (spec §11.6, ADR-025)
├── cmake/
│   ├── ArnsfOptions.cmake      # ARNSF_* options
│   ├── ArnsfCompilerFlags.cmake# warnings, fp flags, sanitizers, no-exceptions
│   ├── ArnsfDependencies.cmake # find_package → pinned FetchContent (dev deps only)
│   └── ArnsfAddModule.cmake    # arnsf_add_module(): targets + header self-containment TUs
├── docs/
├── libs/
│   ├── core/
│   │   ├── CMakeLists.txt
│   │   ├── include/arnsf/core/       # PUBLIC headers
│   │   │   └── detail/               # header-visible impl details, not API
│   │   ├── src/                      # .cpp + PRIVATE headers
│   │   └── tests/                    # unit tests for this module
│   ├── math/        (same layout; header-only)
│   ├── geometry/    (compiled library; partial)
│   ├── numerics/    collision/  dynamics/                 (added in later phases)
│   └── materials/   deformation/  world/                  (added in later phases)
├── tests/
│   ├── support/                # approx helpers, deterministic RNG, allocation counter,
│   │                           # Windows dialog suppression
│   ├── termination/            # one-assertion executables, CTest WILL_FAIL
│   ├── smoke/                  # no-exceptions smoke executable (no test framework)
│   ├── consumer/               # separate CMake project using add_subdirectory
│   ├── static_checks/          # CTest registration + fixtures for tools/check_sources.py
│   ├── integration/            # cross-module tests (Phase 3+)
│   ├── verification/           # analytic solutions, convergence, invariants (Phase 2+)
│   └── regression/             # golden data with tolerances (Phase 2+)
├── benchmarks/
│   ├── micro/                  # Google Benchmark
│   ├── scenarios/              # whole-step scenarios (Phase 4+)
│   └── results/                # only curated, labelled baselines with metadata
├── examples/                   # headless console programs (none in M0)
├── third_party/
│   └── licenses/               # created only when adapted third-party code is added
│                               # (DEPENDENCIES §3); absent until then
└── tools/                      # static source checks, benchmark comparison
```

Directories are created only when their content is created (M0 creates `core`,
`math` and the test/benchmark directories it needs). Empty placeholder
directories are not committed. `libs/` is used instead of `modules/` to avoid
confusion with C++20 modules.

## 5. Public vs internal code

| Location | Visibility | Stability |
|---|---|---|
| `libs/<m>/include/arnsf/<m>/*.hpp` | Public | Public API (unstable until 1.0, then SemVer) |
| `libs/<m>/include/arnsf/<m>/detail/*.hpp` | Visible to consumers (needed by templates/inlines), namespace `arnsf::<m>::detail` | Not API |
| `libs/<m>/src/**` | Private to the module target | Internal |
| `tests/support/**` | Test-only | Internal |

Rules:

1. Public headers include only the standard library and ARNSF public headers.
   No third-party types in public headers.
2. A module's public headers include only headers of modules it is allowed to
   depend on (§3); checked statically (spec §11.5).
3. Each public header is self-contained, verified by one generated translation
   unit per header in `arnsf_add_module()` (spec §11.1) — the only
   implementation of this check.
4. Every public header includes `<arnsf/core/config.hpp>` directly or
   indirectly (spec §11.3).

## 6. Data ownership model (summary)

Detailed in TECHNICAL_SPECIFICATION §4 and §5.

- **Math types** are small value types.
- **Simulation objects** are owned by their container in contiguous arrays.
  Users hold **generational handles**; stale-handle behavior follows spec §4.2.
- **Bulk read access** is a pair of spans (ids + values) in the same, unspecified
  dense order, valid until the next mutating call. **Copy-out APIs** are the
  preferred adapter path (spec §4.3).
- **Transient per-step data** lives in world-owned buffers that keep their
  capacity. **Zero allocations per step** holds whenever no working capacity
  exceeds its previous high-water mark; growth is allowed and visible in
  `memoryUsage()` (spec §5.1).
- **Different subsystems use different layouts.** No framework-wide object
  model, no ECS.

## 7. Step pipeline (target design for `world`, Phase 4)

A design target to guide module boundaries, not implemented behavior.

```
world.step(dt):                         # fixed dt chosen by host
  0. clear event buffers (capacity retained)
  for each substep (n = config.substeps):
    1. accumulate external forces (gravity, user forces)
    2. integrate velocities              (dynamics)
    3. update broad-phase bounds         (collision)
    4. find candidate pairs              (collision, broad-phase)
    5. narrow-phase → contact manifolds  (collision; feature-id persistence)
    6. manifolds → contact constraints   (world; warm start from world's impulse cache)
    7. build islands                     (world)
    8. solve velocity constraints        (dynamics, iterative)
    9. store accumulated impulses        (world's impulse cache)
   10. integrate positions               (dynamics)
   11. position/stabilization pass       (dynamics; method TBD, O-2)
  12. (Phase 6) deformation step(s) and coupling
  13. write events to event buffers      (contact begin/end, breakage)
```

Events are read after `step` returns, never delivered via callbacks during the
step (spec §4.4).

## 8. Threading model (summary)

- A `World` (or `Structure`) is **not** safe for concurrent mutation. Distinct
  worlds may be used concurrently from different threads.
- The only global mutable state is the assertion handler, the log sink and the
  log level, set once at startup. Custom log sinks must be thread-safe
  (spec §7.1).
- ARNSF does not create threads by default. Parallel execution (Phase 7) goes
  through a host-supplied task interface with a serial default (ADR-016).
- Thread-count-independent results are a design goal for parallel stages, not
  a v0.x guarantee (ADR-015).

## 9. Open architectural questions

Tracked in [DECISIONS.md](DECISIONS.md) and spec §14. The most consequential:

1. `float` storage for specific bulk arrays (O-1; ADR-009 fixes `double` for
   simulation state in v0.x).
2. Node-beam time integration scheme (ADR-019) — needs a prototype and
   measurements.
3. Where vehicle-specific models live (ADR-021).
4. Origin of the rigid-body frame (O-11, Phase 2 prerequisite).

Resolved: project license — Apache-2.0 (ADR-022); CI provider — GitHub Actions
with Clang + libc++ required (ADR-025); root namespace `arnsf` and naming
conventions (ADR-002); module set and graph (ADR-003); headers, not C++20
modules (ADR-005); generational handles (ADR-008); scalar type `double`
(ADR-009); logging sink (ADR-012); no third-party runtime dependencies
(ADR-013); test framework Catch2 v3 (ADR-014); Google Benchmark as an optional,
build-time-only dependency (ADR-017) — all Accepted 2026-11-21.
