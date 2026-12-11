# Single-stored-N: proposal for owner review

**Status of this document: a proposal. It is not an approved specification, not normative, and
not reviewed by anyone other than its author.** It is a same-agent draft derived from
[`AUDIT.md`](AUDIT.md) §7 and the corrected [`RESULTS.md`](RESULTS.md). It changes no project
status. It does not authorize implementation.

| Item | Status (unchanged) |
|---|---|
| OB-5 | NOT PASSED |
| T2 | NOT APPROVED |
| Matrix4 production implementation | NOT AUTHORIZED |
| Single-stored-N | **OPEN** |
| K21 | CONDITIONAL |
| K22 | CONDITIONAL |
| K23 | PARTIAL |
| K27 | OPEN |

Source of the problem: draft `RESIDUAL_CERTIFICATE_DRAFT.md` §7 item 9 ("Single stored `N`
(open)") and spec step 16 ("using the stored `B` and `N`"). The SSN-1 to SSN-5 labels and
their meaning are those of `AUDIT.md` §7.2; no label was added or re-defined here.

## 1. Four things that must not be confused

| Term | Meaning in this proposal | Example of how it differs from the others |
|---|---|---|
| **Source expression defining `N`** | The text of the computation, here `N(i,j) = adj(i,j) / d` (spec steps 9–10) | One expression can compile to different bits in different translation-unit contexts, or when written with different operators (`RESULTS.md` obs. 4–5, one compiler) |
| **Stored floating-point representation** | The bit pattern of one element of `N` after it has been produced and written | The thing the certificate's identity, norm bound, residual bound and rescale refer to; in floating point the only well-defined `N` |
| **C++ object holding that representation** | A variable or array such as `std::array<T,16>` | An object does not by itself stop a compiler from re-deriving its value from the defining expression; whether C++ forbids this was not established (K23) |
| **Effective operand** | The value an arithmetic instruction actually uses after FP-environment effects (DAZ turns a subnormal input into zero; FTZ changes results) | Two consumers may read the same stored bits and still have different effective operands |

Which of these the certificate needs (`AUDIT.md` §7.1, deductions): the **stored representation**,
read bit-identically by every consumer. Not needed: one expression, one object, one mathematical
value, or equal effective operands (the last is already covered by the flush premises S_E and S′
and by model M2, and cannot be guaranteed per instruction).

## 2. Proposed requirement (verbatim from `AUDIT.md` §7.2)

> **SSN (Single stored `N`).**
> **SSN-1 (production).** The `d`, `adj` and `N = adj/d` evaluations of step 10 are performed
> once per element. Their results, as binary32/binary64 bit patterns of the type `T`, are
> written to a single array `N̂` of sixteen `T` and are never recomputed or rewritten for the
> remainder of the call.
> **SSN-2 (consumption).** Every later use of `N`: the finiteness test of step 11, `‖N‖∞`
> (step 12), the residual terms `B(i,k)·N(k,j)` (step 16) and the scaling `scalbn(N, −e)`
> (step 19), takes its operand from `N̂`. No consumer evaluates `adj/d`, nor any expression
> derived from `A`, `B`, `adj` or `d`, in place of reading `N̂`.
> **SSN-3 (finiteness).** The finiteness tests of steps 11 and 20 are applied to the elements
> of `N̂` and to the results `R` computed from `N̂` respectively, not to a recomputed value.
> **SSN-4 (scope).** SSN concerns **stored bit patterns**. It does not require equality of
> effective operands after DAZ, FTZ or rounding-mode effects, and it does not alter the models
> M1, M2 (which still allow a consumer's compiler any association and FMA contraction of the
> consumers' own arithmetic) or the exclusion of M3, nor the flush premises S_E and S′.
> **SSN-5 (`B`).** The same statement for the scaled `B` of step 5 (draft P2) is **open**: it
> is not tested here and its inclusion is an owner decision.

(The audit's text ends SSN-5 with "(Section 8)", a reference to its own section on owner
decisions; it is omitted here because this document has its own decision list in §5.)

## 3. How the nine required points map onto SSN-1 to SSN-5

| # | Point | Where it is stated | Note |
|---|---|---|---|
| 1 | `N` is computed at one defined point | SSN-1 ("step 10", "once per element") | See ambiguity A1 |
| 2 | Its stored representation is retained | SSN-1 (`N̂`, "never recomputed or rewritten") | |
| 3 | Every certificate-relevant consumer reads the retained representation | SSN-2 (steps 11, 12, 16, 19) | Steps 13–15 and 20 are not listed in SSN-2; see A3 |
| 4 | Re-evaluation of the defining expression is forbidden | SSN-2 ("No consumer evaluates …") | Stronger than the mathematical need; see A4 |
| 5 | Finiteness checks inspect the retained `N` | SSN-3 | |
| 6 | No assumption that DAZ/FTZ preserve the same effective operand | SSN-4 | Relies on S_E and S′; see A6 |
| 7 | Compiler and target-specific evidence may be required for conformance | Not in the rule text; `AUDIT.md` §7.3 and §4 below | See A8 |
| 8 | `volatile` is neither assumed necessary nor sufficient | Not in the rule text; §4 below | |
| 9 | No portable C++ guarantee has yet been established | Not in the rule text; §4 below | |

## 4. What this proposal does and does not claim

- **No portable C++ guarantee has been established.** The C++ standard text was not inspected
  (K23). Nothing here asserts that C++ requires, or permits, a compiler to read a stored object
  rather than re-derive it.
- **The rule states an abstract requirement, not a technique.** Ordinary local storage, an array,
  a non-inlined producer, `volatile` storage and explicit materialization through an opaque
  boundary are implementation techniques. Each may or may not realize SSN-2 on a given toolchain.
  **`volatile` is not assumed necessary and not assumed sufficient.** It makes each read an
  observable access, which prevents substituting a different evaluation of the read; it says
  nothing about how the value was produced and nothing about DAZ/FTZ, and in the MSVC listing the
  volatile read is an ordinary load.
- **Conformance may need compiler- and target-specific evidence.** For each supported compiler and
  flag set, evidence that in the compiled consumers the operands of steps 11, 12, 16 and 19
  originate from loads of `N̂` (or registers holding the single computed value) and not from
  recomputation, plus a detector test that would fail if a consumer re-derived `N` under that
  toolchain's contraction setting. Consumers compile with the **consumer's** flags (spec lines
  910–913), so ARNSF CI can show this only for the flag sets it builds.
- **Evidence available today is narrow.** On MSVC 19.51.36260 x64 and six flag sets, no
  consumer read a different bit pattern for any of five storage strategies, on the inputs each
  run used (`RESULTS.md` obs. 1). The harness did not discriminate between strategies, never saw
  nonzero subnormal `N` under a flush mode, never supplied a non-finite `N`, did not test the guard
  steps, finiteness of `R` or `B`, and did not run GCC, Clang, AArch64 or `double`. Under
  contraction the same expression produced different bits by context and by spelling (obs. 4–5);
  that is a reason to treat re-evaluation as a risk, not a demonstration of failure.
- **A different kind of assumption is added.** SSN adds no numerical assumption, but depending on
  the owner's decision it adds a compiler-conformance assumption: *the toolchain compiling a
  consumer preserves SSN-2.* The draft lists this as open (§7 item 9); the spec's platform-assumption
  paragraph (lines 905–919) does not list it (this was checked in the audit, not re-checked here).

## 5. Ambiguities and inconsistencies in the audit's wording (preserved, not resolved)

These are left for the owner. Resolving any of them would be a decision this proposal does not make.

- **A1 (SSN-1 scope).** SSN-1 names `d`, `adj` and `N = adj/d` but cites only "step 10". In the
  draft sequence `d` is step 7, the adjugate numerators step 9 and `N` step 10, and `d` is a
  single value, so "once per element" fits `adj` and `N` but not `d`. It is not stated whether
  `d` and `adj` must themselves be retained as stored values, or only `N`.
- **A2 (type).** SSN-1 speaks of "binary32/binary64 bit patterns of the type `T`". The harness
  tested `float` only.
- **A3 (consumer list).** SSN-2 lists steps 11, 12, 16, 19. Steps 13–15 (`κ̂ = ‖B‖·‖N‖` and the
  guards) are not listed, so it is open whether the computed norm value must also be retained and
  read once. Step 20 appears only in SSN-3. The audit asks the owner to confirm whether steps 13–15 and 20
  need further statement (`AUDIT.md` §8, item 1).
- **A4 (strength of the ban).** The audit's §7.1 says "prohibit re-evaluation of the expression
  defining `N`" is a sufficient obligation, checkable by inspection, and **stronger than the
  certificate needs** (a recomputation giving the same bits is harmless); it identifies "every
  consumer uses the same stored representation" as the requirement. SSN-2 as written contains
  both: it requires reading `N̂` and forbids re-evaluation. Whether the ban is normative or an
  implementation obligation that over-approximates the requirement is not settled.
- **A5 (step numbering).** SSN-1 to SSN-3 cite step numbers of the *draft* sequence. If the final
  specification renumbers, the references change.
- **A6 (effective operands and the flush premise).** SSN-4 leaves differences of effective
  operands to the flush premises S_E and S′. Whether S_E also covers a flush **inside `fabs`**
  (the compiled `std::fabs` flushed under FTZ/DAZ in the `/fp:strict` and `/Od` builds, and not at
  `/O2 /fp:precise`) and a DAZ/FTZ state that differs between consumers was **not derived** in the
  audit.
- **A7 (labels versus decision list).** The audit's owner decisions say "adopt, amend or reject
  SSN-1…SSN-4" and treat SSN-5 (B) separately, while the rule block presents SSN-1 to SSN-5 as one
  rule. This proposal keeps both as written.
- **A8 (assumption not in the rule).** The conformance assumption in §4 is described in the
  audit's prose, not as an SSN label. No label was invented for it.
- **A9 (dangling reference in the audit).** `AUDIT.md` §5 (table row `/O2 /fp:strict`) cites
  "F-13", which is not defined; `E-02` (the `fabs` finding) appears to be intended. `AUDIT.md` was
  not edited.

## 6. Owner decisions required (none is made here)

1. **Scope: `N` only, or `N` and `B`?** Does the certificate require the single-stored property for
   the scaled `B` of step 5 as well (SSN-5, draft P2)? The harness did not test `B`.
2. **Is toolchain-specific code-generation evidence acceptable** as the basis for conformance
   (per-compiler, per-flag-set, as in §4), given that consumers compile with their own flags? Or must
   the implementation use a mechanism that does not depend on the toolchain? The cost and
   portability of any such mechanism have not been established.
3. **Are effective operands after DAZ/FTZ outside the Single-stored-N guarantee** (as SSN-4 proposes),
   with the flush behaviour left entirely to S_E and S′ (see A6)?
4. **Can this proposal become normative after independent review?** It is a same-agent draft.
   Whether it needs independent review before adoption, and by whom, is the owner's decision.
5. **Strength of the rule** (A4): keep the ban on re-evaluation as normative, or state only that every
   consumer reads the same stored representation and treat the ban as an implementation obligation.
6. **Rule wording** (A1–A5): adopt, amend or reject SSN-1 to SSN-4, including the open points above.
7. **Whether a compiler-conformance assumption is to be listed** among the spec's platform
   assumptions (A8), and whether any header-level check can enforce it.

## 7. Evidence still missing (from `AUDIT.md` §8; not an implementation plan)

Source-level: enumerate every read of `N` and `B` in the final step list (A3); decide the
`fabs`/S_E question (A6); obtain the C++ wording (K23). Compiler-specific: run the existing
harness unchanged on GCC 14.2 and Clang 19.1 after making `make_inputs` order deterministic and
retaining the `fpenv`/`ctx` listings; one narrow experiment with a producer ending in a
multiplication feeding a consumer multiply-add; make the subnormal case non-vacuous and add an
inf/NaN `N`. Platform-specific: Intel SDM Vol. 2 on DAZ with comparison and `maxss` operands;
AArch64 FPCR.FZ. None of this has been done in this task, and this task does not authorize it.
