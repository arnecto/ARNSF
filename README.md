# ARNSF — ARN Simulation Framework

> **Status: pre-alpha. Milestone M0 (foundation + math core) is complete**: all 22
> acceptance criteria pass, including the recorded benchmark baseline. Master
> Roadmap stage 1 (Foundation) is complete; stage 2 (Math Core) is in progress
> (partly delivered by M0) — see [docs/ROADMAP.md](docs/ROADMAP.md).
> The repository contains the specification,
> `arnsf::core`, `arnsf::math`, a partial `arnsf::geometry` (primitive types, their rigid
> transformation, point queries of line, ray, segment, plane, sphere, box and capsule, triangle
> degeneracy, normal and point queries, intersections with planes and triangles, and closest points
> and distance of two segments) and their tests. There is no physics
> code. Nothing here is a claim about achieved performance or accuracy.

ARNSF is an open-source C++23 framework for mathematical, physical and engineering
simulation. It provides headless building blocks — math, geometry, collision
detection, rigid-body dynamics, and later structural deformation — that
applications compose into simulations.

Its first consumer will be **ARNgine**, a 3D simulation engine focused on vehicle
physics, structural deformation, collisions and destruction. ARNSF does **not**
depend on ARNgine, on any renderer, or on any windowing/GPU API. Every simulation
must be runnable in a plain console process on a machine without a GPU.

## Goals

- **Correct first.** Physical models have documented assumptions; numerical
  methods are verified against analytic solutions and invariants before they are
  optimized.
- **Measurably fast.** Performance claims come from reproducible benchmarks, not
  from design intent. Data layouts are chosen per subsystem and revised when
  measurements justify it.
- **Small and modular.** Each module is a separate CMake target with a strictly
  downward dependency graph. You link only what you use.
- **No mandatory third-party runtime dependencies** in the library itself.
- **Reusable** beyond vehicles: rigid-body dynamics, robotics, structural
  analysis, destruction, mechanical engineering.

## Non-goals (for now)

- Rendering, windowing, input, audio, asset pipelines, scripting.
- An Entity-Component-System. ARNSF owns its simulation data; host applications
  map their entities to ARNSF handles (see [DECISIONS.md](docs/DECISIONS.md), ADR-006).
- Cross-platform bitwise determinism (same-binary determinism is a goal; see ADR-015).
- GPU compute backends.

## Planned modules

Each module is a CMake target `arnsf::<module>` with namespace `arnsf::<module>`
(e.g. `arnsf::core`, `arnsf::math`).

| Module      | Purpose                                                        | First phase |
|-------------|----------------------------------------------------------------|-------------|
| `core`      | Assertions, error types, logging sink, configuration, handles  | M0 |
| `math`      | Vectors, matrices, quaternions, rigid transforms, scalar utils  | M0 (`Vector3`, `Quaternion`, `Matrix3`, `Transform`); 1 (rest) |
| `geometry`  | Shapes, bounding volumes, geometric queries, mass properties    | 1–3 |
| `numerics`  | Generic ODE steppers (reference), small dense solvers           | 2 |
| `dynamics`  | Rigid bodies, forces, integration, constraint solver            | 2–4 |
| `collision` | Broad-phase, narrow-phase, contact manifolds                    | 3 |
| `world`     | Step pipeline connecting collision and dynamics                 | 4 |
| `materials` | Bulk and surface material parameters + validation               | 4–5 |
| `deformation` | Node-beam structural model, plasticity, damage                | 5 |

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the dependency graph and
[docs/ROADMAP.md](docs/ROADMAP.md) for phases and exit criteria.

## Documentation

| Document | Contents |
|----------|----------|
| [docs/MASTER_ROADMAP.md](docs/MASTER_ROADMAP.md) | Strategic stages and overall order of development (ARNSF → ARNgine → ARN Studio); source of truth for stage scope and order |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Module boundaries, dependency direction, repository layout, data ownership |
| [docs/TECHNICAL_SPECIFICATION.md](docs/TECHNICAL_SPECIFICATION.md) | Conventions, API rules, memory, errors, numerics, testing, performance, build |
| [docs/DECISIONS.md](docs/DECISIONS.md) | Architecture Decision Records with rationale and status |
| [docs/DEPENDENCIES.md](docs/DEPENDENCIES.md) | Considered dependencies, licenses, maintenance status, verdicts |
| [docs/ROADMAP.md](docs/ROADMAP.md) | Technical phases and milestones with measurable exit criteria, Master Roadmap mapping, current status |

## Building

Requires CMake ≥ 3.28 and a C++23 compiler. Presets are defined in
`CMakePresets.json` (`debug`, `release`, `relwithdebinfo`, `checked`,
`asan-ubsan`, `no-exceptions`, `bench`, and `vs-multi-config` on Windows):

```
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Google Benchmark is optional and only used with `-DARNSF_BUILD_BENCHMARKS=ON`
(preset `bench`). Consumers add ARNSF with `add_subdirectory()` and link
`arnsf::core` / `arnsf::math`; ARNSF's own tests are then off and no test or
benchmark dependency is needed.

CI runs on GitHub Actions (`.github/workflows/ci.yml`); required configurations
are MSVC, GCC + libstdc++, Clang + libstdc++ and Clang + libc++.

**Minimum compiler versions** — the versions on which the full required CI
matrix passed (GitHub Actions, 2026-11-21). Older versions are untested:

| Toolchain | Version | Where verified |
|---|---|---|
| GCC + libstdc++ | GCC 14.2.0 | CI, Ubuntu 24.04 (`ubuntu-24.04` runner) |
| Clang + libstdc++ | Clang 19.1.1 with libstdc++ 14 | CI, Ubuntu 24.04 |
| Clang + libc++ | Clang 19.1.1 with libc++ 19 | CI, Ubuntu 24.04 |
| MSVC | 19.52.37029 | CI, `windows-2025` runner |
| MSVC | 19.51.36260 (Visual Studio 2026, toolset 14.51) | Local Windows build |
| CMake | 3.31.6 (CI, Linux); 4.4.3 (local) | |

Clang 18 is **not** supported with libstdc++ 14: libstdc++ enables
`std::expected` only for Clang 19 or newer.

See [TECHNICAL_SPECIFICATION.md §11](docs/TECHNICAL_SPECIFICATION.md#11-build-system-and-ci).

## License

**Apache License 2.0** (decided 2026-11-21, [ADR-022](docs/DECISIONS.md#adr-022--project-license--apache-20)).
The full license text is in [LICENSE](LICENSE). Rationale and compatibility notes are in
[DEPENDENCIES.md §5](docs/DEPENDENCIES.md#5-arnsf-license-apache-20).
