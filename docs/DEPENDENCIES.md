# ARNSF Dependencies and Licensing

Version 0.2 (post-audit draft) — 2026-11-21.

> Maintenance status below reflects a check made on **2026-11-21** from public
> package trackers and release listings. Versions were not all confirmed on the
> projects' own release pages. **Re-verify version, license and activity when a
> dependency is actually adopted**, and record the date here.

---

## 1. Policy

1. **Library targets (`libs/*`) depend only on the C++ standard library.**
   (ADR-013)
2. Third-party code is allowed in: tests, benchmarks, tools, and *optional*
   adapter targets that are off by default.
3. Every dependency must have:
   - an OSI-approved license compatible with ARNSF's Apache-2.0 (§5) and
     with typical commercial use by downstream consumers;
   - visible maintenance activity (releases or merged fixes within roughly the
     last 12–18 months) or be small and stable enough to vendor and own;
   - a pinned version (§4).
4. Copyleft licenses (GPL/LGPL/AGPL) are not accepted for anything that is
   linked into consumer binaries. The platform's own standard library is
   exempt when it carries a runtime-library exception (e.g. libstdc++, §6).
5. No dependency is added "for later". It is added in the commit that first
   uses it, with an entry in this file.

## 2. Dependency register

### 2.1 Development-only dependencies for M0

| Dependency | Purpose | License | Maintenance (checked 2026-11-21) | Verdict |
|---|---|---|---|---|
| **Catch2 v3** | Unit and property tests. **Not** used by assertion-termination tests or the no-exceptions smoke test, which use no framework (TECHNICAL_SPECIFICATION §6.5, §10.4) | BSL-1.0 | Active; 3.13 (Feb 2026), 3.14 (Apr 2026) seen in distro trackers, later 3.15.x referenced | **Accepted** (ADR-014, 2026-11-21) |
| **Google Benchmark** | Micro-benchmarks; metadata via `benchmark::AddCustomContext` (TECHNICAL_SPECIFICATION §9.8) | Apache-2.0 | Active; 1.9.5 packaged early 2026, 1.10 version bump seen in mirrors (unconfirmed) | **Accepted** (ADR-017, 2026-11-21) — optional, build-time only |

**Adopted in M0 (2026-11-21), pinned in `cmake/ArnsfDependencies.cmake`:**

| Dependency | Version | Archive | SHA-256 | License re-verified |
|---|---|---|---|---|
| Catch2 | v3.16.1 | `github.com/catchorg/Catch2/archive/refs/tags/v3.16.1.tar.gz` | `d16bd1b8b2364918bd472cb216394acb93bde6784890df0d91bccfb3f28d777d` | BSL-1.0 (LICENSE.txt in archive) |
| Google Benchmark | v1.9.5 | `github.com/google/benchmark/archive/refs/tags/v1.9.5.tar.gz` | `9631341c82bac4a288bef951f8b26b41f69021794184ece969f8473977eaa340` | Apache-2.0 (LICENSE in archive) |

Both are used in M0 (unit tests and the initial micro-benchmarks). Neither is
ever needed by consumers of the ARNSF libraries: Catch2 is used only when
ARNSF's own tests are built (`ARNSF_BUILD_TESTS`, ON only for the top-level
project), Google Benchmark only when benchmarks are built.

**Google Benchmark constraints (owner, ADR-017):**
- Optional build-time / development dependency only, controlled by
  `ARNSF_BUILD_BENCHMARKS` (default `OFF`). When `OFF`, it is neither searched
  for nor fetched.
- Never a runtime dependency: only targets under `benchmarks/` link it; no
  `libs/*` target does (ADR-013).
- Never part of the public API: no public header includes it.
- Consumers never need to install or use it; with benchmarks disabled, the
  libraries and the ordinary tests build and run unchanged.

### 2.2 Optional, later, off by default

| Dependency | Purpose | License | Maintenance | Verdict |
|---|---|---|---|---|
| **Tracy** | Profiler backend for `ARNSF_PROFILE_SCOPE` | BSD-3-Clause | Active; 0.13 (late 2025), 0.14.x (2026) | **Optional adapter**, Phase 7 or when profiling is needed |
| **Eigen** | Sparse/dense solvers if an implicit node-beam integrator is chosen; reference oracle in tests | MPL-2.0 (file-level copyleft: modifications to Eigen files must be shared; using it unmodified is unproblematic for most licenses) | Active; 5.0.0 (Sep 2025, switched to SemVer), 5.0.1 packaged | **Deferred** — decided with ADR-019 |

### 2.3 Considered and rejected (for now)

| Dependency | License | Reason for rejection |
|---|---|---|
| **GoogleTest** | BSD-3-Clause | Not rejected on merit — equally viable, but not selected: the owner chose Catch2 v3 (ADR-014, Accepted 2026-11-21). |
| **doctest** | MIT | Fast compile times, but release cadence has been irregular and maintenance status unclear (2.4.12 widely packaged; a newer 2.5.x is reported but not confirmed). Re-evaluate only if test compile time becomes a measured problem. |
| **nanobench** | MIT | Viable lighter alternative to Google Benchmark; Google Benchmark chosen for its reporting and wide use. |
| **Eigen as core math types** | MPL-2.0 | Fixed-size types are excellent, but: expression templates increase compile time and debug-build cost; historical alignment pitfalls with fixed-size vectorizable types; conventions and API would leak into every public signature; violates ADR-013. Own small math types give full control over layout and `constexpr`. |
| **glm** | MIT (Happy Bunny / MIT dual) | Graphics-oriented (GLSL conventions, `float`-first); conventions belong to rendering adapters, not to the simulation core. |
| **spdlog / {fmt}** | MIT | Logging needs are minimal (ADR-012); `std::format_to_n` into a fixed buffer covers formatting without allocation (TECHNICAL_SPECIFICATION §7.1). |
| **oneTBB** | Apache-2.0 | Heavy runtime dependency; threading goes through a host-supplied interface (ADR-016). |
| **mp-units** | MIT | Compile-time cost and API impact (ADR-010). |
| **xsimd / Google Highway** | BSD-3 / Apache-2.0 | No evidence yet that hand-vectorization is needed; `std::simd` (C++26) may make them unnecessary. Re-evaluate in Phase 7 with profiles. |
| **nlohmann/json, toml++** | MIT | No file-format configuration in the library (ADR-024). May appear in tools or a serialization adapter later. |
| **Physics engines (Box2D, Bullet, Jolt, PhysX, ODE)** | MIT / zlib / MIT / BSD-3 / BSD-3 or LGPL | Not dependencies — ARNSF *is* the physics layer. Used as study references and possibly as comparison baselines in benchmarks (tools only). Any adapted code keeps its license notice and is listed in §3. |

### 2.4 CI services and actions (not linked, not distributed)

| Item | Purpose | License / terms | Policy |
|---|---|---|---|
| **GitHub Actions** | CI service (ADR-025) | GitHub terms of service | Accepted by the owner |
| **First-party actions** (`actions/checkout`, `actions/cache`, `actions/upload-artifact`) | Checkout, caching, artifacts | MIT | Pinned by **full commit SHA**, with the release tag in a comment. M0 uses only `actions/checkout` v7.0.1 = `3d3c42e5aac5ba805825da76410c181273ba90b1` |
| **LLVM apt repository** (`apt.llvm.org`) | `clang-format-22` / `clang-tidy-22` in the static-checks job, matching the LLVM 22 tools used locally (formatting output differs between major versions) | Apache-2.0 with LLVM exception | Official LLVM package repository; tools only, never linked |
| Third-party actions | — | — | None in M0. Each future one needs an entry here (purpose, license, maintenance) and a SHA pin |

Toolchains on CI runners come from the pinned runner image or from the
distribution / LLVM package repositories; versions are printed in job logs.

## 3. Third-party code incorporated into the source tree

None.

If code is adapted from another project (e.g. a GJK implementation), it must
be listed here with: origin URL, commit/version, license, files affected, and
the license text must be retained in `third_party/licenses/` (that directory
is created together with the first such entry; see ARCHITECTURE §4).

## 4. Acquisition and pinning

- `cmake/ArnsfDependencies.cmake` performs `find_package(<dep> CONFIG)` and
  falls back to `FetchContent_Declare(... URL <release-archive> URL_HASH SHA256=...)`
  using `FIND_PACKAGE_ARGS` (ADR-023).
- Versions are pinned to exact release tags; upgrades are separate commits
  that note the reason.
- No git submodules.
- An optional `vcpkg.json` manifest may be added after M0; it must mirror the
  pinned versions and must never be required.
- Offline builds: possible when dependencies are installed system-wide or
  `FETCHCONTENT_FULLY_DISCONNECTED` with a pre-populated cache.

## 5. ARNSF license: Apache-2.0

**Decided 2026-11-21 by the project owner: Apache License 2.0** (ADR-022).
The repository's [`LICENSE`](../LICENSE) is the unmodified official text from
`https://www.apache.org/licenses/LICENSE-2.0.txt` (SHA-256 recorded in ADR-022).

Implications for dependencies and contributions:

- Inbound code (contributions or adapted third-party code) must be under
  Apache-2.0 or a compatible permissive license (MIT, BSD-2/3, BSL-1.0, zlib,
  ISC). Unmodified MPL-2.0 libraries (Eigen) may be used as optional
  dependencies. GPL/LGPL code is not accepted (§1.4); GPLv2-only code is
  license-incompatible in any case.
- Contributions are accepted under Apache-2.0 §5 ("inbound = outbound").
  No CLA or DCO is used at this stage; whether to add one later is open
  (O-10).
- Distributions of ARNSF must include the license text and, if present, the
  NOTICE file.

Options that were compared before the decision (kept for the record):

| License | Pros | Cons |
|---|---|---|
| **MIT** | Simplest, maximally permissive, widely understood | No explicit patent grant |
| **Apache-2.0** | Permissive, **explicit patent grant and patent-retaliation clause** (relevant for algorithmic work), contribution terms built in | Longer; incompatible with GPLv2-only projects; NOTICE file handling |
| **MIT OR Apache-2.0 (dual)** | Users choose; combines simplicity and patent grant; common in some ecosystems | Slightly more documentation |
| **BSD-3-Clause** | Permissive, non-endorsement clause | No patent grant |
| **zlib** | Very permissive, used by Bullet/Box2D (Box2D now MIT) | No patent grant; less familiar to corporate legal teams |
| **MPL-2.0** | File-level copyleft: improvements to ARNSF files flow back, while consumers can stay proprietary | Some organizations avoid any copyleft |

All proposed dependencies (BSL-1.0, Apache-2.0, BSD-3, MIT, MPL-2.0 unmodified)
are compatible with Apache-2.0 for the dev-only/optional use described above.

## 6. Toolchain (not linked, listed for completeness)

| Tool | Use | License |
|---|---|---|
| CMake ≥ 3.28 | Build | BSD-3-Clause |
| Ninja | Generator | Apache-2.0 |
| clang-format / clang-tidy | Formatting, static analysis | Apache-2.0 with LLVM exception |
| GCC / Clang / MSVC | Compilers | Their respective licenses; produced binaries are not restricted |
| libstdc++ / libc++ / MSVC STL | Standard libraries (Tier-1 CI) | GPLv3 with GCC Runtime Library Exception / Apache-2.0 with LLVM exception / Apache-2.0 with LLVM exception | Linked as the platform's standard library; no impact on ARNSF's license |
| Sanitizers (ASan/UBSan/TSan) | CI | Part of compilers |
