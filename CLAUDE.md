# ARNSF — instructions for Claude Code

ARNSF is a headless C++23 simulation framework. This file holds working rules
and pointers; the technical rules live in `docs/` and are not repeated here.

## Project authority

- The project owner makes all architectural and scope decisions.
- Accepted ADRs are never rewritten; a change needs a new ADR that supplements
  or supersedes the old one ([revision policy](docs/DECISIONS.md)).
- An approved specification is not implemented functionality. Report the two
  separately.
- Never present numerical accuracy marked UNVERIFIED as established or
  guaranteed (ADR-035).
- Do not start implementation unless the owner has explicitly asked for it in
  the current task. A "next" or "remaining work" entry in the roadmap is not
  authorization.

## Where to look

1. [docs/ROADMAP.md](docs/ROADMAP.md), starting with **Resume here**: status,
   remaining work, acceptance criteria.
2. [docs/DECISIONS.md](docs/DECISIONS.md): decisions and their status.
3. [docs/TECHNICAL_SPECIFICATION.md](docs/TECHNICAL_SPECIFICATION.md): read
   only the sections the task needs. Do not load the whole file; search for
   headings first.
4. [README.md](README.md): build and test commands.

[docs/MASTER_ROADMAP.md](docs/MASTER_ROADMAP.md) (in Ukrainian) is the source
of truth for stage scope and order.
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) covers module boundaries and
dependency direction, [docs/DEPENDENCIES.md](docs/DEPENDENCIES.md) covers
dependencies and licensing.

## Engineering rules

Preserve the existing architecture and conventions. Section numbers (§) refer to
the technical specification.

| Rule | Authority |
|---|---|
| C++23 and CMake | §2, §11; ADR-001 |
| Namespaces `arnsf::<module>`, naming, SPDX header | §3; ADR-002 |
| Module set and downward dependencies | ARCHITECTURE §2–§3; ADR-003 |
| No exceptions in `libs/` | §6; ADR-011 |
| No third-party runtime dependencies | DEPENDENCIES §1; ADR-013 |
| No dependency on ARNgine, rendering, windowing or GPU APIs | ARCHITECTURE §1; MASTER_ROADMAP §10 (ADR-004 is still Proposed) |
| Floating-point flags and determinism | §10.9; ADR-015 |
| Numerical correctness: conventions and tolerances | §8; ADR-010, ADR-029 |
| Measure before optimizing | §9.1 |

## Workflow and Git safety

- Before starting, inspect Git status and the relevant documentation.
- Never overwrite or revert changes you did not make for the current task.
- Do not commit or push unless the owner explicitly asks.
- Do not change branches, reset, rebase or amend without explicit
  authorization.
- Ask before expanding the task scope.
- Run only the checks appropriate to the task. Report exactly what was run and
  its result; never report a check as passed if it was not run.
- Before finishing, inspect the complete diff, including new files.

## Session continuity

At the beginning of a new task:

1. Read this file.
2. Read **Resume here** in `docs/ROADMAP.md`.
3. Inspect the branch, HEAD and working-tree status. If they differ from the
   resume section, Git is correct: tell the owner about the difference.
4. Read the relevant ADRs and specification sections.
5. Confirm the task's scope before making changes.

At the end of a task:

1. Summarize what was actually completed.
2. Replace the contents of **Resume here** (it is not a log).
3. Record the repository state there: branch, HEAD, relation to `origin/main`,
   uncommitted changes, and CI status with its evidence.
4. Name the next task and any owner decisions required.

Partially done work is recorded as partial, never as complete. If the task was
read-only, give this summary in the reply and do not edit files.
