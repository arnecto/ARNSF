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

[docs/MASTER_ROADMAP.md](docs/MASTER_ROADMAP.md) is the source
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

## Language

- All project files, code, comments, commit messages, task briefs and agent
  reports are in English. Do not write Ukrainian into the repository.
- The owner reads Ukrainian in the Claude desktop chat. That chat explains and
  translates; it is not a source of truth.
- A report to the owner is plain-language: what was done, what was verified
  (which checks actually ran), what is not covered, and what needs an owner
  decision. Derivations stay in linked documents, not in the report body.

## Autonomy and delegation

- Within a task the owner has authorized, work end to end without asking:
  implement, build, run the checks, run the review gates, fix valid findings.
  Stop and ask only for an owner decision:
  - architecture or ADR changes, and any change of a status to "approved";
  - commit, push, branch changes;
  - expanding the task scope;
  - accepting a risk that stays UNVERIFIED.
- Implementation of a specification section is authorized only after the owner
  has approved that section. A draft or a roadmap "next" entry is never
  authorization.
- The main Claude desktop chat coordinates and does not write code. It
  explains, records the owner's decisions and checks results, and reads only
  what the current step needs, to keep its context small. For an authorized
  implementation task it starts a separate coder session without asking again.
  That session implements, runs the checks, runs the reviewer subagents at the
  review gates itself, updates **Resume here** and reports back briefly.
- The brief for such a session is in English, self-contained (task, scope,
  paths, relevant ADRs and spec sections, acceptance checks, what is
  UNVERIFIED) and names the stop conditions above. The chat is responsible for
  the brief's completeness. Follow-up messages to sessions and subagents, and
  their reports, are in English too.
- Reviewer models: Opus only at the critical gates listed below; routine
  reviews go to the Sonnet reviewer.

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

## Independent review gates (two-model workflow)

Roles: Sonnet is the implementing agent in the coder session. Two project
subagents in `.claude/agents/` provide independent read-only review:
`arnsf-reviewer-sonnet` (routine) and `arnsf-reviewer-opus` (critical). Each is
a separate-context subagent inside the same Claude Code session, not a separate
session. Reviewers are advisory. Only the owner approves decisions, changes
project statuses, or authorizes implementation. Both reviewers inspect
repository files themselves and are strictly read-only (tools: Read, Grep,
Glob). Do not change global Claude Code settings or hooks for this workflow.

### Review gates

Review happens at these checkpoints, not continuously:

1. Before presenting a specification section, ADR draft or roadmap/status
   change to the owner.
2. After a mathematical derivation, convention/tolerance choice, or
   oracle/test design.
3. After a non-trivial implementation slice (one the owner asked for), before
   reporting it complete.
4. Before rewriting **Resume here** at the end of a task, when the task changed
   docs or code.
5. When the owner asks for a review.

Do not invoke a reviewer after individual edits, for typos or formatting, or
for read-only Q&A.

### Routing: classify before delegating

Before every review, classify it and state the classification and the chosen
reviewer in one line.

- **CRITICAL: `arnsf-reviewer-opus`, mandatory.** A review is critical if it
  involves any of:
  - mathematical proofs or derivations;
  - numerical stability or floating-point correctness and behavior;
  - determinism guarantees;
  - critical geometric or physical invariants;
  - shared mathematical or engineering assumptions that other work depends on;
  - critical evidence gates, and other high-cost-of-miss decisions where a
    missed error would invalidate substantial downstream work;
  - **fundamental architecture decisions**: a change to the approved module
    set or approved dependency rules (ARCHITECTURE sections 2-3, ADR-003); the
    introduction of an upward or cyclic dependency; a change to a public
    contract on which other components depend; an irreversible ADR-level
    decision or a determinism contract; any decision whose failure could
    invalidate substantial downstream work.
- **ROUTINE: `arnsf-reviewer-sonnet`.** Documentation and specification
  consistency; cross-references, status wording and naming; ordinary API design
  and consistency; routine implementation review; unit-test and ordinary
  test-coverage review; standard algorithm review that relies on no new proof
  and no numerical guarantee; focused verification of fixes (subject to the
  round limit below); and **ordinary architecture review**: checking work
  against already-approved architecture, module placement, dependency
  consistency, and architectural analysis that does not alter foundational
  assumptions. Ordinary architecture is not automatically critical.
- **Uncertain classification.** If it is uncertain whether a task falls within
  a critical category, route it to Opus. Uncertainty about an ordinary task
  does not automatically require Opus.
- Never downgrade a critical review to the Sonnet reviewer for any reason other
  than explicit owner selection (see Priority below), and never split a
  critical review into pieces to make them look routine. The Sonnet reviewer
  can neither downgrade nor waive a critical classification.
- **Automatic escalation.** If `arnsf-reviewer-sonnet` was chosen by these
  routing rules (not by explicit owner selection) and either returns
  `ESCALATION: RECOMMENDED` or reports an unverified claim in a critical
  category, run the review with `arnsf-reviewer-opus`. The critical review gate
  is not complete until that Opus review has completed and its model has been
  verified (see the fail-closed rule below).
- **Unverified claims.** Any claim in a critical category that the Sonnet
  reviewer cannot verify must be escalated to Opus. The Sonnet report must give,
  for each such claim: the exact claim; why it matters; the source material
  needed to assess it; and whether it belongs to a critical category. An
  unverified claim in a non-critical category is reported to the owner and does
  not by itself require Opus. Escalation never depends on the reviewer's
  confidence alone.
- **The Sonnet reviewer never satisfies the critical independent-review
  requirement (never closes a critical review gate) by itself.**
- **Owner-directed Sonnet review.** If the owner explicitly named
  `arnsf-reviewer-sonnet`, do not launch Opus automatically, even if the
  reviewer recommends escalation (see Priority below).

### Priority: owner selection versus mandatory Opus

Priority order, highest first:

1. **Explicit owner selection of a reviewer wins.** The owner's authority takes
   precedence over the mandatory-Opus rule. "Explicit" means the owner names
   `arnsf-reviewer-sonnet` or `arnsf-reviewer-opus` (or says "Sonnet reviewer" /
   "Opus reviewer"). A general remark such as "quick check" is not a selection.
2. If the owner selects the Sonnet reviewer for a review that is CRITICAL or
   may be critical, before running it state in one line that the review is
   critical and that mandatory Opus review is being waived at the owner's
   direction. Then follow the owner's choice without further argument.
3. Report such a review as "owner-directed Sonnet review of a critical item".
   It never silently becomes an Opus review, does not count as one, does not
   satisfy or replace the mandatory Opus independent-review requirement, and
   does not consume any critical Opus round. Report
   any `ESCALATION: RECOMMENDED` and any unverified critical claim the reviewer
   returned, state that the Opus review was not run, and offer the owner the
   option to authorize a separate Opus review. Do not launch Opus
   automatically.
4. If the owner selects the Opus reviewer for a routine review, use Opus.
5. Without an explicit selection, the routing rules above apply, and the
   mandatory-Opus rule is not waivable by the Sonnet reviewer.

### Fail-closed rule for critical reviews

- If `arnsf-reviewer-opus` cannot be launched (denied, errored or unavailable),
  report that the Opus review was not run. Never substitute the Sonnet
  reviewer.
- If the actual resolved model of an Opus review cannot be verified as Opus
  (see "Verifying which model ran" below), report the review as unverified.
- A result that Claude Code marks as partial (the reviewer reached its
  `maxTurns` limit), or a report marked `STATUS: INCOMPLETE`, is an incomplete
  review. It is never a passed review and does not satisfy the
  independent-review requirement. Report it to
  the owner, who decides whether a rerun is authorized.
- A critical review gate remains incomplete until a valid, verified, complete
  Opus review has completed, unless the owner explicitly waives that
  requirement (Priority rule 2). There is no automatic waiver.
- Review completion is not owner approval. A complete Opus review satisfies the
  independent-review requirement only. It does not approve the reviewed work,
  authorize implementation, resolve findings, or constitute owner acceptance.
  Completing the required independent review does not itself close the
  engineering decision or implementation gate. Only the repository owner can
  accept the result, resolve outstanding findings, change project status, or
  authorize implementation.
- Never describe a review that was not run, is unverified or is incomplete as
  completed.

### Handoff brief

Reviewers have no conversation context and no git or shell access. The brief
must give:

- the task and its scope;
- the exact paths of changed and new files, including untracked ones;
- precise source locations wherever possible: file path, section or heading,
  and exact line range when known, plus the definitions and dependencies the
  claim needs;
- the relevant ADR and section numbers;
- the specific claims to check;
- what is UNVERIFIED;
- the diff, when it helps.

Ask what is wrong; do not paste conclusions to be confirmed. For a critical
review, never present another reviewer's conclusions as the basis of the
assessment: the Opus reviewer reads the original sources and derives its own
conclusions. A brief may say which locations changed since an earlier review.

Reviewers start from the cited locations and do not reread large shared
documents in full by default. They may and must read any further context needed
to verify a claim, such as definitions, dependencies and approved decisions
outside the cited ranges. A short brief is not a substitute for sufficient
evidence, and a necessary source is never omitted to save tokens. Reviewers
still read the applicable project rules in this file; automatic loading of this
file into reviewer contexts is not relied on here.

### Finding contract (both reviewers)

Every substantive finding states: severity (BLOCKER, MAJOR or MINOR); the exact
file path and line range where applicable (never invented); the specific claim
or implementation challenged; a concrete failure scenario, counterexample or
derivation; why that evidence demonstrates a defect; and the assumptions or
conditions it depends on. A possible issue that cannot be demonstrated is a
question or an unverified item, not a finding. Reviewers try to falsify a
finding before reporting it, distinguish exact mathematical results from
floating-point or compiled-behavior claims, and never claim a test, build,
compiler configuration or experiment was run unless it was. Every report ends
with a **Not covered** section: files and claims not inspected, tests and
experiments not run, assumptions not independently verified, and any limitation
that prevents a stronger conclusion.

### Review loop and round counting

- The round limit of a critical gate counts formal Opus review rounds, not
  all reviewer launches. A formal Opus review round is one launch of
  `arnsf-reviewer-opus` assessing the gate's critical material. A critical gate
  permits at most 2 formal Opus rounds, plus the third round described below.
  Otherwise, after the second round, unresolved disagreement or open findings
  are escalated to the owner.
- The first Opus review is Round 1, the second is Round 2. A focused Opus
  correction check is a formal Opus round and counts toward the limit; it does
  not become an unlimited extra round.
- **Third round (narrow exception).** A third formal Opus round of a critical
  gate is permitted only if both conditions hold: Round 2 reported at least one
  BLOCKER or MAJOR finding, and the owner explicitly authorizes the third round
  for that gate. It is never automatic and is limited to checking the
  corrections to the Round 2 findings. A fourth round is never permitted.
- A preliminary Sonnet review that finds the material is critical, or cannot
  verify a critical claim, does not consume any critical Opus round.
- An owner-directed Sonnet review of critical material (Priority rule 3) also
  does not consume any critical Opus round. It is never reinterpreted as an
  Opus round.
- Neither kind of Sonnet review satisfies or replaces the mandatory Opus
  independent-review requirement, and neither creates an additional allowance
  beyond the Opus round limit. An explicit owner waiver stays governed by
  Priority rule 2.
- If a correction changes assumptions or substantive derivation content, the
  changed content needs a new critical assessment within the Opus round limit
  above. The counter is not reset automatically.
- A non-critical gate stops after 2 formal review rounds of its own, counted
  separately from Opus rounds; a routine gate that turns out to involve
  critical content continues under the critical-gate rules above.
- Apply valid findings and rebut invalid ones with evidence. Re-review only the
  changed parts, using the same reviewer tier, except where the correction
  introduces critical content.
- Report reviewer findings to the owner faithfully, including ones you
  disagree with and ones left unresolved.
- Reviewer output never counts as owner approval.
- A review that was not run must not be reported as done.

### Verifying which model ran

A reviewer's statement about its own model is not evidence. To verify, check
the router log (`~/.claude/model-router/decisions.jsonl`: `subagent_type`,
resolved model, allow/deny decision) and the model recorded in the subagent
transcript under `~/.claude/projects/`. Whether the global router hook resolves
project-level agents is unverified until tested.
