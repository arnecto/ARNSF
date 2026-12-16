# ARNSF Technical Specification

Version 0.2 (post-audit) — 2026-11-21; ADR statuses updated 2026-11-21 and 2026-11-22 (G-7, ADR-029). Status: **specification draft.** The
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

**Stage 2 scope [ADR-035].** Stage 2 includes `Vector2` and `Vector4` as
aggregates following the `Vector3` design rules; `Matrix4` as a general
column-major 4×4 matrix with `tryInverse` and affine helpers; and Euler-angle
conversions through one generic algorithm covering all 12 axis sequences, each
explicitly identified as intrinsic or extrinsic. Only this scope is decided.
The detailed specification of these types and conversions is drafted in
§8.4.1–§8.4.7 (task T2). The owner approved `Vector2`, `Vector4`, the Euler
angles and `Matrix4` without inversion on 2026-12-11, and the inversion on 2026-12-12.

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
| `tryInverse(m, maxCondition = 1/√ε_T)` → `std::optional` | `Matrix3`. `nullopt` if the computed `det(m)` is not a normal number (zero, subnormal, `±∞`, NaN), if an element of the computed inverse is `±∞` or NaN, or unless the computed `κ∞ = ‖m‖∞ · ‖m⁻¹‖∞` is `≤ maxCondition` (a norm or product that overflows gives `±∞` or NaN there). Default ≈ 6.7·10⁷ (double), ≈ 2.9·10³ (float). | The condition limit is **relative** (units), unlike a chosen threshold on `det`. The determinant test is not scale invariant: see the note below. |
| `inverse(m)` | `Matrix3`. Precondition: `tryInverse(m)` accepts `m`. Level 1 asserts that the computed `det(m)` is a normal number; level 2 also asserts that the computed inverse is finite and `κ∞ ≤ 1/√ε_T`. | Narrow contract. |
| `isUnit(q, tol = √ε_T)` | `|‖q‖² − 1| ≤ tol`; used in unit-quaternion preconditions. | Tolerates rounding from chains of products and renormalization while catching unnormalized input. |

**`Matrix3` inversion: rejections and limits** (owner, 2026-12-12; replaces the
earlier rule "`det` is zero or non-finite, or `κ∞` exceeds `maxCondition`")

- Rounding into the subnormal range adds an absolute error of up to half the
  smallest subnormal, so near the bottom of that range the computed `det` can be
  wrong in magnitude and sign while the matrix is well conditioned. The whole
  subnormal range is rejected, for simplicity. A consequence: a
  well-conditioned matrix whose determinant falls below the normal range is
  rejected too (for `s·I`, about `s < 2.3·10⁻¹³` for `float` and
  `s < 2.8·10⁻¹⁰³` for `double`).
- The inverse is tested for finiteness before its norm is taken: an overflow in
  a cofactor can give a NaN element although `m` and `det` are finite.
- `maxCondition` is not validated. With `maxCondition = +∞` an infinite `κ∞` is
  accepted, but a non-finite inverse never is.
- **Open limitation.** The tests apply to computed values. They do not establish
  that `m` is nonsingular or that the exact `κ∞` is within the limit: a `float`
  matrix with three equal columns `(1, 0.1f, 0.3f)` can be accepted when the
  compiler fuses a product in the cross products. Whether the limit should
  promise anything about the exact condition number is undecided.
- Accuracy is **UNVERIFIED** (ADR-035).

**Mandatory convention tests (M0)**

1. `fromAxisAngle(+Z, +π/2)` rotates **+X to +Y** and +Y to −X.
2. Its rotation matrix, written by rows, is `[[0, −1, 0], [1, 0, 0], [0, 0, 1]]`
   (within tolerance), and `data()` lists it column by column.
3. `(T_AB * T_BC).apply(p)` ≈ `T_AB.apply(T_BC.apply(p))`.
4. `inverse(T_AB) * T_AB` ≈ identity.
5. `q ⊗ conj(q)` = identity for unit `q`; `sameRotation(q, −q, 0)` is true.

#### 8.4.1 Stage 2 additions: status and common rules

> **Status: APPROVED AND IMPLEMENTED (task T2); accuracy UNVERIFIED.** `Vector2`, `Vector4`, the Euler
> angles and `Matrix4` without inversion were approved by the owner on
> 2026-12-11 (the first three are implemented and pass CI); the inversion
> (`tryInverse`, `inverse`, `tryAffineInverse`) was approved on 2026-12-12. ADR-035 decides the scope. The decisions MC-1 … MC-7
> are made (§8.4.7): MC-3 by ADR-036, the others by the owner on 2026-12-09.
> Those decisions did not by themselves approve any part.
>
> The owner also approved on 2026-12-09 the five **Option B** decisions OB-1 …
> OB-5 (residual nonsingularity certificate for `Matrix4` inversion, §8.4.4,
> §8.4.7). On 2026-12-11 the owner accepted [ADR-037](DECISIONS.md), which
> amends OB-3 and OB-4, supersedes D2 and replaces OB-5 for the inversion part
> by acceptance criteria (ADR-037 item 9).
>
> **Part approval (owner, 2026-12-11).** The owner approved, as separable parts
> under ADR-037 item 10, `Vector2` (§8.4.2), `Vector4` (§8.4.3) and the Euler
> angles (§8.4.5, §8.4.6). Their implementation is authorized as a result;
> it is not done. The Euler sections had one independent Opus review round on
> 2026-12-11 after the approval (the findings were applied and not re-reviewed);
> `Vector2` and `Vector4` had no independent review.
>
> **Part approval, `Matrix4` part 1 (owner, 2026-12-11).** `Matrix4` without
> inversion (§8.4.4 storage, algebra and determinant; the affine helpers except
> `tryAffineInverse`; the header-wide compile-time checks; the matching §8.4.7
> rows) was approved after one independent Opus review round (0 BLOCKER, 1
> MAJOR, 5 MINOR; hand derivation only). The findings were applied to the text
> and **not re-reviewed**. Implementation is authorized as a result; it is not
> done.
>
> **Part approval, inversion (owner, 2026-12-12).** `tryInverse`, `inverse` and
> `tryAffineInverse` (§8.4.4, with the matching §8.4.7 rows) were approved after
> two independent Opus review rounds (Round 1: 0 BLOCKER, 2 MAJOR, 5 MINOR;
> Round 2: 0 BLOCKER, 0 MAJOR, 2 MINOR; hand derivation only). The two Round 2
> fixes were **not re-reviewed**. The approval does not authorize implementation,
> which needs a separate owner authorization. The inversion part is accepted when
> its tests pass on the CI toolchains with contraction effective and off.
>
> **Acceptance, inversion (owner, 2026-12-12).** Implemented in commit
> `c1f6885`; CI run `48979356799` passed, including the contraction-effective
> tests (on MSVC in optimized configurations only). The owner accepted the part.
> Accuracy stays UNVERIFIED; AArch64 is not covered.

| Header | Contents |
|---|---|
| `<arnsf/math/vector2.hpp>` | `Vector2<T>`, `Vector2f`, `Vector2d` and their functions |
| `<arnsf/math/vector4.hpp>` | `Vector4<T>`, `Vector4f`, `Vector4d` and their functions |
| `<arnsf/math/matrix4.hpp>` | `Matrix4<T>`, `Matrix4f`, `Matrix4d` and their functions |
| `<arnsf/math/euler.hpp>` | `EulerOrder`, `EulerAngles<T>`, conversions |

Rules for everything below:

- Namespace `arnsf::math`; templates constrained by `std::floating_point`;
  tested for `float` and `double`. Header-only.
- `[[nodiscard]]` on pure functions; `noexcept` per §6.4 (wide contracts only);
  `constexpr` where the standard permits. Functions using `std::sqrt`,
  `std::sin`, `std::atan2`, `std::ilogb` or `std::scalbn` are not `constexpr`.
- Arithmetic is IEEE arithmetic of `T`, evaluated in the order written in this
  section or, where none is written, in the order of the corresponding
  `Vector3` / `Matrix3` function. NaN and infinity propagate; no input is
  checked unless a contract says so.
- Floating-point flags and determinism are those of §10.9. As header-only code,
  these functions are compiled with the including translation unit's flags.
- **No numerical error bound is stated for any operation of §8.4.2–§8.4.6.
  Accuracy is UNVERIFIED**, except where a result is stated to be exact and
  except the residual check of `Matrix4` inversion (§8.4.4), which is a tested
  property about nonsingularity, not about accuracy (ADR-037 item 7).
  Test tolerances are justified checks, not guarantees.
- `Vector3`, `Quaternion`, `Matrix3`, `Transform` and the scalar utilities are
  not changed.

#### 8.4.2 `Vector2<T>`

Aggregate with public members `x, y` in this order, both defaulting to zero.
Trivially copyable, standard-layout, `sizeof == 2·sizeof(T)` (`static_assert`).
Construction: aggregate initialization (`Vector2d{1.0, 2.0}`), `zero()`,
`unitX()`, `unitY()`. Component access is through the members only; there is no
`operator[]`.

| Operation | Result and meaning | Notes |
|---|---|---|
| `a + b`, `a - b`, `-v` | `Vector2`, component-wise | `noexcept` |
| `v * s`, `s * v`, `v / s` | `Vector2`, component-wise by scalar `s` | `noexcept`; division by zero yields infinities or NaN (IEEE) |
| `+=`, `-=`, `*=`, `/=` | `Vector2&`, same as the binary forms | `noexcept` |
| `a == b` | Exact component-wise IEEE equality | `−0 == +0`; NaN is unequal to everything |
| `dot(a, b)` | `a.x·b.x + a.y·b.y` | May overflow or underflow |
| `cross(a, b)` | Scalar `T`: `a.x·b.y − a.y·b.x`, the z component of the 3D cross product; positive when `b` is counter-clockwise from `a`. There is no separate `perpDot` **[MC-1, approved 2026-12-09]** | May cancel for nearly parallel inputs; the sign is not certified |
| `lengthSquared(v)` | `dot(v, v)` | |
| `length(v)` | `std::sqrt(lengthSquared(v))` | Overflows or underflows for extreme components, as `Vector3` |
| `isFinite(v)` | All components finite | |
| `approxEqual(a, b, absTol, relTol)` | Scalar `approxEqual` on every component | |
| `tryNormalize(v)` | `std::optional<Vector2>`; `nullopt` iff `v` is zero (either sign) or has a non-finite component | Divides by the largest absolute component before taking the length |
| `tryNormalize(v, minLength)` | Also `nullopt` if the length is `< minLength` (absolute, units of `v`; a length equal to `minLength` succeeds) | `minLength ≤ 0` or NaN adds no restriction |
| `normalize(v)` | Unit vector | Precondition (`ARNSF_ASSERT`): `v` finite and non-zero. Not `noexcept`. With assertions disabled, a zero input yields NaN |

#### 8.4.3 `Vector4<T>`

Aggregate with public members `x, y, z, w` in this order, **all defaulting to
zero** (including `w`; this differs from `Quaternion`). Trivially copyable,
standard-layout, `sizeof == 4·sizeof(T)`, no 16-byte alignment. Construction:
aggregate initialization, `zero()`, `unitX()`, `unitY()`, `unitZ()`, `unitW()`.

The operations are exactly those of §8.4.2 applied to four components, with the
same contracts, except that there is **no cross product**.
`dot(a, b) = a.x·b.x + a.y·b.y + a.z·b.z + a.w·b.w`, summed left to right.
`length`, `lengthSquared` and normalization are Euclidean over all four
components; `w` has no homogeneous meaning in them.

There are no conversions, implicit or explicit, between `Vector2`, `Vector3`
and `Vector4`, and no swizzles **[MC-2, approved 2026-12-09]**. Callers
construct the destination vector from components, so a homogeneous `w` is
visible at the call site (`Vector4d{v.x, v.y, v.z, 1.0}`).
Not included for either vector type: component-wise vector products, `min`,
`max`, `abs`, interpolation.

#### 8.4.4 `Matrix4<T>`

**Storage and mathematics are separate statements.**

- *Mathematical convention:* column vectors, `v' = M · v`. In `A · B`, `B` is
  applied first. An affine matrix holds its translation in the last **column**:
  `m(0,3), m(1,3), m(2,3)`.
- *Storage:* column-major. `data()` points to 16 contiguous `T` with
  `data()[col*4 + row] == m(row, col)`; the translation is therefore
  `data()[12..14]`.

Not an aggregate; private storage; default-constructed value is the zero
matrix. Trivially copyable, standard-layout, `sizeof == 16·sizeof(T)`
(`static_assert`).

| Operation | Meaning | Notes |
|---|---|---|
| `zero()`, `identity()` | | `noexcept`, `constexpr` |
| `diagonal(Vector4 d)` | Diagonal matrix | |
| `fromColumns(c0, c1, c2, c3)`, `fromRows(r0, r1, r2, r3)` | From `Vector4` columns / rows | |
| `m(row, col)` (const and mutable) | Element reference | Precondition (`ARNSF_ASSERT`): `row, col < 4` |
| `column(i)`, `row(i)`, `setColumn(i, v)` | `Vector4` by value / assignment | Precondition (`ARNSF_ASSERT`, level 1, as for `Matrix3`): `i < 4` |
| `data()` (const and mutable) | See above | `noexcept` |
| `a == b`, `isFinite(m)`, `approxEqual(a, b, absTol, relTol)` | As for `Matrix3` | Element-wise |
| `m * v` | `Vector4`: row `r` is `((m(r,0)·x + m(r,1)·y) + m(r,2)·z) + m(r,3)·w` | `noexcept` |
| `a * b` | Column `j` is `a * b.column(j)` | `noexcept` |
| `a + b`, `a - b`, `m * s`, `s * m` | Element-wise | `noexcept` |
| `transpose(m)` | `transpose(m)(r, c) == m(c, r)` | Exact |
| `determinant(m)` | See below | `noexcept` |

There is no `v * m`, no `m * Vector3`, no unary minus, compound assignment or
division, matching `Matrix3`.

**Determinant.** With `aRC = m(R, C)` (for example `a12 = m(1, 2)`):

```
s0 = a00·a11 − a10·a01    c0 = a20·a31 − a30·a21
s1 = a00·a12 − a10·a02    c1 = a20·a32 − a30·a22
s2 = a00·a13 − a10·a03    c2 = a20·a33 − a30·a23
s3 = a01·a12 − a11·a02    c3 = a21·a32 − a31·a22
s4 = a01·a13 − a11·a03    c4 = a21·a33 − a31·a23
s5 = a02·a13 − a12·a03    c5 = a22·a33 − a32·a23
det = (((((s0·c5 − s1·c4) + s2·c3) + s3·c2) − s4·c1) + s5·c0)
```

Each minor is two products followed by one subtraction. `determinant` evaluates
this on the elements as given. Each arithmetic operation rounds once to `T`: no
`std::fma`, no reassociation and no compensated or error-free evaluation in the
source (as header-only code this does not bind a consumer's compiler flags,
§8.4.1). It may overflow or underflow: it scales as `s⁴` under `m → s·m`, so,
for example, a `float` matrix with entries near `1e-12` has a computed
determinant of zero. For **finite** input the result can also be `±∞`, `0` or
NaN although the exact determinant is representable: an unbalanced matrix such as
`diag(1e20, 1e20, 1e-30, 1e-30)` in `float` has the exact determinant `1e-20`,
but `s0 = ∞` and `c5 = 0`, so `s0·c5` is NaN and the result is NaN. No accuracy,
sign or finiteness guarantee is given (UNVERIFIED, ADR-035).

**`tryInverse(m, maxCondition = 1/√ε_T)` → `std::optional<Matrix4>`**, `noexcept`.
Method: cofactor / adjugate on a power-of-two scaled copy `B` of `m`
**[MC-3; [ADR-036](DECISIONS.md#adr-036--matrix4-inversion-method-mc-3-cofactor--adjugate)]**.

*Parameter validity (owner decision on `maxCondition`).* `maxCondition` is valid
only if it is finite and strictly positive. For NaN, `±∞`, `±0` and negative
values the result is `nullopt`, whatever `m` is. Every finite positive value is
valid; the default `1/√ε_T` is not an upper limit. Validity is a rule about the
argument only: it implies **no guarantee** about invertibility or accuracy, and
it does **not** mean that a matrix is accepted: the internal guard of the
residual certificate (below) may impose a stricter acceptance limit
(`1/(16·ε_T)`, `2¹⁹` for `float`, `2⁴⁸` for `double`) without changing which
`maxCondition` values are valid arguments.

*Operation order.* The owner approved (2026-12-09) the sequence of the
[Stages 1–2 analysis record](analysis/matrix4/CLOSURE_STAGES_1_2.md), §2, as the
operation order of this procedure. It is written out here and, as ADR-036
requires, becomes normative when T2 is approved. It fixes **what is computed**;
it establishes **no accuracy guarantee**. Each arithmetic operation rounds once
to `T`: no fused multiply-add, reassociation or reciprocal substitution. This
describes the source-level procedure; as header-only code it does not ensure
that behaviour under a consumer's compiler flags (§8.4.1). This is model **M1**
of the residual-certificate analysis (reference evaluation order).

**The sixteen steps below are the reference sequence of the closure record,
retained unchanged and not renumbered, as historical material.** They are not
the complete procedure: Option B adds an exponent check and a residual
certificate. The complete sequence is given under *Residual certificate
(Option B)* below. It is normative since the approval of 2026-12-12; the text
below still calls it the *draft sequence*, which is now only its name.

1. Return `nullopt` unless `maxCondition` is finite and `> 0`.
2. Return `nullopt` if `m` has a non-finite element or is the zero matrix.
3. `e = ilogb(max |m(r,c)|)`.
4. `B = scalbn(m, −e)`, element by element. The largest element of `B` has
   magnitude in `[1, 2)`; small elements may be rounded or become zero.
5. Compute the twelve minors of `B`, once, with `bRC = B(R,C)`:

   ```
   s0 = b00·b11 − b10·b01      c0 = b20·b31 − b30·b21
   s1 = b00·b12 − b10·b02      c1 = b20·b32 − b30·b22
   s2 = b00·b13 − b10·b03      c2 = b20·b33 − b30·b23
   s3 = b01·b12 − b11·b02      c3 = b21·b32 − b31·b22
   s4 = b01·b13 − b11·b03      c4 = b21·b33 − b31·b23
   s5 = b02·b13 − b12·b03      c5 = b22·b33 − b32·b23
   ```

6. Compute the determinant from those minors:

   ```
   d = (((((s0·c5 − s1·c4) + s2·c3) + s3·c2) − s4·c1) + s5·c0)
   ```

7. Return `nullopt` if `d == 0`.
8. Compute the sixteen adjugate numerators `adj(i,j)`, listed below by `ij`
   (row `i`, column `j`). Form the three products, negate the first if it is
   marked `−`, then add left to right (a later term marked `−` is subtracted).

   ```
   00  +b11·c5 −b12·c4 +b13·c3      01  −b01·c5 +b02·c4 −b03·c3
   02  +b31·s5 −b32·s4 +b33·s3      03  −b21·s5 +b22·s4 −b23·s3
   10  −b10·c5 +b12·c2 −b13·c1      11  +b00·c5 −b02·c2 +b03·c1
   12  −b30·s5 +b32·s2 −b33·s1      13  +b20·s5 −b22·s2 +b23·s1
   20  +b10·c4 −b11·c2 +b13·c0      21  −b00·c4 +b01·c2 −b03·c0
   22  +b30·s4 −b31·s2 +b33·s0      23  −b20·s4 +b21·s2 −b23·s0
   30  −b10·c3 +b11·c1 −b12·c0      31  +b00·c3 −b01·c1 +b02·c0
   32  −b30·s3 +b31·s1 −b32·s0      33  +b20·s3 −b21·s1 +b22·s0
   ```

9. `N(i,j) = adj(i,j) / d`: sixteen separate divisions.
10. Return `nullopt` if any element of `N` is non-finite.
11. Compute the infinity norms `‖B‖∞` and `‖N‖∞`. Each row sum of absolute
    values is taken left to right; the maximum is taken by sequential comparison
    over rows 0 to 3.
12. `κ = ‖B‖∞ · ‖N‖∞`.
13. Return `nullopt` unless `κ` is finite and `κ ≤ maxCondition`.
14. `R = scalbn(N, −e)`, element by element. Elements may underflow.
15. Return `nullopt` if any element of `R` is non-finite (the inverse is not
    representable).
16. Return `R`.

Steps whose elements are independent of one another (4, 5, 8, 9, 14) prescribe
no order among those elements, which does not affect the values.

In exact arithmetic `κ∞ ≥ 1`, but the test uses the computed `κ`. Whether every
matrix is rejected for a `maxCondition` below 1 is **UNVERIFIED**. The scaling
makes the decision independent of a common power-of-two factor while no element
of `m` or `R` leaves the normal range. This holds for the 16-step reference
sequence only; with the exponent check of the draft sequence it holds only for
`e` inside the exponent range (for `float`, `2⁻¹⁰⁰·I` is accepted and
`2⁻¹⁰⁴·I` is rejected although all elements are normal).

*Singular and near-singular input.* A matrix whose `d` is computed as exactly
zero is rejected. Rounding can make `d` non-zero for an exactly singular matrix,
and the condition test alone does **not** reject it (audit finding F1, observed
in emulation: computed `d ≠ 0`, zero adjugate, `κ = 0`). Rejection of singular
input rests on the residual certificate below. Which side of `maxCondition` a
matrix near the limit falls on is UNVERIFIED. No range of `maxCondition` has
been established within which the result has a stated accuracy.

**Residual certificate (Option B), as amended by ADR-037 (accepted by the owner
2026-12-11).** Decisions OB-1 … OB-4 (owner, 2026-12-09, confirmed final
2026-12-11) as amended by [ADR-037](DECISIONS.md): the exponent range (OB-3)
stays as a cheap check without a flush-mode guarantee, `inverse(m)` (OB-4) is
amended, D2 (`volatile` storage) is superseded and OB-5 is replaced for
inversion by acceptance criteria. The mathematics, constants and limits are in
the [residual certificate analysis](analysis/matrix4/RESIDUAL_CERTIFICATE_DRAFT.md),
a historical, non-normative written proof with two independent Opus review
rounds (2026-12-11, hand derivation only; corrections after Round 2 were not
re-reviewed). The procedure below is the specification of the inversion part of
T2; **approved by the owner on 2026-12-12; implemented and accepted on
2026-12-12 (§8.4.1)**.

*Draft sequence.* The sixteen reference steps with the additions marked **new**;
`(old n)` is the number in the reference list. Each arithmetic operation rounds
once in this source-level description (model M1).

1. (old 1) Return `nullopt` unless `maxCondition` is finite and `> 0`.
2. (old 2) Return `nullopt` if `m` has a non-finite element or is the zero matrix.
3. (old 3) `e = ilogb(max |m(r,c)|)`.
4. **New (OB-3).** Return `nullopt` unless `e_lo ≤ e ≤ e_hi`, with
   `(e_lo, e_hi) = (−103, 119)` for `float` and `(−970, 1015)` for `double`.
5. (old 4) `B = scalbn(m, −e)`.
6. (old 5) The twelve minors of `B`.
7. (old 6) `d`, as written in the reference list.
8. (old 7) Return `nullopt` if `d == 0`.
9. (old 8) The sixteen adjugate numerators.
10. (old 9) `N(i,j) = adj(i,j) / d`.
11. (old 10) Return `nullopt` if any element of `N` is non-finite.
12. (old 11) The norms `‖B‖∞`, `‖N‖∞`.
13. (old 12) `κ̂ = ‖B‖∞ · ‖N‖∞`.
14. (old 13) Return `nullopt` unless `κ̂` is finite and `κ̂ ≤ maxCondition`.
15. **New (OB-2), internal guard.** Return `nullopt` unless `κ̂ ≤ 1/(16·ε_T)`.
16. **New (OB-1).** For each `i, j` compute
    `R̂(i,j) = ((((B(i,0)·N(0,j) + B(i,1)·N(1,j)) + B(i,2)·N(2,j)) + B(i,3)·N(3,j)) − δ(i,j))`,
    with `δ(i,j) = 1` on the diagonal and `0` elsewhere, using the stored `B`
    and `N`.
17. **New.** `ρ̂`: each row sum of `|R̂(i,j)|` taken left to right; the maximum by
    sequential comparison over rows 0 to 3.
18. **New (OB-2).** Return `nullopt` unless `ρ̂ ≤ 1/2`, written so that a NaN
    `ρ̂` rejects.
19. (old 14) `R = scalbn(N, −e)`.
20. (old 15) Return `nullopt` if any element of `R` is non-finite.
21. (old 16) Return `R`.

The residual (steps 16–18) comes after the condition tests and **before** the
final rescale: the guard of step 15 is what bounds the residual evaluation
(no overflow, no NaN). The exponent check (step 4) is placed immediately after
`e` is known, before any matrix arithmetic and before `e` is negated or used as
a `scalbn` argument. Step 20 cannot fire inside the exponent range and the guard
while the one-evaluation rule holds (by hand derivation, `|R|` stays below about
`2¹²²` for `float` and `2¹⁰¹⁸` for `double`); it is kept as defence in depth.
At step 4 `FP_ILOGB0`, `FP_ILOGBNAN` and `INT_MAX` fall outside the
range, so no signed-integer overflow and no out-of-domain integer argument can
occur, given a conforming `ilogb` (ADR-037 item 3). `B` and `N` are each
computed once into local storage and every consumer reads that storage (see
*One evaluation* below).

*Models.* **M1** is the reference evaluation order above. **M2** is the
modelled variation: round-to-nearest with any association of the residual terms
and of the norm sums, and with fused multiply-add, as a consumer's compiler may
produce. Directed rounding (M3) is outside the model. For `float`/`double` the
draft analysis bounds the exact residual `‖B·N − I‖∞`, when the tests pass, by
`0.6250003` / `0.6250001` (M1) and `0.6562505` / `0.6562501` (M2), all below 1
(rounded up). These are bounds of the non-normative draft analysis, not
verified results.

*What a successful certificate means.* In the default environment (below) and
inside the exponent range, as a **tested property** supported by the
non-normative draft analysis, not a proven one (ADR-037 item 7):

- the stored scaled matrix `B` is nonsingular;
- the original matrix `m` is nonsingular;
- the returned matrix satisfies `‖m·R − I‖∞ < 1` (the draft analysis bounds it
  well below 1 in the default environment; its worst-case bounds for FTZ and
  DAZ are not part of this specification).

It does **not** establish any forward-error bound, closeness of `R` to `m⁻¹`, a
bound on `R·m − I`, or the accuracy of `κ̂`.

*Exponent range (OB-3, amended by ADR-037).* The check is a cheap integer
comparison kept as defence in depth. The library cannot portably determine
whether DAZ or FTZ is enabled, does not claim to detect either, and gives **no
guarantee under FTZ or DAZ**. The ranges are sufficient for the draft's flush
analysis, not necessary, and **may reject matrices that would be accepted under
gradual underflow**, including well-conditioned ones with `max |m|` below
`2⁻¹⁰³` or at least `2¹²⁰` (`float`), below `2⁻⁹⁷⁰` or at least `2¹⁰¹⁶`
(`double`). The ranges are not widened and the ranges for directed rounding are
not used.

*Limits (draft).* A `nullopt` result does not mean the matrix is singular. An
invertible matrix may be rejected, including one with `κ` below `maxCondition`;
no matrix is promised to be accepted merely because `κ` is below `maxCondition`.
The acceptance limit is at most `min(maxCondition, 1/(16·ε_T))`. The set of
falsely rejected matrices is not characterised.

*Compile-time checks required of `<arnsf/math/matrix4.hpp>`* (these belong to **part 1**, with the header's first implementation, not only to the inversion; precedent §8.5.6.1;
enforced by the header, not by tests alone):
`std::numeric_limits<T>::is_iec559`, `radix == 2` and `digits` equal to 24 or 53
(this excludes `long double` where it has more than 53 digits, as on x86 GCC and Clang; a `long double` with 53 digits, as in MSVC, passes because it is IEEE binary64; owner decision, 2026-12-11); `FLT_EVAL_METHOD == 0`; and `#error` on
`__FAST_MATH__`, a non-zero `__FINITE_MATH_ONLY__` and `_M_FP_FAST`.
Fast-math must be rejected because it permits removal of the finiteness tests on
which the certificate relies. The checks apply to the **whole header**
(owner decision, 2026-12-11): a consumer compiled with fast-math cannot include
`matrix4.hpp`. The restriction can be loosened later; tightening it later would
break consumers.

*Environment (ADR-037 item 6).* Two separate statements, both for the public
documentation.

- *To return at all:* FP exceptions are masked. The procedure rejects by design
  through non-stop IEEE overflow (for example `adj/d`, `κ̂` and the rescale), so a
  host that enables overflow, divide-by-zero or invalid traps (for example some
  debug builds) can terminate on ordinary rejected inputs instead of receiving
  `nullopt`. Such hosts are not supported. `tryInverse` stays `noexcept`; this
  is a condition of use, not a call precondition checked by the library.
- *For the tested nonsingularity property:* round-to-nearest-even (a documented
  consumer precondition; a condition of the property, not a call precondition;
  the library does not detect or enforce it); gradual underflow (no FTZ or DAZ);
  the platform's `ilogb` and `scalbn` conform (`scalbn` as IEEE 754 `scaleB`
  under round-to-nearest: exact whenever the exact result is representable,
  including a subnormal operand scaled into the normal range, correctly rounded
  for a subnormal result, `±∞` on overflow, which the finite test rejects);
  the one-evaluation rule below holds in the compiled code; FMA contraction and
  association are chosen by the consumer's compiler and are of the kind model
  M2 allows (ARNSF's own flags apply to ARNSF targets only, §8.4.1). Excess
  precision is excluded by the compile-time check. In another environment the
  result is unspecified: a wrong accept, including of a singular matrix, or a
  reject. FTZ and DAZ are not a supported use for nonsingularity. Whether the
  language standard makes non-default FP modes undefined behaviour was not
  checked. The only freedom from undefined behaviour claimed is the integer
  safety of step 4.

*One evaluation (normative implementation rule, ADR-037 item 4).* `B` and `N`
are each computed once into local storage and every consumer (finiteness tests,
norms, guard, residual, rescale) reads that storage; `N` is not recomputed per
consumer. It is not enforced by `volatile` and not inspected per compiler.
Rematerialization or different contraction of a stored value by a compiler is
not covered, and the compiled evidence on MSVC 19.51 did not establish how
often it occurs. The exponent `e` needs no such rule: inside the exponent range
`max |m|` is normal, so any re-evaluation returns the same `e`, and outside it
the matrix is rejected.

*Shared tail (normative implementation rule).* `tryInverse` and `inverse` run
draft steps 12–21 by calling one internal `detail` function that takes `B`, `N`,
`e` and `maxCondition`. The injection tests of §8.4.7 call that same function, so
they test the code the public functions run.

*Scope.* This analysis does **not** cover `Matrix3::tryInverse` or
`tryAffineInverse`, whose behaviour is unchanged by Option B.

*What the analysis covers.* The closed analysis bounds the errors of the minors
(step 5) and the determinant (step 6) only, under its stated IEEE baseline and
relative to the computed `B`, not to `m`. **Inverse accuracy and
condition-estimation accuracy are UNVERIFIED.** The remark in the §8.4
thresholds table that the relative error of an inverse is roughly `κ·ε` is a
heuristic given for the `Matrix3` default; it is not an established property or
a guarantee of `Matrix4` or of `tryAffineInverse`. The separate, draft analysis
of the residual certificate bounds a residual and concludes nonsingularity only.

**`inverse(m)` → `Matrix4` [OB-4, amended by ADR-037 item 8].** `inverse` and
`tryInverse(m)` use **one shared procedure** (the sequence above, with the
default `maxCondition` for `inverse`), so that the same matrix cannot be
accepted by `inverse(m)` through a less restrictive path than `tryInverse`
applies. `inverse` returns the value it computes. Its precondition is that the
shared procedure accepts `m` at that call. Assertions:

- Level 1 asserts that the procedure accepted `m`, which includes the finiteness
  and zero-matrix tests, `d ≠ 0`, the exponent range (step 4), the condition
  tests and guard (steps 14–15), the residual test (step 18) and the finite
  result (step 20). When assertions are off (level 0) the acceptance decision
  may be unused, and the specification does not say whether the residual steps
  are then evaluated.
- The finiteness and zero-matrix tests come **before** step 3: `ilogb(0)` returns
  `FP_ILOGB0`, which may be `INT_MIN`. They are not sufficient alone: under a
  flush mode a nonzero matrix of subnormal elements can yield `max |m| = 0` and
  `e = FP_ILOGB0`. Therefore no `−e` is formed before the exponent-range
  comparison (step 4).
- Not `noexcept`. As for every narrow contract (§6.4), behaviour for an input
  that violates the precondition is not specified where assertions are off; the
  contract is that no such input is passed.
- Under FP contraction, two separate calls, even with the same flags, may differ
  in value for any input and in decision near any rejection threshold (`ρ̂`, `κ̂`,
  `maxCondition`, the guard, `d`, the finiteness tests). This is a documented
  limit.

The rows of the §8.4 thresholds table for `tryInverse` and `inverse` describe
the `Matrix3` rule; this section defines the `Matrix4` rules.

**API contract wording.** `tryInverse(m, maxCondition)`: *Returns an inverse
candidate `R` only if the procedure accepts `m`: `m` finite, non-zero and inside
the exponent range, `κ̂ ≤ min(maxCondition, 1/(16·ε_T))`, and the computed
residual of the scaled matrix satisfies `ρ̂ ≤ 1/2`. In the default environment
(round-to-nearest, gradual underflow, FP exceptions masked, conforming
`ilogb`/`scalbn`; see the environment statements above) an accepted `R` has been
found to satisfy `‖m·R − I‖∞ < 1`, so `m` is nonsingular; this is a tested
property, not a proof, and no property is stated for other environments. No
bound on the forward error or on the accuracy of `R` is given. `nullopt` does
not imply that `m` is singular; an invertible matrix, in particular one with a
condition number below `maxCondition`, may be rejected. Every finite, strictly
positive `maxCondition` is a valid argument.* `inverse(m)`: *Precondition: the
procedure accepts `m` at that call; the result is the value that procedure
computes.*

**Affine matrices and helpers [MC-4, decision of 2026-12-09].** A matrix is *affine* when its last row
equals `(0, 0, 0, 1)` exactly:

```
M = [ A  t ]      A: 3×3 linear part, t: translation
    [ 0  1 ]
```

| Function | Contract |
|---|---|
| `Matrix4::fromAffine(Matrix3 A, Vector3 t)` | The block matrix above; any `A`, `t`. `noexcept` |
| `Matrix4::fromTranslation(Vector3 t)` | `fromAffine(I, t)`. `noexcept` |
| `Matrix4::fromScale(Vector3 s)` | `diagonal(Vector4{s.x, s.y, s.z, 1})`; zero and negative factors allowed (singular or reflecting). `noexcept` |
| `Matrix4::fromRotation(Quaternion q)` | `fromAffine(toRotationMatrix(q), 0)`. Precondition (expensive assert, inherited): `isUnit(q)`. No normalization |
| `Matrix4::fromTransform(Transform T_AB)` | `fromAffine(toRotationMatrix(T_AB.rotation), T_AB.translation)`; same precondition |
| `isAffine(m)` | Exact last-row test: each of the four elements compared with IEEE `==` (so `−0` counts as `0`). `noexcept`. Does not test `A` or `t` |
| `linearPart(m)` → `Matrix3`, `translationPart(m)` → `Vector3` | The upper-left block and the upper three elements of column 3, for any `m`. `noexcept` |
| `transformPoint(m, p)` → `Vector3` | `A·p + t` (`w = 1`). Precondition (`ARNSF_ASSERT`, level 1, owner decision 2026-12-11): `isAffine(m)`. No perspective divide |
| `transformDirection(m, v)` → `Vector3` | `A·v`, evaluated as the `Matrix3` product of `linearPart(m)` and `v`; column 3 is not read (so a non-finite translation has no effect); no normalization. Same precondition. Not the transformation rule for surface normals |
| `tryAffineInverse(m, maxCondition = 1/√ε_T)` → `std::optional<Matrix4>` | Inverse candidate of an affine matrix: power-of-two scaling of `A`, then `Matrix3` `tryInverse`; procedure below. No nonsingularity certificate (see the limits below). `noexcept` |

Composition: `fromTranslation(t) * fromRotation(q) * fromScale(s)` scales first,
then rotates, then translates.

`tryAffineInverse` exists because the general criterion depends on the
translation: for a pure translation by length `L` along one axis,
`κ∞ = (1 + |L|)²` in exact arithmetic, which exceeds the default limit beyond
about 8·10³ (`double`) or 52 (`float`) length units. `tryInverse` tests the
computed `κ`; which matrices it accepts near that threshold is UNVERIFIED.

**`tryAffineInverse` procedure**, in this order:

1. Return `nullopt` unless `maxCondition` is finite and `> 0` (the `tryInverse`
   rule), before any matrix arithmetic or delegation.
2. Return `nullopt` if `m` is not affine or has a non-finite element.
3. `A = linearPart(m)`, `t = translationPart(m)`. Return `nullopt` if every
   element of `A` is zero (before `ilogb`).
4. `e_A = ilogb(max |A(r,c)|)`. The translation does not take part. Return
   `nullopt` unless `−149 ≤ e_A ≤ 127` (`float`) or `−1074 ≤ e_A ≤ 1023`
   (`double`), before `−e_A` is formed. A conforming `ilogb` of a non-zero finite
   value is always inside this range, so the check changes no decision in the
   default environment; it keeps `FP_ILOGB0`, `FP_ILOGBNAN` and `INT_MAX` (for
   example under a flush mode) away from the negation and from `scalbn`.
5. `S = scalbn(A, −e_A)`, element by element, that is `S = A·2^(−e_A)` up to
   the rounding of elements that leave the normal range.
6. `N = math::tryInverse(S, maxCondition)` (the `Matrix3` function, called on `S`);
   return `nullopt` if it does.
7. `R = scalbn(N, −e_A)`, element by element. Since `A = S·2^(e_A)`,
   `A⁻¹ = S⁻¹·2^(−e_A)`: the exponent has the **same sign** in steps 5 and 7.
8. Return `nullopt` if any element of `R` is non-finite. Elements may underflow.
9. `u = −(R·t)`: the `Matrix3·Vector3` product, then component-wise negation.
10. Return `nullopt` if any component of `u` is non-finite. An overflow in an
    intermediate of `R·t` therefore rejects, even where the exact translation
    would be representable.
11. Return `fromAffine(R, u)`.

Properties and limits:

- The condition limit, the determinant test and the finiteness test of
  `Matrix3` (§8.4) apply to `S` only (`det(A)` itself may be subnormal). They
  concern the linear part: the result says nothing about the accuracy of the
  translation column.
- The scaling keeps a uniformly very large or very small `A` from driving the
  determinant out of range. It **does not** help when the elements of `A` differ
  greatly in magnitude: intermediates can still overflow or underflow.
- **Nonsingularity of `A` is not established (documented limit, owner decision
  2026-12-12).** The determinant test sees a rounded determinant and this
  path has no residual check, so an exactly singular `A` can be accepted, even at
  the default limit. Example: `float` `A` with three equal columns
  `(1, 0.1f, 0.3f)` when the compiler fuses a product in the cross product
  (reproduced in compiled code with MSVC, contraction effective, 2026-12-12). A
  returned value is not evidence that `A` is invertible.
- **No equivalence with `math::tryInverse(A)` is claimed**, neither bit for bit
  nor in accept/reject decisions.
- `tryAffineInverse` and the general `tryInverse` may decide differently on the
  same matrix.
- Accuracy is **UNVERIFIED**. The Stages 1–2 `Matrix4` analysis does not cover
  this `Matrix3` path.

Not included: projection and view (look-at) matrices, decomposition into
translation/rotation/scale, conversion to `Transform`.

#### 8.4.5 Euler angles: conventions and API

**Elementary rotations** are active, right-handed rotations about a coordinate
axis, as `Quaternion::fromAxisAngle`. All angles are radians (§8.1).

**Sequences.** Six Tait–Bryan (three different axes): XYZ, XZY, YXZ, YZX, ZXY,
ZYX. Six proper Euler (first axis repeated): XYX, XZX, YXY, YZY, ZXZ, ZYZ.

**Meaning.** For the sequence `ABC` and angles `(α, β, γ)`, the letters and the
angles are in **order of application**. The result is `R_AB` of §8.2: it maps
coordinates in the rotated frame to the reference frame.

| Kind | Axes of the 2nd and 3rd rotation | Composition |
|---|---|---|
| Intrinsic | Of the already rotated frame | `R = R_A(α) · R_B(β) · R_C(γ)` |
| Extrinsic | Of the fixed reference frame | `R = R_C(γ) · R_B(β) · R_A(α)` |

Hence extrinsic `ABC (α, β, γ)` is the same rotation as intrinsic
`CBA (γ, β, α)`. This is an identity between **rotations**. It does not carry
over to decomposition at gimbal lock, where `third = 0` is applied in the
requested order (§8.4.6), so the two orders do not return reversed angles.

**Types.** All 24 orders (12 intrinsic, 12 extrinsic) are supported
**[MC-5, approved 2026-12-09]**. One enum names the complete convention; there
are no separate sequence and frame enums and no default order
**[MC-6, approved 2026-12-09]**.

```cpp
enum class EulerOrder : std::uint8_t {
    IntrinsicXYZ, IntrinsicXZY, IntrinsicYXZ, IntrinsicYZX, IntrinsicZXY, IntrinsicZYX,
    IntrinsicXYX, IntrinsicXZX, IntrinsicYXY, IntrinsicYZY, IntrinsicZXZ, IntrinsicZYZ,
    ExtrinsicXYZ, ExtrinsicXZY, ExtrinsicYXZ, ExtrinsicYZX, ExtrinsicZXY, ExtrinsicZYX,
    ExtrinsicXYX, ExtrinsicXZX, ExtrinsicYXY, ExtrinsicYZY, ExtrinsicZXZ, ExtrinsicZYZ,
};

template <std::floating_point T>
struct EulerAngles {  // aggregate; order of application; exact operator==
    T first{};
    T second{};
    T third{};
};
```

`EulerAngles` is a transport type for conversions; ARNSF state never stores it
(§8.1). It does not carry its order: the caller passes the same `EulerOrder` to
both directions. No function has a default order. Members are deliberately not
named after axes, roll, pitch or yaw.

| Function | Contract |
|---|---|
| `quaternionFromEuler(EulerOrder, EulerAngles<T>)` → `Quaternion<T>` | Preconditions (`ARNSF_ASSERT`): the order is a listed enumerator; angles finite (any magnitude). Not `noexcept` |
| `eulerFromQuaternion(EulerOrder, Quaternion<T> q)` → `EulerAngles<T>` | Preconditions (`ARNSF_ASSERT`): listed enumerator; `isUnit(q)`. Always succeeds under them. Not `noexcept` |

At assertion level 0 an unlisted `EulerOrder` value gives an unspecified but
finite result (the identity quaternion or zero angles) and **no undefined
behaviour**: the implementation must not index a table by the raw enumerator
value without checking it. (Other invalid inputs are benign at level 0: the
decomposition is scale invariant, a zero quaternion gives finite angles and NaN
propagates.)

*Compile-time checks required of `<arnsf/math/euler.hpp>`* (owner decision,
2026-12-11, as for `matrix4.hpp` under ADR-037 item 2): `std::numeric_limits<T>::is_iec559`,
`radix == 2` and `digits` equal to 24 or 53; `FLT_EVAL_METHOD == 0`; and
`#error` on `__FAST_MATH__`, a non-zero `__FINITE_MATH_ONLY__` and `_M_FP_FAST`.
The singular-branch detection of §8.4.6 assumes IEEE arithmetic of `T` without
excess precision and without fast-math. The checks apply to the whole header.

There are no matrix overloads: compose with `toRotationMatrix` and
`Quaternion::fromRotationMatrix`.

**`quaternionFromEuler`.** With `qₐ = fromAxisAngle(unit axis A, α)` and so on:
intrinsic `(q_A ⊗ q_B) ⊗ q_C`; extrinsic `(q_C ⊗ q_B) ⊗ q_A`. The result is not
renormalized or sign-canonicalized. All-zero angles give the identity exactly.
Very large angles are accepted, but their reduction is limited by the spacing
of `T` at that magnitude.

#### 8.4.6 Euler angles: decomposition

One algorithm serves all 24 orders (the direct quaternion method of Bernardes
and Viollet, *PLOS ONE* 17(11), 2022). Below, `P = std::numbers::pi_v<T>`.

**Canonical output ranges** (as values of `T`):

| Angle | Tait–Bryan | Proper Euler |
|---|---|---|
| `first`, `third` | `(−P, P]` | `(−P, P]` |
| `second` | `[−P/2, P/2]` | `[0, P]` |

**Procedure.** Number the axes X = 0, Y = 1, Z = 2.

1. Form the *extrinsic* axis triple `(i, j, k)`: the sequence as written for an
   extrinsic order, reversed for an intrinsic order.
2. `proper = (i == k)`; if proper, set `k = 3 − i − j`.
   `σ = +1` if `j == (i + 1) mod 3`, else `−1`.
3. With `w = q.w` and `qᵢ` the vector component along axis `i`:
   - proper: `a = w`, `b = qᵢ`, `c = qⱼ`, `d = σ·qₖ`;
   - Tait–Bryan: `a = w − qⱼ`, `b = qᵢ + σ·qₖ`, `c = qⱼ + w`, `d = σ·qₖ − qᵢ`.
4. `μ = 2·atan2(hypot(c, d), hypot(a, b))`, `p = atan2(b, a)`,
   `m = atan2(d, c)`.
5. **Singularity test** with `τ = 64·ε_T`, where
   `ε_T = std::numeric_limits<T>::epsilon()` and `τ` is in radians: *lower* if
   `μ ≤ τ`; *upper* if `P − μ ≤ τ`.
6. Regular case: `θ₁ = p − m`, `θ₃ = p + m`; for Tait–Bryan, `θ₃ = σ·θ₃`.
   `(θ₁, θ₃)` are `(first, third)` for an extrinsic order and `(third, first)`
   for an intrinsic order.
7. Singular case **[MC-7, approved 2026-12-09]**: set `μ` to `0` (lower) or `P` (upper) and
   **`third = 0`** in the caller's order:
   - extrinsic: `first = 2p` (lower) or `−2m` (upper);
   - intrinsic: `first = 2p` (lower) or `2m` (upper), multiplied by `σ` for
     Tait–Bryan.
8. `second = μ` (proper) or `μ − P/2` (Tait–Bryan). Wrap `first` and `third`
   into `(−P, P]` by adding or subtracting `2P` once.

**Gimbal lock.** At `second = ±π/2` (Tait–Bryan) or `0`, `π` (proper) only a
sum or difference of the outer angles is determined. The rule above puts all of
it into `first`. This canonicalization is intentional: a representation choice,
not an error. `EulerAngles` has no singularity flag and no result field for it.

**Detecting the canonical branch.** For a value returned by
`eulerFromQuaternion`, the singular branch was taken exactly when `third == 0`
and `second` equals a snapped value:

| Orders | Lower | Upper |
|---|---|---|
| Tait–Bryan | `second == −P/2` | `second == P/2` |
| Proper Euler | `second == 0` | `second == P` |

The regular branch cannot produce these `second` values: there `μ` is more than
`τ` from `0` and from `P`, a margin that the subtraction of `P/2` does not round
away (IEEE arithmetic of `T` without excess precision). `third == 0` alone does
not identify the branch. The rule says nothing about an `EulerAngles` value
obtained in any other way.

**Meaning of `τ`.**

- It is an engineering tolerance: a margin for recognizing inputs that are
  singular up to rounding. It is **not** a proven worst-case error bound, and
  inputs with more accumulated noise can fall outside it.
- In exact arithmetic, snapping changes the represented rotation by the angular
  distance of `μ` from the singular value, hence by at most `τ + |π − P|` (`P` is
the value of π in `T`; the second term is below `1.3·10⁻¹⁶` for `double`). The outer
  angles, however, may change by much more.
- No threshold can separate mathematical singularity from a rounded or noisy
  near-singular input.

**Properties.**

- The output reproduces the *rotation*, not necessarily the input angles:
  inputs outside the canonical ranges or at gimbal lock return other values.
- In exact arithmetic `q` and `−q` give the same angles. In floating point,
  values at the `±P` wrap boundary may come out on either side.
- Near, but outside, the singular band, `first` and `third` are individually
  ill-conditioned: small changes of `q` change them strongly while the rotation
  changes little. Compare results with `sameRotation`, not angle by angle.
- Reconstruction accuracy is **UNVERIFIED**.

#### 8.4.7 Required tests and decisions (Stage 2 math)

Tests run for `float` and `double`, use seeded inputs (§10.5) for property
tests, and justify every tolerance in a comment. Expected values marked *exact*
use inputs whose arithmetic is exact (small integers, powers of two).

| Area | Required cases |
|---|---|
| `Vector2`, `Vector4` | Layout `static_assert`s; default zero; unit factories; every operator and compound form (*exact*); `==` with `−0` and NaN; `dot`, `length` (*exact*); `Vector2` `cross` sign, antisymmetry, parallel inputs; `isFinite` and `approxEqual` with one differing component at each position; `tryNormalize` of zero, `−0`, NaN, infinity, subnormal, huge and tiny vectors; `minLength` below, equal to and above the length; termination test for `normalize(zero)` |
| `Matrix4` structure | Layout `static_assert`s; every factory; `data()[col*4+row] == m(row, col)`; translation at `data()[12..14]`; `row`/`column`/`setColumn`; termination test for an index of 4; `==` with `−0` and NaN; `isFinite` and `approxEqual` with one differing element at each of the 16 positions; `linearPart` and `translationPart`; **compile-time configuration tests for `matrix4.hpp` (part 1 includes the header-wide checks of §8.4.4, owner decision 2026-12-11)**: `-ffast-math`, `-ffinite-math-only` and `/fp:fast` fail to compile with the header's own message, `long double` with other than 24 or 53 digits and `FLT_EVAL_METHOD ≠ 0` are rejected, a control probe compiles (as the Euler row; the mechanism of `HeaderConfigChecks.cmake`) |
| `Matrix4` algebra | Non-symmetric `M·v` and `A·B` against hand-computed values (*exact*), including `(A·B)·v == A·(B·v)`; identity and zero; `transpose`; element-wise `+`, `−`, `m·s` and `s·m` (*exact*); `determinant` (*exact*): identity, a triangular, a permuted (sign) and a general integer matrix with all six terms `sᵢ·cⱼ` non-zero, one permutation matrix per term isolating its sign (for example the cyclic permutation with ones at `(0,1)`, `(1,2)`, `(2,3)`, `(3,0)` isolates `s3·c2` and gives `−1`), a rank-deficient integer matrix (exact result `0`), and the closure record's matrix X1 (rows `[1 1 0 0] [0 0 1 t] [1 1 0 0] [0 0 1 1]`, `t = 2⁻³⁰` for `float`, `2⁻⁶⁰` for `double`) with the bit-exact expected value `−t` (a transposed implementation returns `0`); the unbalanced example of the overflow note returns NaN (documents the limit, not a guarantee) |
| Inversion | Property `tryInverse(m)·m ≈ I` on diagonally dominant random matrices (an **empirical sanity check only**: it concerns the left residual `R·m`, which the certificate does not bound, so its tolerance is not derived from the proof and is not a guarantee; owner decision, 2026-12-11); rejection of zero, rank 1, 2 and 3 integer matrices, NaN and infinity; `diag(1,1,1,d)` on each side of the default and of a caller limit; NaN, `±∞`, `±0` and negative limits return `nullopt` from `tryInverse` and `tryAffineInverse` on the identity; a limit of 0.5 rejects the identity and the largest finite `T` accepts it (*exact*); `m·2^k` gives exactly `inverse·2^−k` for `k` inside the exponent range of OB-3, including magnitudes where `determinant(m·2^k)` is zero or infinite (for example `k = −100`, `110` in `float`; `−960`, `1000` in `double`), and `nullopt` for `k` just outside it (`e = −104`, `120` in `float`; `−971`, `1016` in `double`); a non-finite `N` (step 11) returns `nullopt` (for example `diag(1,1,1,2⁻¹⁴⁰)` in `float`, `diag(1,1,1,2⁻¹⁰⁶⁰)` in `double`); `inverse` equals `tryInverse`; termination test for `inverse(zero)`. Exact equality between two separate calls (`m·2^k` against `inverse·2^−k`, `inverse` against `tryInverse`) is asserted with contraction off; with contraction effective it is asserted only for inputs whose arithmetic is exact (§8.4.4, `inverse(m)`, last bullet) |
| `Matrix3` inversion rejections | `float` and `double`: subnormal `det` (`s·I`, a non-diagonal well-conditioned matrix whose computed `det` has the wrong sign, an exactly singular matrix), `s·I` on each side of the smallest normal `det`; a non-finite inverse from finite input with the default `maxCondition` and with `+∞`; an overflowing norm; termination tests of `inverse(m)` for a subnormal `det` (level 1) and a non-finite inverse (level 2); the unit tests also run with contraction effective |
| Inversion certificate (Option B) | Exactly singular rank 1, 2 and 3 matrices whose computed `d` is non-zero (including the audit's F1 examples, once reproduced in compiled code) return `nullopt`; at least one test, by injection of `B` and `N`, shows that the residual check (not an earlier rejection) rejects an F1-type matrix (it tests the wiring, not that the compiled adjugate reproduces F1); every accepted matrix has exact residual (evaluated by the test in exact arithmetic) `‖B·N − I‖∞` below 1 and `‖m·R − I‖∞ < 1`; boundary matrices on each side of `κ̂ = 1/(16·ε_T)`; boundary cases on each side of `ρ̂ = 1/2` by injection of `B` and `N` (this and the F1 injection use the internal `detail` function of §8.4.4, *Shared tail*, with given `B`, `N`, `e` and `maxCondition`); `e` at `e_lo`, `e_lo − 1`, `e_hi`, `e_hi + 1`; a `maxCondition` above `1/(16·ε_T)` is a valid argument and does not widen acceptance; `inverse(m)` at level 1 asserts that the shared procedure accepted `m` and returns the value that procedure computes (no path less restrictive than `tryInverse`; value equality as in the Inversion row); a smoke test with all elements subnormal and DAZ set under the UBSan job returns without a diagnostic (where DAZ applies to the zero test the input is rejected at step 2, so this does not exercise step 4); compile-time configuration tests (as FP1, §8.5): `-ffast-math`, `-ffinite-math-only` and `/fp:fast` each fail to compile, `long double` (where `digits` is not 24 or 53) and `FLT_EVAL_METHOD ≠ 0` are rejected; runs with FTZ/DAZ enabled and disabled (mode set by the test, not detected by the library; no guarantee is claimed under FTZ/DAZ, so with a flush mode enabled the only pass criterion is that the calls return without a sanitizer diagnostic: no accept/reject or value is asserted); runs with contraction **effective** (on x86-64 `/fp:contract /arch:AVX2`, or `-ffp-contract=fast -mfma` or `-march=x86-64-v3`) and with contraction off, including a probe test that fails if no fusion occurred (the contraction-effective test target is an exception, for tests only, to the contraction-off rule of §10.9 and ROADMAP M0-AC-07); the acceptance criterion of ADR-037 item 9 |
| Affine helpers (part 1; the `tryAffineInverse` cases are listed after the semicolon at the end of this row and belong to the inversion part, ADR-037 items 9 and 10) | Each factory's elements; `linearPart` and `translationPart` on a non-trivial matrix; `isAffine` true on composed products of finite factories; termination tests (level 1) for a non-affine matrix passed to `transformPoint` and `transformDirection`, and (level 2) for a non-unit quaternion passed to `fromRotation` and `fromTransform`; composition order on a non-commuting example; `transformPoint(fromTransform(T), p) ≈ T.apply(p)`; `fromTransform(T1 * T2) ≈ product`; `transformDirection` ignores translation, including a non-finite one (`fromTranslation({+∞, 0, 0})` with `v = (1, 0, 0)` gives `(1, 0, 0)`, not NaN); `isAffine` rejects a one-ulp change of the last row and accepts a last row of `(−0, 0, 0, 1)`; **inversion part:** `tryAffineInverse` succeeds for a large translation where `tryInverse` returns `nullopt`, and rejects zero `A`, singular `A` with small-integer elements (all intermediates exact, so the determinant is exactly zero with and without contraction; a general singular `A` is not promised to be rejected, §8.4.4), non-affine and non-finite input; `A = 2^k·I` is inverted to `2^−k·I` (*exact*) for `k` where the unscaled determinant is zero or infinite (for example `−50`, `43` in `float`; `−400`, `400` in `double`); non-finite inverse translation returns `nullopt` |
| Euler construction | For all 24 orders, `quaternionFromEuler` against the explicit product of three `fromAxisAngle` quaternions written out independently of the implementation; at least one hand-computed matrix distinguishing intrinsic from extrinsic; the reversal identity for constructed rotations (not for decomposition at gimbal lock); zero angles give identity |
| Euler decomposition | For all 24 orders: random rotations round-trip (`sameRotation`) and satisfy the ranges; canonical input angles away from singularities are recovered; both singularities give `third == 0` and the exact singular `second`, **and the snapped result reproduces the rotation**: for every order and both bands, inputs with both outer angles non-zero and unequal (for example the extrinsic proper order XYX with angles `(0.3, π, 0.5)` and the intrinsic Tait–Bryan order ZXY at `(α, −π/2, γ)`) satisfy `sameRotation(q, quaternionFromEuler(order, result), tol)`, with `tol` justified from the snap distance (about `τ` plus rounding slack) so that a sign or `σ` error in the singular branch fails; offsets from each singularity comfortably inside `τ` (about `4·ε_T`, snapped, with the same `sameRotation` check) and comfortably outside it (about `1000·ε_T`, `second` not a snapped value), not only boundary cases; outer angles at `±π`; `q` and `−q` give the same rotation; identity input (for Tait–Bryan orders compared with a stated tolerance, not exactly, because the result depends on `atan2` and `hypot` of the platform library); random rotations from a generator that uses only `sqrt` (for example rejection sampling in the 4-ball and normalization) when inputs must be identical across platforms (§10.5); termination tests for a non-unit quaternion, a non-finite angle and an unlisted `EulerOrder` value (both functions); compile-time configuration tests for `euler.hpp` as for `matrix4.hpp` |
| Integration | The no-exceptions smoke executable (§6.5) and the consumer project exercise the new APIs; micro-benchmark baselines recorded (no targets) |

**Decisions.** All are made; all parts of T2 are approved (the last on
2026-12-12).

| Id | Decision | Authority | Specified in |
|---|---|---|---|
| MC-1 | `Vector2` `cross(a, b)` returns the scalar; no `perpDot` | Owner, 2026-12-09 | §8.4.2 |
| MC-2 | No conversions between vector sizes and no swizzles | Owner, 2026-12-09 | §8.4.3 |
| MC-3 | `Matrix4` inversion by cofactors on a power-of-two scaled copy | ADR-036 | §8.4.4 |
| MC-4 | Full affine helper set; `tryAffineInverse` scales `A` by a power of two and delegates to `Matrix3` `tryInverse`; no separate 3×3 LU. A wrong accept of an exactly singular `A` is a documented limit (owner, 2026-12-12) | Owner, 2026-12-09 | §8.4.4 |
| MC-5 | 24 Euler orders: 12 intrinsic and 12 extrinsic | Owner, 2026-12-09 | §8.4.5 |
| MC-6 | One `EulerOrder` enum; no default order | Owner, 2026-12-09 | §8.4.5 |
| MC-7 | `τ = 64·ε_T`; snapped `second`, `third = 0`; no flag | Owner, 2026-12-09 | §8.4.6 |
| OB-1 | Option B is the basis of `Matrix4::tryInverse`: a residual certificate from `B·N − I` on the stored scaled matrix; it establishes nonsingularity, not a forward-error bound or accuracy | Owner, 2026-12-09; confirmed final 2026-12-11 | §8.4.4 |
| OB-2 | Threshold `ρ̂ ≤ 1/2`; internal guard `κ̂ ≤ 1/(16·ε_T)`; the guard does not change the validity rule for `maxCondition` | Owner, 2026-12-09; confirmed final 2026-12-11 | §8.4.4 |
| OB-3 | Conservative runtime exponent check, regardless of DAZ/FTZ state (not detected): `float` `−103 ≤ e ≤ 119`, `double` `−970 ≤ e ≤ 1015`; sufficient, may reject matrices that work under gradual underflow. **Amended by ADR-037:** kept as a cheap defence in depth; no guarantee under FTZ/DAZ | Owner, 2026-12-09; confirmed final 2026-12-11; amended by ADR-037 | §8.4.4 |
| OB-4 | `inverse(m)` uses the same shared procedure as `tryInverse`. **Amended by ADR-037:** asserts acceptance at level 1; precondition is that the procedure accepts `m` at that call | Owner, 2026-12-09; confirmed final 2026-12-11; amended by ADR-037 | §8.4.4 |
| OB-5 | T2 remains a draft until separate proof review, compiled-C++ tests on supported configurations and platform checks. **Replaced by ADR-037 for the inversion part:** acceptance criteria after approval and implementation (ADR-037 item 9); T2 itself stays a draft until the owner approves it, or its parts | Owner, 2026-12-09; replaced by ADR-037 | §8.4.1 |
| D2 | Single stored `N` and `B` by `volatile` storage as an evidence-based per-configuration guarantee | Owner, 2026-12-11; **superseded by ADR-037** (source-level one-evaluation rule instead) | §8.4.4 |
| ADR-037 | Fidelity target (physically plausible); simplified `Matrix4` inversion certificate; T2 may be approved in parts | **Accepted**, owner, 2026-12-11 | DECISIONS.md |

OB-1 … OB-5 and D2 are recorded here, like MC-1, MC-2 and MC-4 … MC-7; ADR-037
records the changes to OB-3, OB-4, OB-5 and D2. Whether MC-1, MC-2, MC-4 … MC-7,
OB-1 and OB-2 need an ADR is an open owner question.

### 8.5 `geometry` module — general-purpose geometry

> **Status: APPROVED FOR IMPLEMENTATION (owner, 2026-12-12); partly
> implemented** (the primitive types of §8.5.4 and `transformed` of §8.5.5.6
> except for `Plane`, accepted by the owner, 2026-12-12; the point queries of
> §8.5.5.1–§8.5.5.3 for `Line`, `Ray`, `Segment`, `Sphere`, `Box` and
> `Capsule`, accepted by the owner, 2026-12-13; the scaling procedure, DEG,
> `tryNormal` and the `Plane` factories and point queries, accepted by the
> owner, 2026-12-13; `closestPoint`, `distance`, `tryBarycentric` and
> `flipped` of `Triangle`, accepted by the owner, 2026-12-13; the intersections
> of lines, rays, segments and planes with planes, accepted by the owner,
> 2026-12-13; the intersections of rays and segments with triangles, accepted
> by the owner, 2026-12-13). The segment-pair operations
> (`closestPoints` and `distance` for two segments) were implemented on
> 2026-12-16 and accepted by the owner the same day. Each further part
> needs a separate authorization. The open items of
> §8.5.9 are not decided by this approval. This section
> specifies the stage 2 (Math Core) part of the `geometry` module. Design
> choices are marked **[G-n]** and collected in §8.5.9: G-1 … G-5 (ADR-026),
> G-6 (ADR-028), G-7 (ADR-029), G-8 (ADR-033), G-9 (ADR-030, ADR-031),
> G-10 (ADR-034), G-11 (ADR-032), G-12 (ADR-035) and G-13 (ADR-027) are
> **approved** by the owner. The Stage 2 sign-off policy for numerical
> accuracy items marked UNVERIFIED is recorded in ADR-035.
> Everything else here is not implemented: approval of a specification is not
> implementation or verification.

#### 8.5.1 Scope and staging

The `geometry` module (ARCHITECTURE §2) eventually holds single shapes and
pairwise shape algorithms. Its content is delivered in three Master Roadmap
stages (owner decisions D3 and D5, [ROADMAP.md](ROADMAP.md)). A stage decides
*when* a capability is delivered; the architecture decides *which module* holds
it. Each geometric type is defined once and reused by later stages.

| Stage | Content of the `geometry` module | Section |
|---|---|---|
| **2 — Math Core** (Phase 1) | General-purpose primitives (§8.5.4) and their mathematical operations (§8.5.5): distances, projections, closest points, containment, basic intersections with planes and triangles, rigid transformation of primitives | This section |
| 3 — Physics & Dynamics (Phase 2) | Mass properties of the stage 2 sphere, box and capsule: mass, center of mass, inertia tensor for a given density | §8.5.8 |
| 4 — Collision System (Phase 3) | Bounding volumes (AABB, bounding sphere), collision-specific representation and use of sphere/box/capsule, convex hull and triangle-mesh collision shapes, support functions, GJK/EPA/SAT, ray/shape casts, overlap tests between shapes | §8.5.8, §8.7 |

Stage 2 contains **no** collision world, broad or narrow phase, contact
generation, collision response, bounding-volume hierarchy, mass or inertia.
Stage 2 APIs must not carry stage 3 or stage 4 data (no density, mass, margin,
material, feature ids or contact data).

#### 8.5.2 Module form

- Namespace `arnsf::geometry`; CMake target `arnsf_geometry`, alias
  `arnsf::geometry`; headers `<arnsf/geometry/<file>.hpp>` (ADR-002, ADR-003).
- Allowed dependencies: `math`, `core` (ARCHITECTURE §3). No third-party
  dependency (ADR-013).
- **Module form [G-9, approved; [ADR-030](DECISIONS.md#adr-030--geometry-module-form-hybrid-static-library)].**
  `arnsf_geometry` is a **static library** (ADR-018) with public headers and
  compiled sources. The target, the floating-point guards, the primitive types,
  their `transformed` and the point queries of `Line`, `Ray`, `Segment`,
  `Sphere`, `Box` and `Capsule` are implemented; those types (except the
  `Plane` factories), `transformed` and those queries are in headers. Of the
  G-7 procedures, scaling S, DEG (`isDegenerate`, `tryNormal`),
  `tryBarycentric`, the `Plane` factor and factories and the `Plane` point
  queries are implemented, in compiled sources; so are `closestPoint` and
  `distance` of `Triangle` (§8.5.6.6), and the intersections with planes
  (§8.5.6.8).
  - *Public headers* (`include/arnsf/geometry/`) contain: class templates and
    their data layouts; trivial accessors and default states; tolerance types;
    result tags, payloads and variant aliases; declarations of the numerical
    procedures; and the floating-point model guards required by G-7
    (§8.5.6.1).
  - *Compiled sources* (`src/`) contain every procedure governed by G-7
    (§8.5.6) and all associated numerical calculations — scaling, degeneracy
    checks, distances, parallelism, in-plane tests, intersections and
    certificates — and the computation of the private `Plane` factor `k̂`.
    Public headers contain no definition of these procedures.
  - *Numerical procedures not governed by G-7* (ADR-031) may be implemented either in
    public headers or in compiled sources. Their placement is decided per
    procedure, when it is implemented, from API requirements, performance,
    implementation dependencies and template-instantiation requirements.
    There is no blanket rule that every numerical procedure is compiled, and
    G-9 decides the placement of no individual operation (for example
    `closestPoint` or `transformed`); the API shape remains with G-11.
  - *Scalar types (ADR-031):* **every public geometry template** supports `float` and
    `double` only; any other scalar type is rejected at compile time with a
    `static_assert` (consistent with FA1, §8.5.6.1), so no geometry type is
    partially supported. All G-7 numerical procedures are **explicitly
    instantiated for `float` and `double`**. This restriction applies to
    `arnsf::geometry` only; the `arnsf::math` templates keep their broader
    `std::floating_point` support (§8.3, §8.4).
  - *`k̂`:* computed by a **single out-of-line function** in the compiled
    sources, used by every `Plane` factory, and stored as a private member.
    The function may be marked non-inlinable if implementation-level
    verification justifies it; other numerical procedures are not required to
    be non-inlinable.
  - *Floating-point flags:* the compiled sources are built with ARNSF's
    floating-point compiler flags (§10.9, `arnsf_apply_build_flags`). This
    makes the G-7 computations use ARNSF's compiled implementation; it does
    **not** strengthen any G-7 guarantee. Bit-identity of `k̂` and of `Plane`
    `operator==` across call sites remains CONDITIONAL on uniform contraction
    (§8.5.6.11), and no bit-identity across compilers or platforms is
    guaranteed (ADR-015: D3 is not a goal).
  - *IPO/LTO:* geometry builds currently use no interprocedural or link-time
    optimization. Enabling it in the future requires a separate verification
    of the floating-point guarantees of §8.5.6.
  - *Test FP2 (ADR-031):* the G-7 bounds must also be tested with floating-point
    contraction enabled (§8.5.7). **Production configuration:** contraction
    stays disabled as required by ADR-015, and ARNSF's normal compiler flags
    are unchanged. **FP2 test configuration:** a dedicated, isolated test build
    of ARNSF itself may enable contraction; this is a narrowly scoped testing
    exception to verify the G-7 bounds under contraction, and it must not
    alter the production configuration or weaken production guarantees.
    Implemented for the procedures that exist (GCC and Clang on x86-64,
    `-O2 -ffp-contract=fast -mfma`; not in sanitizer builds); the tests it runs
    are listed in §8.5.7.
  - *Not decided by G-9:* API shape (G-11), boundary inclusion (G-8),
    parallel segment pairs (G-10), surface variants and measures (G-12);
    shared libraries (ADR-018); C++20 modules (ADR-005).
- Types are templates with `f`/`d` aliases (`Planef`, `Planed`, …), like the
  math types (§8.3), but restricted to `float` and `double` by the scalar-type
  rule above.

#### 8.5.3 Common conventions

These follow existing ARNSF conventions. The one deliberate refinement —
primitives with invariants guarantee them by construction — comes from the
approved decisions G-2 (ADR-026) and G-13 (ADR-027).

- **Frames and units.** A primitive's coordinates are expressed in one frame,
  named by the caller (§8.2); lengths in metres, angles in radians (§8.1). A
  primitive carries no frame identifier. Rigid transformation of primitives:
  §8.5.5.6.
- **Points and directions [G-1, approved].** Points and free vectors are both
  `math::Vector3<T>`; their role is given by the parameter name and contract,
  exactly as `Transform::apply` (points) and `Transform::rotate` (directions) do
  today. A *direction* is a unit `Vector3` (`|‖d‖² − 1| ≤ √ε`, the `isUnit`
  rule of §8.4 applied to vectors, implemented as a `geometry`-internal
  helper; the `math` API is unchanged). There are no separate `Point3` or
  `Direction3` wrapper types.
- **Value semantics.** All primitives are trivially copyable, standard-layout
  value types without allocation, virtual functions or handles (ADR-008 applies
  to simulation objects, not to math values).
- **Construction and invariants.** Two existing math precedents apply:
  - *Validated, non-aggregate types* — like `Matrix3` (§8.4): private data
    members, read-only accessors, no public setters, named factories that
    return `std::optional`, and a valid default state. Invariants are
    guaranteed by construction; no invalid instance can be created through the
    public API. **`Line`, `Ray` [G-2, approved], `Plane`, `Sphere`, `Box` and
    `Capsule` [G-13, approved] use this form.**
  - *Aggregates with public members* — like `Vector3` and `Transform`:
    **`Segment` and `Triangle`** (whose only invariant is finiteness) use this
    form; for them finiteness is a precondition of the operations, checkable
    with `isValid`.
- **No silent normalization [G-2, G-13].** No factory normalizes an input
  vector unless its name says so (`tryNormalizing…`). A factory that takes a
  direction or normal without "Normalizing" in its name validates that the
  vector is already unit length with the `isUnit` rule of §8.4
  (`|‖v‖² − 1| ≤ √ε`) and fails otherwise. Factories that derive a direction
  or normal from points (`tryFromPoints`) normalize the derived vector, which is
  part of their documented definition, not a hidden change of an input.
- **Equality.** `operator==` is exact member-wise IEEE equality
  (representation equality), as for the math types. Geometric equivalence (for
  example two representations of the same plane) is not provided in stage 2.
- **Contracts (§6.3, §6.4).** Functions with preconditions are not `noexcept`
  and check them with assertions: cheap checks with `ARNSF_ASSERT`; invariant
  checks that cost noticeable work on hot query paths (unit directions,
  finiteness of all inputs) with `ARNSF_ASSERT_EXPENSIVE`, as `rotate()` does
  for unit quaternions. Functions without preconditions are `noexcept`.
- **Results.** Queries return values or small result structs. Three kinds of
  "no value" are kept apart:
  - *Construction or validation failure* (invalid input to a factory, a `try`
    operation that is numerically impossible such as `tryNormal` of a
    degenerate triangle): `std::optional` — the existing convention.
  - *Geometric outcomes of an intersection* (no intersection, a point, a line,
    containment, coincidence): a **typed, operation-specific
    `std::variant`** listing only the outcomes possible for that pair of
    primitives (§8.5.5.4) **[G-6, approved]**.
  - Never an `Error`/`Result<T>`, which is reserved for recoverable errors at
    API boundaries (§6.2), and never an exception.
- **No global epsilon (ADR-010).** Every tolerance belongs to one of three
  separate classes (angular, degeneracy, distance), each caller-supplied with
  default 0; the implementation adds only the rounding allowances derived for
  each criterion (§8.5.6, **[G-7, approved; ADR-029]**). `√ε` appears only
  through the `isUnit` rule.

#### 8.5.4 Primitive types

All members are expressed in the caller's frame. "Valid" means the
invariants below hold. `Line`, `Ray`, `Plane`, `Sphere`, `Box` and `Capsule`
are always valid by construction (G-2, G-13). For the aggregates `Segment` and
`Triangle`, finiteness is a precondition of the operations and can be checked
with `isValid(primitive)` (wide contract, `noexcept`).

| Type | Members (in order) | Meaning | Invariants (valid state) | Degenerate but valid | Factories |
|---|---|---|---|---|---|
| Point | `math::Vector3<T>` | A position | Finite | — | — |
| Direction | `math::Vector3<T>` | A unit free vector | Finite, unit length (`√ε` rule) | — | `math::tryNormalize` |
| `Line<T>` | private; accessors `origin()`, `direction()` | Infinite line `{origin + t·direction : t ∈ ℝ}` | Finite; `direction` unit — **guaranteed by construction [G-2]** | — | See "Line and Ray construction" below |
| `Ray<T>` | private; accessors `origin()`, `direction()` | Half-line `{origin + t·direction : t ≥ 0}`; the origin belongs to the ray | Finite; `direction` unit — **guaranteed by construction [G-2]** | — | As `Line` |
| `Segment<T>` | `start`, `end` | Closed segment `{start + t·(end − start) : t ∈ [0, 1]}`; both endpoints belong to it | Finite | `start == end` (a point) | — |
| `Plane<T>` | private; accessors `normal()`, `distance()`; plus a private derived factor `k̂ = 1/‖normal‖` computed from the stored normal by every factory (no accessor, no normalization) **[G-7, ADR-029]** | Hessian normal form `{x : dot(normal, x) = distance}`; `distance` is the stored offset of that equation. The signed distance of the plane from the frame origin along `normal` is `distance/‖normal‖`, which equals `distance` only for an exactly unit normal. Positive side: the half-space `normal` points into | Finite unit `normal` (`isUnit` rule); finite `distance` — **guaranteed by construction [G-13]** | — | See "Plane, Sphere, Box and Capsule construction" below |
| `Triangle<T>` | `a`, `b`, `c` | Closed triangle (interior and edges) with vertices in this order. Its normal is `normalize((b − a) × (c − a))`: the vertices are counter-clockwise when viewed from the side the normal points to (right-hand rule, §8.1) | Finite | Collinear or coincident vertices (zero area) — see §8.5.6 | — |
| `Sphere<T>` | private; accessors `center()`, `radius()` | Closed solid ball `{x : ‖x − center‖ ≤ radius}` | Finite `center`; finite `radius ≥ 0` — **guaranteed by construction [G-13]** | `radius == 0` (a point) **[G-5, approved]** | See below |
| `Box<T>` | private; accessors `pose()`, `halfExtents()` | Closed solid **oriented** box (OBB) **[G-3, approved]**. `pose` (`math::Transform<T>`, box-to-reference frame `T_RB`, §8.2) places the box center at `pose.translation` with edges along the rotated axes; in the box frame the box is `{q : abs(q_i) ≤ halfExtents_i}` | Valid `pose`: finite translation and a finite unit rotation quaternion (`isUnit` rule); every `halfExtents_i` finite and `≥ 0` — **guaranteed by construction [G-13]** | One, two or three zero extents (a rectangle, segment or point) **[G-5, approved]** | See below |
| `Capsule<T>` | private; accessors `segment()`, `radius()` | Closed solid set of points within `radius` of `segment` (a sphere-swept segment) **[G-4, approved]**. No other endpoint or orientation state: axis, length and end caps are derived from `segment` | Valid `segment` (finite endpoints); finite `radius ≥ 0` — **guaranteed by construction [G-13]** | `segment.start == segment.end` (a sphere); `radius == 0` (its central segment); both (a point) **[G-5, approved]** | See below |

An axis-aligned box is a `Box` whose `pose.rotation` is the identity. No
separate general-purpose axis-aligned box (AABB) type is defined in stage 2:
axis-aligned bounding volumes and other collision-specific bounds are stage 4
representations **[G-3, approved]**. Negative radii or half-extents are invalid
**[G-5, approved]**.

**Closed sets [G-8, approved; ADR-033].** Every stage 2 primitive denotes a
closed set: the origin of a ray, both endpoints of a segment, the edges and
vertices of a triangle and the surface of a sphere, box or capsule belong to
it. Degenerate shapes of G-5 are closed lower-dimensional sets without
interior. Boundary contact counts as intersection and is reported through the
result alternatives already defined by G-6 and G-7 (§8.5.5.4); G-8 adds no
alternative, no three-way (inside/on/outside) classification and no tolerance.
How computed values are compared with zero is specified by G-7 (§8.5.6) and is
not changed by G-8.

**The set denoted by a `Box`.** The stored quaternion satisfies `isUnit` but
need not be exactly unit. The box is the set
`{translation + R(q̄)·x : |x_i| ≤ halfExtents_i}`, where `R(q̄)` is the rotation
of the normalized quaternion `q̄ = q/‖q‖`. Every box query computes
`q̂ = math::normalize(pose.rotation)` and rotates with `q̂` and its conjugate;
the stored quaternion is not changed.

**Line and Ray construction [G-2, approved].** Construction never normalizes
silently; normalization is visible in the factory name and reported through
`std::optional` (the `tryNormalize` convention of §8.4):

| Factory | Behaviour |
|---|---|
| `Line<T>::tryNormalizing(origin, direction)` | Returns `nullopt` if `origin` is non-finite or `direction` is zero or non-finite; otherwise a line through `origin` with `direction` explicitly normalized (scaled computation of `tryNormalize`, so tiny or huge finite directions work) |
| `Line<T>::tryNormalizing(origin, direction, minLength)` | Also `nullopt` if `length(direction) < minLength` (absolute, caller-chosen, as `tryNormalize(v, minLength)`) |
| `Line<T>::tryFromPoints(a, b)` | Line through `a` and `b`, direction `b − a` normalized explicitly; `nullopt` if `a == b` or any input is non-finite |
| `Ray<T>::tryNormalizing(origin, direction [, minLength])`, `Ray<T>::tryFromPoints(origin, through)` | Same rules; the ray starts at `origin` / passes through `through` |
| Default constructor | The valid line/ray through the frame origin along +X (`origin = 0`, `direction = unitX`) |

`Line` and `Ray` have no setters and no public members: a new value is created
through a factory. They stay trivially copyable and standard-layout (all
members private), and `operator==` compares the stored members exactly. This
is the smallest change that makes invalid instances impossible while keeping
the value semantics of §8.4; the `Matrix3` precedent shows the form is already
used in `arnsf::math`.

**Plane, Sphere, Box and Capsule construction [G-13, approved].** All
factories return `std::optional` and fail (`nullopt`) on any non-finite input
and on any violated invariant; none normalizes silently:

| Factory | Behaviour |
|---|---|
| `Plane<T>::tryFromPointNormal(point, normal)` | Validates that `normal` is already unit length (`isUnit` rule) — it does **not** normalize; `distance = dot(normal, point)` must be finite |
| `Plane<T>::tryNormalizingFromPointNormal(point, normal [, minLength])` | Explicitly normalizes `normal` (scaled `tryNormalize` computation; optional absolute `minLength`); `nullopt` if it is zero or non-finite |
| `Plane<T>::tryFromNormalDistance(normal, distance)` | Validates a unit `normal` (no normalization) and a finite `distance` |
| `Plane<T>::tryFromPoints(a, b, c [, degeneracy])` | Normal derived by the right-hand rule `(b − a) × (c − a)` and normalized as part of that definition (`tryNormal`); `nullopt` ⇔ the points are degenerate by the DEG procedure or the distance is not finite (§8.5.6.6, **[G-7, ADR-029]**; degeneracy tolerance default 0) |
| `Sphere<T>::tryFromCenterRadius(center, radius)` | Finite `center`, finite `radius ≥ 0` |
| `Box<T>::tryFromPoseHalfExtents(pose, halfExtents)` | Finite `pose.translation`; finite unit `pose.rotation` (`isUnit` rule, validated, not normalized); every half-extent finite and `≥ 0` |
| `Capsule<T>::tryFromSegmentRadius(segment, radius)` | Finite `segment` endpoints; finite `radius ≥ 0` |
| Default constructors | `Plane`: normal `+Z`, distance 0 (the plane `z = 0`). `Sphere`: center at the origin, radius 0. `Box`: identity pose, zero half-extents. `Capsule`: zero-length segment at the origin, radius 0. All are valid states (the zero-size defaults are valid degenerate forms under G-5) |

"Non-finite input" above means the geometric inputs. A `degeneracy` tolerance
follows §8.5.6.0 (finite and not negative, an asserted precondition, so a
factory that takes one is not `noexcept`); its range is that of P1
(§8.5.6.2), `[0, 1]`. A `minLength` argument follows
`math::tryNormalize(v, minLength)`: it is not validated.

No other normalizing factory is defined; the quaternion stored by a `Box` is
never renormalized implicitly. Like `Line` and `Ray`, these types have private
members, read-only accessors and no setters, remain trivially copyable and
standard-layout, and compare members exactly with `operator==`. Operations that
produce new instances (for example `transformed`, §8.5.5.6) preserve the
invariants; §8.5.5.6 states how.

**Degenerate dimensions: operation-specific behaviour [G-5, approved].** Zero
radius and zero half-extents are valid; every stage 2 operation is specified
for them as follows. Later stages specify their own behaviour (for example mass
properties of zero-volume shapes in stage 3).

| Operation | Sphere, `radius == 0` (point) | Box with zero half-extents (rectangle, segment or point) | Capsule, `radius == 0` (segment) or zero-length segment (sphere) |
|---|---|---|---|
| `closestPoint` | The center | Defined: clamping to `±0` along degenerate axes | Defined: closest point of the central segment, or of the sphere |
| `distance` | Distance to the center | Distance to the lower-dimensional box | Distance to the segment, or to the sphere |
| `signedDistance` | Equals `distance` (never negative: no interior) | Never negative (no interior when any half-extent is zero) | `radius == 0`: equals `distance`; zero-length segment: sphere signed distance |
| `contains(p)` (exact) | True only for the center itself | True only for points exactly on the lower-dimensional box | True only for points exactly on the segment (when `radius == 0`) |
| `contains(p, tolerance)` | Defined (`distance ≤ tolerance`); the practical form for degenerate shapes | Defined | Defined |
| `transformed` | Defined | Defined | Defined |
| `isValid` | True | True | True |

Exact containment in a zero-volume shape is mathematically correct but
numerically fragile; callers should use the tolerance overload for degenerate
shapes. No stage 2 operation divides by a radius or half-extent.

#### 8.5.5 Operations (stage 2)

Conventions for this subsection: `p` is a point; *parameter* `t` locates a
point on a line, ray or segment as in §8.5.4. Every operation has the
precondition "all inputs valid" (§8.5.4), checked with
`ARNSF_ASSERT_EXPENSIVE` unless stated otherwise. Argument order follows the
API shape below **[G-11]**.

The numerical procedures, tolerances, certificates and uncertainty bands of
the operations below are specified in §8.5.6 **[G-7, approved; ADR-029]**.
This subsection lists the operations and their results; where the two differ
in detail, §8.5.6 is authoritative.

**API shape [G-11, approved; [ADR-032](DECISIONS.md#adr-032--geometry-public-api-shape-g-11)].**
Implemented so far: factories, accessors, `isValid` and `transformed` of the
primitives; `closestPoint` and `distance` of `Line`, `Ray`, `Segment`,
`Plane`, `Sphere`, `Box` and `Capsule`; `signedDistance` of `Plane`, `Sphere`,
`Box` and `Capsule`; `contains` of `Sphere`, `Box` and `Capsule`;
`isDegenerate`, `tryNormal`, `closestPoint`, `distance`, `tryBarycentric` and
`flipped` of `Triangle`; `intersect` of `Line`, `Ray`, `Segment` and `Plane`
with a `Plane`; `intersect` of `Ray` and `Segment` with a `Triangle`;
`closestPoints` and `distance` of two segments (accepted, 2026-12-16). The other
operations (among them `flipped(Plane)` and the line-pair operations) are
not implemented.

- **Free functions.** Every geometry operation is a free function template in
  `arnsf::geometry`. Factories remain static member functions and accessors
  remain member functions (G-2, G-13); no geometry operation is a member
  function.
- **Scalar type.** Function templates support `float` and `double`; the
  scalar type is deduced from the arguments (ADR-031). G-7-governed
  procedures follow the compiled-source and explicit-instantiation
  architecture of ADR-030 and ADR-031.
- **Argument order.**
  - Point queries: (primitive, point).
  - Pair operations: the primitive whose parameter the result reports comes
    first, following the order of §8.5.4: line, ray, segment, plane,
    triangle.
  - Same-type pairs keep the caller's argument order; the payload's "first"
    and "second" fields (for example `pointOnFirst`, `pointOnSecond`) refer to
    argument positions.
  - `transformed(T_AB, primitive)` takes the transform first (§8.2).
  - There are no reversed-order overloads.
- **Tolerances.** Tolerance parameters come last. Every intersection
  operation has a separate overload taking `IntersectionTolerances<T>` (G-7);
  other operations take their trailing tolerance parameters as specified in
  this subsection.
- **Naming.** Every function that returns `std::optional` is named `try…`;
  predicates are named `is…`; `transformed` and `flipped` keep their names.
  The `try` rule is a naming convention, not permission to introduce new
  operations that return `std::optional`. Accordingly the function
  `barycentric` is named **`tryBarycentric`** (a rename only: its return type
  and the G-7 mathematics are unchanged). The line-pair closest-points
  operation is named `tryClosestPoints` only if it returns `std::optional`;
  its return type and parallel-pair semantics were left to G-10, which
  decides them (ADR-034): it returns `std::optional` and is therefore named
  `tryClosestPoints` (§8.5.5.2). Struct fields named `barycentric` are unchanged.
- **Internal access to private state.** Compiled procedures read private state
  that has no public accessor (such as the `Plane` factor `k̂`) only through
  `detail::PlaneAccess`. The public `Plane` header contains only a forward
  declaration of `detail::PlaneAccess` and a friend declaration; its
  definition exists only in a private header under `libs/geometry/src/`. It
  provides read-only access to the private state that compiled procedures
  need; it exposes no mutation, no construction and no public accessor, does
  not bypass validated construction (G-13), and is an internal implementation
  mechanism, not supported public API.
- **Not decided by G-11:** boundary inclusion (G-8), parallel segment-pair and
  line-pair behaviour (G-10), surface variants and measures (G-12).

##### 8.5.5.1 Projection and closest point to a point

| Operation | Output | Behaviour and edge cases |
|---|---|---|
| `closestPoint(Line, p)` | `PointOnLine<T>{point, t}` | Orthogonal projection; `t = dot(p − origin, direction)` (unit direction) |
| `closestPoint(Ray, p)` | `PointOnLine<T>` | As `Line`, with `t` clamped to `t ≥ 0` |
| `closestPoint(Segment, p)` | `PointOnLine<T>` | Projection clamped to `[0, 1]`. Degenerate segment: `t = 0`, point = `start`. No division by a near-zero length: the clamped formula is used, so near-degenerate segments give a finite result |
| `closestPoint(Plane, p)` | point | The Euclidean projection `p − h_E(p)·normal/‖normal‖`, computed in scaled units and returned in world units (§8.5.6.5); it does not assume an exactly unit normal |
| `closestPoint(Triangle, p)` | `TriangleClosestPoint<T>{point, barycentric}` | Candidates: the closest points of the edges ab, bc, ca, and the face point when the triangle is not degenerate and `p` projects inside all three edges (§8.5.6.6; owner decision, 2026-12-13); a degenerate triangle returns the closest point of its edges. The face candidate is kept unless an edge is strictly closer by computed distance; edge ties follow the order ab, bc, ca. Barycentric coordinates `(u, v, w)` locate the result; `u + v + w = 1` is the mathematical contract, not an exact floating-point equality. Numerical accuracy and representable range: **UNVERIFIED** (§8.5.6.12); no accuracy guarantee is given |
| `closestPoint(Sphere, p)` | point | Closest point of the **solid**: `p` itself if inside; otherwise on the surface toward `p` |
| `closestPoint(Box, p)` | point | `p` transformed into the box frame (`rotate(conjugate(q̂), p − translation)`, §8.5.4). If every local coordinate is within `±halfExtents_i`, `p` itself is returned, unchanged; otherwise each coordinate is clamped and the point is transformed back with `q̂`. `contains` and `signedDistance` use the same local coordinates |
| `closestPoint(Capsule, p)` | point | Closest point of the solid: from the segment's closest point, move toward `p` by `radius` if `p` is outside |

Sphere/box/capsule `closestPoint` refers to the solid; a surface-only variant is
not part of stage 2 **[G-12, approved; ADR-035]**.

**Accuracy and range of the point queries: UNVERIFIED.** This covers
`closestPoint`, `distance`, `signedDistance` and `contains` for `Line`, `Ray`,
`Segment`, `Sphere`, `Box` and `Capsule`. "Exact" in these tables describes the
mathematical contract, not the floating-point result. No bound and no
representable input range is stated; intermediate overflow or underflow can
make a result non-finite or wrong, never undefined behaviour.

##### 8.5.5.2 Distances

| Operation | Output | Behaviour |
|---|---|---|
| `distance(Line \| Ray \| Segment \| Triangle, p)` | `T ≥ 0` | `‖p − closestPoint‖` |
| `signedDistance(Plane, p)` | `T` | Euclidean signed distance `h_E(p) = (dot(normal, p) − distance)/‖normal‖`, positive on the normal side, zero on the plane; computed with the cached factor `k̂` in scaled units and returned in world units, with the error bound of §8.5.6.5 |
| `distance(Plane, p)` | `T ≥ 0` | `abs(signedDistance)` |
| `signedDistance(Sphere \| Box \| Capsule, p)` | `T` | Negative inside, zero on the surface, positive outside (exact Euclidean signed distance) |
| `distance(Sphere \| Box \| Capsule, p)` | `T ≥ 0` | Distance to the solid: `max(signedDistance, 0)` |
| `closestPoints(Segment, Segment)` | `ClosestPointPair<T>{pointOnFirst, pointOnSecond, s, t}`, `s, t ∈ [0, 1]` | See "Segment and line pairs" below **[G-10, approved; ADR-034]** |
| `distance(Segment, Segment)` | `T ≥ 0` | ‖pointOnFirst − pointOnSecond‖ of the pair returned by `closestPoints(Segment, Segment)`, computed with the scaled norm of the S5 row "Norm of a non-unit vector" (§8.5.6.4), never from unscaled component squares. When D2 returns `non-parallel`, SS-A is used and the distance equals D* in exact arithmetic. When D2 returns `parallel`, R2 is used and the distance is at least D* and exceeds it by at most 2σ‖Q₁ − Q₀‖ in exact arithmetic. It can be > 0 for segments that touch. Rounding: UNVERIFIED **[G-10, approved; ADR-034]** |
| `tryClosestPoints(Line, Line)` | `std::optional<ClosestPointPair<T>>`; `s`, `t` are signed lengths in world units | See "Segment and line pairs" below **[G-10, approved; ADR-034]**. Deferred from Stage 2 (ADR-035) |
| `distance(Line, Line)` | — | **Deferred from stage 2** **[G-10, approved; ADR-034]** |

**Segment and line pairs [G-10, approved; [ADR-034](DECISIONS.md#adr-034--closest-points-for-segment-and-line-pairs-g-10-d1d2-evaluation-clarification)].**
The segment-pair operations are implemented (accepted, 2026-12-16); the line-pair
operations are not. Notation: the first segment is `P₀ = first.start`,
`P₁ = first.end`, the second `Q₀ = second.start`, `Q₁ = second.end`; D* is the
exact minimum distance; σ is the sine of the angle between the two directions.
The numerical procedures are specified in §8.5.6.13.

*Contract of `closestPoints(Segment, Segment)`:*

- *Mathematical minimum.* The minimum distance D* between the two closed
  segments always exists. The minimizing pair is unique except when the
  segments are exactly parallel and their projections overlap with positive
  length. The parameter on a zero-length segment is never unique.
- *Numerical classification.* The pair is classified by test D2 with τa = 0
  (§8.5.6.5). "Non-parallel" certifies σ > 0, so the pair is unique.
  - D2 is a numerical classification, not an exact-parallelism test. An
    exactly parallel pair is always classified as parallel.
  - The guarantees are one-way: a `parallel` result implies σ ≤ 6.8285ε; a
    `non-parallel` result implies σ > 1.1715ε.
  - Between these bounds, no classification outcome is guaranteed by the
    derived bounds alone.
- *Non-parallel branch.* Procedure SS-A yields, in exact arithmetic, the
  unique minimizing pair.
- *Parallel branch: a representative.*
  - For exactly parallel segments, R2 attains D*.
  - For non-parallel segments routed to R2, R2 returns a representative pair
    and does not guarantee that it is the minimizing pair; it may coincide
    with the minimizer in particular configurations.
  - In exact arithmetic, its distance satisfies
    D* ≤ d_R2 ≤ D* + 2σ‖Q₁ − Q₀‖.
  - When the minimizing set is not unique, the pair R2 returns is the
    midpoint of the overlap.
- *Zero-length segments* get parameter 0 (G-5).
- *Range.* Results are finite when every input coordinate satisfies
  abs ≤ Ω/4 (CONDITIONAL). This is **not** an asserted precondition: outside
  it, results are unspecified but never undefined behaviour (§8.5.6.0).
- *Floating-point accuracy:* UNVERIFIED.

*Contract of `tryClosestPoints(Line, Line)`:*

- *Stage 2 status:* **deferred from Stage 2** ([ADR-035](DECISIONS.md#adr-035--stage-2-scope-closure)).
  The contract below remains on record unchanged. Its formula and
  computed-magnitude bound have not been derived; no further derivation or
  implementation is required for Stage 2, and the operation is implemented in
  a later stage or a separately approved task. The segment-pair operations
  `closestPoints(Segment, Segment)` and `distance(Segment, Segment)` remain in
  Stage 2.
- `nullopt` is returned exactly when test D1 classifies the directions as
  parallel.
  - This is a numerical classification, not an exact-parallelism test. An
    exactly parallel pair is always classified as parallel.
  - The one-way guarantees are: a `parallel` result implies σ ≤ 3.4159ε; a
    `non-parallel` result implies ‖d₁ × d₂‖ ≥ 0.5852ε.
  - These are separate bounds on different quantities. They do not define a
    single interval for σ or fully characterize the classification in terms
    of σ alone.
- A value means the lines are certified non-parallel, so the pair is unique.
- *Precondition:* every coordinate of `first.origin()` and
  `second.origin()` satisfies abs ≤ B_T/2 (§8.5.6.3), checked by
  `ARNSF_ASSERT`, not in release builds. Under the precondition the exact
  result is representable (PROVEN).
- Finiteness of the computed result: UNVERIFIED. The formula and its bound
  on computed magnitudes are a separate pre-implementation item; the
  operation is not implemented before that item is recorded.
- Accuracy: UNVERIFIED; the problem is inherently ill-conditioned.

*Other rules:*

- No caller-configurable angular tolerance (τa = 0); the derived rounding
  allowances still apply.
- Free function templates for `float` and `double` only (ADR-031). Both
  operations use D1/D2 and are therefore G-7-governed procedures in the
  compiled sources, explicitly instantiated (ADR-030, ADR-031).
- B_T remains the precondition of the intersection queries (§8.5.6.3).
- `closestPoint(Segment, p)` (§8.5.5.1) is not modified by G-10. R2's c₀ and
  c₁ equal its results mathematically; no bitwise relation is claimed.
- **F9 symmetry criterion.** Assume a rule φ that returns a pair from the
  minimizing set M, depends only on M, and commutes with proper rigid
  motions. Then φ must return the midpoint pair, because of the π-rotation
  about the axis that lies in the plane of the lines, is perpendicular to
  them and passes through the centre of M. Without the second assumption,
  other rules exist. This is a design criterion, not a uniqueness theorem.

##### 8.5.5.3 Containment

| Operation | Output | Mathematical contract | Implementation |
|---|---|---|---|
| `contains(Sphere \| Box \| Capsule, p)` | `bool` | True if and only if `p` belongs to the closed set of §8.5.4; points on the surface are contained | Evaluates the defining inequality on floating-point values with zero tolerance (in a form that avoids square roots where practical). Zero tolerance does not mean exact arithmetic |
| `contains(Sphere \| Box \| Capsule, p, tolerance)` | `bool` | True if and only if the mathematical signed distance of `p` is `≤ tolerance` (inclusive). `tolerance` is absolute, in length units, chosen by the caller; a negative `tolerance` is permitted and shrinks the set | Evaluates with floating-point values |

**[G-8, approved; ADR-033].** Numerical status of `contains` — UNVERIFIED. The
mathematical contract above is the definition of `contains`; it is not
weakened or made approximate by the following. How closely the floating-point
result follows that contract has not been analysed: for points near the
boundary, for degenerate shapes (G-5) and for extreme magnitudes the computed
result may differ from the mathematical one, and no bound on that difference
is given. `contains` is not a procedure of §8.5.6: none of the G-7
certificates, uncertainty bands, rounding allowances or tolerance classes
applies to it, and no G-7 guarantee may be inferred for it.

Containment for lines, rays, segments, planes and triangles is "distance ≤
caller tolerance" (inclusive); no dedicated `contains` predicate is provided
for these measure-zero sets **[G-8, approved; ADR-033]**.

##### 8.5.5.4 Intersections with planes and triangles

**Typed result model [G-6, approved; ADR-028; result lists amended by G-7, ADR-029].**
Each intersection operation returns its own `std::variant` alias whose
alternatives are exactly the outcomes possible for that pair of primitives.
There is no universal result structure with optional fields, and an
intersection never reports a construction or validation failure (that is
`std::optional`, §8.5.3). Outcomes chosen by a tolerance test are
classifications within the configured tolerances (§8.5.6.2, P3); their meaning
is defined in §8.5.6.10.

Payload and tag types (all trivially copyable, allocation-free, in
`arnsf::geometry`):

| Type | Payload | Used by |
|---|---|---|
| `NoIntersection` | Empty tag. Returned only when a branch condition of §8.5.6.9 holds: the primitives are then certified disjoint, or the exact configuration lies in the quantified band of that decision (Lemma BC) | Ray/Segment vs. Plane; Ray/Segment vs. Triangle |
| `ParametricPoint<T>` | `t` — parameter of the intersection on the line, ray or segment, in the parameterization of §8.5.4 (for `Line`/`Ray` a signed distance from `origin()`, because the direction is unit); `point` — the intersection point, in world units | Line/Ray/Segment vs. Plane |
| `ContainedInPlane` | Empty tag: the line, ray or segment is parallel to the plane and its origin/start lies in the plane, both within tolerance (§8.5.6.10) | Line/Ray/Segment vs. Plane |
| `ParallelWithinTolerance` | Empty tag: classified parallel, but neither in the plane nor coincident. It makes **no claim of disjointness** (§8.5.6.10) | Line/Ray/Segment vs. Plane; Plane vs. Plane; Ray/Segment vs. Triangle |
| `Line<T>` | The validated `Line` type itself (§8.5.4), created internally with its invariants: `direction() = normalize(first.normal() × second.normal())` (order of the arguments, right-hand rule); `origin()` = the point of the line closest to the frame origin, computed without assuming unit normals (§8.5.6.8) | Plane vs. Plane |
| `CoincidentPlanes` | `sameOrientation` — `dot(first.normal(), second.normal()) > 0` (certified, §8.5.6.5). The planes coincide within the configured tolerances, measured from the frame origin (Lemma J) | Plane vs. Plane |
| `TriangleHit<T>` | `t` (ray/segment parameter), `point`, `barycentric` (`Barycentric<T>`, weights of `a`, `b`, `c`; range and sum per Lemma W, §8.5.6.10) | Ray/Segment vs. Triangle |
| `CoplanarIntersection<T>` | `tEnter`, `tExit` — the set of parameter values `{t in the domain : the point at t lies in the closed triangle}` of the projected ray or segment, for a ray also limited to `t ≤ T_max` (§8.5.6.8, T7), a bound on the distance from the origin to the points of the triangle: for a ray accepted as parallel or in the plane through a tolerance or a large rounding allowance, this limit can shorten the interval or leave none (`NoIntersection`); `0 ≤ tEnter ≤ tExit`, finite; a parameter interval, not a geometric length | Ray/Segment vs. Triangle |
| `DegenerateTriangle` | Empty tag: the triangle is degenerate by the DEG procedure (§8.5.6.6) | Ray/Segment vs. Triangle |

Operation-specific results:

| Operation | Result type | Alternatives |
|---|---|---|
| `intersect(Line, Plane)` | `LinePlaneIntersection<T> = std::variant<ParallelWithinTolerance, ParametricPoint<T>, ContainedInPlane>` | `ParametricPoint`: the line is certified non-parallel and crosses the plane once (any `t`). `ContainedInPlane` / `ParallelWithinTolerance`: classified parallel, origin in / not in the plane. `NoIntersection` is not possible: a certified non-parallel line always meets the plane, and exact parallelism cannot be certified |
| `intersect(Ray, Plane)` | `RayPlaneIntersection<T> = std::variant<NoIntersection, ParametricPoint<T>, ContainedInPlane, ParallelWithinTolerance>` | `NoIntersection`: not parallel and the ray points away from the plane (sign branch, §8.5.6.8). `ParametricPoint`: one crossing with `t ≥ 0` (the origin counts). `ContainedInPlane` / `ParallelWithinTolerance`: classified parallel |
| `intersect(Segment, Plane)` | `SegmentPlaneIntersection<T>`, same four alternatives | `ParametricPoint`: one crossing with `t ∈ [0, 1]` (endpoints count). `NoIntersection`: both endpoints strictly on one side. `ContainedInPlane`: a segment of positive length classified parallel with its start in the plane. `ParallelWithinTolerance`: classified parallel, start not in the plane. A zero-length segment is a point: `ParametricPoint` with `t = 0` if it lies in the plane (criterion P), otherwise `NoIntersection`; it is never `ContainedInPlane` |
| `intersect(Plane, Plane)` | `PlanePlaneIntersection<T> = std::variant<ParallelWithinTolerance, Line<T>, CoincidentPlanes>` | `Line`: certified non-parallel. `CoincidentPlanes`: classified parallel and coincident within tolerance. `ParallelWithinTolerance`: classified parallel, not coincident. `NoIntersection` is not possible (exact parallelism cannot be certified) |
| `intersect(Ray, Triangle)` | `RayTriangleIntersection<T> = std::variant<NoIntersection, TriangleHit<T>, CoplanarIntersection<T>, DegenerateTriangle, ParallelWithinTolerance>` | Procedure T1–T7 of §8.5.6.8; double-sided; domain `t ≥ 0` |
| `intersect(Segment, Triangle)` | `SegmentTriangleIntersection<T>`, same five alternatives | Procedure of §8.5.6.8 (Segment–Triangle); domain `t ∈ [0, 1]` |

Every intersection operation also has an overload taking
`IntersectionTolerances<T>` (§8.5.6.2); the overload without it uses the
defaults (all zero).

Variant usage rules: the first alternative is an empty tag —
`NoIntersection` where it is possible, otherwise `ParallelWithinTolerance` — so
a default-constructed result is valid. Library code inspects results only with
`std::visit`, `std::holds_alternative` or `std::get_if` — never `std::get`,
which throws (§6.5). Callers may use any `std::variant` access.

Zero-length segments: Segment–Plane returns `ParametricPoint{t = 0}` for a
point in the plane (G-6 convention); Segment–Triangle returns
`CoplanarIntersection{0, 1}` for a point in the plane inside the closed
triangle. The interval `{0, 1}` describes the set of parameter values, not a
geometric length (the geometric length is `(tExit − tEnter)·‖end − start‖`).

Intersections of rays, segments or planes with spheres, boxes and capsules, and
overlap tests between solids, are **stage 4** (ray/shape casts, overlap
queries; ROADMAP owner decision D3) and are not part of stage 2.

##### 8.5.5.5 Triangle and plane helpers

| Operation | Output | Behaviour |
|---|---|---|
| `isValid(Triangle)` | `bool` (wide contract) | All coordinates finite; zero-area triangles are valid. `isValid` exists for every primitive; for the types that are valid by construction it returns `true` |
| `isDegenerate(Triangle, degeneracy = 0)` | `bool` | DEG procedure (§8.5.6.6); precondition `isValid` |
| `tryNormal(Triangle, degeneracy = 0)` | `std::optional<Vector3<T>>` | `nullopt` ⇔ degenerate (PROVEN, §8.5.6.6); otherwise the unit normal (right-hand rule) with the error bound of Lemma U |
| `tryBarycentric(Triangle, p, degeneracy = 0)` | `std::optional<Barycentric<T>>`, `Barycentric<T>{u, v, w}` = weights of `a`, `b`, `c` (in §8.5.6.6: `u = λ̂₂`, `v = λ̂₃`, `w = λ̂₁`) | Barycentric coordinates of the projection of `p` onto the triangle plane (§8.5.6.6, Lemma B); `nullopt` ⇔ degenerate under the CONDITIONAL range of §8.5.6.6, otherwise `nullopt` may also mean "not representable" |
| `flipped(Plane)` / `flipped(Triangle)` | same type | Opposite orientation (`-normal, -distance`; vertex order `a, c, b`) |

##### 8.5.5.6 Rigid transformation

`transformed(const math::Transform<T>& T_AB, const Primitive& inB) →
Primitive` (in frame A) for every primitive type. No scaling is supported
(§8.1); radii and half-extents are unchanged. The Point and Direction rows of
§8.5.4 are plain `math::Vector3` values (G-1), not primitive types of their
own, and have no `transformed`: use `Transform::apply` and
`Transform::rotate`, which do not renormalize the rotation as described
below, so a caller who needs a unit direction normalizes the result.

The `isUnit` rule accepts quaternions and directions that are not exactly unit,
and `math::rotate` with such a quaternion is not a rotation: the errors can add
up beyond the tolerance. `transformed` therefore renormalizes explicitly, as
part of its contract:

- `q̂ = math::normalize(T_AB.rotation)` is used for every rotation.
- Points (including `Segment` and `Triangle` vertices, `Line` and `Ray` origins,
  centers and capsule endpoints) become `rotate(q̂, p) + T_AB.translation`.
- A `Line` or `Ray` direction is rotated with `q̂` and normalized again by the
  `tryNormalizing` factory that builds the result (once).
- A `Plane` normal is rotated with `q̂` and normalized again with
  `math::tryNormalize`, giving `n′`.
- A `Plane` offset becomes
  `distance/‖normal‖ + dot(n′, T_AB.translation)`.
- A `Box` rotation becomes `normalize(q̂ * pose.rotation)`; its center is
  transformed as a point.
- A validated result is built through its public factory
  (`Line`/`Ray` `tryNormalizing`, `tryFromNormalDistance`,
  `tryFromCenterRadius`, `tryFromPoseHalfExtents`, `tryFromSegmentRadius`), so
  a `Plane` recomputes `k̂` as every factory does. Under the precondition the
  factory succeeds. It can fail only when a precondition is violated; then
  `transformed` returns the default-constructed value of the type, never
  dereferences an empty `std::optional` and never throws (ADR-011).

Preconditions, checked by `ARNSF_ASSERT`: `T_AB` has a finite translation and a
rotation that satisfies `isUnit`; the primitive is valid; every coordinate of
its points, every component of `T_AB.translation` and a plane offset are
≤ `B_T` in magnitude (§8.5.6.3), which keeps every intermediate far from
overflow. A result may exceed `B_T`. Because of the renormalization, the
identity transform need not return a bitwise equal primitive. Numerical
accuracy: UNVERIFIED.

##### 8.5.5.7 Explicitly not in stage 2

Bounding volumes and their construction, overlap between two solids,
ray/shape casts against sphere/box/capsule, support functions, GJK/EPA/SAT,
convex hulls, triangle meshes, contact points, volume/area/mass/inertia
**[G-12, approved; ADR-035]** (volume and area are deferred to stage 3 with the
mass properties), surface-only closest-point and distance variants **[G-12,
approved; ADR-035]**, swept or continuous queries, spatial partitioning.

#### 8.5.6 Numerical model and guarantees [G-7, approved; ADR-029]

> **Status: APPROVED — PARTLY IMPLEMENTED.** This subsection records G-7
> Revision 9, approved by the owner on 2026-11-22
> ([ADR-029](DECISIONS.md#adr-029--numerical-accuracy-of-stage-2-geometry-tolerances-scaling-certificates-and-uncertainty-bands)), including the
> clarification of regression tests Z-2 and E-1. Implemented: scaling S, DEG,
> `tryNormal`, `tryBarycentric`, the `Plane` factor, factories and point
> queries. `closestPoint(Triangle)` is implemented too and has no G-7
> guarantee (§8.5.6.6). The intersections with planes (criteria A, B and P,
> Plane–Plane) and the ray and segment intersections with triangles (T1–T7,
> with ADR-039) and the segment-pair procedure are implemented; the line-pair
> procedure is not implemented.
> Of the regression tests of §8.5.7, only those of the implemented procedures
> and FP1 have been executed. The labels **PROVEN**, **CONDITIONAL**, **UNVERIFIED** and
> **NOT APPLICABLE** describe the status of the mathematical derivations, not
> of an implementation:
>
> - **PROVEN** — complete derivation under the assumptions of §8.5.6.1.
> - **CONDITIONAL** — proven under an additional, stated precondition.
> - **UNVERIFIED** — not established; no guarantee is given.
> - **NOT APPLICABLE** — does not apply.
>
> Parts of Revision 9 refer to earlier approved revisions for unchanged
> content: the Plane–Plane procedure and Lemmas J and N (Revision 3), the line
> and segment pair tests D1/D2 (Revision 2), and Lemma CL (Revision 6). They are
> recorded here from those revisions without change. Since 2026-12-13 three
> exceptions, all accepted by the owner on that day: the operation order and
> scaling of the Plane–Plane line origin and the `std::fma` part of FA3 follow
> ADR-038; the zero-length segment against a triangle follows ADR-039; and side
> certificates under underflow follow ADR-040 (one group per segment endpoint,
> an η term in criterion P and in the plane side certificates, and rows 13, 27,
> 29 and 39 CONDITIONAL). ADR-040 is implemented in the code and tests of the
> plane and triangle intersections. The owner accepted that implementation and
> geometry part 6 (the triangle intersections) on 2026-12-13. Since 2026-12-14
> the evaluation of the T6 edge allowance follows
> [ADR-041](DECISIONS.md#adr-041--triangle-t6-edge-certificate-evaluation-order-of-e_t-and-its-underflow-count)
> (row 29 stays CONDITIONAL; no code change).

##### 8.5.6.0 General rules

| Topic | Rule |
|---|---|
| Invalid input | `Line`, `Ray`, `Plane`, `Sphere`, `Box` and `Capsule` cannot hold invalid values (G-2, G-13): invalid input is rejected by their factories with `nullopt`. For `Segment`, `Triangle` and plain arguments (points, tolerances), violating the stated preconditions (non-finite values, negative tolerances where not allowed) is a precondition violation: asserted (§8.5.3); with assertions disabled the result is unspecified (may be NaN or meaningless) but never undefined behaviour. `isValid` lets callers check aggregates first |
| Non-finite values | Never valid input. `try` factories return `nullopt` for non-finite geometric input, like `tryNormalize` (tolerance and `minLength` arguments: §8.5.4) |
| Near-zero vectors and directions | Directions are only created through `tryNormalize`-based factories (§8.4: `nullopt` only for zero or non-finite input; optional caller `minLength`). Operations never normalize internally where a clamped or unnormalized formula exists (segments, triangles) |
| Degenerate segment | Exact `start == end` handled as a point; near-degenerate segments are handled by clamping without dividing by a near-zero length |
| Boundary inclusion | Closed sets: endpoints, edges, surfaces included **[G-8, approved; ADR-033]** (§8.5.4). The procedures of §8.5.6.8 use this closed-set convention (a zero computed value counts as inside); their branch conditions, certificates, uncertainty bands and guarantees are those of G-7 and are not changed by G-8 |
| Precision-sensitive computations | Closest points between segments, point–triangle closest point, signed distances to box and capsule use formulations that avoid cancellation where practical (region tests on unnormalized quantities, clamping before square roots); each such function documents its accuracy assumptions in the header and is tested near its degenerate configurations. Their accuracy is not covered by G-7 unless stated in §8.5.6 |
| Determinism | Results depend only on the inputs; ties are broken by documented, deterministic rules, never by iteration order or addresses (§10.9); see also §8.5.6.11 |

##### 8.5.6.1 Floating-point assumptions (FA) and notation

**Assumptions:**

- **FA1.** IEEE 754 binary32 or binary64 (`is_iec559`), round-to-nearest-even,
  `FLT_EVAL_METHOD == 0`.
- **FA2.** No reassociation and no finite-math assumptions: no `-ffast-math`,
  `-fassociative-math`, `-ffinite-math-only` or `/fp:fast`.
- **FA3.** `+ − × / sqrt` are correctly rounded; `ilogb` and `scalbn` are exact.
  `std::fma` is correctly rounded; only the Plane–Plane line origin (§8.5.6.5)
  uses it (owner decision, 2026-12-13, recorded in ADR-038).
- **FA4.** FMA contraction may or may not occur (it is off in ARNSF's own
  builds, §10.9; header code compiled by a consumer may be contracted).

**Enforcement:** public geometry headers `#error` on `__FAST_MATH__`, a nonzero
`__FINITE_MATH_ONLY__`, or `_M_FP_FAST`, and
`static_assert(std::numeric_limits<T>::is_iec559 && FLT_EVAL_METHOD == 0)`.

**Notation:**

- ε = `numeric_limits<T>::epsilon()`, u = ε/2, γₙ = nu/(1 − nu).
- Ω = largest finite value; λ_min = 2^emin.
- Double: p = 53, emin = −1022, emax = 1023. Float: p = 24, emin = −126,
  emax = 127.
- η = 2^(emin−p+5): the underflow allowance in scaled units.
- A hat (^) marks a computed value. ⊕ ⊖ ⊗ ⊘ are rounded operations.
- A subscript *s* marks a value scaled by S (§8.5.6.4). Values without it are in
  world (original) units.

**L0, rounding count [PROVEN].** Every bound is derived by counting the
rounding factors (1 + δ), abs(δ) ≤ u, on each term. An FMA never increases any
term's count, so every bound remains valid under FA4. No guarantee relies on a
rounding being exact; in particular, a computed zero is never taken as
evidence of an exact zero (§8.5.6.9).

**Implemented `dot` [PROVEN].** `math::dot` is `a.x*b.x + a.y*b.y + a.z*b.z`
(§8.4): ((x₁y₁ + x₂y₂) + x₃y₃), 5 rounded operations, at most 3 roundings on
any term. So abs(fl(x·y) − x·y) ≤ γ₃·Σ abs(xᵢyᵢ) ≤ γ₃·‖x‖‖y‖. If one operand is
a computed difference, the bound is γ₄.

##### 8.5.6.2 Principles

- **P1. Three tolerance classes.** `IntersectionTolerances<T>{angular,
  degeneracy, distance}`, every field defaulting to 0. Preconditions: angular
  ∈ [0, ½]; degeneracy ∈ [0, 1]; distance ≥ 0; all finite. `angular` is a
  sine (dimensionless), `degeneracy` a shape ratio (dimensionless), `distance`
  a length. There is no global epsilon (ADR-010); √ε appears only through
  `isUnit` (G-13).
- **P2. Allowances.** Each decision compares a computed quantity Q̂ with
  (τ + R)·Ŝ, where τ is the caller's tolerance and R a rounding allowance
  derived for that criterion (not configurable). Every criterion has three
  guarantees:
  - **G1 (completeness):** abs(Q) ≤ τ·S·(1 − 12u) ⇒ the result is "zero"
    (parallel, in plane, degenerate or coincident).
  - **G2 (certification):** a "nonzero" result ⇒ abs(Q) > τ·S·(1 − 12u),
    Q ≠ 0, and the sign of Q is certified.
  - **Soundness:** a "zero" result ⇒ abs(Q) ≤ τ·S·(1 + 12u) + R′·S.
- **P3. Honesty.** Every decision that returns `NoIntersection` or
  `TriangleHit` has a **branch condition** (what the algorithm tests) and a
  **certificate** (a computable inequality or exact equality implying the
  result is geometrically correct). When the branch condition holds but the
  certificate does not, the exact configuration provably lies in the
  quantified band of that decision (§8.5.6.9). `ContainedInPlane`,
  `CoincidentPlanes`, `CoplanarIntersection` and `ParallelWithinTolerance` are
  classifications within tolerance.
- **P4. Sidedness.** Triangles are double-sided, with no culling. The
  orientation convention is C = (b − a) × (c − a), right-handed; callers
  derive facing from the sign of `dot(direction, normal)`.
- **P5.** Inputs are treated as exact. Nothing is claimed about rounding that
  happened before the call.

##### 8.5.6.3 Supported input range

- **Intersection queries** (Line/Ray/Segment–Plane, Plane–Plane,
  Ray/Segment–Triangle): precondition that the largest absolute coordinate or
  plane distance is ≤ B_T = 2^(emax−p), i.e. 2⁹⁷⁰ ≈ 1.0e292 for double and
  2¹⁰³ ≈ 1.0e31 for float; checked by `ARNSF_ASSERT`, not in release builds.
  Inside B_T every intermediate and result is finite (PROVEN for the mandatory
  procedures of §8.5.6.8; for the computed Plane–Plane line origin by the
  derivation in ADR-038, and for the zero-length segment against a triangle by
  the derivation in ADR-039, given in §8.5.6.8).
- **Queries without that precondition:** `isDegenerate` and `tryNormal` accept
  every finite input. `tryBarycentric`, `Plane::tryFromPoints`, `signedDistance`,
  `distance` and `closestPoint(Plane)` have the conditional ranges stated in
  their sections.
- **All inputs are finite** (precondition or validated construction).

##### 8.5.6.4 Scaling procedure S

**S1. Exponent selection.** A *group* is a set of finite values scaled
together. Let m = max abs over the group, computed exactly.

- **m = 0 (zero branch):** `ilogb(0)` is never called. Each operation defines
  its zero-branch result in the S5 table.
- **m > 0** (normal or subnormal): e = `ilogb(m)` = ⌊log₂ m⌋, and each value
  becomes x_s = `scalbn(x, −e)`, so max abs(x_s) ∈ [1, 2).
- **Non-finite values:** excluded by the preconditions and never produced by
  the proven intermediates; checked builds assert this.

**S2. Exactness.** Scaling up (e < 0) is always exact, subnormal inputs
included. Scaling down is exact unless a result falls below λ_min; such a
component carries absolute error ≤ 2^(emin−p) in scaled units, which η covers.
A nonzero component becomes zero only if abs(x) < m·2^(emin−p); its
contribution is then below η. It is negligible against an allowance only if
that allowance carries η or is bounded below, for example by the norm of a
vector that sets the group's exponent (ADR-040). Precision lost before the call
is not recovered.

**S3. Overflow.** Scaled group values are < 2, so the intermediates are
bounded. `scalbn(τd, −e)` can overflow to +∞ only when τd > Ω·2^e; treating the
comparison as "within tolerance" is then exact. Underflow of τd_s is absorbed
by η.

**S4. Fast path.** Without overflow or underflow, scaling by a power of two
commutes with every rounded operation, so an implementation may skip scaling;
results are then bitwise identical under the same contraction pattern and
otherwise satisfy the same bounds.

**S5. Groups and zero branches**

| Operation | Values scaled together | Zero branch |
|---|---|---|
| Norm of a non-unit vector v | v | ‖v‖ = 0 |
| DEG (degeneracy, `tryNormal`, triangle queries) | e₁ = b − a, e₂ = c − a, e₃ = c − b (exponent k) | degenerate |
| Criterion B | d̂ = end − start | zero-length segment, handled earlier |
| Point vs. plane (criterion P, `signedDistance`, `closestPoint(Plane)`) | x, dist (τd with the same exponent in criterion P) | x = 0 and dist = 0 ⇒ signedDistance = 0 and closestPoint = x |
| Segment–Plane endpoint sides (ADR-040) | each endpoint its own group {x_j, dist} (exponent e_j) | x_j = 0 and dist = 0 ⇒ ŝd_j,s = 0 |
| Line/Ray–Plane side and parameter | o, dist; d (unit) is not scaled | ĥ_s = 0 ⇒ t̂ = 0 |
| Plane–Plane coincidence | d₁, d₂; τd | d₁ = d₂ = 0 ⇒ coincident, if parallel |
| Plane–Plane line origin (ADR-038) | d₁, d₂; the normals are not scaled | d₁ = d₂ = 0 ⇒ p₀ = 0 |
| Triangle in-plane test and ray side test | o − a (exponent j_q); τd | o = a ⇒ ĥ_s = 0, and h(o) = 0 exactly (vertex coincidence) |
| Segment–Triangle endpoint sides (ADR-040) | start − a (exponent j₀); end − a (exponent j₁) | x_j = a ⇒ ĥ_j,s = 0 |
| Segment–Triangle, zero length (ADR-039) | x − a, x − b, x − c (exponent j_r); edges use the DEG exponent k | not reachable |
| Edge tests Tᵢ | {w₁, w₂, w₃} share exponent j_w (wᵢ = vᵢ − o); the edges gᵢ use the DEG exponent k; a segment's d̂ uses exponent j_d; a ray's unit direction is not scaled (j_d := 0) | wᵢ = 0 ⇒ T̂ᵢ = 0 exactly |
| Coplanar clipping | each 2D edge vector, for its own normalization; all other T7 quantities in world units | not applicable |
| Plane factor k̂ | none (the normal is approximately unit) | not applicable |
| D1 (Line–Line parallel test) **[G-10, ADR-034]** | none: the unit directions are not scaled | not applicable |
| D2 and the segment-pair procedure (§8.5.6.13) **[G-10, ADR-034]** | û = P₁ ⊖ P₀, v̂ = Q₁ ⊖ Q₀ and r̂ = P₀ ⊖ Q₀ each form their own group (exponents e_u, e_v, e_r); in a mixed pair only the segment direction is scaled | û = 0 ⇔ P₀ = P₁: zero-length segment, handled before D2 (likewise v̂); r̂ = 0 ⇒ r_s = 0 and e_r := 0 |

**S6. Scale invariance [CONDITIONAL].** If every input of a query is
multiplied by 2ᵐ and every scaled input is exactly representable, the scaled
intermediates and the classification are bitwise identical, provided
contraction is applied identically. Nothing is claimed for scale factors that
are not powers of two, nor for rotations or translations.

**S7. Units of results [PROVEN].** Every public length or position result is
returned in world units: `signedDistance`, `distance`, `closestPoint`,
`ParametricPoint` t and point for lines and rays, the `Line` origin,
`TriangleHit` t and point, and `CoplanarIntersection` t for rays. A value
computed in scaled units with group exponent e is returned as
`scalbn(value_s, e)`; that step is exact unless the result is subnormal (then
it adds ≤ 2^(emin−p)) or overflows (excluded by the stated ranges). Scale-free
results are never rescaled: classifications, comparisons, sign tests, segment
parameters t ∈ [0, 1], barycentric weights and ratios of quantities in the
same scaled units. **Mixing rule:** every sum, difference or comparison
combines only operands in the same units, and an error bound derived in
scaled units is converted to world units with the same factor as the quantity
it bounds.

##### 8.5.6.5 Plane, plane operations and parallelism criteria

**Representation (G-13 with the cached factor).** A `Plane` stores the normal
n, validated by `isUnit`, so abs(m − 1) ≤ √ε/2 + ε where m = ‖n‖ [PROVEN]; the
distance dist; and the private derived factor k̂ = 1 ⊘ fl(√fl(n·n)). k̂ is
computed by one private helper from the **stored** normal in every factory,
the normalizing ones included; it is never assumed to be 1. The default plane
(normal (0, 0, 1), distance 0) has k̂ = 1, which equals that formula. Plane
stays trivially copyable and standard-layout; `operator==` compares members,
which is equivalent to comparing (n, dist) under FA with uniform contraction.
No public accessor or normalization is added.

**Lemma K [PROVEN].** abs(k̂·m − 1) ≤ 3.7u: fl(n·n) = m²(1 + θ) with
abs(θ) ≤ γ₃; the square root contributes 1.5u + u and the reciprocal u, plus
second-order terms.

**Symbols.** For a point x, use the group {x, dist} with exponent e:
h(x) = n·x − dist (positive on the normal side), h_E(x) = h(x)/m (Euclidean
signed distance), Σ(x) = Σ abs(nᵢxᵢ); scaled counterparts
h_s = 2^−e·h, h_E,s = 2^−e·h_E, Σ_s = 2^−e·Σ hold exactly.

| Operation | Computation | Guarantee | Status |
|---|---|---|---|
| `signedDistance(P, x)` | ŝd_s = (fl(n·x_s) ⊖ dist_s) ⊗ k̂; ŝd = scalbn(ŝd_s, e) | abs(ŝd − h_E) ≤ 6u·abs(h_E) + 1.51ε·Σ/m + η·2^e + 2^(emin−p) | PROVEN |
| | | Finite when every coordinate and dist ≤ Ω/4 (abs(ŝd) ≤ 2.75·max) | CONDITIONAL |
| `distance(P, x)` | abs(ŝd) | Same bound | PROVEN |
| `closestPoint(P, x)` | q_s,i = x_s,i ⊖ (ŝd_s ⊗ (nᵢ ⊗ k̂)); qᵢ = scalbn(q_s,i, e) | The distance from q̂ to the plane is ≤ 7ε·(‖x‖ + abs(h_E)) + 2η·2^e + 2^(emin−p+1) | PROVEN |
| | | Finite when inputs ≤ Ω/4 (≤ 0.94Ω) | CONDITIONAL |
| A: Line/Ray–Plane parallel | abs(fl(n·d)) ⊗ k̂ ≤ τa ⊕ 2ε | G1, G2; soundness σ ≤ τa(1+12u) + 3.6ε, where σ is the sine of the angle between the line and the plane | PROVEN |
| B: Segment–Plane parallel | abs(fl(n·d̂_s)) ⊗ k̂ ≤ (τa ⊕ 4ε) ⊗ N̂(d̂_s) | G1, G2; soundness σ ≤ τa(1+12u) + 6.1ε | PROVEN |
| P: point in plane | in scaled units: abs(ŝd_s) ≤ τd_s ⊕ ((2ε ⊗ (Σ̂_s ⊗ k̂)) ⊕ η) (ADR-040), where Σ̂_s = (abs(n_x x_s,x) + abs(n_y x_s,y)) + abs(n_z x_s,z) | G1 (an exact on-plane point is always "in plane"), G2; soundness abs(h_E) ≤ τd(1+12u) + 3.6ε·Σ/m + 2η·2^e | CONDITIONAL (underflow step is a term count; row 13) |

Derivations: every operation runs in scaled units, where the Revision 4
analysis gives abs(ŝd_s − h_E,s) ≤ 6u·abs(h_E,s) + 1.51ε·Σ_s/m + η (underflow
contributions ≤ 8·2^(emin−p) ≤ η); multiplying by 2^e converts exactly, and
`scalbn(ŝd_s, e)` adds ≤ 2^(emin−p) only for a subnormal result.
`closestPoint` uses only the scaled ŝd_s with the scaled x_s; in exact
arithmetic q = x − h_E·n/m. For B, the dot product with a difference operand
has error ≤ γ₄·m‖d‖; k̂ contributes 3.7u, N̂ 3.6u and the threshold rounding
2u; G1 holds because σ(1 + 9.3u) + 2.01ε ≤ (τa + 4ε)(1 − 2u) whenever
σ ≤ τa(1 − 12u).

**Underflow in criterion P and in the plane side certificates** ([ADR-040](DECISIONS.md#adr-040--side-certificates-under-underflow-one-exponent-per-segment-endpoint-and-an-underflow-term-for-planes)).
Σ is componentwise: a large component along a direction with nᵢ = 0 sets the
exponent and adds nothing to Σ, so the threshold 2ε ⊗ (Σ̂_s ⊗ k̂) can fall below
the underflow error of ŝd_s, also for a single point. With μ = 2^(emin−p)
(η = 32μ) that error is at most 8μ. Underflow in computing the threshold loses
at most μ·(1 + 6·2^(1−p)) against the margin of 24μ; a subnormal sum with η is
exact, and for a normal 2ε ⊗ (Σ̂_s ⊗ k̂) the rounding of the sum is covered by
the relative slack between 2ε·Σ̂_s·k̂ and 1.51ε·Σ_s/m. Hence a wrong sign of
ŝd_s implies abs(ŝd_s) ≤ 1.51ε·Σ_s/m + 8μ, which is below the threshold; an
exactly on-plane point is "in plane"; and the soundness and band terms are
2η·2^e. The underflow step is a term count (CONDITIONAL).

**Line and segment pair parallelism (Revision 2; used by `closestPoints`,
whose parallel rule is G-10).** With L-cross (§8.5.6.7), and d₁, d₂ the
directions (unit for lines, computed differences for segments, scaled by S):

| Test | Condition for "parallel" | Rounding bound | Status |
|---|---|---|---|
| D1: Line–Line | fl‖d₁ × d₂‖ ≤ τa ⊕ 2ε | √2·γ₂ ≈ 1.42ε | PROVEN |
| D2: pairs with a segment | fl‖d̂₁ × d̂₂‖ ≤ (τa ⊕ 4ε) ⊗ N̂(d̂₁) ⊗ N̂(d̂₂) | √2·γ₄ ≈ 2.83ε (√2·γ₃ ≈ 2.12ε for a mixed pair) | PROVEN |

The solver for segment pairs uses ‖d̂₁ × d̂₂‖² as its denominator, not
1 − cos². The classification semantics of D1/D2 for closest points is
decided by G-10 (§8.5.5.2, ADR-034).

**D1/D2 evaluation clarification [G-10, approved; ADR-034; supplements
ADR-029].** The D1/D2 formulas, thresholds and rounding bounds above are
unchanged. Their evaluation is specified as follows:

- **K1 (scaling groups).** As in the S5 rows for D1 and D2 (§8.5.6.4): D1
  does not scale the unit directions; D2 scales û, v̂ (and, in the
  segment-pair procedure, r̂) each by its own exponent.
- **K2 (norms).** fl‖Ĉ‖ and N̂(·) in D1/D2 are computed by the S5 row "Norm of
  a non-unit vector".
- **K3 (underflow).** The D1/D2 cross products carry the η underflow
  allowance (S2).
- **K4 (range).** Segment-pair operations: conditional finiteness range
  abs ≤ Ω/4 for every input coordinate (not an asserted precondition). Line
  pairs: asserted precondition abs ≤ B_T/2 on the origins (§8.5.5.2).
  Intersection queries: B_T, unchanged (§8.5.6.3).
- **K5 (derived one-way guarantees, τa = 0).** Recorded with conservative
  constants valid for binary32 and binary64:

  | Test | `parallel` implies | `non-parallel` implies |
  |---|---|---|
  | D2 | σ ≤ 6.8285ε | σ > 1.1715ε |
  | D1 | σ ≤ 3.4159ε | ‖d₁ × d₂‖ ≥ 0.5852ε |

  σ is the sine of the angle between the exact directions. The D1 lower
  bound is a bound on ‖d₁ × d₂‖, not on σ: the two D1 bounds are separate
  bounds on different quantities and do not define a single interval for σ.
  None of these guarantees is bidirectional. G1 holds for both tests: exactly
  parallel nonzero directions are classified `parallel`. Exact values of the
  derived bounds (binary64 / binary32): 6.8284271ε / 6.8284303ε,
  1.1715729ε / 1.1715697ε, 3.4142136ε / 3.4158828ε, 0.5857864ε / 0.5852973ε;
  the recorded constants are rounded outward. Derivation: §8.5.6.13, P7.
  Status: CONDITIONAL on K1–K4; PROVEN with K1–K4 recorded here
  (guarantee rows 50–51).

**Plane–Plane (Revision 3).** Planes P₁ = {n₁·x = d₁} and P₂ = {n₂·x = d₂}.
Exact quantities: mᵢ = ‖nᵢ‖, M = m₁m₂, C = n₁ × n₂, σ = ‖C‖/M (sine of the
angle between the normals), V = d₂n₁ − d₁n₂, g = ‖V‖/M (distance between the
planes' points nearest the frame origin), δᵢ = dᵢ/mᵢ, W = abs(d₂)m₁ + abs(d₁)m₂
(W/M = abs(δ₁) + abs(δ₂)). The planes coincide exactly ⇔ C = 0 and V = 0; the
test needs no orientation sign and is invariant under positive rescaling of
either (nᵢ, dᵢ), so it does not assume unit normals.

| Step | Computation |
|---|---|
| PAR | sᵢ = (nᵢx² + nᵢy²) + nᵢz²; m̂ᵢ = √sᵢ; M̂ = m̂₁·m̂₂; Ĉ = n₁ × n₂ (component formula of L-cross); N̂ = √((Ĉx² + Ĉy²) + Ĉz²); parallel ⇔ N̂ ≤ (τa ⊕ 2ε) ⊗ M̂ |
| ORIENT (only if PAR) | ĉ = (n₁x·n₂x + n₁y·n₂y) + n₁z·n₂z; sameOrientation ⇔ ĉ > 0 |
| COIN (only if PAR) | If d₁ = d₂ = 0: coincident. Otherwise group {d₁, d₂} with τd (exponent from max(abs(d₁), abs(d₂))): V̂j = d′₂·n₁j − d′₁·n₂j; P̂ = √((V̂x² + V̂y²) + V̂z²); Ŵ = abs(d′₂)·m̂₁ + abs(d′₁)·m̂₂; coincident ⇔ P̂ ≤ (τ′d ⊗ M̂) ⊕ (2ε ⊗ Ŵ) |
| Line (if not PAR) | direction normalize(Ĉ); origin p₀ = (C × V)/‖C‖², valid for non-unit normals (n₁·p₀ = d₁, n₂·p₀ = d₂, p₀·C = 0); operation order and scaling below |

**Line origin, operation order and scaling** (owner decision, 2026-12-13;
recorded in [ADR-038](DECISIONS.md#adr-038--planeplane-line-origin-operation-order-scaling-and-stdfma)). (C × V)/‖C‖² is the same expression as
(d₁(n₂ × C) − d₂(n₁ × C))/‖C‖². `d₁, d₂` are scaled together by one power of
two (group {d₁, d₂}); zero branch d₁ = d₂ = 0: p₀ = 0; normals are not scaled;
p₀ is returned with `scalbn`. The components of the C and V used for p₀ are
differences of products ab − cd computed with Kahan's algorithm
(w = c ⊗ d, e = fma(−c, d, w), f = fma(a, b, −w), result f ⊕ e); C × V,
‖C‖² = (Cx² + Cy²) + Cz² and the quotient are ordinary arithmetic. The
direction stays normalize(Ĉ) with the Ĉ of PAR. The computed p₀ is finite
inside B_T by the derivation in ADR-038: ‖p̂₀‖ ≤ (1 + 16u)·‖p₀‖ plus
negligible underflow terms. This bounds the magnitude only; accuracy stays
UNVERIFIED.

Guarantees (preconditions τa ∈ [0, ½], τd ≥ 0 finite):

| Id | Statement | Status |
|---|---|---|
| P-G1 | σ ≤ τa(1 − 12u) ⇒ PAR (in particular exactly parallel normals) | PROVEN |
| P-G2 | Not PAR ⇒ σ > max(τa(1 − 12u), 0.58ε): the planes truly intersect in a line | PROVEN |
| P-S | PAR ⇒ σ ≤ τa(1 + 12u) + 3.5ε | PROVEN |
| O | PAR ⇒ sameOrientation = sign(n₁·n₂) (σ < 0.51 gives abs(n₁·n₂) > 0.86·M; the dot-product error is ≤ γ₃·M) | PROVEN |
| C-G1 | Exactly coincident ⇒ PAR and COIN for any tolerances; PAR and g ≤ τd(1 − 12u) ⇒ COIN | PROVEN |
| C-G2 | PAR and not COIN ⇒ g > τd(1 − 12u) | PROVEN |
| C-S | COIN ⇒ g ≤ τd(1 + 12u) + 3.1ε·(abs(δ₁) + abs(δ₂)) | PROVEN |
| Range | `Line` origin finite inside B_T: ‖p₀‖ ≤ (abs(δ₁) + abs(δ₂))/σ < 0.86Ω | PROVEN |
| Accuracy of the `Line` result | — | UNVERIFIED |

**Lemma J (exact) [PROVEN].** For every x in P₁: dist(x, P₂) ≤ g + ‖x‖·σ, and
symmetrically. **Lemma N (exact) [PROVEN].** g² = dist(foot₁, P₂)² + δ₁²σ², so
any common point x satisfies ‖x‖ ≥ g/σ − min(abs(δ₁), abs(δ₂)).

Underflow and overflow: normal components are ≤ 1.01, so PAR and ORIENT cannot
overflow; underflowed products add ≤ 2√3·2^(emin−p), absorbed by the
≥ 0.58ε·M slack. After scaling, the larger abs(d′) lies in [1, 2), so COIN
cannot overflow; underflow of the smaller d′ and of τ′d is absorbed by the
2ε·W′ slack; τ′d overflowing to +∞ gives COIN, which is then correct.

##### 8.5.6.6 Triangles

**`isValid(tri)`.** All coordinates finite; zero-area triangles are valid.

**DEG(tri, τdeg) [PROVEN for every finite input].**

1. Compute e₁, e₂, e₃. If a difference overflows, halve the vertices and
   repeat (never needed inside B_T).
2. Scale the edges with S, exponent k (zero branch: degenerate).
3. Compute Ĉs = e₁s × e₂s, N̂ = ‖Ĉs‖ and L̂s² = max over i of ‖eᵢs‖².
4. The triangle is degenerate ⇔ N̂ ≤ (τdeg ⊕ 4ε) ⊗ L̂s².

Guarantees: ‖Ĉs − C_s‖ ≤ √2·γ₄·‖e₁s‖‖e₂s‖ + η; G1 and G2 hold for
ρ = ‖C‖/L², with ½·sin θ_min ≤ ρ ≤ sin θ_min; a non-degenerate result ⇒ C ≠ 0,
the angle between Ĉ and C is below 90°, and N̂ > 4ε(1 − 2u)·L̂s².

**Lemma U [PROVEN].** With n̂ = Ĉs ⊘ N̂ and ν = C/‖C‖:
‖n̂ − ν‖ ≤ δ̂_n := 6ε·L̂s²/N̂ + 2ε (from ‖a/‖a‖ − b/‖b‖‖ ≤ 2‖a − b‖/‖b‖,
‖Ĉs − C_s‖ ≤ 2.83ε(1 + cu)L_s² + η, ‖Ĉs‖ ≥ N̂(1 − 2.6u),
L_s² ≤ L̂s²(1 + γ₅), 3.6u from normalization, and 2η/N̂ ≪ ε).

**`tryNormal(tri, τdeg)` [PROVEN].** Returns `nullopt` ⇔ DEG says degenerate.
Otherwise it returns n̂: finite, satisfying `isUnit`, with ‖n̂ − ν‖ ≤ δ̂_n.

**`Plane::tryFromPoints(a, b, c, τdeg)`.** normal = `tryNormal`,
dist = fl(n̂·a), k̂ = f(n̂). `nullopt` ⇔ degenerate or dist not finite
[PROVEN]. dist is finite when a's coordinates are ≤ Ω/2 (abs(fl(n̂·a)) ≤ 0.87Ω,
partial sums ≤ 0.71Ω), so `nullopt` ⇔ degenerate under that condition
[CONDITIONAL].

**`tryBarycentric(tri, x, τdeg)`.**

1. Run DEG; return `nullopt` if degenerate.
2. rᵢ = x − vᵢ, scaled with exponent k. Where step 1 of DEG halved the
   vertices to avoid overflow, x is halved too, so that rᵢ = x/2 − vᵢ/2 is in
   the frame of the edges (owner, 2026-12-13).
3. f̂ᵢ = fl(n̂ · fl(ĝᵢs × rᵢs)) for the edges gᵢ ∈ (b − a, c − b, a − c).
4. The weight of the vertex opposite edge i is λ̂ᵢ = f̂ᵢ ⊘ N̂ (not
   renormalized).
5. Return `nullopt` if any intermediate is not finite.

- `nullopt` ⇔ degenerate [CONDITIONAL] on coordinates ≤ Ω/2 and
  ‖x − a‖ ≤ 2^⌊emax/4⌋·L; outside these conditions `nullopt` may also mean
  "not representable" (callers distinguish with `isDegenerate`).
- **Lemma B [PROVEN].** abs(λ̂ᵢ − λᵢ) ≤ E_λ,i := (E_f,i/N̂ + abs(λ̂ᵢ)(κ + u))/(1 − κ),
  κ = δ̂_n/2 + 1.4ε (< 0.76), E_f,i = (δ̂_n + 5ε)·Ĝᵢ·N̂(rᵢ)·(1 + 8u) + η.
- Σλ = 1 in exact arithmetic; abs(Σλ̂ − 1) ≤ Σ E_λ,i. Lemma B applies only to
  this function, not to `TriangleHit`.

**`closestPoint(Triangle, x)`** (owner decision, 2026-12-13; §8.5.9).
Behaviour as in §8.5.5.1. Compiled with ARNSF's floating-point flags and
explicitly instantiated for `float` and `double`; G-7 gives no guarantee for
it. Accuracy and range are **UNVERIFIED**.

1. Candidates: the closest points of the edges ab, bc and ca, each a
   projection clamped to [0, 1]; plus the face point, only if DEG(tri, 0)
   says not degenerate and the projection of x lies inside all three edges.
2. The face candidate, when it exists, is kept unless some edge is strictly
   closer (computed distance). Among the edges the order is ab, bc, ca; a later
   edge replaces an earlier one only if strictly closer.
3. Only positive values are divisors; no finite input leads to 0/0.
4. The weights are non-negative; on an edge the weight of the opposite vertex
   is exactly 0 for an edge candidate (a face candidate kept on a tie can have
   a tiny positive weight there). An exact floating-point sum of 1 is not
   promised. (Restriction of the exact 0 to edge candidates: confirmed by the
   owner, 2026-12-13.)

Implementation choices within that decision (not part of it, and not
guarantees): if a coordinate of the vertices or of x exceeds Ω/4 in magnitude,
the computation is done in quarters and the point and distance are multiplied
back; on an edge, the edge vector and x − start are scaled separately by
powers of two; the face test uses fᵢ = fl(Ĉs · fl(ĝᵢs × rᵢs)), rᵢ = x − vᵢ
scaled by a common power of two, with fᵢ ≥ 0 as inside and weights fᵢ/Σf (no
face candidate if Σf is not positive); a computed point is limited to the
coordinate range of its edge or triangle; distances are computed with the
scaled norm. When x is very far from the triangle, the computed distances can
round to one value, and the order of step 2 then decides.

##### 8.5.6.7 Common lemmas

| Lemma | Statement | Status |
|---|---|---|
| L-cross | Each cross-product component has error ≤ γ₂(abs(p) + abs(q)), or γ₄ for difference operands; the error vector is ≤ √2·γ·‖a‖‖b‖ (because ‖w‖ ≤ √2·‖a‖‖b‖) | PROVEN |
| L-norm | A norm computed under S equals ‖v‖(1 + θ) with abs(θ) ≤ 2.6u, plus η relative | PROVEN |
| L-ratio (R) | If abs(â − a) ≤ E_a, abs(b̂ − b) ≤ E_b < abs(b̂) and x̂ = â ⊘ b̂, then sign(b) = sign(b̂) and abs(x̂ − a/b) ≤ (E_a/abs(b̂) + abs(x̂)(β + u′))/(1 − β), with β = E_b/abs(b̂) and u′ = u/(1 − u) | PROVEN |
| L-plane | With A_E := 4ε + 8ε·L̂s²/N̂, s = ν·d and h(x) = ν·(x − a), each evaluated in its S5 group (that of x − a holds no other point, ADR-040; N̂ is the scaled norm of S5): abs(ŝ − s) ≤ A_E·N̂_d and abs(ĥ − h) ≤ A_E·N̂(x − a), both sides in the same scaled units | PROVEN |

**L-scale (exact) [PROVEN].** In world units let wᵢ = vᵢ − o,
gᵢ = v_{i+1} − vᵢ, d the ray's unit direction or end − start for a segment,
and Tᵢ := d · (wᵢ × gᵢ). With w_{i,s} = 2^(−j_w)·wᵢ, g_{i,s} = 2^(−k)·gᵢ,
d_s = 2^(−j_d)·d and **J := j_w + k + j_d** (j_d := 0 for Ray–Triangle):
T_{i,s} := d_s·(w_{i,s} × g_{i,s}) = 2^(−J)·Tᵢ exactly, and s_s = 2^(−j_d)·s.
J is the same for all three edges; 2^J > 0, so signs are preserved.

**L-identity [PROVEN].** Let s = ν·d ≠ 0, p* = o + t*·d with t* = −h(o)/s,
and fᵢ(x) := ν·(gᵢ × (x − vᵢ)). Then (i) Tᵢ = s·fᵢ(p*) in world units, and
(ii) T_{i,s} = 2^(−J)·s·fᵢ(p*) = s_s·2^(−(j_w+k))·fᵢ(p*) in scaled units.
fᵢ(x) = ‖gᵢ‖ × the signed in-plane distance from x to edge line i, positive
inside; Σfᵢ = ‖C‖ in the plane; the barycentric weight of the opposite vertex
is fᵢ/‖C‖. Units: fᵢ is [L²]; for a ray s is dimensionless and Tᵢ is [L²]; for
a segment s is [L] and Tᵢ is [L³].

**L-triple [PROVEN].** T6 computes T̂ᵢ = fl(d̂_s · fl(ŵ_{i,s} × ĝ_{i,s})). In
scaled units: abs(T̂ᵢ − T_{i,s}) ≤ E_T,i := 6ε·N̂_{d,s}·N̂_{w_i,s}·N̂_{g_i,s} + η,
with N̂_{d,s} := 1 for a ray (actual error ≤ 4.33ε for a ray, 4.83ε for a
segment, times the norms). In world units:
abs(2^J·T̂ᵢ − Tᵢ) ≤ 2^J·E_T,i ≤ 6ε(1 + 12u)·‖d‖·‖wᵢ‖·‖gᵢ‖ + 2^(J+1)·η.
(2^J·T̂ᵢ is never computed in floating point; the conversion is a statement
about real numbers.)

The certificates of §8.5.6.9 use the allowance as computed
([ADR-041](DECISIONS.md#adr-041--triangle-t6-edge-certificate-evaluation-order-of-e_t-and-its-underflow-count)):
Ê_T,i := (((6ε ⊗ N̂_{d,s}) ⊗ N̂_{w_i,s}) ⊗ N̂_{g_i,s}) ⊕ η, with the scaled
norms of S5 of the computed scaled vectors and N̂_{d,s} := 1 for a ray; a
certificate compares strictly. Where §8.5.6.9 and the tests of §8.5.7 write
E_T,i in a certificate or in a certificate's failure, they mean this value.

**Lemma SC, side certificates [PROVEN].** For a point x and the S5 group
{x − a}, which holds no other point (ADR-040: each endpoint of a segment has its
own group), write E_x := A_E·N̂(x − a)_s, with N̂ the scaled norm of S5, in the
same scaled units as ĥ_s(x).

1. **Certified sign.** If abs(ĥ_s(x)) > E_x, then sign(h(x)) = sign(ĥ_s(x))
   and h(x) ≠ 0 (L-plane; h_s = 2^(−j)·h(x) with 2^(−j) > 0).
2. **Certified zero.** If x equals one of the vertices a, b or c in every
   component (exact floating-point equality), then h(x) = 0 exactly: every
   vertex lies in its own triangle's plane. In particular x = a ⇔ the group
   {x − a} is zero.
3. **Uncertain.** Otherwise the side of x is not certified; a computed zero
   ĥ_s(x) = 0 belongs here. Band: abs(h(x)) ≤ 2.01·A_E·‖x − a‖ (world units;
   the 2.01 covers N̂(x − a)_s·2^j ≤ ‖x − a‖(1 + 3.7u) and the underflow in
   L-plane).
4. **Along the line.** With direction d and s ≠ 0, x + τ·d meets the plane at
   τ = −h(x)/s, at world distance abs(h(x))/sin θ from x, where θ is the angle
   between the line and the plane. In case 3 the crossing lies within
   2.01·A_E·‖x − a‖/sin θ of x.

No exact zero other than vertex coincidence can be certified under FA without
exact predicates (§8.5.6.12).

##### 8.5.6.8 Intersection procedures

Steps run in this order: degeneracy (triangles only), zero-length segments,
the parallel test, then the branches. ĥ_s is the computed signed height in its
S5 group, positive on the normal side: fl(n·o_s) ⊖ dist_s for planes,
n̂·(o − a)_s for triangles.

**Line–Plane.** Criterion A parallel: P(origin) → `ContainedInPlane`,
otherwise `ParallelWithinTolerance`. Not parallel: ŝ = fl(n·d),
t̂ = scalbn(−ĥ_s ⊘ ŝ, e), point o ⊕ t̂ ⊗ d → `ParametricPoint`. Inside B_T,
abs(t̂) ≤ 1.4·2^(emax−1) and the point is finite [PROVEN]; the error of t̂ is
bounded by L-ratio, a posteriori [PROVEN].

**Ray–Plane.**

1. Parallel branch: as Line–Plane.
2. Not parallel, branch condition: sign(ĥ_s)·sign(ŝ) > 0 (the ray moves away
   from the plane) → `NoIntersection`.
3. Otherwise t̂ = +0 if ĥ_s = 0, else scalbn(−ĥ_s ⊘ ŝ, e) with −0 normalized
   to +0 → `ParametricPoint{t̂, o ⊕ t̂ ⊗ d}`, t̂ ≥ 0 by construction. The
   branch never inspects the sign of the computed t̂, which can underflow to
   −0.

The side certificate of step 2, with its η term (ADR-040), is in §8.5.6.9.

**Segment–Plane.**

1. Zero length (end equals start in every component): P(start) →
   `ParametricPoint{0, start}`, otherwise `NoIntersection` (certified by G2 of
   P, which is CONDITIONAL, row 13).
2. Criterion B parallel: P(start) → `ContainedInPlane`, otherwise
   `ParallelWithinTolerance`.
3. Not parallel (ADR-040): ŝd_j,s of each endpoint in its own group
   {x_j, dist}, exponent e_j. Both strictly positive or both strictly negative →
   `NoIntersection`. Otherwise t̂ = 0 if ŝd₀,s = 0; else 1 if ŝd₁,s = 0; else,
   with E = max(e₀, e₁) and H_j = scalbn(ŝd_j,s, e_j − E),
   t̂ = H₀ ⊘ (H₀ ⊖ H₁) ∈ [0, 1] → `ParametricPoint{t̂, start ⊕ t̂ ⊗ (end ⊖
   start)}`. The zero tests use the values before rescaling. Never 0/0.

**Plane–Plane.** PAR, ORIENT, COIN and the `Line` result of §8.5.6.5.

**Ray–Triangle (mandatory procedure).**

1. **T1.** DEG says degenerate → `DegenerateTriangle`.
2. **T2.** Compute n̂, A_E and δ̂_n.
3. **T3.** ŝ = n̂·d (d unit, not scaled; j_d = 0). Parallel ⇔
   abs(ŝ) ≤ τa ⊕ A_E.
4. **T4 (parallel).** In the group {o − a} with τd:
   abs(ĥ_s) ≤ τd_s ⊕ A_E ⊗ N̂_q,s → T7; otherwise `ParallelWithinTolerance`.
5. **T5 (not parallel).** Branch condition: sign(ĥ_s)·sign(ŝ) > 0 →
   `NoIntersection`; otherwise continue to T6. Certificates: §8.5.6.9
   (Lemma SC).
6. **T6 (not parallel), edge tests.** For the edges i ∈ (a→b, b→c, c→a), in
   the edge-test group (exponents j_w and k; j_d = 0):
   T̂ᵢ = fl(d · fl(ŵ_{i,s} × ĝ_{i,s})), σ_e = sign(ŝ) = sign(s). Branch
   condition: σ_e·T̂ᵢ < 0 for some i → `NoIntersection`. Otherwise
   `TriangleHit` with payload:
   - t̂ = scalbn(−ĥ_s ⊘ ŝ, j_q), or +0 if ĥ_s = 0;
   - p̂ = o ⊕ t̂ ⊗ d, in world units;
   - weights wᵢ = abs(T̂ᵢ), Ŝ = (w₁ ⊕ w₂) ⊕ w₃; if Ŝ > 0 the weight of the
     vertex opposite edge i is wᵢ ⊘ Ŝ, if Ŝ = 0 all three weights are
     fl(1/3). Every T̂ᵢ carries the same factor 2^(−J), so these ratios are the
     same in scaled and world units;
   - all values are finite inside B_T; the scaled T̂ ≤ 41.6 [PROVEN].

   The hit point is never used to choose the branch.
7. **T7 (coplanar clipping).** Projection axis = argmax abs(Ĉs component),
   ties x < y < z (dropping a coordinate is an exact projection). Orientation
   σ_o = sign(Ĉs[axis]), certified [PROVEN]: abs(Ĉ_ax − C_ax) ≤ 2.0001ε·L²
   while abs(Ĉ_ax) ≥ 2.309ε·L²(1 − 7u). All T7 quantities are in world units:
   projected vertices vᵢ₂, origin o₂, direction D₂, unit outward normals ν̂ᵢ
   (each from its own scaled normalization), numᵢ = ν̂ᵢ·(o₂ − vᵢ₂),
   denᵢ = ν̂ᵢ·D₂. Constraint numᵢ + t·denᵢ ≤ 0: denᵢ = 0 and numᵢ > 0 → empty;
   denᵢ < 0 → lower bound −numᵢ/denᵢ; denᵢ > 0 → upper bound −numᵢ/denᵢ. Ray
   domain [0, ∞), upper bound clamped to
   T_max = (scalbn(N̂_q,s, j_q) ⊕ scalbn(max(Ĝ₁,s, Ĝ₂,s), k)) ⊗ (1 + 8ε),
   where q = o − a and Ĝ₁,s, Ĝ₂,s are the norms of the scaled DEG edges
   e₁ = b − a and e₂ = c − a, not of the first two edge-test edges b − a and
   c − b (their maximum can be too small, since ‖c − a‖ can exceed both)
   (finite, ≤ 10.5·B_T; valid because any triangle point x satisfies
   ‖x − o‖ ≤ ‖q‖ + max‖eᵢ‖). lo ≤ hi → `CoplanarIntersection{lo, hi}`,
   otherwise `NoIntersection`. ±∞ values are only compared; NaN is impossible
   [PROVEN].

**Segment–Triangle.** As Ray–Triangle, with these changes:

- After T1, a zero-length segment is a point x = start: not in plane (T4) →
  `NoIntersection` (always certified); in plane and inside (all f̂ᵢ ≥ 0) →
  `CoplanarIntersection{0, 1}`; in plane and outside → `NoIntersection`. The
  f̂ᵢ are computed as follows (ADR-039):
  1. rᵢ = x − vᵢ (i = a, b, c) form one S5 group with exponent j_r, taken from
     the largest absolute component of the three differences:
     r_{i,s} = 2^(−j_r)·rᵢ. The edges keep the DEG exponent k. Inside B_T, DEG
     halves nothing and x is not halved; outside B_T the result is
     unspecified.
  2. f̂ᵢ = fl(n̂ · fl(ĝ_{i,s} × r_{i,s})), with the edges of `tryBarycentric`.
  3. Inside ⇔ all f̂ᵢ ≥ 0.

  *Finiteness* [PROVEN]: inside B_T the differences x − vᵢ are finite. After
  scaling, every component of r_{i,s} and of ĝ_{i,s} is at most 2 in magnitude,
  so the cross products, the dot product with the computed unit normal, the two
  norms and E_f,i are all bounded by small constants; no NaN or infinity can
  arise. *Error* (status: CONDITIONAL, row 64 of §8.5.6.12): with
  F_i = ν·(g_{i,s} × r_{i,s}), which has the sign of fᵢ(x) (L-identity), the
  bound abs(f̂ᵢ − F_i) ≤ E_f,i of Lemma B (§8.5.6.6) also holds for these
  j_r-scaled f̂ᵢ, with E_f,i = (δ̂_n + 5ε)·‖ĝ_{i,s}‖·‖r_{i,s}‖·(1 + 8u) + η
  and both norms computed with the scaled norm (L-norm). Components of r_{i,s}
  lost to underflow are covered by η by a count of terms, not by a full
  underflow analysis. Lemma B otherwise still applies only to
  `tryBarycentric`.
- T3: d̂_s = 2^(−j_d)·d̂; parallel ⇔ abs(ŝ) ≤ (τa ⊕ A_E) ⊗ N̂_{d,s}.
- T5 (endpoint sides, ADR-040): ĥ_j,s = n̂·q_j,s with q₀ = start − a and
  q₁ = end − a, each its own S5 group (exponents j₀, j₁); q_j = 0 gives
  ĥ_j,s = 0. Branch condition: both strictly positive or both strictly negative
  → `NoIntersection`. Otherwise t̂ = 0 if ĥ₀,s = 0; else 1 if ĥ₁,s = 0; else,
  with J = max(j₀, j₁) and H_j = scalbn(ĥ_j,s, j_j − J),
  t̂ = H₀ ⊘ (H₀ ⊖ H₁). The zero tests use the values before rescaling.
- T6 runs with o = start and the same d̂_s as T3, so J = j_w + k + j_d; the
  payload is as for a ray, with p̂ = start ⊕ t̂ ⊗ d̂.
- T7 uses the domain [0, 1].

**Lemma CL, coplanar certificate (Revision 6) [PROVEN].** Per constraint:
E_num,i = 5ε·N̂(o₂ − vᵢ₂) + η and E_den,i = 5ε·N̂(D₂) + η (actual errors
≤ 4.3ε: 2.8ε from the unit normal, 0.5ε from the difference, 1ε from the
2-term dot product). A constraint's type (lower or upper bound) is certified
when abs(den̂ᵢ) > E_den,i; L-ratio then gives each bound t̂ᵢ to within Δᵢ.
Emptiness is certified when every type is certified and lo⁻ > hi⁺, with
lo⁻ = max(domain lower bound, max over lower bounds of (t̂ᵢ − Δᵢ)) and
hi⁺ = min(domain upper bound, T_max, min over upper bounds of (t̂ᵢ + Δᵢ)).
Because the projection is exact and bijective on the plane (C_ax ≠ 0
certified) and the only possible meeting point of the actual ray with the
triangle projects to itself, an empty exact clip means the primitives are
disjoint, even if the ray is not exactly coplanar.

##### 8.5.6.9 Branch conditions, certificates and bands

**Lemma BC [PROVEN].** Every `NoIntersection` or `TriangleHit` produced by a
branch is either **certified** — the result is geometrically correct
(disjoint, respectively intersecting) — or **uncertified**, in which case the
exact configuration satisfies the stated band inequality, in world units.
There is no third case. The rows for Ray–Plane, Segment–Plane and Triangle T6
are CONDITIONAL (ADR-040 and ADR-041; rows 27 and 29 of §8.5.6.12). The PROVEN label does not cover the zero-length
segment row: its certificate and band are CONDITIONAL (ADR-039; row 64 of
§8.5.6.12).

`NoIntersection` decisions:

| Decision | Branch condition | Certificate | Certified ⇒ | Branch holds, certificate fails ⇒ band (world units) |
|---|---|---|---|---|
| Ray–Plane side | sign(ĥ_s)·sign(ŝ) > 0 | abs(ŝd_s(o)) > (2ε ⊗ (Σ̂_s ⊗ k̂)) ⊕ η | t* < 0, so disjoint | abs(h_E(o)) ≤ 3.6ε·Σ(o)/m + 2η·2^e |
| Segment–Plane sides | both ŝd_j,s strictly on the same side | each abs(ŝd_j,s) > (2ε ⊗ (Σ̂_j,s ⊗ k̂)) ⊕ η, each endpoint in its own group | disjoint | some endpoint has abs(h_E) ≤ 3.6ε·Σ_j/m + 2η·2^(e_j) |
| Segment–Plane, zero length, off plane | P fails | identical to the branch condition (G2 of P, CONDITIONAL) | point not on the plane | none |
| Triangle T5 (ray) | sign(ĥ_s)·sign(ŝ) > 0 | abs(ĥ_s) > A_E·N̂_q,s (Lemma SC.1) | t* < 0, so disjoint | abs(h(o)) ≤ 2.01·A_E·‖o − a‖ (Lemma SC.3) |
| Triangle T5 (segment) | both ĥ_j,s strictly on the same side | each abs(ĥ_j,s) > A_E·N̂_j,s, each endpoint in its own group | disjoint | some endpoint within 2.01·A_E·‖x_j − a‖ of the plane |
| Triangle T6 | σ_e·T̂ᵢ < 0 for some i | σ_e·T̂ⱼ < −E_T,j for some j (scaled units) | fⱼ(p*) < 0: p* outside the triangle, so disjoint | for every i with σ_e·T̂ᵢ < 0: dist(p*, edge line i) ≤ 12ε(1 + 12u)·‖o − vᵢ‖/sin θ + 2^(J+2)·η/(abs(s)·‖gᵢ‖) |
| Zero-length segment, in plane, outside | some f̂ᵢ < 0 | f̂ᵢ < −E_f,i for some edge i, E_f,i with ‖r_{i,s}‖ scaled by 2^(−j_r) (§8.5.6.8) | point outside the triangle | for every i with f̂ᵢ < 0: within 2^(j_r)·2E_f,i/‖g_{i,s}‖ of edge line i (underflow step: a term count) |
| T7 clipping | lo > hi | Lemma CL margin | exact clip empty, so disjoint | a constraint type is uncertain (abs(den̂ᵢ) ≤ E_den,i), or lo* − hi* ≤ (lo − hi) + Δ_lo + Δ_hi (a posteriori) |

In the T6 row θ is the angle between the line and the plane
(abs(s) = ‖d‖·sin θ); J = j_w + k for a ray and j_w + k + j_d for a segment;
o = start for a segment.

T6 proofs:

- **Certified case:** σ_e·T̂ⱼ < −Ê_T,j gives abs(T̂ⱼ − T_{j,s}) < abs(T̂ⱼ)
  (ADR-041), so σ_e·T_{j,s} < 0; by L-scale σ_e·Tⱼ < 0; σ_e = sign(s) is
  certified by the non-parallel classification, so s·Tⱼ < 0; by L-identity (i)
  s·Tⱼ = s²·fⱼ(p*), hence fⱼ(p*) < 0. A non-parallel line meets the plane only
  at p*, so the primitives are disjoint.
- **Uncertified case:** abs(T̂ᵢ) ≤ Ê_T,i ⇒ abs(T_{i,s}) ≤ Ê_T,i +
  abs(T̂ᵢ − T_{i,s}), which is at most the band below in scaled units (ADR-041)
  ⇒ dist(p*, edge line i) = abs(Tᵢ)/(abs(s)·‖gᵢ‖)
  ≤ 12ε(1 + 12u)·‖o − vᵢ‖/sin θ + 2^(J+2)·η/(abs(s)·‖gᵢ‖). If p* is in fact
  outside the triangle, the `NoIntersection` is correct anyway.

The branch conditions stay strict sign tests rather than "≤ −E": the algorithm
must return exactly one result for every input and there is no "uncertain"
result type. With a −E threshold, inputs with −E ≤ σ_e·T̂ᵢ < 0 would have to be
returned as `TriangleHit`, weakening `TriangleHit` without strengthening
`NoIntersection`.

**`TriangleHit`.** Branch condition: T5 did not reject and σ_e·T̂ᵢ ≥ 0 for every
i. A **certified hit** means the primitives intersect, at p* with t* in the
domain and p* in the closed triangle.

| Query | Certificate (any one suffices) | What it proves |
|---|---|---|
| Ray | **V (vertex coincidence):** o equals a, b or c in every component | o lies on the triangle, so the intersection includes t = 0 (Lemma SC.2) |
| Ray | **R (side and edges):** sign(ĥ_s) = −sign(ŝ), abs(ĥ_s) > A_E·N̂_q,s, and σ_e·T̂ᵢ > E_T,i for every i | h(o)·s < 0 (Lemma SC.1, sign(s) certified by T3), so t* = −h(o)/s > 0; fᵢ(p*) > 0 for every i (L-triple, L-scale, L-identity) |
| Segment | **V:** start or end equals a, b or c in every component | that endpoint is a common point |
| Segment | **S (crossing and edges):** each endpoint in its own group; one endpoint certified positive (ĥ_j,s > E_j), the other certified negative (ĥ_k,s < −E_k), and σ_e·T̂ᵢ > E_T,i for every i | h₀·h₁ < 0, so t* = h₀/(h₀ − h₁) ∈ (0, 1) exactly; fᵢ(p*) > 0 |

Endpoint-side classification for segments (Lemma SC): each endpoint x_j is
exactly one of (a) certified positive, ĥ_j,s > E_j; (b) certified negative,
ĥ_j,s < −E_j; (c) certified on the plane, x_j equals a vertex (exact); (d)
uncertain — anything else, including ĥ_j,s = 0 when x_j is not a vertex.

| Combination | Meaning |
|---|---|
| (a) and (b) | certified crossing, t* ∈ (0, 1) |
| (c) for either endpoint | certified common point; covered by certificate V |
| both (a), or both (b) | certified to be on one side; T5 returns a certified `NoIntersection` |
| any endpoint (d) and no (c) | crossing not certified: the segment may cross, may touch, or may lie entirely on one side with the uncertain endpoint within its band |

Failing to trigger the same-side branch does **not** prove a crossing; it
only means the computed signs differ or one is zero.

**Uncertified `TriangleHit` [PROVEN].** If no certificate holds, every
applicable condition below is satisfied (world units):

- **Ray, side uncertain** (ĥ_s = 0 with o not a vertex, or
  abs(ĥ_s) ≤ A_E·N̂_q,s): abs(h(o)) ≤ 2.01·A_E·‖o − a‖, and the crossing p* lies
  within 2.01·A_E·‖o − a‖/sin θ of o, so if t* < 0 the hit lies behind the
  origin by at most that distance (Lemma SC.3, SC.4).
- **Segment, endpoint j uncertain:** abs(h_j) ≤ 2.01·A_E·‖x_j − a‖ and p* lies
  within 2.01·A_E·‖x_j − a‖/sin θ of x_j along the line; if the segment does
  not actually reach the plane, it misses by at most that distance beyond x_j.
- **Edge i with failed certificate** (0 ≤ σ_e·T̂ᵢ ≤ Ê_T,i):
  dist(p*, edge line i) ≤ 12ε(1 + 12u)·‖o − vᵢ‖/sin θ
  + 2^(J+2)·η/(abs(s)·‖gᵢ‖), with o = start for a segment (ADR-041).

If every side and edge inequality were strict and certified, certificate R or
S would hold; so an uncertified hit has at least one failed component, and
each failed component yields its band.

##### 8.5.6.10 Meaning of each result

| Result | Meaning |
|---|---|
| `NoIntersection` | Returned exactly when a branch condition of §8.5.6.9 holds. If that decision's certificate holds, the primitives are disjoint; otherwise the exact configuration satisfies that decision's band inequality (Lemma BC). |
| `ParametricPoint` | The computed crossing, in world units. Existence is certified when the deciding test is certified; the accuracy of t follows from L-ratio. For rays, t̂ ≥ 0. Zero-length segments follow the G-6 convention. |
| `ContainedInPlane` | Parallel within τa and start within τd, both plus allowances: dist(x(t), plane) ≤ [τd(1+12u) + 3.6ε·Σ/m + 2η·2^e] + abs(t)·‖d‖·[τa(1+12u) + R′]. CONDITIONAL (row 39). |
| `CoincidentPlanes` | Lemma J: for every x in either plane, dist(x, other plane) ≤ [τd(1+12u) + 3.1ε(abs(δ₁) + abs(δ₂))] + ‖x‖·[τa(1+12u) + 3.5ε]. "Coincident within the configured tolerances, measured from the frame origin"; exact coincidence always yields it (C-G1). |
| `CoplanarIntersection` | Parallel and in plane within tolerance; {lo, hi} in the units of t. Accuracy CONDITIONAL on every constraint type being certified: abs(lo − lo*) ≤ the largest Δᵢ among the lower bounds, and likewise for hi. |
| `ParallelWithinTolerance` | Classified parallel, not in plane or coincident. **No claim of disjointness.** For planes, Lemma N: common points satisfy ‖x‖ ≥ g/σ − min(abs(δᵢ)). For lines, rays, segments and triangles: any crossing satisfies abs(t) ≥ abs(h)/abs(s), with abs(s) ≤ (τa(1+12u) + R′)‖d‖. |
| `DegenerateTriangle` | DEG says degenerate. |
| `TriangleHit` | Returned when the branch condition of §8.5.6.9 holds. **Certified** (V, R or S): the primitives intersect. **Uncertified:** the exact configuration satisfies every applicable band of §8.5.6.9 — the side band (the intersection may lie just behind the ray origin or just beyond an uncertain segment endpoint) and/or the edge bands. A computed zero height never certifies by itself. The payload is unchanged: t̂ ≥ 0 for rays and t̂ ∈ [0, 1] for segments by construction; weights follow Lemma W; the accuracy of individual weights is UNVERIFIED. |

**Lemma W, weights of `TriangleHit` [PROVEN].**

1. **Range.** For nonnegative a, b, fl(a + b) ≥ max(a, b) (monotone rounding,
   max representable), so Ŝ ≥ wᵢ and λ̂ᵢ = wᵢ ⊘ Ŝ ∈ [0, 1].
2. **Sum.** With W = w₁ + w₂ + w₃, Ŝ = W(1 + θ), (1 − u)² ≤ 1 + θ ≤ (1 + u)²
   (nonnegative terms; subnormal additions are exact);
   λ̂ᵢ = (wᵢ/Ŝ)(1 + δᵢ) + ζᵢ, abs(δᵢ) ≤ u, abs(ζᵢ) ≤ 2^(emin−p) only on
   quotient underflow. Hence abs(Σλ̂ − 1) ≤ 3u/(1 − 4u) + 3·2^(emin−p), the sum
   taken exactly. (The bound 3u alone is not proven: the upper limit is
   3u + O(u²).) No multiplications are involved, so contraction does not
   matter.
3. **Fallback.** Ŝ = 0 ⇔ every T̂ᵢ = 0. Then every edge certificate fails and
   the hit is uncertified unless certificate V holds; p* lies within
   6ε(1 + 12u)·‖o − vᵢ‖/sin θ + 2^(J+1)·η/(abs(s)·‖gᵢ‖) of all three edge
   lines; the fallback weights 3·fl(1/3) sum to within u/2 of 1.

Items 1 and 2 are independent of scaling, because every wᵢ carries the same
factor 2^(−J).

##### 8.5.6.11 Determinism and contraction

- **D1** (same binary, run twice, §10.9) holds for these procedures
  [CONDITIONAL on FA and on following the mandatory procedures].
- **Bit-identical results across call sites**, including k̂ and therefore
  `operator==` on planes built from identical inputs, require uniform
  contraction [CONDITIONAL]. Whether these numerics are compiled under ARNSF's
  own flags depends on the module form **[G-9, approved; ADR-030]**: they are
  compiled in `arnsf_geometry` with ARNSF's flags (§8.5.2), which does not
  change the CONDITIONAL status.
- Exact cancellation of identical products (Revision 3, L4) is not a
  guarantee [NOT APPLICABLE].

##### 8.5.6.12 Limitations and guarantee status

Limitations that must stay visible:

1. Every band is forward and per decision. No backward-error guarantee is
   given.
2. Band growth: triangle side bands scale as (1/ρ̂)·‖x − a‖, along the line as
   ‖x − a‖/(ρ̂·sin θ); edge bands as ‖o − vᵢ‖/sin θ; the coplanar band is a
   posteriori only.
3. **UNVERIFIED:** the accuracy of the Plane–Plane `Line`; the accuracy and
   representable range of `closestPoint(Triangle)`; the accuracy of individual
   `TriangleHit` weights. Known limitation of the `Line`: its direction comes
   from the ordinary Ĉ, so for nearly parallel planes its error is roughly
   ε/angle (analytic estimate, not measured).
4. B_T is not checked in release builds. Queries without that precondition
   have the conditional ranges stated above.
5. FA must hold where the code is compiled; contraction affects bit-equality
   only.
6. G-8 is decided by ADR-033, G-9 by ADR-030, G-10 by ADR-034, G-11 by
   ADR-032 and G-12 by ADR-035 (this subsection does not depend on G-12).
7. An exact zero height is certified only by vertex coincidence. A ray origin
   or segment endpoint lying exactly on the plane, but not at a vertex, is
   always treated as uncertain; certifying it would need exact predicates,
   which are outside stage 2.
8. The inside verdict of a zero-length segment against a triangle has no
   certificate and no band. The rounding allowance of the inside test grows
   with ‖x − vᵢ‖, which includes the height of x above the plane: with a large
   τd, a point far above a small triangle can be reported inside although its
   projection is outside. On a tilted plane the same rounding can also report
   "outside" for a point whose projection is inside; that verdict is
   uncertified and covered by its band.
9. A ray against a plane whose origin has one very large component, along a
   direction where the normal has none, stays uncertified near the plane: the
   band term 2η·2^e grows with that component (ADR-040).

Guarantee status (status of the derivations, not of the implementation; for that
see the status note of §8.5.6 and §8.5.7):

| # | Guarantee | Status |
|---|---|---|
| 1 | All bounds hold with or without FMA contraction (L0) | PROVEN |
| 2 | γ₃ bound for the implemented `dot` | PROVEN |
| 3 | `isUnit` ⇒ abs(m − 1) ≤ √ε/2 + ε | PROVEN |
| 4 | Lemma K | PROVEN |
| 5 | Bit-equality of k̂ and `operator==` across call sites | CONDITIONAL (uniform contraction) |
| 6 | S1–S3: no `ilogb(0)`, exact scaling, no overflow, underflow within η | PROVEN |
| 7 | S4 fast path is bitwise identical | CONDITIONAL |
| 8 | S6 scale invariance for powers of two | CONDITIONAL |
| 9 | S7: every public length or position is in world units | PROVEN |
| 10 | `signedDistance` and `distance` bound | PROVEN |
| 11 | `signedDistance` and `closestPoint(Plane)` finiteness | CONDITIONAL (≤ Ω/4) |
| 12 | `closestPoint(Plane)` bound | PROVEN |
| 13 | Criteria A, B, P | CONDITIONAL (ADR-040: the underflow step of P is a term count; A and B are unaffected) |
| 14 | DEG: G1, G2, correct half-space, for all finite inputs | PROVEN |
| 15 | Lemma U | PROVEN |
| 16 | `tryNormal` returns `nullopt` ⇔ degenerate | PROVEN |
| 17 | `tryFromPoints`: `nullopt` ⇒ degenerate or dist not finite | PROVEN |
| 18 | `tryFromPoints`: `nullopt` ⇔ degenerate | CONDITIONAL (≤ Ω/2) |
| 19 | `tryBarycentric` accuracy (Lemma B) | PROVEN |
| 20 | `tryBarycentric`: `nullopt` ⇔ degenerate | CONDITIONAL |
| 21 | `closestPoint(Triangle)` accuracy and range | UNVERIFIED |
| 22 | L-plane, L-scale, L-identity, L-triple | PROVEN (L-plane for the group {x − a}, ADR-040). L-triple relies on `scalbn` rounding to nearest into the subnormal range (S2), spot-checked with MSVC 19.51 only, not with GCC or Clang; for a ray the middle inequality of its world-unit chain (2^J·E_T,i ≤ 6ε(1 + 12u)·‖d‖·‖wᵢ‖·‖gᵢ‖ + 2^(J+1)·η) also needs a lower bound on ‖d‖ close to 1, which no stated accuracy bound of `tryNormalizing` provides (ADR-041; its figure 1 − 6u is too weak for this step: counting the rounding of the differences, ‖d‖ ≥ 1 − 4.7u is enough) |
| 23 | Coplanar projection orientation certified | PROVEN |
| 24 | Finiteness of every intersection query inside B_T, including T_max | PROVEN (computed Plane–Plane line origin: by the derivation in ADR-038; zero-length segment against a triangle: by the derivation in ADR-039) |
| 25 | Every branch maps to exactly one alternative; every alternative is reachable | PROVEN |
| 26 | Zero-length conventions | PROVEN |
| 27 | Lemma BC for Ray–Plane (sign branch) and Segment–Plane | CONDITIONAL (ADR-040: underflow step is a term count) |
| 28 | Lemma BC for triangle T5 | PROVEN |
| 29 | Lemma BC for triangle T6 (band in world units with J) | CONDITIONAL (ADR-041: the underflow step is a term count; `scalbn` rounding into the subnormal range is checked on MSVC only; no test reaches the worst case) |
| 30 | Lemma BC for T7 (Lemma CL, a posteriori) | PROVEN |
| 31 | An a-priori coplanar band | UNVERIFIED (not claimed) |
| 32 | `TriangleHit` certificates V/R (ray) and V/S (segment) ⇒ the primitives intersect | PROVEN. The edge certificates of R and S rely on `scalbn` rounding to nearest into the subnormal range (S2), spot-checked with MSVC 19.51 only, not with GCC or Clang (ADR-041) |
| 32a | Lemma SC: certified sign, certified zero by vertex coincidence, band for the uncertain case | PROVEN |
| 32b | Uncertified `TriangleHit` ⇒ side band(s) and/or edge band(s), in world units | PROVEN |
| 32c | Certifying an exact zero height other than by vertex coincidence | UNVERIFIED (not claimed) |
| 33 | Lemma W: range and sum | PROVEN |
| 34 | Lemma W: fallback (uncertified unless V; band in world units) | PROVEN. The band is derived through L-triple, so it relies on the same `scalbn` rounding as row 22 and, for a ray, as derived, on the same lower bound on ‖d‖ |
| 35 | Accuracy of individual `TriangleHit` weights | UNVERIFIED |
| 36 | `CoplanarIntersection` accuracy | CONDITIONAL |
| 37 | A backward-error band | UNVERIFIED |
| 38 | `ParallelWithinTolerance` and its radius statements | PROVEN |
| 39 | Tolerance meaning of `ContainedInPlane`, `CoincidentPlanes`, `CoplanarIntersection` | CONDITIONAL (ADR-040: underflow step is a term count) |
| 40 | Plane–Plane guarantees and Lemmas J and N | PROVEN |
| 41 | Plane–Plane `Line` is representable | PROVEN |
| 42 | Plane–Plane `Line` accuracy | UNVERIFIED |
| 43 | `ParametricPoint` t accuracy; t̂ ≥ 0 for rays | PROVEN |
| 44 | Classification does not depend on winding, outside the bands | PROVEN |
| 45 | D1 determinism | CONDITIONAL |
| 46 | Exact cancellation of identical products (Revision 3, L4) | NOT APPLICABLE |
| 47 | Parallel tests D1/D2 for line and segment pairs | PROVEN (bounds); semantics G-10 (ADR-034); constants rows 50–51 |
| 48 | R2 lemma (u, v ≠ 0) | PROVEN |
| 49 | SS-A yields the minimizer in exact arithmetic | PROVEN (conditional on row 50) |
| 50 | D2: σ ≤ 6.8285ε for `parallel`, σ > 1.1715ε for `non-parallel`, G1 | PROVEN under K1–K4 (recorded by ADR-034; CONDITIONAL without them) |
| 51 | D1: σ ≤ 3.4159ε for `parallel`, ‖d₁ × d₂‖ ≥ 0.5852ε for `non-parallel`, G1 | PROVEN under K1–K4 (recorded by ADR-034; CONDITIONAL without them) |
| 52 | MS: no overflow, exact zero and sign, relative error ≤ u + 2λ | PROVEN |
| 53 | QC/CQ: exact BELOW, no false ABOVE, value within one rounding, no overflow | PROVEN |
| 54 | Both branches agree at every branch boundary (exact arithmetic) | PROVEN |
| 55 | Δ̂_s ≥ 16ε² (separate groups) | PROVEN |
| 56 | Correct branch for mathematical values within accumulated rounding of 0 or 1 | UNVERIFIED (no band) |
| 57 | Segment-pair outputs finite | CONDITIONAL (abs ≤ Ω/4) |
| 58 | Floating-point accuracy of segment-pair parameters, points and distance | UNVERIFIED |
| 59 | Line pair: exact result representable under B_T/2 | PROVEN |
| 60 | Line pair: computed result finite | UNVERIFIED (pre-implementation item) |
| 61 | Line pair: accuracy | UNVERIFIED |
| 62 | Bit-identical pair results across call sites | CONDITIONAL (uniform contraction) |
| 63 | Reversal invariance of pair results | PROVEN in exact arithmetic; bitwise not guaranteed in general |
| 64 | Certificate and band of the zero-length segment against a triangle (ADR-039) | CONDITIONAL (underflow step is a term count; the proof of Lemma B is not written down) |

Rows 48–63 are recorded by G-10 (ADR-034); their procedures and proofs are in
§8.5.6.13.

##### 8.5.6.13 Segment-pair and line-pair procedures [G-10, approved; ADR-034]

Procedure SP is implemented (`closest_points.cpp`; accepted, 2026-12-16); the
line-pair part is not. Notation as in §8.5.5.2 ("Segment and line pairs"); ε, u, λ,
η, Ω and B_T as in §8.5.6.1–§8.5.6.3. Exact quantities: u = P₁ − P₀,
v = Q₁ − Q₀, r = P₀ − Q₀, a = u·u, b = u·v, c = v·v, d = u·r, e = v·r,
Δ = ac − b² = ‖u × v‖².

**Scaled quantities.** With the S5 groups for D2 (û, v̂, r̂ with exponents
e_u, e_v, e_r):

- a_s = u_s·u_s, b_s = u_s·v_s, c_s = v_s·v_s, d_s = u_s·r_s, e_s = v_s·r_s
  (implemented `dot`, §8.5.6.1).
- Δ̂_s = N̂_C ⊗ N̂_C, using D2's own N̂_C (separate groups).
- num_s = Ĉ·(v_s × r_s).
- World identities (exact in exact arithmetic): a = 2^(2e_u)·a_s,
  b = 2^(e_u+e_v)·b_s, c = 2^(2e_v)·c_s, d = 2^(e_u+e_r)·d_s,
  e = 2^(e_v+e_r)·e_s, Δ = 2^(2e_u+2e_v)·Δ_s,
  be − cd = 2^(e_u+2e_v+e_r)·num_s.
- **Conversions:** s_world = 2^(e_r−e_u)·s_scaled and
  t_world = 2^(e_r−e_v)·t_scaled. Scaled clamp intervals:
  s_scaled ∈ [0, 2^(e_u−e_r)] and t_scaled ∈ [0, 2^(e_v−e_r)]. All clamps are
  performed in world parameters through QC/CQ, so neither 2^(e_u−e_r) nor an
  unclamped world parameter is ever formed.

**MS(x, p, y, q)** represents S = 2^p·x + 2^q·y as 2^m·N (x, y finite; p, q
integers):

1. x = y = 0 → (0, 0).
2. Exactly one term is zero, say x = 0 → (scalbn(y, −ilogb(y)), q + ilogb(y)).
   This scaling is exact.
3. Otherwise compute E_x = p + ilogb(x), E_y = q + ilogb(y),
   m = max(E_x, E_y), X = scalbn(x, p − m) and Y = scalbn(y, q − m). The
   dominant term lies in [1, 2) and is exact, subnormal coefficients
   included. The other term is exact unless its magnitude relative to the
   dominant one is below 2^emin; it then carries an absolute error ≤ λ or
   becomes 0.
4. N = X ⊕ Y; return (N, m).

**QC(n, d, k)** (d > 0 and normal) classifies x = 2^k·n/d:

1. n < 0 → BELOW; n = 0 → value 0.
2. j_n = ilogb(n), j_d = ilogb(d), ρ̂ = scalbn(n, −j_n) ⊘ scalbn(d, −j_d),
   E = j_n − j_d + k.
3. E ≥ 1 → ABOVE.
4. E ≤ −1 → value scalbn(ρ̂, E).
5. E = 0 → ABOVE if ρ̂ > 1, otherwise value ρ̂.

**CQ(n, d, k)** is QC clamped: BELOW → 0, ABOVE → 1, otherwise the value.

**Procedure SP** (`closestPoints(Segment, Segment)`):

- **Z (zero-length segments).**
  - P₀ = P₁ and Q₀ = Q₁ → (0, 0).
  - P₀ = P₁ only → s = 0, t = CQ(e_s, c_s, e_r − e_v).
  - Q₀ = Q₁ only → t = 0, s = CQ(−d_s, a_s, e_r − e_u).
- **D.** Run D2 (§8.5.6.5). `non-parallel` → SS-A; `parallel` → R2.
- **SS-A.**
  - A1: s₁ = CQ(num_s, Δ̂_s, e_r − e_u).
  - A2: (N, m) = MS(b_s ⊗ s₁, e_u, e_s, e_r), then q = QC(N, c_s, m − e_v);
    this is t₁ = (b·s₁ + e)/c.
  - A3: q is a value → (s₁, q). q = BELOW → (CQ(−d_s, a_s, e_r − e_u), 0).
    q = ABOVE → (M, m′) = MS(b_s, e_v, −d_s, e_r), then
    (CQ(M, a_s, m′ − e_u), 1).
- **R2.**
  - c₀ = CQ(−d_s, a_s, e_r − e_u).
  - c₁ = CQ(M, a_s, m′ − e_u), with (M, m′) as in A3.
  - s_R = (c₀ ⊕ c₁) ⊗ ½.
  - (N_R, m_R) = MS(b_s ⊗ s_R, e_u, e_s, e_r), then
    t_R = CQ(N_R, c_s, m_R − e_v).
- **Points.** P̂ = P₀ ⊕ (s ⊗ û) and Q̂ = Q₀ ⊕ (t ⊗ v̂), componentwise in world
  units.
- **Distance.** The S5 scaled norm of P̂ ⊖ Q̂ (zero branch 0).

**Uncertainty near branch boundaries.** MS and QC are exact or tightly bounded
for the values they receive; those values already carry rounding. When the
mathematical s₀, t₁, k(0) or k(1) lies within the accumulated rounding of 0 or
1, the computed branch may differ from the exact one. No band is derived
(UNVERIFIED, row 56). At a boundary, both branches give the same pair in exact
arithmetic (P2), so a misclassification is an accuracy question, not a jump
in the result.

**Proofs.**

- **P1 — R2 lemma [PROVEN, exact arithmetic].** *Scope:* nonzero segment
  directions u, v ≠ 0. Zero-length segments never reach R2: they are handled
  by the Z branch, whose result is the clamped projection, or (0, 0) when both
  segments are points.
  - Let v′ be the projection of v onto u's direction, and S₂′ = Q₀ + t·v′ the
    straightened auxiliary segment. The Hausdorff distance between S₂ and S₂′
    is at most σ‖v‖.
  - Both segments give the same c₀, c₁, because v − v′ is perpendicular to u.
  - Applied to (S₁, S₂′), R2 attains the minimum. S₂′ is either exactly
    parallel to S₁ or, when v ⊥ u, collapses to a point; that collapse is a
    step of this proof, not an input case of R2. The axial-interval cases are:
    overlapping, entirely below, entirely above.
  - Hence D* ≤ d_R2 ≤ D* + 2σ‖v‖ for u, v ≠ 0, with or without overlap and
    with either endpoint order.
- **P2 — SS-A [PROVEN in exact arithmetic; conditional on D2 certifying
  Δ > 0].** f(s, t) = ‖r + s·u − t·v‖² is strictly convex, so the box minimizer
  is unique and characterized by the KKT conditions. Let h(s) = (bs + e)/c,
  k(t) = (bt − d)/a and (s₀, t₀) = ((be − cd)/Δ, (ae − bd)/Δ).
  - *t₁ ∈ [0, 1]:* ∂f/∂t = 0, and ∂f/∂s = (2Δ/c)(s₁ − s₀) has the required
    sign.
  - *t₁ < 0:* s₂ = clamp(k(0)) satisfies the s-condition. The t-condition
    needs h(s₂) ≤ 0. If t₀ < 0: h(k(0)) = t₀Δ/(ac) < 0 and s₂ lies between
    k(0) and s₁; h is affine, so h(s₂) ≤ max(t₀Δ/(ac), t₁) < 0 for every sign
    of b. If t₀ ≥ 0: s₁ is the endpoint nearest s₀; b > 0 gives s₁ = 1 and
    h(s₂) ≤ h(1) < 0; b < 0 gives s₁ = 0 and h(s₂) ≤ h(0) < 0; b = 0 gives
    h ≡ t₁ < 0.
  - *t₁ > 1:* reverse the second segment (b′ = −b, d′ = d − b, e′ = c − e,
    s₀′ = s₀, t₁′ = 1 − t₁) and apply the previous case.
  - *Boundary agreement:* if t₁ = 0, (s₁, 0) is the global minimizer, so s₁
    minimizes f(·, 0), which forces s₁ = clamp(k(0)); likewise at t₁ = 1 and
    at the clamp boundaries of s₀.
  - *Zero-length:* the free parameter is set to 0 and the other is the clamped
    projection.
- **P3 — MS [PROVEN].** With N the exact value S·2^(−m), for the
  floating-point inputs x and y: (i) abs(N̂) < 4, so no overflow; (ii) S = 0 ⇒
  N̂ = 0, and sign(N̂) = sign(S); (iii) abs(N̂ − N) ≤ (u + 2λ)·abs(N).
  - (i) abs(X), abs(Y) ≤ 2 − 2^(1−p), and 4 − 2^(2−p) is representable, so
    rounding cannot reach 4.
  - (ii) S = 0 ⇒ E_x = E_y and X = −Y exactly, so the sum is 0.
  - Opposite signs with abs(Y) ≥ abs(X)/2: the subtraction is exact
    (Sterbenz). Otherwise abs(X + Y) ≥ ½, a normal number, so one rounding:
    relative error ≤ u. An underflowed Y means abs(Y) < 2^emin with error
    ≤ λ, while abs(X + Y) ≥ 1 − 2^emin: relative error ≤ 2λ.
  - MS does not recover precision already lost in x or y.
- **P4 — QC [PROVEN].** For its floating-point inputs: BELOW ⇔ n < 0 (exact);
  ABOVE ⇒ x > 1 (exact; ρ̂ > 1 implies ρ > 1 by monotone rounding); a value
  implies x ≤ 1 + u and lies within one rounding (plus λ if subnormal) of
  min(x, 1); no intermediate exceeds 2. *Limitation:* x in (1, 1 + u] may be
  returned as the value 1 rather than ABOVE; CQ's result is the same either
  way, and for QC in A2 the two branches agree at the boundary (P2).
- **P5 — Conversions [PROVEN].** Substituting s = 2^(e_r−e_u)·σ and
  t = 2^(e_r−e_v)·τ turns the world normal equations exactly into the scaled
  ones.
- **P6 — Finiteness [CONDITIONAL: abs ≤ Ω/4].** û, v̂, r̂ ≤ Ω/2;
  a_s, c_s ∈ [1, 12]; abs(b_s), abs(d_s), abs(e_s) ≤ 12; abs(num_s) ≤ 192;
  abs(N), abs(M) < 4; abs(P̂ⱼ) ≤ (Ω/4)(1 + 5.2u), since P is a convex
  combination; ‖P̂ − Q̂‖ ≤ (√3/2)·Ω·(1 + cu) < Ω with the scaled norm.
- **P7 — K5 constants and Δ̂_s [PROVEN under K1–K4].** The derivation combines
  threshold rounding, scaled norms with θ_N = (1 + u)^2.5·(1 + 3λ)^½ − 1,
  computed differences, L-cross √2·γ₄ + η, and ‖dᵢ,s‖ ≥ 1/(1 + u); for D1 the
  isUnit bound μ = √ε/2 + ε on the line directions. The recorded constants are
  rounded outward. Δ̂_s ≥ 16ε² **for separate groups only:** N̂_u, N̂_v ≥ 1, so
  the threshold is ≥ 4ε and N̂_C > 4ε; this bound is not claimed for a common
  scaling group.

**Line pairs.** `tryClosestPoints(Line, Line)` uses D1 (τa = 0) for
classification. Its formula and the bound on computed magnitudes are a
separate pre-implementation item; the operation is not implemented before
that item is recorded (rows 59–61). The operation is deferred from Stage 2
(ADR-035).

#### 8.5.7 Tests and benchmarks (stage 2)

For each type and operation, for `float` and `double`, following §10.3–§10.5 and
the tolerance-justification rule of §8.4:

- Reference values for hand-computable cases (axis-aligned, right angles,
  unit primitives).
- Property tests with the deterministic RNG: argument symmetry
  (`distance(s1, s2)` against `distance(s2, s1)`), **rigid-motion invariance**
  (transforming all inputs by the same `Transform` transforms results and
  preserves distances), closest-point optimality (no sampled point of the
  primitive is closer), consistency between `distance`, `signedDistance`,
  `closestPoint` and `contains`. These are mathematical properties; no
  guarantee of §8.5.6 covers them bitwise or for every input. A test asserts
  one only where the expected result follows exactly (exact inputs, or
  configurations proven outside every band) or where a tolerance is justified
  as §8.4 requires; "follows exactly" includes a result fixed by the specified
  operation sequence. Otherwise the test records the observation and asserts
  nothing. Each property listed above has at least one set of inputs for which
  the test asserts it.
- Degenerate and boundary coverage: zero-length segments, collinear triangle
  vertices, zero radii and extents, points exactly on boundaries, parallel and
  nearly parallel configurations around the certificate and band boundaries
  of §8.5.6, non-finite inputs to `try` factories, termination tests for
  violated preconditions (§10.4).
- **G-7 regression tests** (below): exact-arithmetic checks use the
  independent oracle of §10.6a. A test that recomputes a decision must use the
  specified operation order of §8.5.6 to identify which branch fired, and must
  check the band in exact arithmetic.
- Micro-benchmark baselines for the main queries (Phase 1 exit criterion),
  recorded per §9.8; no targets.

**G-7 regression test catalogue [G-7, approved; ADR-029].** All tests below
were recorded as proposals. **Implemented and executed: PS-1 to PS-5, SD-1,
SD-2, K1 to K3, PF-1, S-zero, S-sub, S-mix, DEG-scale, TFP-big, Bary-far, FP1
and FP2; LP1 to LP3, RP1 to RP4, BC-1, BC-2, BC-7, SP1 to SP4, PP1 to PP6,
PC-1 to PC-9, CR-1, B_T-1, UF2 and UF3; RT1 to RT3, ST1, BT1 to BT3, PS-7,
UF1, ZT1 to ZT5, ET-band, ET-cert, Orient, BC-3 to BC-6, BC-8 to BC-10, BW-1
to BW-3, Z-1 to Z-5, E-1 to E-6 and VAR**. Among the triangle tests, RT1, RT2
and ST1 run for `double` only; for `float`, ET-band uses sin θ ≈ 10⁻⁴, BC-6 a
height of 1e-40, and ZT2 to ZT5 the values listed for it; BW-2 checks a sum in
exact arithmetic only where an error-free floating-point pre-check cannot
decide it; UF1 aims at (side/4, side/4, 0), which is exact, instead of the
centroid; BW-3 uses a constructed ray perpendicular to the triangle, not a
searched grazing one; the segment variant of BC-9 compares the edge values and
certificate decisions but not the computed band; VAR has no explicit matrix,
the alternatives are returned across the plane and triangle tests; E-4 uses a
short segment that is not far from vertex a; in the contraction build an
uncertified triangle `NoIntersection` is checked only against some side or edge
band, not the band of the branch that rejected. PC-2 and PC-5 use plane distances of at most B_T,
the asserted precondition of §8.5.6.3, instead of 2¹⁰⁰⁰ and ≈ Ω; for the inputs
of PP2 the far line lies at about 1e9 (the row says ≈ 1e6). Further deviations:
PC-1 uses c = fl(1 + 1e-10) for `double` only (`float` rounds it to 1) and
1 + 2⁻¹³ for `float`; PC-2 takes j = 1, and its subnormal distance is 2⁻¹⁰⁴⁶
(`float` 2⁻¹³⁴) because λ·d is not representable at 2⁻¹⁰⁶⁰; the inside cases of
CR-1 and PC-4 use τa(1 − 32u), leaving room for the rounding of the stored
direction or normal; for `float`, PC-2 uses 2^±100 and PC-5 a ratio of 2⁻¹⁰⁰,
as the listed powers are outside its range. In part:
PS-6 (there is no fast path, so the scaled
operations are compared with unscaled ones, for `signedDistance` and
`tryNormal` on random inputs). Two further tests check the Plane–Plane line
origin for nearly parallel planes against exact arithmetic (an estimated
tolerance, not a bound) and `std::fma` rounding on random inputs. The FP2 build runs every test of the implemented procedures that
checks an error bound or a classification; K1, K2, PF-1 and PS-6 require
bit-identical results and are left out of it (owner decision, 2026-12-13).
Each line gives the setup, the expected result and the guarantee
checked. The origin of each test is the approved revision named in brackets
(`#n` is the test's number in that revision); expected results are stated in
the final (Revision 9) semantics, and a row says so where a later revision
changed an expected result. Tests from different revisions are kept as
separate rows; the only merged entries are SD-1 and SD-2, because Revision 5's
K4 is defined as a re-run of exactly Revision 4's tests #8 and #9 with the same
expected results.

Plane, scaling and construction:

| Id | Setup | Expected | Checks |
|---|---|---|---|
| PS-1 [R7] | Plane n = (1, 0, 0), dist = 0; x = (8, 0, 0) | `signedDistance` = 8 exactly, `distance` = 8, `closestPoint` = (0, 0, 0) exactly (an unscaled bug would give 1 and (7, 0, 0)) | S7 |
| PS-2 [R7] | Same plane; x = (−8, 0, 0) | −8 and (0, 0, 0) | sign after unscaling |
| PS-3 [R7] | n = (1, 0, 0), dist = 2; x = (8, 3, −5) | `signedDistance` = 6 exactly; `closestPoint` = (2, 3, −5) exactly | common group {x, dist} |
| PS-4 [R7] | double: n = (1, 0, 0), dist = 2⁵⁹⁹, x = (2⁶⁰⁰, 0, 0); float: the analogue with powers 2⁵⁰ | 2⁵⁹⁹ (float analogous) | large exponents |
| PS-5 [R7] | x = (2^(emin+1), 0, 0), dist = 0 | 2^(emin+1) exactly | subnormal boundary, scaling up |
| PS-6 [R7] | Fast path versus the fully scaled path on PS-1 … PS-3 | bitwise identical (ARNSF build without contraction) | S4 |
| SD-1 [R4 #8; R5 K4] | float: c = 1 + 2⁻¹³ (passes `isUnit`), n = (c, 0, 0), dist = c (the plane x = 1), p = (1000, 0, 0) | `signedDistance` within the §8.5.6.5 bound of 999 (the uncorrected formula gives ≈ 999.122) | Euclidean semantics with non-unit normals |
| SD-2 [R4 #9; R5 K4] | Same plane, p = (1000, 5, 5) | `closestPoint` within 7ε·(‖p‖ + 999) of (1, 5, 5) (the uncorrected formula is 0.244 off the plane) | `closestPoint` bound |
| CR-1 [R4 #10] | Criteria A and P with non-unit normals, both sides of each threshold: σ = τa(1 − 16u) and abs(h_E) = τd(1 − 16u) inside; soundness bound plus margin outside | "parallel"/"in plane" inside; the opposite outside | G1, G2, soundness of A and P |
| K1 [R5] | Planes from every factory, including the default | k̂ == f(stored n) bit for bit; default k̂ == 1 | k̂ initialization |
| K2 [R5] | `tryFromPointNormal(p, n)` versus `tryFromNormalDistance(n, fl(n·p))` | identical k̂; `operator==` true. **Assumes uniform contraction** (§8.5.6.11, row 5 of the guarantee matrix: CONDITIONAL); valid in ARNSF's own test builds, where k̂ is computed by the one compiled function under ARNSF's flags (§8.5.2) | determinism under FA |
| K3 [R5] | Copy, assign and move a Plane | equal to the original; `signedDistance` bit-identical | invariant preserved |
| PF-1 [R4 #12] | Planes with the same (n, dist) built by different factories | bitwise-identical k̂, so `operator==` holds. **Assumes uniform contraction** (§8.5.6.11, row 5 of the guarantee matrix: CONDITIONAL); valid in ARNSF's own test builds, where k̂ is computed by the one compiled function under ARNSF's flags (§8.5.2) | k̂ determinism across factories |
| S-zero [R6] | Segments, planes and triangle origins with o = a, d₁ = d₂ = 0, or start = end | the zero-branch results of the S5 table; `ilogb(0)` never called | S1 |
| S-sub [R6] | Triangle with edges 2^(emin+1) | not degenerate; a hit near the centroid | S2 |
| S-mix [R6] | One group containing 2^emax/4 and 2^emin | no overflow; the small component's error ≤ η | S2, S3 |
| FP1 [R5] | Configure-time compile test of a geometry header with `-ffast-math` | `#error` | FA enforcement |
| FP2 [R5] | G-7 property tests with floating-point contraction enabled (`-ffp-contract=fast` and FMA, Clang/GCC). Because `arnsf_geometry` is compiled with ARNSF's own flags (§8.5.2), this requires a dedicated, isolated test configuration/build of ARNSF itself in which the geometry sources are compiled with contraction on — a narrowly scoped testing exception (ADR-031). The production configuration is unchanged: contraction stays disabled (ADR-015) and production guarantees are not weakened. Implemented for the existing procedures | all bounds hold | L0 |
| B_T-1 [R4 #11] | A coordinate of 1e300 (double) in an intersection query | `ARNSF_ASSERT` fires (termination test) | B_T precondition |

Line, ray, segment and plane intersections:

| Id | Setup | Expected | Checks |
|---|---|---|---|
| LP1 [R5] | Plane z = 0; line through (0, 0, 1) with direction (1, 0, 0) | `ParallelWithinTolerance` | honesty; criterion A |
| LP2 [R5] | The same line in the plane z = 0 | `ContainedInPlane` | criterion P |
| RP1 [R5] | Plane z = 0; ray from (0, 0, 1), direction (0, 0, 1) | `NoIntersection` | certified t < 0 |
| BC-1 [R7] | Plane z = 0; ray from (0, 0, 1), direction (0, 0, 1) | `NoIntersection`, and the Ray–Plane certificate abs(ŝd_s(o)) > (2ε ⊗ (Σ̂_s ⊗ k̂)) ⊕ η holds (ADR-040) | Ray–Plane sign branch with its certificate (Lemma BC) |
| RP2 [R5] | Ray from (0, 0, 1), direction (1, 0, 0) | `ParallelWithinTolerance` | honesty |
| RP3 [R4 #4] | Ray certified non-parallel, pointing away from the plane | `NoIntersection` | Ray–Plane `NoIntersection` alternative |
| RP4 [R4 #5] | Ray parallel to the plane and off it | `ParallelWithinTolerance` | honesty |
| BC-2 [R7] | Plane with a general normal, built so the exact h(o) has magnitude < 2^(emin−p) and the pair is not parallel (search in exact arithmetic) | `NoIntersection` if sign(ĥ_s)·sign(ŝ) > 0; never `ParametricPoint{−0}` | sign branch |
| SP1 [R5] | Non-unit normal (c = 1 + 2⁻¹³, float); segment crossing at t = 0.5 with s about 2× the allowance | `ParametricPoint`, t ≈ 0.5 | endpoint rule |
| SP2 [R5] | Coordinates about 2⁵⁰ (double); segment of length 1; both ĥ = 0; classified non-parallel | `ParametricPoint{t = 0}`, no NaN | zero rule |
| SP3 [R5] | Zero-length segment off / on the plane | `NoIntersection` / `ParametricPoint{0}` | zero-length convention |
| SP4 [R4 #6] | Segment–Plane: crossing outside [0, 1]; parallel and off the plane; zero-length segment off / on the plane | `NoIntersection`; `ParallelWithinTolerance`; `NoIntersection` / `ParametricPoint{0}` | Segment–Plane alternatives |
| LP3 [R4 #3] | Line nearly (not exactly) parallel to a plane, off the plane, within τa | `ParallelWithinTolerance`, never `NoIntersection` | honesty |
| BC-7 [R7] | Segment whose endpoints lie on one side within the band | uncertified `NoIntersection`, and the band holds | Lemma BC, segment sides |
| PP1 [R5] | n₁ = (0, 0, 1), d₁ = 0; n₂ = normalize(0, 1e-12, 1), d₂ = 1e-3 | `Line`; its point satisfies both plane equations to rounding level | far intersection representable |
| PP2 [R5] | PP1 with τa = 1e-9 | `ParallelWithinTolerance`; the exact intersection line lies at ≥ g/σ − min abs(δ) (≈ 1e6) | Lemma N |
| PP3 [R5] | abs(d) = B_T; σ just above the parallel threshold | `Line`, ‖p₀‖ finite | B_T for Plane–Plane |
| PP4 [R5] | Planes z = 0 and z = 1 | `ParallelWithinTolerance`, returned by the function | variant completeness |
| PP6 [R4 #1] | Exactly parallel planes z = 0 and z = 1 | `ParallelWithinTolerance`; a `static_assert` checks that `PlanePlaneIntersection` and `LinePlaneIntersection` contain no `NoIntersection` | removal of `NoIntersection` from those variants |
| PP5 [R4 #2] | Nearly parallel, distinct planes (σ ≈ 1e-17, double) | `ParallelWithinTolerance`; Lemma N radius checked in exact arithmetic | honesty, Lemma N |
| PC-1 [R3 #1] | n₁ = (1, 0, 0), d₁ = 1; n₂ = c·n₁ = (c, 0, 0), d₂ = c with c = fl(1 + 1e-10), zero tolerances (the same plane, normals scaled differently and equally oriented); and n₂ = (−c, 0, 0), d₂ = −c | `CoincidentPlanes{sameOrientation = true}` and `CoincidentPlanes{sameOrientation = false}`; regression: the superseded Revision 2 criterion abs(d₁ − s·d₂) ≤ distance would not classify them as coincident | coincidence despite differently scaled normal representations |
| PC-2 [R3 #2] | n₂ = λn₁, d₂ = λd₁ exactly representable and passing `isUnit`, λ = ±(1 + j·2⁻²⁸) (double) / ±(1 + j·2⁻¹³) (float); abs(d) at 2^±40, 2^±300, 2¹⁰⁰⁰ and subnormal 2⁻¹⁰⁶⁰ | always `CoincidentPlanes`, orientation = sign of λ | C-G1, O |
| PC-3 [R3 #3] | Exactly parallel, **distinct** planes (gap g > 0); not the coincident case of PC-1 | `ParallelWithinTolerance` when τd < g(1 − 12u); `CoincidentPlanes` when τd ≥ g(1 + 12u) + band | C-G2, C-S. Revision 3 expected `NoIntersection` in the first case; Revision 4 removed `NoIntersection` from the Plane–Plane result (ADR-029), so the expected alternative is `ParallelWithinTolerance` |
| PC-4 [R3 #4] | σ = τa(1 − 16u) and σ = τa(1 + 12u) + 3.5ε + margin; the same pattern for g against τd | PAR, respectively `Line`; analogous for COIN | threshold bands |
| PC-5 [R3 #5] | d₁ = d₂ = 0; d₁ = 0 with d₂ subnormal; abs(d) ≈ Ω; abs(d₁)/abs(d₂) = 2⁻¹⁰⁰⁰; τd = 1e308 with tiny d | the specified results; no overflow; COIN when PAR on the τd overflow path | extreme distances |
| PC-6 [R3 #6] | τa = ½, planes at 29°; τa > ½ | correct orientation; assertion on τa > ½ (termination test) | O, precondition |
| PC-7 [R3 #7] | Exactly translated exactly parallel planes; a nearly parallel pair translated far from the origin | classification unchanged; respectively changed consistently with Lemma J | frame dependence |
| PC-8 [R3 #8] | `Line` origin with non-unit normals | residuals of both plane equations at rounding level relative to abs(d) + ‖p₀‖ | non-unit-safe origin formula |
| PC-9 [R3 #9] | Two identical runs of the Plane–Plane tests | bitwise-identical results | D1 |

Triangles:

| Id | Setup | Expected | Checks |
|---|---|---|---|
| RT1 [R5] | Triangle (0,0,0), (1,0,0), (0,1,0); ray from (−1000, 0.25, 1.00025e-3), direction normalize(1, 0, −1e-6) | `TriangleHit`, t ≈ 1000.25, barycentric ≈ (0.5, 0.25, 0.25) | nearly parallel ray with a real hit |
| RT2 [R5] | RT1 with τa = 1e-5 | `ParallelWithinTolerance` (not `NoIntersection`) | honesty |
| ST1 [R5] | Segment from (−1000, 0.25, z₀) to (1000, 0.25, z₀ − 2e-3), z₀ = 1.00025e-3 | `TriangleHit` at t ≈ 0.500125 | nearly parallel segment |
| BT1 [R5] | Triangle with edges 2⁹³⁰ near coordinates ±2⁹⁶⁹ (double; float analogous); ray from −B_T | `TriangleHit` or `NoIntersection`; all values finite | B_T for the procedure |
| BT2 [R5] | Segment of length about 3.4·B_T (float, coordinates about 1e31) | N̂_d finite; correct classification | requirement S |
| BT3 [R5] | Exactly coplanar ray near B_T, nearly parallel to one edge | finite interval with tExit ≤ T_max, or `NoIntersection` | T_max clamp |
| PS-7 [R7] | Coplanar ray; triangle with side 2⁻⁴⁰ far from the ray origin (‖o − a‖ ≈ 2⁴⁰) | T_max ≥ the exact tExit; finite interval or `NoIntersection` | T_max units |
| RT3 [R4 #7] | Ray/Segment–Triangle classified parallel and off the plane | `ParallelWithinTolerance`, never `NoIntersection` | honesty |
| DEG-scale [R2] | Triangles scaled by exact powers of two (double 2⁻⁶⁶⁴ and 2⁴⁹⁸; float 2^±60) | identical degeneracy classification | S6 (conditional) |
| UF1 [R5] | Triangle with edges 2^(emin+1); ray aimed at its centroid | `TriangleHit` | DEG scaling, underflow |
| UF2 [R5] | Segment of length 2^emin crossing a plane | `ParametricPoint` | S, underflow |
| UF3 [R5] | Point at subnormal coordinates, exactly on a plane through the origin | in-plane classification | S for criterion P |
| ZT1 [R5] | Zero-length segment against a triangle: off the plane / in the plane inside / in the plane outside / degenerate triangle | `NoIntersection` / `CoplanarIntersection{0, 1}` / `NoIntersection` / `DegenerateTriangle` | zero-length convention, check order |
| ZT2 [ADR-039] | Triangle a = 0, b = (L, 0, 0), c = (0, L, 0), L = 2⁻⁵⁰⁰ (double) or 2⁻⁶⁰ (float), also for ZT3–ZT5; zero-length segment x = (H, H, 0), H = 2⁹⁰⁰ or 2⁹⁰; τd = 0 | `NoIntersection` | finiteness and outside verdict for a far point |
| ZT3 [ADR-039] | x = (L/4, L/4, H), H as in ZT2, τd = 2H | `CoplanarIntersection{0, 1}`; every f̂ᵢ is exactly zero | finiteness only |
| ZT4 [ADR-039] | x = (L/4, L/4, H), H = 2⁵³⁰ (double) or 2⁷⁰ (float), τd = 2H | `CoplanarIntersection{0, 1}`; every f̂ᵢ is positive (in-plane components survive as subnormals) | exponent j_r, inside |
| ZT5 [ADR-039] | As ZT4 with x = (L, L, H) | `NoIntersection`, uncertified: f̂ᵢ < 0 for the edge b → c only, far below E_f,i | exponent j_r, outside |
| ET-band [R6] | Ray at sin θ ≈ 10⁻¹⁰ crossing near an edge | if uncertified, the exact distance of p* from the edge ≤ the T6 band, checked in exact arithmetic | T6 band |
| ET-cert [R6] | Ray passing at 10⁶ × that bound outside an edge | `NoIntersection` with the certificate holding | T6 certificate |
| Bary-far [R6] | ‖x − a‖ = 2^⌊emax/4⌋·L | finite λ̂; error within E_λ | `tryBarycentric` conditional range |
| TFP-big [R6] | Coordinates of a at 0.6Ω | `nullopt` allowed although not degenerate; `isDegenerate` reports false | `tryFromPoints` conditional range |
| Orient [R6] | Sliver with ρ̂ just above 4ε, coplanar ray | orientation sign correct; clipping consistent | T7 orientation |
| BC-3 [R7] | Triangle (0,0,0), (1,0,0), (0,1,0); ray at (2, 2, 0) | `NoIntersection`, T6 certificate holds | T6 certified |
| BC-4 [R7] | Same triangle; ray at (0.5, 0, 0), exactly on an edge | `TriangleHit` (closed sets), uncertified | T6 boundary (G-8) |
| BC-5 [R7] | Same triangle; ray at (0.5, −1e-17, 0) with o at distance ≈ 1 | if `NoIntersection`: certificate fails and the world-unit T6 band holds (exact check); if `TriangleHit`: uncertified | Lemma BC, T6 |
| BC-6 [R7] | Ray origin 1e-300 above the triangle plane, direction upward at 45° | `NoIntersection` from T5; if uncertified, abs(h(o)) ≤ 2.01·A_E·‖o − a‖ | Lemma BC, T5 |
| BC-8 [R8] | Ray–Triangle with all exponents different and nonzero (edges ≈ 2⁻³⁰, ‖o − a‖ ≈ 2³⁰); segment variant with length ≈ 2¹⁰ | for every i, abs(2^J·T̂ᵢ − Tᵢ) ≤ 2^J·E_T,i (exact, with the exact J); sign(T̂ᵢ) = sign(Tᵢ) whenever abs(T̂ᵢ) > E_T,i | L-scale, L-triple |
| BC-9 [R8] | BC-5 with every input multiplied by 2⁴⁰ and by 2⁻⁴⁰; segment variant | classification and certificate decisions identical (S6, uniform contraction); if uncertified the world-unit band holds and the computed band scales by exactly 2^(±40) | units of the T6 band |
| BC-10 [R8] | Segment–Triangle crossing near an edge, d̂ scaled (j_d ≠ 0), start far from the triangle | if uncertified, dist(p*, edge line) ≤ 12ε(1 + 12u)·‖start − vᵢ‖/sin θ + 2^(J+2)·η/(abs(s)·‖gᵢ‖) (exact check) | j_d in J |
| BW-1 [R7] | Hit with exact weights (0.25, 0.25, 0.5) | each λ̂ᵢ ∈ [0, 1]; abs(Σλ̂ − 1) ≤ 3u/(1 − 4u) + 3·2^(emin−p), exact sum | Lemma W, sum |
| BW-2 [R7] | Random hits, 10⁶ per type, checked in exact arithmetic | the same bounds; no weight −0 | Lemma W |
| BW-3 [R7] | Weight normalization with input (0, 0, 0); a searched end-to-end fallback input (tiny triangle, distant grazing ray) | (fl(1/3), fl(1/3), fl(1/3)), sum within u/2; every fallback is uncertified unless V, and the fallback band of Lemma W holds for all three edges | Lemma W, fallback |
| Z-1 [R9] | Ray with o = a exactly, pointing into the triangle (not parallel) | `TriangleHit` with t̂ = +0, certified by V | exact zero by vertex coincidence |
| Z-2 [R9, clarified] | Ray origin o = b exactly (the group {o − a} is not zero); the direction is one that T3 classes as non-parallel | (a) `TriangleHit` certified by V (the accuracy of t̂ is not part of this test); or (b) `NoIntersection`, where the test recomputes the deciding values with the specified operation order (ĥ_s, ŝ for T5; T̂ᵢ for T6) to identify the decision, which must be **uncertified** with its band holding in exact arithmetic: T5 rejection — abs(ĥ_s) ≤ A_E·N̂_q,s and abs(h(o)) ≤ 2.01·A_E·‖o − a‖; T6 rejection at edge i — −E_T,i ≤ σ_e·T̂ᵢ < 0 and dist(p*, edge line i) ≤ 12ε(1 + 12u)·‖o − vᵢ‖/sin θ + 2^(J+2)·η/(abs(s)·‖gᵢ‖), J = j_w + k. A certified `NoIntersection` is a failure; the rejection need not come from T5 | V; Lemma BC for T5 and T6; an exact intersection is never certified disjoint |
| Z-3 [R9] | Triangle in the plane z = 0; o = (0.2, 0.2, 0); non-parallel direction | `TriangleHit`, uncertified (side), even if ĥ_s = 0 | a computed zero does not certify |
| Z-4 [R9] | Tilted triangle; exact h(o) tiny with h(o)·s > 0 (t* < 0), built so T5 passes (search in exact arithmetic) | if `TriangleHit`, it is uncertified and abs(t*)·‖d‖ ≤ 2.01·A_E·‖o − a‖/sin θ | band behind the origin |
| Z-5 [R9] | o at height ±10⁻²⁰·‖o − a‖ above the plane, pointing toward it | uncertified hit or `NoIntersection`; the band holds | uncertain side |
| E-1 [R9, clarified] | Segment with start = b exactly, end ≠ start; the direction d̂ is one that T3 classes as non-parallel | (a) `TriangleHit` certified by V; or (b) `NoIntersection`, where the test recomputes the deciding values (ĥ₀,s, ĥ₁,s for T5; T̂ᵢ for T6), and the decision must be **uncertified** with its band holding in exact arithmetic: T5 rejection — the certificate fails, at least because abs(ĥ₀,s) ≤ A_E·N̂₀,s for the start, and some endpoint lies within 2.01·A_E·‖x_j − a‖ of the plane (at least the start, where h₀ = 0); T6 rejection at edge i — −E_T,i ≤ σ_e·T̂ᵢ < 0 and dist(p*, edge line i) ≤ 12ε(1 + 12u)·‖start − vᵢ‖/sin θ + 2^(J+2)·η/(abs(s)·‖gᵢ‖), J = j_w + k + j_d. A certified `NoIntersection` is a failure; the rejection need not come from T5 | segment V; Lemma BC for T5 and T6; an exact intersection is never certified disjoint |
| E-2 [R9] | Segment from height +1 to −1 through the interior | `TriangleHit` certified by S | certified crossing |
| E-3 [R9] | One endpoint certified on one side; the other at a tiny nonzero exact height of the same sign as the first (about 10⁻²⁰·‖x − a‖ or the rounding size of the type) but with ĥ of the opposite sign or zero (search in exact arithmetic) | uncertified `TriangleHit` (if the edges pass); the uncertain endpoint satisfies abs(h) ≤ 2.01·A_E·‖x − a‖; the segment truly lies on one side | "entirely on one side within the band" |
| E-4 [R9] | Both endpoints uncertain (short segment far from vertex a, nearly at the plane, classed non-parallel) | uncertified; both endpoint bands hold | (d) for both endpoints |
| E-5 [R9] | Both ĥ have the same sign but are uncertain | `NoIntersection`, uncertified; the T5 band holds | segment branch |
| E-6 [R9] | Endpoint exactly on an axis-aligned plane (z = 0), not a vertex, with ĥ = 0 | never "certified on plane"; the hit is uncertified | limitation 7 |
| VAR [R5] | A test matrix linking each variant alternative to a test above that returns it | every alternative returned at least once by an actual function | completeness |

Why Z-2 and E-1 cannot be certified disjoint (from proven statements):
h(b) = 0 exactly (Lemma SC.2), so the T5 certificate (abs(ĥ_s) > A_E·N̂_s)
cannot hold; the line meets the plane at p* = b, so fᵢ(b) ≥ 0 for every i and
the T6 certificate (some fⱼ(p*) < 0) cannot hold.

**Side-underflow regression tests
([ADR-040](DECISIONS.md#adr-040--side-certificates-under-underflow-one-exponent-per-segment-endpoint-and-an-underflow-term-for-planes)).
Implemented as tests, accepted by the owner on 2026-12-13.** In a build with FMA
contraction (test FP2) SU-5 does not assert the returned alternative. `u` =
2⁻¹¹⁴, `H` = 2⁹⁶⁰ (`float`: `u` = 2⁻⁴⁹, `H` = 2¹⁰⁰). T1 = (0,0,0), (5,0,3),
(0,1,0); T2 = (0,0,0), (5,1,3), (−5,1,−3); N = the plane through the origin
with normal (−3, 0, 5) normalized; E2 = (0, H/2, −H).

| Id | Setup | Expected | Checks |
|---|---|---|---|
| SU-1 | Segment (500.6u, 0, 300.4u) → E2, T1 | `TriangleHit` with t̂ = 0 | own group per endpoint |
| SU-2 | The same segment, plane N | `ParametricPoint` | own group per endpoint, plane |
| SU-3 | Unit triangle; segment (0, 0, −2⁻¹⁰⁰⁰) (`float` −2⁻¹⁰⁰) → (−H, −H, −H) | `NoIntersection`, T5 certificate holds | no false hit |
| SU-4 | Segment (109.45u, 0.25, 65.55u) → E2, T2 | `NoIntersection` | no certificate S for a disjoint segment |
| SU-5 | Ray from (500.6u, H, 300.4u), direction (1, 0, −1) normalized, plane N | `NoIntersection`; the plane side certificate does not hold; the band with 2η·2^e holds | η term in the certificate |
| SU-6 | Zero-length segment at (601u, H, 300.5u), plane with normal (−1, 0, 2) normalized (the point is exactly on it) | `ParametricPoint{0, start}` | G1 of P under underflow |
| SU-7 | Triangle (0,0,0), (3,0,1), (0,7,1); segment from (3, 21, 4)·2⁻⁵⁴² (`float` (15, 7, 6)·2⁻⁷⁹), exactly on the plane, to (0, 0, 1) | the start's side is not certified; a `NoIntersection` is uncertified and its band holds | the certificate as the test evaluates it (the library computes none). It fails only if that evaluation uses both one exponent for the two endpoints and an unscaled norm: with its own group per endpoint the scaled and unscaled norms of the start coincide, and with the scaled norm the choice of group changes nothing, so neither choice is tested on its own. With both, it fails where the computed height is then nonzero (it is with MSVC without contraction; the test does not assert it) |

**G-10 test requirements [G-10, approved; ADR-034].** The segment-pair groups
are implemented in `libs/geometry/tests/test_closest_points.cpp` (2026-12-16);
the line-pair tests, including NP-4 and LR-3, are deferred. Exact-arithmetic
checks use the oracle of §10.6a. Not implemented, or implemented short of the
text (the QC-1 and DC-1 departures accepted by the owner, 2026-12-16; SB-1
stays open):
SB-1 is not implemented, because the expression of P7 that derives the K5
constants is not recorded, and a comparison of the listed values with the
recorded ones cannot fail;
QC-1 has no input with x ∈ (1, 1 + u]: after scaling, n and d lie in [1, 2) on a
grid of spacing 2u, so x > 1 implies x > 1 + u, and the test uses the nearest
quotients above 1, (2 − ε)/(2 − 2ε) and 2/(2 − ε);
DC-1 is not asserted in the contraction build, where the test's own norm may be
fused differently.

| Group | Tests |
|---|---|
| Exact oracle | R2-LEM (the R2 lemma, u, v ≠ 0); SB-1 (exact derived constants ≤ the recorded bounds of K5); SSA-EX (SS-A against exhaustive exact minimization: b > 0, b < 0, b = 0, all edges and corners); BND-1 (branch agreement at t₁ ∈ {0, 1}) |
| MS / QC | MS-1: zero terms, subnormal coefficients, exponent gaps up to the full range, exact and near cancellation; asserts row 52 against the oracle. MS-2: p = 1000, x = 2⁻¹⁰⁷⁴, q = −100, y = 1 (scaling both terms by max(p, q) fails it). QC-1: E ∈ {−1, 0, 1}, x ∈ (1, 1 + u], n = 0, subnormal n |
| Classification | D2-G1 (exactly parallel → `parallel`), D2-SB (`parallel` ⇒ oracle σ ≤ 6.8285ε), D2-CERT (`non-parallel` ⇒ oracle σ > 1.1715ε); NP-4 and LR-3 (test D1) are deferred, see the line-pair row |
| Exact-parallel R2 | SS-1 to SS-12, SS-16, each compared with the oracle |
| SS-8 (reversal) | (a) Oracle: in exact arithmetic, reversing the second segment leaves s and both points unchanged and gives t′ = 1 − t. (b) Bitwise assertion only for verified cases: the test replays every floating-point operation of procedure SP for both runs and checks each rounded result against its exact value; only if all are exact does it assert s, pointOnFirst and pointOnSecond bitwise equal and t′ = 1 − t exactly. SS-8's inputs pass this check by hand; the test must re-verify them mechanically. (c) All other cases: observation only (UNVERIFIED) |
| Near-parallel representative | CE-1 (binary64: (0,0,0)–(1,0,0) vs (0,0,0)–(1,2⁻⁵³,0): `parallel`, s = t = 0.5, distance 2⁻⁵⁴, D* = 0; binary32 analogue with 2⁻²⁴: distance 2⁻²⁵), CE-1×2⁶⁰ (distance 64, D* = 0), CE-2 ((0,0,0)–(1,0,0) vs (0,−2⁻⁵⁵,0)–(1,3·2⁻⁵⁵,0): `parallel`, R2 distance 2⁻⁵⁵, D* = 0 at s* = t* = ¼) |
| Range | RG-1: coordinates near ±Ω/4 with large differences between e_u, e_v, e_r → finite results |
| Line pairs (deferred from Stage 2 with the operation, ADR-035) | LR-1 (origin coordinates 2⁹⁷⁴ violate the B_T/2 precondition → `ARNSF_ASSERT` termination test); LR-2 (asserted only after the pre-implementation item); LL-1 to LL-6 (`nullopt` cases only); NP-4 (D1 recomputed in the specified order); LR-3 (D1 `nullopt` for directions that are not exactly parallel) |
| Accuracy | Observation only, no assertion: NP-1(b), NP-2(c), SS-17 under general rotations |
| Consistency | DC-1 (`distance` is bitwise equal to the length of the returned pair); DET-1 (two identical runs) |

**Definitions of the named G-10 tests [APPROVED — owner, 2026-12-16].**
The rows above name SS-1 to SS-12, SS-16, SS-17, NP-1(b), NP-2(c) and NP-4
without defining them (SS-8 only in part: no inputs). The definitions below are
accepted, including SS-13 to SS-15. With the approval the owner deferred NP-4
and LR-3 together with the line-pair operation, and kept NP-1 and NP-2 as
observations only (no assertion on the computed result). The three corrections
made after the third review round of this text were not reviewed, and no review
round is left for that gate.

*Origin.* The inputs and expected values were recovered from the G-10 design
analysis of 2026-11-22 (two drafts, the second revising the first), which was
never committed: it survives only in a local session transcript (session
`3ceeabf7-d10f-4a17-b429-5750d4fb6b5a`), which is not durable. Those drafts
were proposals made before ADR-034 and were never approved. Rows marked
**recovered** repeat the inputs and stated results of the drafts; rows marked
**changed** differ and say how; "recovered intent" means the assertion is the
drafts' but the inputs are those of the changed (a) row. Where a draft stated
only some of s, t, the points and the distance, the others (in the SS table,
in SS-16 and in NP-1(b)) are **new** derivations. So are D* = 1 and the excess
statement in the NP-2 rows and the computed NP-2 result quoted under
"Near-parallel pairs"; the drafts gave no NP-2 values. The drafts also had SS-13 to SS-15 and
NP-3, which the approved rows do not name.

*Segment pairs.* S₁ is the first argument, S₂ the second, each written
start–end; `float` and `double`. Expected values: s, t, `pointOnFirst` /
`pointOnSecond`, distance. Assert s, t and both points with `==` (so −0 equals
+0; only the SS-8 row is bitwise) and the distance `==` `std::sqrt(T(D²))`,
where D² is the integer square of the listed distance. The oracle of §10.6a
checks the listed values: D² is the exact minimum and the exact squared
distance of the returned points equals D². The oracle has no box minimizer, so
the test computes the minimum with the oracle's rationals as the smallest value
over these candidates (s, t): each of the four endpoints with its clamped
projection onto the other segment, and, when Δ ≠ 0 and it lies in [0,1]², the
stationary point ((be − cd)/Δ, (ae − bd)/Δ) (SS-15 needs it). A zero-length
segment takes parameter 0, also as the other segment of a projection. These
suffice: on each edge of the box the squared distance is convex, so the edge
minimum is the clamped projection; a minimum inside the box is a stationary
point, the one above when Δ ≠ 0; and when Δ = 0 the minimizers form a line or
the whole plane, so if one lies inside the box, one also lies on its boundary.
Every product in these cases is exact, so the tests also run in the
contraction build FP2. For these inputs the values follow from the specified operation
sequence (§8.5.7, "follows exactly"); they are not an accuracy guarantee for
other inputs.

| Id | S₁ ; S₂ | Expected | Checks | Origin |
|---|---|---|---|---|
| SS-1 | (0,0,0)–(4,0,0) ; (1,1,0)–(3,1,0) | 0.5, 0.5; (2,0,0)/(2,1,0); 1 | R2: parallel, overlapping, not collinear | recovered |
| SS-2 | (0,0,0)–(1,0,0) ; (3,1,0)–(5,1,0) | 1, 0; (1,0,0)/(3,1,0); √5 | R2: parallel, disjoint | recovered |
| SS-3 | (0,0,0)–(1,0,0) ; (3,0,0)–(5,0,0) | 1, 0; (1,0,0)/(3,0,0); 2 | R2: collinear, disjoint | recovered |
| SS-4 | (0,0,0)–(1,0,0) ; (1,0,0)–(2,0,0) | 1, 0; (1,0,0)/(1,0,0); 0 | R2: touching (G-8) | recovered |
| SS-5 | (0,0,0)–(2,0,0) ; (1,0,0)–(3,0,0) | 0.75, 0.25; (1.5,0,0)/(1.5,0,0); 0 | R2: partial overlap | recovered |
| SS-6 | (0,0,0)–(4,0,0) ; (1,0,0)–(2,0,0) | 0.375, 0.5; (1.5,0,0)/(1.5,0,0); 0 | R2: one inside the other | recovered |
| SS-7 | (0,0,0)–(2,0,0) ; (0,0,0)–(2,0,0) | 0.5, 0.5; (1,0,0)/(1,0,0); 0 | R2: identical | recovered |
| SS-8 | SS-5 and SS-5 with S₂ = (3,0,0)–(1,0,0) | reversed run: 0.75, 0.75; (1.5,0,0)/(1.5,0,0); 0 | reversal; assertions as in the SS-8 row above | recovered inputs; the assertion rule is the approved row |
| SS-9 | (0,0,0)–(2,0,0) ; (2,0,0)–(0,0,0) | 0.5, 0.5; (1,0,0)/(1,0,0); 0 | R2: identical, reversed | recovered |
| SS-10 | (1,1,0)–(1,1,0) ; (0,0,0)–(2,0,0) | 0, 0.5; (1,1,0)/(1,0,0); 1 | Z: first has zero length | recovered |
| SS-11 | (0,0,0)–(2,0,0) ; (3,1,0)–(3,1,0) | 1, 0; (2,0,0)/(3,1,0); √2 | Z: second has zero length | recovered |
| SS-12 | (0,0,0)–(0,0,0) ; (0,3,4)–(0,3,4) | 0, 0; (0,0,0)/(0,3,4); 5 | Z: both have zero length | recovered |
| SS-13 | (0,0,0)–(2,0,0) ; (1,1,0)–(1,3,0) | 0.5, 0; (1,0,0)/(1,1,0); 1 | SS-A: endpoint–interior | recovered; not named above |
| SS-14 | (0,0,0)–(1,0,0) ; (2,1,0)–(2,3,0) | 1, 0; (1,0,0)/(2,1,0); √2 | SS-A: endpoint–endpoint | recovered; not named above |
| SS-15 | (−1,0,0)–(1,0,0) ; (0,−1,1)–(0,1,1) | 0.5, 0.5; (0,0,0)/(0,0,1); 1 | SS-A: interior–interior, skew | recovered; not named above, but SS-16 uses it |
| SS-16 | SS-1, SS-5 and SS-15 with the arguments swapped | SS-1: 0.5, 0.5; (2,1,0)/(2,0,0); 1. SS-5: 0.25, 0.75; (1.5,0,0)/(1.5,0,0); 0. SS-15: 0.5, 0.5; (0,0,1)/(0,0,0); 1 | argument order, for these three inputs only (swapping is not bitwise in general) | recovered |

The approved table files SS-1 to SS-12 and SS-16 under "Exact-parallel R2".
That label is approximate: SS-10 to SS-12 take the zero-length branch Z, and
SS-16 includes SS-15, which takes SS-A.

*SS-17 (rigid motion).* (a) SS-1 to SS-15
under each of the 24 rotations that are signed axis permutations, each followed
by the translations (0,0,0), (8,−16,32), (2¹⁰,2¹⁰,−2¹⁰) and (−2²⁰,0,2²⁰).
The test builds the moved inputs and checks with the oracle that no coordinate
was rounded; then s, t and the distance `==` those of the unmoved case and both
points `==` the moved points.
(b) General rotations: observation only, as the approved "Accuracy" row says.
**Changed:** the first draft used random motions; the second limited equality
to motions that change no floating-point value and listed axis permutations,
sign flips and power-of-two translations. The lists of rotations and
translations in (a) are **new**.

*Near-parallel pairs.* NP-1 and NP-2 are recovered in intent. Both first-draft
inputs are changed: NP-1's fails for `float`, and NP-2's (`double` only in the
drafts) fails altogether. Running NP-2 for `float` as well is **new**. **As
named, neither NP-1 nor NP-2 asserts anything about the library's output:** (a)
checks only that the input lies on the intended side of D2 (the test recomputes
it); NP-1(b) and NP-2(c) are observations; NP-2(b) is exact arithmetic. The computed result is nevertheless
fixed by the specified operation sequence (NP-1: s = 0.25, t = 0,
(1,0,0)/(1,1,0), distance 1; NP-2: s = t = 0.5, (2,−1,0)/(2,2⁻⁶¹,0),
distance 1). No such assertion is made: the owner kept NP-1 and NP-2
observation only (2026-12-16).

| Id | Setup | Assertion | Origin |
|---|---|---|---|
| NP-1(a) | S₁ (0,0,0)–(4,0,0); S₂ (1,1,0)–(3, 1 + δ, 0), δ = 2⁻²⁰ (`double`), 2⁻¹⁰ (`float`) | D2, recomputed in the specified order, is `non-parallel` | **changed**: for `float` the drafts' δ = 2⁻²⁰ gives σ ≈ 4ε, inside the gray zone, and D2 as specified returns `parallel` |
| NP-1(b) | As NP-1(a) | Observation only: record s, t, the points and the distance beside the exact minimum (s = 0.25, t = 0, (1,0,0)/(1,1,0), distance 1) | recovered intent; s, t and distance are **new**; observation only, as the approved "Accuracy" row says |
| NP-2(a) | S₁ (0,−1,0)–(4,−1,0); S₂ (1,0,0)–(3, 2⁻⁶⁰, 0) | D2, recomputed in the specified order, is `parallel` | **changed**: the drafts' S₂ end y = 1 + 2⁻⁶⁰ is not representable in either type, so their pair was exactly parallel. This is the same configuration moved by (0,−1,0) |
| NP-2(b) | As NP-2(a) | Exact arithmetic only: d_R2 − D* ≤ 2σ‖v‖, with D* = 1 from the oracle (a case of R2-LEM) | recovered intent |
| NP-2(c) | As NP-2(a) | Observation only: record the computed distance beside D*. The excess is far below one rounding unit, so the record shows nothing about accuracy | recovered intent |

*NP-4 and LR-3 (test D1; deferred, owner, 2026-12-16).* The second draft's
NP-4: line pairs just above the D1 threshold, D1 recomputed in the specified
order, a value is returned if and only if the computed fl‖d₁ × d₂‖ > 2ε. LR-3
above has the same subject. Both assert the result of
`tryClosestPoints(Line, Line)`, which is deferred (ADR-035), and no Stage 2
operation uses D1; both are deferred with that operation, as LR-1, LR-2 and
LL-1 to LL-6 are.

The other cases that the G-10 review record (§11, item 4) lists as missing are
not covered by these definitions and remain open.

*Not defined:* NP-3 (its subject is LR-3's) and the drafts' LL-1 to LL-6
definitions (deferred with the line pair).

*Checks made before the approval.* A bit-level emulation of procedure SP, D2 and
the S5 norm (exact rationals with rounding to nearest-even, `double` and
`float`; not C++, no contraction, no signed zero) reproduced the SS-1 to SS-16
values, D*² from an exact minimization, the SS-17(a) equalities (2 880 runs),
the NP-1 and NP-2 findings and NP-2(b) on the exact R2 pair. The script is
outside the repository, so these runs cannot be repeated from it.


#### 8.5.8 Later-stage content of the module (not stage 2)

Recorded here only to keep the module boundary visible; specified in later
stages:

- Stage 3 (Phase 2): mass properties of `Sphere`, `Box`, `Capsule` for a given
  density — mass, center of mass, inertia tensor — using the stage 2 types
  without redefining them. Mesh mass properties use the divergence-theorem
  formulation for closed meshes; open meshes are rejected.
- Stage 4 (Phase 3): bounding volumes (AABB, bounding sphere), convex hull and
  static triangle-mesh collision shapes, support functions, GJK distance,
  EPA/SAT penetration, ray/shape casts and overlap queries; collision-specific
  use of `Sphere`, `Box`, `Capsule` through the stage 2 types.

#### 8.5.9 Design decisions and open items

| Id | Question | Status | Decision / proposal | Alternatives |
|---|---|---|---|---|
| G-1 | Representation of points and directions | **APPROVED** (owner, 2026-11-21; ADR-026) | Plain `math::Vector3<T>` with roles defined by contracts and parameter names; no `Point3`/`Direction3` wrappers | Strong wrapper types |
| G-2 | Line/ray direction | **APPROVED with refinement** (owner, 2026-11-21; ADR-026) | Unit direction guaranteed by construction; no silent normalization: explicit factories `tryNormalizing` / `tryFromPoints` returning `std::optional`; non-aggregate with private members (§8.5.4) | Arbitrary non-zero direction; aggregates with the invariant as a precondition |
| G-3 | Box representation | **APPROVED** (owner, 2026-11-21; ADR-026) | One general-purpose oriented `Box` (OBB) = `Transform` pose + half-extents (finite, `≥ 0`); no stage 2 AABB; axis-aligned and collision bounds are stage 4 | A stage 2 `AlignedBox` |
| G-4 | Capsule representation | **APPROVED** (owner, 2026-11-21; ADR-026) | `Segment` + radius (finite, `≥ 0`); no redundant endpoint or orientation state | Pose + half height + radius |
| G-5 | Zero radius / zero extents | **APPROVED** (owner, 2026-11-21; ADR-026) | Valid degenerate states (point, segment, rectangle); negative dimensions invalid; operation-specific behaviour in §8.5.4 | Require strictly positive values |
| G-6 | Reporting intersection outcomes | **APPROVED** (owner, 2026-11-21; ADR-028) | Typed, operation-specific `std::variant` results listing only the outcomes possible for each pair of primitives, with named payload structures (§8.5.5.4); `std::optional` stays for construction/validation failures | `std::optional` only; one universal result structure |
| G-7 | Numerical thresholds, degeneracy, triangle sidedness and intersection classification | **APPROVED — PARTLY IMPLEMENTED** (owner, 2026-11-22; [ADR-029](DECISIONS.md#adr-029--numerical-accuracy-of-stage-2-geometry-tolerances-scaling-certificates-and-uncertainty-bands); Revision 9 with the clarification of tests Z-2 and E-1) | §8.5.6: IEEE floating-point model FA; three tolerance classes with default 0 plus derived rounding allowances; power-of-two scaling S1–S7; cached plane factor `k̂`; certificates and quantified uncertainty bands (Lemma BC, Lemma SC); double-sided triangles; `CoplanarIntersection`, `DegenerateTriangle` and `ParallelWithinTolerance` results (amending the result lists of ADR-028); regression tests as listed in §8.5.7 | Superseded draft: `√ε` defaults, coplanar overlap and degenerate triangles reported as no hit; single-sided triangle test; caller-supplied thresholds only |
| G-8 | Boundary inclusion | **APPROVED** (owner, 2026-11-22; [ADR-033](DECISIONS.md#adr-033--boundary-inclusion-semantics-closed-sets-g-8)) — partly implemented (point containment) | Approach A: every primitive is a closed set (§8.5.4); boundary contact is intersection through the existing G-6/G-7 alternatives; the G-7 tie rule (a computed zero counts as included) and all §8.5.6 procedures, certificates and bands are unchanged; `contains` has a mathematical contract (closed set; tolerance overload inclusive, absolute, may be negative) separate from its floating-point implementation, whose numerical status is UNVERIFIED and outside G-7 (§8.5.5.3); no new API, classification, flag or tolerance. Watertight-mesh rules and solid–solid tangency are deferred to stage 4 | Open sets; half-open (tie-breaking) conventions; three-way inside/on/outside classification; a certification flag on `contains` |
| G-9 | Module form | **APPROVED** (owner, 2026-11-22; [ADR-030](DECISIONS.md#adr-030--geometry-module-form-hybrid-static-library), clarified by [ADR-031](DECISIONS.md#adr-031--g-9-clarifications-procedure-placement-scalar-types-and-fp2)) — partly implemented | Hybrid static library `arnsf_geometry` (§8.5.2): class templates, layouts, trivial accessors, tolerance and result types and declarations in public headers; every G-7 procedure and the computation of `k̂` in compiled sources built with ARNSF's floating-point flags, explicitly instantiated for `float` and `double` only; G-7 guarantees unchanged | Header-only templates like `math` (the earlier draft: consumer flags would compile the G-7 procedures); fully compiled with every member out of line (no benefit for trivial members) |
| G-10 | Parallel segment pairs and closest-points semantics | **APPROVED** (owner, 2026-11-24; [ADR-034](DECISIONS.md#adr-034--closest-points-for-segment-and-line-pairs-g-10-d1d2-evaluation-clarification)) — segment pairs implemented (accepted, 2026-12-16), line pairs not | §8.5.5.2 and §8.5.6.13: `closestPoints(Segment, Segment)` returns `ClosestPointPair<T>`; D2 (τa = 0) selects SS-A (`non-parallel`: the minimizer in exact arithmetic) or R2 (`parallel`: the overlap midpoint, a representative within 2σ‖Q₁ − Q₀‖ of D* when not exactly parallel); one-way D1/D2 guarantees (K5); `distance(Segment, Segment)` is the length of the returned pair; `tryClosestPoints(Line, Line)` returns `nullopt` exactly for D1 `parallel`, with an asserted B_T/2 precondition; `distance(Line, Line)` deferred; separate scaling groups, MS, QC/CQ and procedure SP; segment-pair finiteness conditional on abs ≤ Ω/4; floating-point accuracy UNVERIFIED; no caller angular tolerance | The draft rule (s from the second segment's start only); renaming or a tagged result; better-of-candidates; a common scaling group; `distance(Line, Line)` via the distance from `second.origin()`; scaling a mixed sum by max(p, q) |
| G-11 | API shape | **APPROVED** (owner, 2026-11-22; [ADR-032](DECISIONS.md#adr-032--geometry-public-api-shape-g-11)) — partly implemented | §8.5.5: free function templates for every operation; static member factories and member accessors; canonical argument order without reversed overloads; tolerances last (separate `IntersectionTolerances<T>` overloads for intersections); `try…` for every `std::optional` return (`barycentric` renamed `tryBarycentric`), `is…` for predicates; `transformed`, `flipped` kept; read-only internal access to private state through `detail::PlaneAccess` | Member functions on primitives; a mixed member/free style; reversed-order overloads; a public or `detail/` header accessor for `k̂` |
| G-12 | Surface variants and measures | **APPROVED** (owner, 2026-11-24; [ADR-035](DECISIONS.md#adr-035--stage-2-scope-closure)) | Not in stage 2: closest-point and distance operations stay solid-only; surface-only variants are outside stage 2; volume and area are deferred to stage 3 with the mass properties; no stage 2 work added | Add surface closest points and volume/area as general geometry in stage 2 |
| G-13 | Construction form of `Plane`, `Sphere`, `Box`, `Capsule` (raised while applying G-2) | **APPROVED with refinement** (owner, 2026-11-21; ADR-027) | Validated construction: private members, read-only accessors, no setters, `std::optional` factories, valid default states; `Segment` and `Triangle` stay aggregates. No factory normalizes silently: `Plane::tryFromPointNormal` validates a unit normal, normalization only through `tryNormalizingFromPointNormal`; unit length checked with the `isUnit` rule (§8.5.4) | Aggregates with invariants as preconditions plus `isValid` |

**Open items (review of 2026-12-12).** Each is settled before the part of the
implementation that needs it; none in the table is decided yet. Former items,
now decided: FP2 (§8.5.7); `closestPoint(Triangle)` (owner, 2026-12-13: edge
candidates with a face candidate, so that nothing is divided by zero; face
kept on ties, then ab, bc, ca; the barycentric sum is not exactly 1 in
floating point; compiled and explicitly instantiated, without a G-7 guarantee;
§8.5.5.1, §8.5.6.6); the operation order and scaling of the Plane–Plane line
origin `p₀` (owner, 2026-12-13: (C × V)/‖C‖² with Kahan `std::fma` differences
of products for C and V, `d₁, d₂` scaled together, direction unchanged;
accuracy UNVERIFIED; §8.5.6.5, recorded in ADR-038); the zero-length segment
against a triangle (owner, 2026-12-13: x − vᵢ gets its own exponent j_r;
certificate and band CONDITIONAL; §8.5.6.8, recorded in ADR-039); the G-10 test definitions (owner, 2026-12-16:
the definitions of §8.5.7 approved, NP-4 and LR-3 deferred with the line pair,
NP-1 and NP-2 observation only).

| Item | Needed before |
|---|---|
| Line–Triangle intersection: listed in the roadmap scope (D3), not defined here | Stage 2 sign-off |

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

### 10.6a Exact arithmetic oracle (test support, stage 2)

- Lives in `tests/support/` (`arnsf_test/exact.hpp`) and is linked **only into
  test executables**. It is the independent oracle that geometry regression
  tests use wherever G-7 requires exact arithmetic (exact signs, exact
  heights and triple products, band inequalities).
- Every finite `float`/`double` is converted exactly to a rational; sums,
  differences, products and quotients are exact (unreduced fractions of
  arbitrary-precision integers); comparisons are exact. Square roots are
  bounded rigorously from below and above (`sqrtLowerBound`, `sqrtUpperBound`).
- It shares no code with `libs/` and performs no floating-point arithmetic after
  the exact conversion of its inputs.
- Self-tests check it against constants (powers of two, factorials, the binary
  value of `0.1`) and against the IEEE error-free transformations TwoSum and
  TwoProduct, which are theorems of round-to-nearest arithmetic without FP
  contraction and do not involve the oracle.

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
- No reassociation in ARNSF's own targets also when a consumer's global flags
  ask for it: `-fno-associative-math -fno-reciprocal-math -fsigned-zeros`
  (GCC/Clang) and `-ftrapping-math` (GCC only; owner decisions, 2026-12-13).
  GCC 15 needs the last one: with `-funsafe-math-optimizations` and only the
  first three, `b·0.5 − a·0.5` in DEG was still rewritten as `(b − a)·0.5`,
  which overflows. Clang does not need it, and with it stops contracting, which
  the contraction test builds need. These flags do not reach code a
  consumer compiles, including inline functions of ARNSF headers that the
  consumer's translation units emit and the linker may select; flush-to-zero
  set by the consumer's link flags is also not overridden.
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
  library linking `arnsf::core`. `arnsf_geometry` is a static library with
  public headers and compiled sources linking `arnsf::math` and `arnsf::core`
  (§8.5.2, ADR-030); its only compiled source so far is the floating-point
  guard query.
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
| O-15 | Stage 2 general-purpose geometry design decisions G-1 … G-12 (§8.5.9) | **RESOLVED** — G-1 … G-5 (ADR-026) and G-6 (ADR-028) approved 2026-11-21; G-7 (ADR-029), G-8 (ADR-033), G-9 (ADR-030, clarified by ADR-031) and G-11 (ADR-032) approved 2026-11-22 (G-7, G-8, G-9 and G-11 partly implemented); G-10 (ADR-034) approved 2026-11-24, partly implemented (segment pairs, accepted 2026-12-16); G-12 (ADR-035) approved 2026-11-24: not in stage 2 | Before stage 2 geometry is implemented |
| O-16 | Construction form of `Plane`, `Sphere`, `Box`, `Capsule` — decision G-13 (§8.5.9) | **RESOLVED** — approved with refinement 2026-11-21 (ADR-027): validated construction, no silent normalization | — |
