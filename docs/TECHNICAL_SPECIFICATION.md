# ARNSF Technical Specification

Version 0.2 (post-audit) — 2026-11-21; ADR statuses updated 2026-11-21. Status: **specification draft.** The
approval status of each decision is recorded in [DECISIONS.md](DECISIONS.md)
and is authoritative. Stage scope and order: [MASTER_ROADMAP.md](MASTER_ROADMAP.md);
technical phases, acceptance criteria and status: [ROADMAP.md](ROADMAP.md).

> **v0.2 changes.** Incorporates the pre-implementation audit findings B1–B7
> (critical) and C1–C12 (important). Audit notes that were not part of that
> set (numerical-review notes and future risks) are listed as open items in
> §14 and are not yet reflected in the text.

Normative words: **must** = required; **should** = default unless a documented
reason exists; **may** = permitted. Items marked **[OPEN]** are unresolved;
items marked **[ASSUMPTION]** are working assumptions to be confirmed.
Decision numbers (ADR-nnn) refer to [DECISIONS.md](DECISIONS.md); milestone
criteria (M0-AC-nn) refer to [ROADMAP.md](ROADMAP.md).

---

## Contents

1. Scope
2. Language and toolchain baseline
3. Naming and code conventions
4. Public API design rules
5. Memory ownership and allocation
6. Error handling, assertions, exceptions
7. Logging, configuration, diagnostics
8. Mathematical and physical conventions, per-module specification
9. Performance strategy
10. Testing and scientific reliability
11. Build system and CI
12. Cross-platform considerations
13. Dependency management
14. Assumptions and open items

---

## 1. Scope

This specification covers ARNSF v0.x: the structure, conventions and
engineering rules under which modules are implemented. It does **not** define
final algorithms for every module; where a choice needs a prototype and
measurement, it is marked [OPEN] and scheduled in [ROADMAP.md](ROADMAP.md).

Sections marked **"Phase N prerequisite"** record decisions that later phases
must follow. They are **not** part of milestone M0 and must not be implemented
in M0.

## 2. Language and toolchain baseline

- **C++23** (`CMAKE_CXX_STANDARD 23`, `CMAKE_CXX_STANDARD_REQUIRED ON`,
  `CMAKE_CXX_EXTENSIONS OFF`). ADR-001.
- **CMake ≥ 3.28.** ADR-001.
- **Tier-1 toolchains** (all required in CI, §11.6): MSVC; GCC with libstdc++;
  Clang with libstdc++; **Clang with libc++** (owner decision, ADR-025).
- **Minimum compiler versions [ASSUMPTION A-1]:** the oldest versions on which
  the full required CI matrix passes; recorded in the README when M0 completes,
  not guessed now.
- **C++23 feature allowlist.** A C++23 *library* feature may be used only after
  it is confirmed to compile and pass tests on every Tier-1 configuration,
  including Clang + libc++.

  | Feature | Use | Status |
  |---|---|---|
  | `std::expected` | `Result<T>` (§6.2) | Required — M0 must confirm on all Tier-1 toolchains (A-2) |
  | `std::span`, concepts, `constexpr` (C++20) | API, math | Allowed |
  | `std::format_to_n` (C++20) | log formatting into a fixed buffer (§7.1) | Allowed; allocation behavior verified by test (M0) |
  | `std::print` | tools only | Allowed where available; never in `libs/` |
  | Deducing `this`, `if consteval`, `std::unreachable`, `std::to_underlying` | internal | Allowed after CI check |
  | `std::mdspan` | possible bulk views | Not yet — evaluate |
  | `std::flat_map` / `std::flat_set` | — | Not yet — uneven library support |
  | C++20 modules / `import std` | — | Not used (ADR-005) |
  | `std::execution` parallel algorithms | — | Not used (ADR-016) |

## 3. Naming and code conventions

ADR-002 (Accepted). The root namespace `arnsf` and the conventions in this
table are decided; they are enforced with clang-format/clang-tidy.

| Item | Convention | Example |
|---|---|---|
| Root namespace | `arnsf`. It contains **only** module namespaces: no type, function or variable is declared directly in `arnsf`. | |
| Module namespace | `arnsf::<module>`, one per CMake target | `arnsf::core::Error`, `arnsf::math::Vector3d` |
| Forbidden | `arn::` or any other root namespace for ARNSF code | |
| Implementation details in headers | `arnsf::<module>::detail` | |
| Types, concepts, enums | `PascalCase` | `RigidBodyDesc`, `ErrorCode` |
| Functions, variables, members | `camelCase` | `computeInertia()`, `linearVelocity` |
| Private data members | `m_` prefix | `m_slots` |
| Constants and enumerators | `PascalCase`; namespace-scope constants may use `k` prefix | `ErrorCode::StaleHandle`, `kNoContext` |
| Macros | `ARNSF_` + `UPPER_SNAKE` | `ARNSF_ASSERT` |
| Files | `snake_case.hpp` / `snake_case.cpp` | `handle_table.hpp` |
| Include style | `<arnsf/<module>/<file>.hpp>` | `#include <arnsf/math/vector3.hpp>` |
| CMake targets | `arnsf_<module>` with alias `arnsf::<module>`; consumers use **only** the alias | `arnsf::core`, `arnsf::math` |
| Header guard | `#pragma once` | |
| License header | First line of every source file (ADR-022) | `// SPDX-License-Identifier: Apache-2.0` |

## 4. Public API design rules

### 4.1 General rules

1. **Value types for math, handles for objects.** Math types are trivially
   copyable value types (§8.4). Simulation objects are referenced by
   generational handles (§4.2).
2. **Descriptor structs for creation.** Objects are created from plain
   `...Desc` structs with documented SI-unit defaults. Descriptors are
   validated once at creation; invalid descriptors produce an `Error`
   (§6.2), never undefined behavior in later steps.
3. **No raw owning pointers, no `shared_ptr` in the API.**
4. **No virtual hierarchies on hot paths.** Shapes are a closed set
   identified by a type enum with type-specific storage. Host extension
   points (log sink, assertion handler, future task dispatcher) are plain
   function pointers plus a user-data pointer.
5. **No third-party types in public headers.**
6. **Units are SI and documented on every public quantity** (§8.1).
7. **`[[nodiscard]]`** on functions returning `Result<T>`, handles, and pure
   computations. **`noexcept`** follows §6.4.
8. **Const-correct, explicit.** Single-argument constructors are `explicit`
   unless they model a lossless conversion.
9. **Global state** is limited to the assertion handler, the log sink and the
   log level, all set once at startup before any other ARNSF call (§6.3, §7.1).
10. **API stability:** none before 1.0. From 1.0, Semantic Versioning for the
    public API (not `detail`, not ABI).

### 4.2 Handles and stale-handle policy

**M0 delivers** `arnsf::core::Handle<Tag>` and `arnsf::core::HandleTable<Tag>`
(a slot table: allocate, release, `isValid`, index lookup — no object
storage). The owner policy below is a **Phase 2 prerequisite**.

```cpp
// Sketch only — not final code.
template <class Tag>
struct Handle {
    std::uint32_t index      = 0xFFFF'FFFF;  // invalid by default
    std::uint32_t generation = 0;            // 0 is never issued to a live object
};
```

- A default-constructed handle is invalid. Generation 0 is never issued.
- A `HandleTable` is constructed with a maximum index count (default and upper
  bound: the full range `0 … 0xFFFF'FFFE`); allocating beyond it returns
  `ErrorCode::CapacityExceeded`.
- **Generation overflow:** when a slot whose generation has reached
  `0xFFFF'FFFF` is released, the slot is **retired permanently** and never
  reused. Cost: one unusable slot per 2³²−1 reuses of that slot.
- Handles are trivially copyable, 8 bytes, hashable (`std::hash`
  specialization) and not convertible between different `Tag`s.
- Owner-internal dense arrays may be reordered without invalidating handles.

Owner policy (Phase 2 prerequisite):

| Operation kind | Contract | Stale or invalid handle |
|---|---|---|
| `isValid(id)` | Wide, `noexcept` | Returns `false` |
| State accessors and setters (`pose(id)`, `setLinearVelocity(id, v)`) | Narrow: precondition `isValid(id)` | `ARNSF_ASSERT` (level ≥ 1). At level 0: undefined behavior, documented on each accessor |
| Lifetime mutators (`destroy(id)`) | Wide | Returns `Result<void>` with `ErrorCode::StaleHandle` |
| Creation (`create(desc)`) | Wide | Returns `Result<Id>`; `InvalidArgument` or `CapacityExceeded` |

Rationale: returning `Result` from every accessor makes each read noisy and
adds a branch per access. Hosts that cannot guarantee validity call
`isValid`; the Checked configuration (§11.4) catches misuse at usable speed.

### 4.3 Bulk views and copy-out (Phase 2 / Phase 5 prerequisite)

- A **bulk view** is a pair of spans of equal length in the same order:
  `ids[i]` identifies the object whose value is `values[i]`.
- The order is the owner's dense order. It is **unspecified** and may change
  on any mutating call, including `step()`. Hosts must not cache indices
  across mutating calls.
- A view is valid until the next mutating call on its owner (including
  `step()`); this is documented on each accessor.
- **Copy-out APIs are the preferred adapter path**, e.g.
  `std::size_t copyPositions(std::span<BodyId> idsOut, std::span<math::Vector3f> valuesOut) const`
  (same dense order; double → float by round-to-nearest; returns the number
  of elements written). They decouple the host from internal layout and
  precision.
- **Meaning of "SoA" in ARNSF:** one contiguous array per field, each element
  a complete math value (e.g. positions as contiguous `Vector3d`).
  Component-split storage (separate x/y/z arrays) is **not** implied; if it is
  ever adopted (Phase 7, with benchmark evidence), it is exposed only through
  copy-out APIs, never through spans.
- Exposing a span for a field commits that field's layout; every such
  accessor is an explicit API decision.

### 4.4 Events (Phase 4 prerequisite)

- Events (contact begin/end, breakage, ...) are written during `step()` into
  buffers owned by the world and read **after** `step()` returns through
  spans.
- Event spans are valid until the next `step()` or any other mutating call.
- Event buffers are **cleared at the beginning of the next step**; their
  capacity is retained (§5.1).
- Events may name handles that the host destroyed before reading them; hosts
  check `isValid`.
- No callbacks are invoked during a step.

## 5. Memory ownership and allocation

### 5.1 Principles and the zero-allocation guarantee

- Memory behavior is a **measured property**: every simulation container
  reports `memoryUsage()` (bytes reserved, per category).
- No per-object heap allocation for simulation objects.
- Allocation happens at setup and on capacity growth.
- **Zero-allocation guarantee (definition).** A simulation step performs no
  heap allocation **if no working capacity** (pairs, contacts, constraint
  rows, islands, events, scratch buffers) **exceeds its previously observed
  high-water mark.** A step that exceeds one grows that buffer; growth is
  allowed, is not an error, and is observable through `memoryUsage()`.
- Hosts that need allocation-free steps from the first step use **capacity
  reservation hints in `WorldConfig`** (Phase 4; fields defined then).
- Error and logging paths are also allocation-free (§6.2, §7.1).
- **Scope by milestone:** M0 delivers the allocation counter (§10.6) and this
  policy. Zero-allocation tests for simulation steps start in Phase 2 (§9.2).
- Custom allocators are not built before a measurement shows need.

### 5.2 Strategy per kind of data

| Data | Lifetime | Strategy (initial) | Revisit when |
|---|---|---|---|
| Math values | Scope | Stack / by value | — |
| Rigid bodies | Long, add/remove at runtime | Dense arrays + `HandleTable`; swap-remove; hot/cold split (state vs. rarely used properties) as an initial hypothesis | Body-count benchmarks show cache misses dominate |
| Shapes (primitive) | Long | Per-type dense arrays | — |
| Shapes (mesh, hull) | Long, large, immutable | Framework-owned compact copy, shared by handle | Memory reports show duplication |
| Broad-phase tree | Long, incremental | Node pool in a vector + free list, indices not pointers | — |
| Contacts / pairs / constraint rows | One step | Per-world reusable buffers | Profiling shows rebuild cost |
| Warm-start impulse cache | Across steps | Owned by `world`, keyed by (pair id, feature id); open addressing in contiguous storage or a sorted vector | Profiling |
| Node-beam structure | Topology fixed after build | SoA as defined in §4.3 for node state; beam array; broken beams flagged, compacted only on explicit request | Benchmarks compare layouts |
| Temporary per-step scratch | One step | Reused `std::vector`s; arena only if profiling shows benefit | Profiling |

### 5.3 Hot-path rules (apply from Phase 2 to every function executed during a step)

1. **No node-based containers** (`std::map`, `std::set`, `std::unordered_*`,
   `std::list`, `std::forward_list`, `std::deque`). Persistent caches use open
   addressing in contiguous storage or sorted vectors.
2. **No `std::stable_sort`, `std::stable_partition`, `std::inplace_merge`**
   (they may allocate). `std::sort` is allowed; sort keys must be unique
   (stable ids) so results do not depend on sort stability.
3. **No dynamic strings:** no `std::string`, `std::format`, `std::to_string`,
   iostreams.
4. **No `std::function`** or other type-erased callables that may allocate;
   use a function pointer plus a context pointer.
5. Buffers are `clear()`ed and reused, never reconstructed or copied.
6. No `malloc`/`calloc`/`realloc`/`free` anywhere in `libs/` (static check,
   §11.5).
7. Event buffers are cleared at the start of the next step (§4.4).

### 5.4 Allocator customization [OPEN, O-6]

Unchanged: deferred until a host requests it; allocation sites stay inside
owner containers so retrofitting is localized.

## 6. Error handling, assertions, exceptions

ADR-011.

### 6.1 Categories

| Category | Examples | Mechanism |
|---|---|---|
| **Programming error** (contract violation) | Index out of range, accessor called with a stale handle, non-unit quaternion where unit is required | Assertions (§6.3) |
| **Recoverable error at an API boundary** | Invalid descriptor, capacity exhausted, `destroy` with a stale handle | `Result<T>` (§6.2) |
| **Numerical failure at runtime** | NaN/Inf in state, solver divergence | Optional post-step diagnostics (§7.3); hot loops stay branch-free |

### 6.2 Error model (`arnsf::core`)

```cpp
// Sketch — names are normative, implementation details are not.
namespace arnsf::core {

enum class ErrorCode : std::uint16_t {
    InvalidArgument = 1,  // parameter/descriptor violates a documented constraint
    OutOfRange,           // index or value outside a documented range
    StaleHandle,          // handle does not refer to a live object
    CapacityExceeded,     // fixed or index capacity exhausted
    NotFinite,            // NaN or infinity where a finite value is required
    Unsupported,          // valid request the implementation does not support
};

inline constexpr std::uint32_t kNoContext = 0xFFFF'FFFF;

struct Error {
    ErrorCode     code;        // generic category (core)
    std::uint16_t moduleCode;  // module-specific detail, 0 = none
    std::uint32_t context;     // e.g. offending element index, or kNoContext
    const char*   message;     // static string, never null
};

template <class T>
using Result = std::expected<T, Error>;

}  // namespace arnsf::core
```

**Contract**

- `Error` is trivially copyable and standard-layout (checked by
  `static_assert`). On 64-bit targets it is 16 bytes (informative).
- Creating, copying and returning an `Error` never allocates (tested, M0).
- `message` points to a string with static storage duration (a literal), is
  never null, is English and is never formatted at runtime. Dynamic
  information goes into `context`.
- **`moduleCode` partitioning.** High 4 bits = module slot, low 12 bits =
  module-local code (1–4095; 0 = no module detail).

  | Slot | Module | Slot | Module |
  |---|---|---|---|
  | 0x0 | core | 0x5 | dynamics |
  | 0x1 | math | 0x6 | materials |
  | 0x2 | geometry | 0x7 | deformation |
  | 0x3 | numerics | 0x8 | world |
  | 0x4 | collision | 0x9–0xE | reserved for future ARNSF modules |
  | | | 0xF | reserved for adapters/extensions outside `libs/` |

  Each module defines its own `enum class <Module>ErrorCode : std::uint16_t`
  in its own namespace, with values that already include its slot. **`core`
  never includes or names these enums**; the slot table is documentation, and
  each module `static_assert`s that its values carry its slot.
- Equality: two errors are equal when `code` and `moduleCode` are equal;
  `context` and `message` are diagnostic only.
- The library never logs and returns the same error; the caller decides.
- `Result::value()` (which throws) is not used in `libs/` (static check, §11.5).

**Limitations (accepted)**

- No dynamic text, no cause chain, no file/line (programming errors use
  assertions, which carry file/line).
- `context` is one 32-bit value: it can carry an index but not a full 64-bit
  handle.
- At most 15 module slots × 4095 module-local codes.
- New `ErrorCode` categories are added only when no existing one fits.
- Not ABI-stable before 1.0.

### 6.3 Assertions

- `ARNSF_ASSERT(cond)` is active when `ARNSF_ASSERT_LEVEL ≥ 1`;
  `ARNSF_ASSERT_EXPENSIVE(cond)` when `ARNSF_ASSERT_LEVEL ≥ 2`.
- **Inactive assertions never evaluate the condition.** The condition may
  appear only as an unevaluated operand (e.g. inside `sizeof`) so that it is
  still type-checked; its side effects never occur.
- **Failure sequence:** the installed handler is called with
  `AssertionInfo{expression, file, line}` (expression as a string literal,
  file as a static string, line as `std::uint32_t`). **After the handler
  returns, the library always calls `std::abort()`.** A handler cannot make
  execution continue.
- Handler type: `using AssertionHandler = void (*)(const AssertionInfo&) noexcept;`
  The `noexcept` in the function-pointer type means a potentially-throwing
  function cannot be installed. **ARNSF does not rely on, or support,
  exceptions thrown from assertion handlers.**
- `setAssertionHandler(handler)`: `nullptr` restores the default handler. It
  must be called once at startup before any other ARNSF call; it is not
  synchronized.
- Default handler: writes one line
  `ARNSF assertion failed: <expression> at <file>:<line>` to `stderr` with a
  single unformatted write, does not allocate, and does not use the log sink.
- Handlers must not call ARNSF functions.
- Library code never changes process-wide state (abort behavior, CRT report
  modes, signal handlers). That belongs to hosts and test executables (§10.4).

### 6.4 `noexcept` policy

- `noexcept` is used only on functions with **wide contracts**: no
  preconditions (anything checked by an assertion is a precondition), cannot
  fail, do not allocate. Examples: `isValid(id)`, vector addition, `dot`,
  `tryNormalize`.
- Functions with preconditions are **not** `noexcept`, e.g. `normalize(v)`
  (requires non-zero finite `v`), `inverse(m)` (requires invertible `m`),
  `m(row, col)` (requires indices < 3).
- Destructors, move operations and `swap` are `noexcept` as usual.
- Rationale: marking narrow-contract functions `noexcept` gives negligible
  optimization benefit in a library that never throws, and it closes off
  future contract-checking strategies. `noexcept` then reliably documents
  "always safe to call". Assertion behavior does not depend on `noexcept`,
  because a failed assertion always aborts.

### 6.5 Exceptions and the no-exceptions verification

- Code in `libs/` does not `throw`, `try` or `catch`, and does not call
  `.value()` (on `Result`, `std::optional` or anything else). Standard-library
  functions that throw for ordinary failures (e.g. `at()`) should not be used;
  bounds are asserted instead.
- With exceptions disabled, allocation failure terminates the process. This
  is accepted.
- **CI job `no-exceptions`** (Linux only, two jobs: GCC and Clang, §11.6):
  1. Configure with `ARNSF_DISABLE_EXCEPTIONS=ON`, which compiles every
     `libs/*` target and the smoke executable `tests/smoke/no_exceptions` with
     `-fno-exceptions`. `ARNSF_BUILD_TESTS` is `OFF` in this job, so Catch2 is
     not built.
  2. The smoke executable uses no test framework. It exercises every M0
     public API path (success and failure `Result`s, `HandleTable` allocate /
     release / stale detection, logging at enabled and disabled levels,
     M0 math operations) with plain checks and returns 0 only if all pass.
  3. The job passes only if the build succeeds and the smoke executable exits
     with 0.
- **Static source check** (all platforms, §11.5) forbids `throw`, `try`,
  `catch` and `.value()` in `libs/`.
- **MSVC is not required** to build without exceptions: disabling exceptions
  in the MSVC standard library is not a documented, supported configuration
  [ASSUMPTION A-6]. MSVC builds use `/EHsc`; the no-throw policy is enforced on
  MSVC by the static check.
- Normal unit tests run in exception-enabled configurations on all platforms.

## 7. Logging, configuration, diagnostics

### 7.1 Logging (ADR-012)

- Levels `Trace`, `Debug`, `Info`, `Warn`, `Error`; a global minimum level.
- Sink: `using LogSink = void (*)(LogLevel, std::string_view message, void* user) noexcept;`
  Default sink writes to `stderr`.
- `ARNSF_LOG(level, format, args...)`: if `level` is below the minimum, the
  arguments are **not evaluated**.
- **Allocation contract:** formatting uses `std::format_to_n` into a
  fixed-size buffer on the stack (size is a documented compile-time constant
  chosen in M0). Longer messages are truncated and end with a truncation
  marker. The logging path performs **no heap allocation**; verified by the
  allocation counter on all Tier-1 configurations (M0).
- **Floating-point arguments** (implementation finding, M0): libc++'s
  `std::format` allocates when formatting floating point. ARNSF therefore formats
  floating-point log arguments itself with `std::to_chars` into a stack buffer,
  with `std::format` semantics for `{}`, `{:.N}`, `{:e}`, `{:f}`, `{:g}` and their
  precision forms; other format-spec features (fill, alignment, width, sign) are
  rejected at compile time for floating-point arguments. Fixed notation too long
  for the buffer falls back to the shortest scientific form.
- **Thread-safety contract:** the sink, its user pointer and the minimum level
  are set once at startup and are not synchronized. Logging calls may occur
  concurrently (e.g. separate worlds on separate threads), so **custom sinks
  must be thread-safe**. The default sink emits each message, including its
  newline, with one `std::fwrite` call so that lines from different threads do
  not interleave within a line [ASSUMPTION A-7].
- No logging on hot paths: the library logs at setup, in debug-only paths, and
  when diagnostics are enabled.
- No third-party logging library.

### 7.2 Configuration (ADR-024)

Configuration is plain C++ structs with defaults and
`validate() -> Result<void>`. ARNSF does not parse configuration files.

### 7.3 Diagnostics

- `memoryUsage()` on every container.
- Optional `StepDiagnostics` (Phase 2+): counts, solver residual, finiteness
  check, energy, momentum. Off by default; cost measured.
- Profiling: `ARNSF_ENABLE_PROFILING` is a header-affecting configuration value
  (§11.3). In M0 only the value and its propagation exist; profiling scopes
  and any backend (e.g. Tracy) are out of M0 scope.

## 8. Mathematical and physical conventions, per-module specification

### 8.1 Global conventions (ADR-010)

| Topic | Convention |
|---|---|
| Units | SI everywhere: m, kg, s, N, N·m, Pa, J, rad. No implicit unit conversion. |
| Angles | Radians. Degree helpers only as explicit conversion functions. |
| Coordinate system | Right-handed. **No implied "up" axis**; gravity is a world parameter. |
| Vectors | Column vectors; `v' = M * v`. |
| Matrix storage | Column-major (§8.4). |
| Frames | Notation and composition as defined in §8.2. |
| Rotations | Unit quaternions, Hamilton convention (`i² = j² = k² = ijk = −1`). |
| Euler angles | Never stored. Conversion utilities (post-M0) name their convention explicitly. |
| Rigid transform | Rotation + translation, **no scale** (§8.2). `Matrix4` (post-M0) serves affine/projective needs of adapters. |
| Tolerances | No global epsilon. Approximate comparisons take explicit tolerances; defaults, where they exist, are relative and justified (§8.4). |

### 8.2 Frames, notation, composition

- Frame symbols: `W` = world, `B` = body; other frames are named where used.
- **`X_AB`** (rotation `R_AB`, quaternion `q_AB`, transform `T_AB`)
  **transforms coordinates expressed in frame B into coordinates expressed in
  frame A**: `p_A = T_AB.apply(p_B)`. Equivalently, `X_AB` is the pose of
  frame B relative to frame A.
- `T_AB = (R_AB, t_AB)`, where `t_AB` is the origin of B expressed in A.
  **`apply(p) = R * p + t`**; `rotate(v) = R * v` (directions, no
  translation).
- **Composition:** `T_AC = T_AB * T_BC`, i.e. `R_AC = R_AB · R_BC` and
  `t_AC = R_AB · t_BC + t_AB`. For quaternions `q_AC = q_AB ⊗ q_BC` (Hamilton
  product); for matrices `R_AC = R_AB * R_BC`.
- **Inverse:** `T_BA = inverse(T_AB) = (R_ABᵀ, −R_ABᵀ · t_AB)`.
- **Vector rotation by quaternion:** `v_A = q_AB ⊗ (0, v_B) ⊗ conj(q_AB)`.
- **Body pose is body-to-world:** `T_WB`.
- **Angular velocity is expressed in the world frame**, `ω_W`. Orientation
  integration (Phase 2):
  `q_WB ← normalize(q_WB + (dt/2) · (0, ω_W) ⊗ q_WB)`.
  Where a body-frame quantity is needed (e.g. the implicit gyroscopic step),
  `ω_B = R_WBᵀ · ω_W` is computed and the result converted back. Linear
  velocity is also stored in the world frame. Rationale: constraint Jacobians
  and contact impulses are formulated in the world frame, so world-frame
  velocities avoid per-constraint-row conversions.
- Origin of the body frame (center of mass vs. a user reference point) is a
  **Phase 2 prerequisite** [OPEN, O-11].

### 8.3 Scalar precision (ADR-009, Accepted)

- Math types are templates with `f`/`d` aliases (`Vector3f`, `Vector3d`).
- Simulation state uses `arnsf::core::Real`, fixed to `double` in v0.x.
- `float` storage for specific bulk arrays is an optimization candidate
  evaluated with accuracy and stability measurements in Phase 5/7.
- `Real` is not a build option in v0.x.

### 8.4 `math` module

**M0 subset:** `Vector3<T>`, `Quaternion<T>`, `Matrix3<T>`, `Transform<T>` and
the scalar utilities they need. **Not in M0:** `Vector2`, `Vector4`, `Matrix4`,
Euler-angle conversions (Phase 1, after M0).

Header-only (`arnsf_math` is an INTERFACE target linking `arnsf::core`).
`constexpr` where the standard permits (`std::sqrt` is not `constexpr` before
C++26).

**Construction, aggregate policy, defaults**

| Type | Aggregate? | Construction | Default value |
|---|---|---|---|
| `Vector3<T>` | **Yes.** Public members `x, y, z` in this order | `Vector3d{1.0, 2.0, 3.0}`; `zero()`, `unitX()`, `unitY()`, `unitZ()` | Zero (default member initializers) |
| `Quaternion<T>` | **No.** Has a user-declared default constructor and no positional 4-scalar constructor | `identity()`, `fromXYZW(x, y, z, w)`, `fromWXYZ(w, x, y, z)`, `fromAxisAngle(axis, angle)`, `fromRotationMatrix(m)` | Identity |
| `Matrix3<T>` | **No.** Private column-major storage | `identity()`, `zero()`, `fromColumns(c0, c1, c2)`, `fromRows(r0, r1, r2)`, `diagonal(d)` | Zero |
| `Transform<T>` | **Yes.** Public members `rotation, translation` in this order (different types, so the order is unambiguous) | `Transformd{q, t}`, `identity()` | Identity |

- `Quaternion` members `x, y, z, w` are public. No unit-norm invariant is
  enforced by the type; operations that require a unit quaternion state it as
  a precondition.
- All four types are trivially copyable and standard-layout, with no padding:
  `sizeof(Vector3<T>) == 3·sizeof(T)`, `sizeof(Quaternion<T>) == 4·sizeof(T)`,
  `sizeof(Matrix3<T>) == 9·sizeof(T)` (`static_assert`). `Vector3` is not
  padded to 16 bytes.

**Matrix access**

- `m(row, col)` → `T&` / `const T&`, zero-based; precondition `row, col < 3`
  (asserted).
- `column(i)` and `row(i)` → `Vector3<T>` by value; `setColumn(i, v)`.
- `data()` → pointer to 9 contiguous `T` in column-major order:
  `data()[col * 3 + row] == m(row, col)`.

**Comparison**

- `operator==` on all math types is **exact component-wise equality**
  (representation equality, used by determinism tests). For quaternions it does
  **not** test rotation equality.
- `approxEqual(a, b, absTol, relTol)` per component:
  `|a − b| ≤ max(absTol, relTol · max(|a|, |b|))`.
- **Quaternion rotation equality** accounts for `q` and `−q` describing the
  same rotation:
  - `angularDistance(a, b)` = rotation angle of `conj(a) ⊗ b`, computed as
    `2 · atan2(‖vec(conj(a) ⊗ b)‖, |w(conj(a) ⊗ b)|)`. It is sign-invariant
    and accurate near zero (unlike `2·acos(|dot|)`).
  - `sameRotation(a, b, angleTol)` ⇔ `angularDistance(a, b) ≤ angleTol`
    (radians). Precondition: unit quaternions.
- Quaternions are **not** sign-canonicalized automatically (that would make
  integrated orientations discontinuous).

**Interpolation**

- `slerp(a, b, t)`: preconditions unit `a`, `b` and `0 ≤ t ≤ 1`. **Shortest
  path:** if `dot(a, b) < 0`, `−b` is used, so the interpolated rotation never
  exceeds π. When the angle between the inputs is so small that `sin θ` loses
  precision, it falls back to normalized linear interpolation (threshold is a
  documented constant fixed in M0). `slerp(a, b, 0) == a` exactly;
  `slerp(a, b, 1)` is `sameRotation` with `b`.
- `nlerp(a, b, t)` follows the same shortest-path rule.

**Thresholds (no global epsilon)**

| Function | Rule | Rationale |
|---|---|---|
| `tryNormalize(v)` → `std::optional` | `nullopt` **iff** `v` is zero or has a non-finite component. Implementation scales by the largest absolute component before computing the length, so tiny or huge finite vectors normalize without underflow/overflow. | A vector has no intrinsic scale; any built-in non-zero threshold would be a unit-dependent global epsilon. |
| `tryNormalize(v, minLength)` | Also `nullopt` if `length(v) < minLength`. `minLength` is **absolute**, in `v`'s units, chosen by the caller. | Only the caller knows the physical scale (e.g. a contact normal from a 1 nm separation). |
| `normalize(v)` | Precondition: `v` finite and non-zero (asserted). Not `noexcept`. | Narrow contract (§6.4). |
| `tryInverse(m, maxCondition = 1/√ε_T)` → `std::optional` | `nullopt` if `det(m)` is zero or non-finite, or if the ∞-norm condition number `κ∞ = ‖m‖∞ · ‖m⁻¹‖∞` exceeds `maxCondition`. Default ≈ 6.7·10⁷ (double), ≈ 2.9·10³ (float). | **Relative** criterion: invariant under `m → s·m` (units), unlike a threshold on `det`. The relative error of the inverse is roughly `κ·ε`, so the default keeps about half of the significant digits. |
| `inverse(m)` | Precondition: invertible. Level 1 asserts `det ≠ 0` and finite; level 2 also asserts `κ∞ ≤ 1/√ε_T`. | Narrow contract. |
| `isUnit(q, tol = √ε_T)` | `|‖q‖² − 1| ≤ tol`; used in unit-quaternion preconditions. | Tolerates rounding from chains of products and renormalization while catching unnormalized input. |

**Mandatory convention tests (M0)**

1. `fromAxisAngle(+Z, +π/2)` rotates **+X to +Y** and +Y to −X.
2. Its rotation matrix, written by rows, is `[[0, −1, 0], [1, 0, 0], [0, 0, 1]]`
   (within tolerance), and `data()` lists it column by column.
3. `(T_AB * T_BC).apply(p)` ≈ `T_AB.apply(T_BC.apply(p))`.
4. `inverse(T_AB) * T_AB` ≈ identity.
5. `q ⊗ conj(q)` = identity for unit `q`; `sameRotation(q, −q, 0)` is true.

### 8.5 `geometry` module (staged: Phase 1 and Phase 3, see below)

Single shapes and **pairwise** shape algorithms: shape definitions (sphere,
capsule, box, convex hull, static triangle mesh), local AABBs, support
functions, closest points, GJK distance, EPA/SAT penetration, ray/shape casts
against one shape, mass properties for a given density. Mesh mass properties
use the divergence-theorem formulation for closed meshes; open meshes are
rejected.

**Staging (owner decision D3, 2026-11-21; [ROADMAP.md](ROADMAP.md)).**
General-purpose geometry — primitives for points, directions, lines, rays,
segments, planes and triangles; distances, projections, closest points and
basic intersections — is delivered in Master Roadmap stage 2 (technical
Phase 1). Sphere, box and capsule are stage 2 general primitives
(representation and basic geometric operations); their mass properties (mass,
center of mass, inertia tensor) are delivered in stage 3 (Phase 2); their use
as collision shapes — collision-specific representation and operations — and
bounding volumes, support functions, GJK/EPA/SAT and ray/shape casts are
delivered in stage 4 (Phase 3) (owner decision D5, resolves O-13). Each
primitive type is defined once and reused by later stages. The stage 2
primitive types and their conventions must be specified in this section before
implementation.

### 8.6 `dynamics` module (rigid bodies, Phase 2+)

- State per body: pose `T_WB`, world-frame linear and angular velocity
  (§8.2), inverse mass, inverse principal inertia, force/torque accumulators,
  sleep state, body type (static / kinematic / dynamic).
- **Integration (ADR-020, proposed):** semi-implicit Euler with the
  orientation update of §8.2; implicit gyroscopic step (one Newton iteration)
  as the candidate, verified by the free-rigid-body tests (§10.7).
- **Constraint solver (ADR-020, proposed):** PGS / sequential impulses with
  warm starting. Constraint rows carry warm-start input and output impulses;
  the impulse cache itself is owned by `world` (§5.2). Position-drift
  correction method [OPEN, O-2], decided by Phase 4 benchmarks.
- Joints (Phase 4+), maximal coordinates. Reduced-coordinate articulations are
  a future extension.

### 8.7 `collision` module (Phase 3+)

- Broad-phase: permanent brute-force reference implementation (test oracle) plus
  one production structure chosen by benchmark.
- Pair management and narrow-phase **dispatch**, invoking `geometry`'s pairwise
  algorithms.
- Contact manifolds (up to 4 points per convex pair) with feature ids;
  persistence across frames is **by feature id only**. `collision` never
  stores impulses.
- Scene-level queries over many shapes (raycast, overlap) using the
  broad-phase.
- Continuous collision detection [OPEN, O-5].

### 8.8 `materials` module (Phase 4/5)

Plain data with validation; no solvers.

| Group | Parameters (SI) | Validation |
|---|---|---|
| Bulk | density ρ [kg/m³], Young's modulus E [Pa], Poisson's ratio ν [–], yield stress σ_y [Pa], ultimate stress σ_u [Pa], ultimate strain ε_u [–], hardening modulus H [Pa], damping (ratio or Rayleigh α, β) | ρ > 0, E > 0, −1 < ν < 0.5, 0 < σ_y ≤ σ_u, ε_u > 0, H ≥ 0 |
| Surface | static/dynamic friction μ_s ≥ μ_d ≥ 0, restitution e ∈ [0, 1] | as stated |
| Pair combination | friction: geometric mean (default), min, max, multiply; restitution: max (default), min, mean | configurable per world |

Shipped material values must cite their source.

### 8.9 `deformation` module (node-beam, Phase 5)

Model description (target; parameters and integrator are [OPEN]):

- **Nodes**: mass, position, velocity, accumulated force.
- **Beams**: two node indices, rest length L₀, axial stiffness k, damping c,
  plastic state (current rest length), damage state (intact / yielded /
  broken), thresholds for yield and break.
- **Elastic response**: `F = k·(L − L₀) + c·(dL/dt)` along the beam.
- **Plasticity**: rest-state update when the yield threshold is exceeded;
  optional hardening.
- **Breakage**: beam flagged broken, excluded from force computation, event
  emitted.
- **Bending/torsion** representation [OPEN, O-4].
- **Relationship to continuum parameters [ASSUMPTION A-5]:** `k = E·A / L₀` is
  an approximation for a lattice; calibration against reference results is
  required and documented.
- **Time integration (ADR-019) [OPEN, O-3]:**

  | Option | Stability | Cost per step | Notes |
  |---|---|---|---|
  | Explicit symplectic Euler + substeps | Conditional: dt < 2/ω_max | Cheap, parallel, SoA/SIMD friendly | Stiff beams + light nodes force very small dt |
  | XPBD (compliant constraints) | Stable in practice | Iterative; Gauss–Seidel ordering limits parallelism | Physical interpretation of compliance must be validated |
  | Implicit (backward) Euler | Unconditionally stable for linear problems | Sparse linear solve per step | Numerical damping; needs sparse solvers |

  Phase 5 prototypes at least two options on the same test structures.
- **Collision of deformables**: node-vs-shape first; deformable-vs-deformable
  and self-collision later (Phase 6).

### 8.10 Time stepping

- ARNSF takes `dt` from the host; it does not own a clock.
- Fixed `dt` is strongly recommended; variable `dt` is excluded from
  determinism guarantees.
- Sub-stepping is a world configuration parameter.
- [ASSUMPTION A-4] Required step frequency for structural simulation is
  determined by the Phase 5 stability study.

## 9. Performance strategy

### 9.1 Principles

1. No optimization without a measurement showing the problem; no claim of
   improvement without a before/after measurement on the same machine and
   build.
2. Design for optimizability: contiguous storage, handles instead of pointers,
   no hidden allocation, no virtual dispatch per element.
3. No numeric performance targets until baselines exist; targets are then set
   relative to baselines and to measured host needs.

### 9.2 Memory allocations

- Allocation counting via the test-only counter (§10.6).
- From Phase 2: every step function has a test that, after warm-up steps,
  runs N further steps within the high-water marks and observes **zero**
  allocations (definition §5.1). Growth scenarios are excluded and
  documented.

### 9.3 Memory footprint

- `memoryUsage()` per container; benchmarks report bytes per element (body,
  node, beam) as a tracked metric.
- External tools for investigation: heaptrack / Valgrind massif (Linux),
  Visual Studio diagnostic tools / ETW (Windows), Instruments (macOS).

### 9.4 Cache locality and data layout

- Rigid bodies: AoS with hot/cold split as an initial hypothesis. Node-beam:
  SoA as defined in §4.3.
- Layout changes need benchmarks plus hardware counters.
- Layout is internal behind handles, except explicitly exposed spans (§4.3).

### 9.5 SIMD

- v0.x: no hand-written intrinsics; inspect vectorization reports for hot
  loops.
- Later, each with evidence: restructure data; `std::simd` (C++26) or a
  portable library; intrinsics behind dispatch as a last resort.
- Default builds target the baseline ISA. `ARNSF_ENABLE_NATIVE_ARCH` is for
  local experiments only.

### 9.6 Multithreading

- v0.x: single-threaded; no hidden global mutable state, so separate worlds
  run in parallel safely (given a thread-safe log sink, §7.1).
- Phase 7: host-supplied task interface (ADR-016), serial default.
- Parallel stages must partition work deterministically where determinism is
  promised (§10.9).

### 9.7 CPU utilization

Per-stage timing via profiling scopes (when enabled); benchmark reports
include wall time and, where available, CPU time per thread.

### 9.8 Benchmark metadata and reproducibility

Every recorded benchmark result must include:

| Field | Source |
|---|---|
| Git commit hash and **dirty flag** | Custom context (`benchmark::AddCustomContext`) |
| Compiler id **and version** | Custom context |
| **Build type** and **CMake preset** name | Custom context |
| Compile flags | Custom context |
| CPU model, core count, OS, caches | Google Benchmark built-in context plus custom fields |
| Power plan / frequency governor state | Recorded by the person running the benchmark (not available in CI) |
| Repetitions (≥ 5) with min / median / p95 | `--benchmark_repetitions`; p95 via a custom statistic |
| Scenario parameters and random seed | Benchmark arguments / custom context |

Rules:

- Micro-benchmarks: Google Benchmark (ADR-017), optimized build, assertions off.
- Scenario benchmarks (Phase 4+): in-repo harness emitting JSON with the same
  metadata.
- Comparisons are valid only on the same machine and configuration.
- CI runs benchmarks only as a **smoke test** (they build, run briefly, and the
  JSON contains the custom-context keys). CI timings are never used as
  performance evidence.
- No benchmark result is committed or published without its metadata.

## 10. Testing and scientific reliability

### 10.1 Terminology

| Term | Question | How ARNSF addresses it |
|---|---|---|
| **Numerical correctness (code verification)** | Does the code solve the discretized equations as intended? | Unit tests, analytic solutions, observed convergence order, invariant checks |
| **Model assumptions** | What physics is (and is not) represented? | A "model card" per model: equations, assumptions, validity range, known failure modes |
| **Verification (solution verification)** | Is the numerical error for a given setup small enough? | Step-size and iteration refinement studies; error estimates |
| **Validation** | Do the model's predictions match reality for the intended use? | Comparison with experimental or trusted reference data, with uncertainty, on data **not** used for calibration |

**Calibration ≠ validation.** No model is described as "validated" without a
referenced dataset and a documented comparison.

### 10.2 Test framework

Catch2 v3 (ADR-014, Accepted). Tests run via CTest. Floating-point
comparisons use explicit tolerances (absolute, relative, ULP or angular),
except determinism tests where exact equality is the point. Assertion
termination tests and the no-exceptions smoke test do **not** use the test
framework (§10.4, §6.5).

### 10.3 Test categories

| Category | Location | Content | Runs |
|---|---|---|---|
| Unit | `libs/<m>/tests` | Function-level behavior and edge cases | Every build |
| Property-based | `libs/<m>/tests` | Randomized inputs from the deterministic RNG (§10.5) with fixed seeds | Every build |
| Termination (assertion) | `tests/termination` | One expected abort per executable (§10.4) | Every build |
| No-exceptions smoke | `tests/smoke` | §6.5 | `no-exceptions` jobs |
| Consumer | `tests/consumer` | Separate CMake project using `add_subdirectory` (§11.1) | `consumer` job |
| Header self-containment | generated by CMake (§11.1) | Each public header compiles alone | Every build |
| Static source checks | `tools/` script run as a CTest test and CI step | §11.5 | Every build |
| Integration | `tests/integration` | Cross-module (Phase 3+) | Every build |
| Verification | `tests/verification` | §10.7 (Phase 2+) | Every build (fast subset) + nightly |
| Regression | `tests/regression` | §10.10 (Phase 2+) | Every build |
| Allocation | `libs/<m>/tests`, `tests/integration` | Label `alloc` (§10.6) | Every non-sanitizer build |
| Benchmarks (smoke) | `benchmarks/` | §9.8 | `benchmarks-smoke` job |

### 10.4 Assertion termination tests

- Each test is a **separate small executable** (no test framework) that
  triggers exactly one assertion. It is registered with CTest property
  **`WILL_FAIL TRUE`** and a `TIMEOUT`.
- Required for M0. Because `WILL_FAIL` also passes on unrelated crashes, each
  executable installs a handler that prints a unique marker before returning.
  Each executable also installs a test-support `SIGABRT` observer that exits
  with code 3, so the expected `std::abort()` is an ordinary non-zero exit on
  every platform (CTest does not invert signal terminations). An executable
  whose assertion is inactive at the current level exits with 77, registered
  as `SKIP_RETURN_CODE` (reported as skipped, never as passed).
  Additionally checking that marker through a CTest driver is **permitted**
  and decided during M0 implementation; it is not an M0 acceptance requirement.
- **Level-0 non-evaluation** is tested by an ordinary unit test that counts the
  side effects of the condition and expects `1` when `ARNSF_ASSERT_LEVEL ≥ 1`
  and `0` otherwise. Because the level is a build-wide value (§11.3), the
  Release jobs cover level 0, Checked covers level 1, Debug covers level 2.
- **Windows: no dialogs.** Every test executable (termination tests and unit
  test runners), through shared test-support code — **never** code in
  `libs/` — calls at startup:
  `_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT)`;
  `_CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE)` and the same for
  `_CRT_ERROR`, with `_CrtSetReportFile(..., _CRTDBG_FILE_STDERR)`;
  `SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX)`.
  Backstops: CTest `TIMEOUT` per test and a job-level timeout in CI.

### 10.5 Deterministic random number generation (test support)

- Engine: **`std::mt19937_64`** (output sequence specified by the standard).
  Self-check: the **10000th output of a default-constructed engine is
  `9981545732273789042`**.
- **Uniform `double` in [0, 1):** `(x >> 11) · 2⁻⁵³`, i.e. the high 53 bits of
  one engine output multiplied by `2⁻⁵³`. Ranges `[a, b)` use `a + (b − a)·u`;
  this is reproducible across platforms because FP contraction is disabled
  (§10.9).
- **Uniform integer in [0, n):** rejection sampling: with
  `limit = 2⁶⁴ − (2⁶⁴ mod n)`, draw `x` until `x < limit`, return `x mod n`.
- **Forbidden** for cross-platform-identical inputs: distributions that depend
  on platform-dependent transcendental functions (`log`, `exp`, `sin`, `cos`,
  …), e.g. Box–Muller normals, and all `std::*_distribution` classes (their
  algorithms are implementation-defined).
- **Committed references:** the first **K = 16** values of (a) the raw engine,
  (b) the uniform `double` function, and (c) the uniform integer function for a
  non-power-of-two `n`, each with a fixed seed recorded in the test, are
  committed and must match on every CI job.

### 10.6 Allocation counter (test support, M0)

- Lives in `tests/support/` and is linked **only into test executables**.
- Replaces every replaceable global `operator new` form: scalar and array;
  with and without `std::align_val_t`; with and without `std::nothrow_t`
  (and the matching `operator delete` forms).
- Counts per thread (`thread_local`), through a scoped API: a guard object
  records the allocations performed on the current thread while it is alive.
- Self-tests: `new int` → 1; growing a `std::vector` beyond its capacity → ≥ 1;
  an empty scope → 0; aligned `new` → counted.
- Library code may not call `malloc`-family functions directly (static check,
  §11.5), so the counter sees every allocation made by `libs/`.
- Tests that use the counter carry the CTest label **`alloc`**. The sanitizer
  job excludes them (`ctest -LE alloc`), because replacing `operator new`
  bypasses part of the sanitizer's allocator checks; they run in all other jobs.

### 10.7 Verification test catalogue (Phase 2+)

| Test | Reference | Checks |
|---|---|---|
| Projectile under constant gravity | `x(t) = x₀ + v₀t + ½gt²` | Position/velocity error; convergence order as dt is halved |
| Undamped harmonic oscillator | `x(t) = A cos(ωt + φ)` | Energy bounded (symplectic) vs. growing (explicit Euler) |
| Damped oscillator | Closed form | Decay rate error |
| Torque-free symmetric top | Analytic precession rate | Precession frequency error; angular momentum drift bound |
| Torque-free asymmetric body | Intermediate-axis instability; conserved \|L\| and energy | Drift bounds over long runs |
| Mass properties | Closed-form inertia; parallel-axis theorem | Relative error; `I₁ + I₂ ≥ I₃` |
| Elastic collision of two spheres | Momentum and energy conservation (e = 1) | Momentum to round-off; energy within bound |
| Inelastic collision | Momentum conserved | Energy change within the bound of §10.8 |
| Resting contact / stack | Static equilibrium | Penetration and drift below bounds after settling |
| Pendulum via joint | Small-angle period `2π√(L/g)` | Period error |
| Axial bar (node-beam) | `δ = F·L / (E·A)` | Static deflection error |
| Cantilever (node-beam) | Euler–Bernoulli `δ = F·L³ / (3·E·I)` | Error vs. model resolution |
| Yield and unload | Elastic–perfectly-plastic bar | Residual deformation |

### 10.8 Physical invariants: measured bounds, not universal guarantees

Invariant checks are **measured quantities with scenario-specific bounds.**
Each test states the scenario, the quantity, the bound, and the justification
of the bound (e.g. derived from dt, iteration count or a refined reference
run). The documentation distinguishes what the **physical model** implies from
what the **numerical method** guarantees:

| Quantity | Model says | Method guarantees | Test expectation |
|---|---|---|---|
| Linear momentum, isolated system | Conserved | Conserved up to accumulated round-off **if** every impulse is applied equal-and-opposite (position-correction method must be checked) | Bound growing with step count |
| Angular momentum, isolated system | Conserved | **Not exact**: contact points on the two bodies may differ (penetration/separation); semi-implicit gyroscopic integration | Relative drift bound per scenario |
| Mechanical energy with damping or inelastic contact | Non-increasing | **May increase**: position correction (e.g. Baumgarte), warm starting and restitution thresholds can inject energy | Bound on energy increase; each energy-injecting mechanism documented in the model card |
| Energy, conservative translational motion, symplectic Euler | Conserved | Bounded oscillation | Oscillation bound |
| Energy, free rotation | Conserved | Integrator is not symplectic on SO(3) after renormalization | Drift bound |
| Quaternion norm | — | Renormalized each step | Within `isUnit` tolerance after every step |
| Finite state | — | — | No NaN/Inf, always |
| Mass > 0, inertia SPD | Model data | Validated at creation | Always |
| Penetration at rest | Zero | Bounded by method and tolerances | Below scenario bound |

### 10.9 Determinism (ADR-015)

| Level | Definition | Status |
|---|---|---|
| D1 | **Same simulation, same sequence of API calls, same configuration, same binary, same machine**, single-threaded → bitwise-identical state | **Goal for v0.x** |
| D2 | D1 plus independent of thread count | Design goal for Phase 7 |
| D3 | Bitwise identical across compilers, OSes or CPUs | **Not a goal** |

**How D1 is tested:** the same simulation is run **twice in the same
process** and the state hashes (64-bit hash over the bit patterns of the
state arrays, in dense order, after N steps) are compared for exact equality.
A two-process run on the same machine may be added.

**Why not committed hashes:** CI runners differ in CPU model, and math
libraries may select different implementations of transcendental functions at
runtime depending on the CPU (e.g. FMA/AVX2 variants in glibc's libm). The same
binary can therefore produce different bits on different runners. **Committed
reference data is compared with justified tolerances**, never with hashes that
must match across machines.

Rules supporting D1/D2:

- No `-ffast-math` / `/fp:fast` in any ARNSF build.
- FP contraction disabled explicitly: `-ffp-contract=off` (GCC/Clang); MSVC
  `/fp:precise` [ASSUMPTION A-3: no contraction under the chosen MSVC
  version; verified by an M0 test].
- No iteration over unordered containers in simulation paths; pair lists
  sorted by unique stable ids.
- No dependence on addresses for ordering or hashing.
- Seeded randomness only, provided by the host.

### 10.10 Regression data

- Golden data is small (summary values, short trajectories), stored as text in
  `tests/regression/data`, regenerated only by an explicit script with a reason
  in the commit message.
- Comparisons use tolerances whose justification is recorded next to the data.

## 11. Build system and CI

### 11.1 CMake structure

- Top-level `CMakeLists.txt` defines options and adds `libs/*`, `tests`,
  `benchmarks`, `examples` conditionally.
- `arnsf_add_module(<name> ...)` creates the target and its `arnsf::<name>`
  alias, include directories (PUBLIC `include/`, PRIVATE `src/`), warning
  flags, and **one generated translation unit per public header** for the
  header self-containment check. This is the **only** implementation of that
  check.
- `arnsf_core` is a static library; `arnsf_math` is an INTERFACE (header-only)
  library linking `arnsf::core`.
- **Consumption in M0:** `add_subdirectory` is supported and tested by
  `tests/consumer`, a separate CMake project that adds ARNSF as a
  subdirectory and links `arnsf::core` and `arnsf::math`. `FetchContent` works
  through the same mechanism but is not separately tested in M0.
- **Install/export and packaging** (`find_package(arnsf CONFIG)`, package
  config files, CPack) are **not part of M0**. Target definitions must not
  prevent them later (use `BUILD_INTERFACE`/`INSTALL_INTERFACE` for include
  directories).
- Libraries are **static only** in v0.x (ADR-018).

### 11.2 Options

| Option | Default | Purpose |
|---|---|---|
| `ARNSF_BUILD_TESTS` | ON if top-level project | Unit, property, termination and other in-tree tests (the consumer project is built separately by the `consumer` job) |
| `ARNSF_BUILD_BENCHMARKS` | OFF | Benchmarks. Only when ON is Google Benchmark searched for or fetched; only `benchmarks/` targets link it; OFF never affects building or using the libraries or the ordinary tests (ADR-017) |
| `ARNSF_BUILD_EXAMPLES` | ON if top-level project | Headless examples (none in M0) |
| `ARNSF_ASSERT_LEVEL` | empty → per-configuration default (§11.3) | 0 = off, 1 = cheap checks, 2 = + expensive checks |
| `ARNSF_ENABLE_PROFILING` | OFF | Header-affecting profiling switch (§11.3) |
| `ARNSF_WARNINGS_AS_ERRORS` | OFF locally, ON in CI | |
| `ARNSF_SANITIZERS` | empty | e.g. `address;undefined` |
| `ARNSF_ENABLE_NATIVE_ARCH` | OFF | Local experiments only |
| `ARNSF_DISABLE_EXCEPTIONS` | OFF | GCC/Clang only; builds `libs/*` and the smoke test with `-fno-exceptions` (§6.5) |
| `ARNSF_PRESET_NAME` | empty (presets set `${presetName}`) | Informational only: recorded in benchmark metadata (§9.8); has no effect on the build |

### 11.3 Configuration propagation and ODR safety

- **Header-affecting configuration values** — `ARNSF_ASSERT_LEVEL`,
  `ARNSF_ENABLE_PROFILING`, and any future value that changes inline code in
  public headers — are set **only by ARNSF's CMake**, as **PUBLIC compile
  definitions of `arnsf_core`**. Every ARNSF target links `arnsf::core`
  (INTERFACE targets via INTERFACE linkage), so every consumer translation unit
  that links any ARNSF target receives identical values. Consumers must not
  define these macros themselves.
- `<arnsf/core/config.hpp>`, included directly or indirectly by every public
  header, emits `#error` if `ARNSF_ASSERT_LEVEL` is undefined (a consumer
  bypassed the CMake targets) or outside 0–2.
- **Multi-config generators** (Visual Studio, Ninja Multi-Config): if the
  `ARNSF_ASSERT_LEVEL` cache variable is empty (default), the definition's value
  is the generator expression **`$<IF:$<CONFIG:Debug>,2,0>`**, evaluated per
  configuration. If it is set explicitly (0, 1 or 2), it applies to all
  configurations; the Checked preset sets 1. `ARNSF_ENABLE_PROFILING` is a plain
  ON/OFF value for all configurations.
- **Mismatch detection** between ARNSF objects and consumer objects:
  - **MSVC:** `config.hpp` contains `#pragma detect_mismatch("arnsf_assert_level", "<n>")`
    and `#pragma detect_mismatch("arnsf_profiling", "<0|1>")`; the linker reports
    `LNK2038` when objects disagree.
  - **GCC/Clang (also usable on MSVC):** a **link-time check symbol.**
    `arnsf_core` defines exactly one function whose name encodes the
    configuration (e.g. a name containing `a2_p0`). `config.hpp` ODR-uses that
    name from every translation unit in a way that survives optimization. A
    translation unit compiled with a different configuration references a
    different, undefined symbol, so linking fails with an error that names the
    configuration. The exact mechanism is finalized during M0.
  - **Acceptance:** a deliberately mismatched consumer fails to link (an
    expected-failure build test in M0).
  - **Rejected alternative:** an inline namespace per configuration. It avoids
    the ODR violation by giving each configuration distinct mangled names, but
    it silently allows mixed configurations in one program, which is exactly
    what must be detected.
  - **Limitation:** detection covers translation units that include ARNSF
    headers and link `arnsf::core`. Copying ARNSF headers into another build
    without its targets is unsupported.

### 11.4 Build configurations

| Configuration | Optimization | Assert level | Use |
|---|---|---|---|
| Debug | `-O0 -g` / `/Od /Zi` | 2 (default) | Development |
| Checked (preset: Release + `ARNSF_ASSERT_LEVEL=1`) | `-O2` | 1 | Long scenarios with contract checks at usable speed |
| RelWithDebInfo | `-O2 -g` | 0 (default) | Profiling, benchmarks |
| Release | `-O2` (or `-O3` if measured beneficial) | 0 (default) | Distribution |
| ASan/UBSan preset | `-O1 -g` | 2 | CI |
| No-exceptions preset | Release + `ARNSF_DISABLE_EXCEPTIONS=ON`, `ARNSF_BUILD_TESTS=OFF` | 0 | CI (§6.5) |

Presets in `CMakePresets.json` use Ninja on all platforms; a Visual Studio
(multi-config) preset exists on Windows to exercise §11.3.

### 11.5 Warnings and static checks

- GCC/Clang: `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
  -Wnon-virtual-dtor -Wold-style-cast -Woverloaded-virtual -Wnull-dereference
  -Wdouble-promotion -Wimplicit-fallthrough`.
- MSVC: `/W4 /permissive- /Zc:__cplusplus /utf-8 /EHsc`.
- clang-format check and clang-tidy (curated bugprone, performance, modernize
  subsets) in CI.
- **Static source checks** (a script in `tools/`, created in M0, run as a CTest
  test and as a CI step, on all platforms):
  1. **Forbidden constructs in `libs/`:** `throw`, `try`, `catch`, `.value()`,
     `malloc`, `calloc`, `realloc`, `free(`.
  2. **Include rules:** for each module, every `#include <arnsf/<x>/...>` must
     name the module itself or a module it is allowed to depend on
     (ARCHITECTURE §3). In M0: `core` includes only the standard library and
     `core`; `math` includes only the standard library, `core` and `math`.
     Together with the CMake target graph, this detects dependency cycles.
  3. Exceptions to a rule require an inline marker
     `// arnsf-check: allow <rule> — <reason>`, reviewed in the pull request.

### 11.6 Continuous integration (GitHub Actions, ADR-025)

All jobs below are **required** for merging. Runner images are pinned to
explicit versions (not `*-latest`); compiler versions are printed in each job
log and the minimums are recorded in the README (A-1).

| Job | OS | Compiler / standard library | Configurations | Generator | Purpose |
|---|---|---|---|---|---|
| `windows-msvc` | Windows x64 | MSVC | Debug, Release | Visual Studio (multi-config) | Tier 1; exercises §11.3 defaults |
| `linux-gcc` | Linux x64 | GCC / libstdc++ | Debug, Release, Checked | Ninja | Tier 1 |
| `linux-clang` | Linux x64 | Clang / libstdc++ | Debug, Release | Ninja | Tier 1 |
| `linux-clang-libcxx` | Linux x64 | **Clang / libc++** | Debug, Release | Ninja | Tier 1 (required, owner decision) |
| `sanitizers` | Linux x64 | Clang / libstdc++ | ASan+UBSan preset | Ninja | `-fno-sanitize-recover=all`; `ctest -LE alloc` |
| `no-exceptions-gcc` | Linux x64 | GCC / libstdc++ | No-exceptions preset | Ninja | §6.5 |
| `no-exceptions-clang` | Linux x64 | Clang / libstdc++ | No-exceptions preset | Ninja | §6.5 |
| `consumer` | Linux x64 and Windows x64 | GCC; MSVC | Debug | Ninja; Visual Studio | `tests/consumer` via `add_subdirectory`; ARNSF source placed in a **path containing a space**; includes the expected-failure mismatch build (§11.3) |
| `static-checks` | Linux x64 | — | — | — | clang-format, clang-tidy, static source checks (§11.5) |
| `benchmarks-smoke` | Linux x64 | GCC / libstdc++ | RelWithDebInfo | Ninja | Build and briefly run benchmarks; verify JSON custom-context keys (§9.8) |

- Third-party GitHub Actions: only first-party `actions/*` initially, pinned by
  full commit SHA (DEPENDENCIES §2.4).
- Toolchain selection uses the standard `CC`/`CXX` environment variables; the
  libc++ jobs add `-stdlib=libc++` through `CXXFLAGS` and `LDFLAGS`, so ARNSF
  and its fetched test dependencies are built against the same standard library.
- Workflow: `.github/workflows/ci.yml`.
- Tier-2 jobs (macOS arm64, Linux arm64) may be added as non-blocking jobs; they
  are not M0 acceptance criteria.

## 12. Cross-platform considerations

| Tier | Platforms | Meaning |
|---|---|---|
| 1 | Windows x64 (MSVC); Linux x64 (GCC + libstdc++, Clang + libstdc++, **Clang + libc++**) | Required CI jobs (§11.6), every merge |
| 2 | macOS arm64 (AppleClang), Linux arm64 | CI-built when added, non-blocking; may lag on C++23 library features |
| 3 | Others (clang-cl, MinGW, WebAssembly) | Best effort |

- No OS APIs in `libs/` except behind `core` platform macros; the library
  needs no filesystem, networking or windowing.
- Assumes IEEE-754 `float`/`double`, 8-bit bytes, 32/64-bit two's-complement
  integers (`static_assert`s in `core`).
- Paths with spaces must work in all scripts and CMake code (tested by the
  `consumer` job).

## 13. Dependency management

Summary — details and licensing in [DEPENDENCIES.md](DEPENDENCIES.md):

- Library targets have zero third-party runtime dependencies (ADR-013).
- Development dependencies (Catch2, Google Benchmark) are acquired via
  `find_package` first, falling back to `FetchContent` pinned to an exact
  release with a hash (ADR-023), and only when the option that needs them is
  ON (`ARNSF_BUILD_TESTS`, `ARNSF_BUILD_BENCHMARKS`). Neither is linked by
  `libs/*` or visible in public headers (ADR-013, ADR-017).
- CI actions are pinned by commit SHA (DEPENDENCIES §2.4).

## 14. Assumptions and open items

| Id | Item | Type | Resolved by |
|---|---|---|---|
| A-1 | Minimum compiler versions | **RESOLVED** — GCC 14.2.0, Clang 19.1.1 (libstdc++ 14 and libc++ 19), MSVC 19.51/19.52; recorded in README (CI run 2026-11-21) | — |
| A-2 | `std::expected` and `std::format_to_n` work on all Tier-1 toolchains incl. libc++ | **RESOLVED** with two findings: Clang needs version 19+ for `std::expected` from libstdc++ 14; libc++ `std::format` allocates for floating point, handled per §7.1 | — |
| A-3 | MSVC does not contract FP operations under `/fp:precise` | **RESOLVED** — FP-contraction test passes on MSVC 19.51 and 19.52 (and GCC/Clang with `-ffp-contract=off`) | — |
| A-4 | Required step frequency for structural simulation | ASSUMPTION | Phase 5 stability study |
| A-5 | `k = E·A/L₀` adequate as a starting point for beam stiffness | ASSUMPTION | Phase 5 calibration tests |
| A-6 | Disabling exceptions in the MSVC standard library is not a supported configuration (reason MSVC is excluded from the no-exceptions job) | ASSUMPTION | If wrong, nothing breaks; MSVC job may be added later |
| A-7 | One `std::fwrite` per log line keeps lines from interleaving on Tier-1 C runtimes | **RESOLVED** — `arnsf_log_concurrency` passes on all Tier-1 jobs | — |
| O-1 | `float` storage for specific bulk arrays (ADR-009 accepted `double` for simulation state in v0.x) | OPEN | Phase 5/7 measurements |
| O-2 | Position-correction method for rigid constraints | OPEN | Phase 4 benchmarks |
| O-3 | Node-beam integrator (ADR-019) | OPEN | Phase 5 prototype |
| O-4 | Bending/torsion representation in node-beam model | OPEN | Phase 5 |
| O-5 | Continuous collision detection approach | OPEN | Phase 4+ |
| O-6 | Allocator customization interface | OPEN | Host request |
| O-7 | Location of vehicle-specific models (ADR-021) | OPEN | Owner |
| O-8 | Project license (ADR-022) | **RESOLVED** — Apache-2.0 | — |
| O-9 | Hosting / CI provider | **RESOLVED** — GitHub Actions (ADR-025) | — |
| O-10 | Copyright holder line for source headers / `NOTICE`; whether to add a CLA or DCO later (none for now) | OPEN — **not an M0 prerequisite** | Owner |
| O-11 | Origin of the body frame (center of mass vs. user reference point) | OPEN | Phase 2 prerequisite |
| O-12 | Audit notes not yet incorporated: convergence-order tests must avoid integrators that are exact for the reference solution; exact large-angle pendulum reference; "numerical stability" as its own category in §10.1; ω_max estimate and XPBD wording in §8.9; calibration-vs-verification separation for the axial bar; plasticity strain definition; rigid–deformable coupling risks; D2 chunking in the task interface (ADR-016); CCD for vehicles; float/GPU implications of ADR-009; scaling-benchmark methodology | OPEN | Before the phase each note concerns (Phase 2–7) |
| O-13 | Stage of solid primitive shapes (sphere, box, capsule) and of shape mass properties | **RESOLVED** — owner decision D5 (ROADMAP.md): primitives in stage 2, mass properties in stage 3, collision-shape use in stage 4; types defined once | — |
| O-14 | Whether verified CI build artifacts are appropriate at Master stage 1 | **RESOLVED** — owner decision D4 (ROADMAP.md): not required at stage 1; may be revisited on concrete need; releases/packaging/installation stay in stage 9 | — |
