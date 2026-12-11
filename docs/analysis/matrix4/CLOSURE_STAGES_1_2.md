# Matrix4 numerical analysis, Stages 1–2: closure record

**Status: CLOSED. Stages 1–2 are closed by owner sign-off (section 10).**
Prepared 2026-12-08 against commit `a006d4d`, with the T2 draft changes then
uncommitted.

**Closing Matrix4 Numerical Analysis Stages 1–2 does not close T2, does not
approve the Matrix4 specification, does not establish inverse accuracy, and
does not complete ARNSF Stage 2: Math Core.**

## 1. Scope

- Stage 1: error of the twelve 2×2 minors.
- Stage 2: error of the determinant.
- Not covered: adjugate numerators, divisions, norms, condition estimate,
  rescaling.
- Method: cofactor / adjugate (MC-3,
  [ADR-036](../../DECISIONS.md)). It is selected, not approved as part of T2,
  and not implemented.

## 2. Algorithm

`bRC = B(R,C)`; each operation rounds once.

1. Reject unless `maxCondition` is finite and `> 0`.
2. Reject a non-finite element or the zero matrix.
3. `e = ilogb(max |m|)`.
4. `B = scalbn(m, −e)`, element by element.
5. Compute the twelve minors, once.
6. Compute the determinant `d`.
7. Reject if `d == 0`.
8. Compute the sixteen adjugate numerators.
9. `N = adj / d`, sixteen divisions.
10. Reject a non-finite element of `N`.
11. Compute the infinity norms of `B` and `N`.
12. `κ = ‖B‖∞ · ‖N‖∞`.
13. Reject unless `κ` is finite and `κ ≤ maxCondition`.
14. `R = scalbn(N, −e)`.
15. Reject a non-finite element of `R`.
16. Return `R`.

Minors:

    s0 = b00·b11 − b10·b01      c0 = b20·b31 − b30·b21
    s1 = b00·b12 − b10·b02      c1 = b20·b32 − b30·b22
    s2 = b00·b13 − b10·b03      c2 = b20·b33 − b30·b23
    s3 = b01·b12 − b11·b02      c3 = b21·b32 − b31·b22
    s4 = b01·b13 − b11·b03      c4 = b21·b33 − b31·b23
    s5 = b02·b13 − b12·b03      c5 = b22·b33 − b32·b23

Determinant:

    d = (((((s0·c5 − s1·c4) + s2·c3) + s3·c2) − s4·c1) + s5·c0)

Numerators `adj(i,j)`, listed by `ij`. Form the three products, negate the first
if it is marked, then add left to right.

    00  +b11·c5 −b12·c4 +b13·c3      01  −b01·c5 +b02·c4 −b03·c3
    02  +b31·s5 −b32·s4 +b33·s3      03  −b21·s5 +b22·s4 −b23·s3
    10  −b10·c5 +b12·c2 −b13·c1      11  +b00·c5 −b02·c2 +b03·c1
    12  −b30·s5 +b32·s2 −b33·s1      13  +b20·s5 −b22·s2 +b23·s1
    20  +b10·c4 −b11·c2 +b13·c0      21  −b00·c4 +b01·c2 −b03·c0
    22  +b30·s4 −b31·s2 +b33·s0      23  −b20·s4 +b21·s2 −b23·s0
    30  −b10·c3 +b11·c1 −b12·c0      31  +b00·c3 −b01·c1 +b02·c0
    32  −b30·s3 +b31·s1 −b32·s0      33  +b20·s3 −b21·s1 +b22·s0

Each row sum of a norm is taken left to right; the maximum is taken by
sequential comparison over rows 0 to 3.

## 3. Baseline and notation

**Baseline.** IEEE binary32/64, round-to-nearest-even, `FLT_EVAL_METHOD == 0`,
gradual underflow (no FTZ/DAZ), no FMA, reassociation, fast-math or reciprocal
substitution, traps disabled, correct `ilogb` and `scalbn`. Every result below
assumes it.

- `u` = 2⁻²⁴ (binary32), 2⁻⁵³ (binary64). `λ`: smallest normal. `α`: smallest
  subnormal. `η = α/2`. `γn = nu/(1 − nu)`.
- `b* = 2^(−e)·m` exactly. `B` is `b*` rounded; every entry has `|b| < 2`.
- `D = det B`.
- `P = Σk σk·ŝk·ĉ(5−k)` evaluated exactly, `σ = (+,−,+,+,−,+)`; hats denote
  computed minors.
- `d`: the computed determinant.
- Multiplication: `fl(x) = x(1+δ) + ξ`, `|δ| ≤ u`, `|ξ| ≤ η`, `δξ = 0`.
  Addition and subtraction have no `ξ`, because subnormal results are exact.
- No overflow occurs in the minors or the determinant.

## 4. Stage 1: minors (proven by hand)

For `ŝ = fl(fl(x·y) − fl(z·w))` and `s = x·y − z·w`, where `x, y, z, w` are
entries of the computed scaled matrix `B`, so `|x|, |y|, |z|, |w| < 2`:

- `|ŝ − s| ≤ 8u`. Each product is below 4, so its rounding error is at most
  `2u`; the difference is below 8, so its rounding error is at most `4u`.
- `|ŝ − s| ≤ u·|s| + (1+u)·(u·(|x·y| + |z·w|) + 2η)`.
- Against the exactly scaled entries: `|ŝ − s(b*)| ≤ 8u + 8η + 2η²`.
- `s = 0` gives `ŝ = 0`, and `ŝ` is zero or has the sign of `s`, because
  rounding is monotone.

**Limitations.** The zero and sign property holds for `B` only: scaling can
create (E7) or destroy (X8) a zero relative to `m`. There is no useful relative
bound.

**Examples** (`s = x·y − z·w`; binary32 / binary64 where they differ):

| | Inputs | Result | Shows |
|---|---|---|---|
| E1 | `x = y = 1+2u`, `z = 1+4u`, `w = 1` | `s = 4u²`, `ŝ = 0` | False zero, normal range |
| E2 | `x·y = η` (2⁻⁷⁵·2⁻⁷⁵ / 2⁻⁵³⁷·2⁻⁵³⁸), `z = w = 0` | `ŝ = 0` | False zero by underflow |
| E3 | E2's `x·(1+2u)·y − x·y` | `s = 2uη`, `ŝ = α` | Relative error about `1/u` |
| E4 | `t` = 3·2⁻¹² / 3·2⁻²⁷: `(1+t)² − (1+2t)·1` | `s = t²`, `ŝ = 8t²/9` | Cancellation |
| E5 | `x·y = 3η` (3·2⁻⁷⁶·2⁻⁷⁴ / 3·2⁻⁵³⁸·2⁻⁵³⁷), `z = w = 1` | `s = 3η−1`, `ŝ = −1` | Subnormal product |
| E6 | `1·(λ+α) − 1·λ` | `ŝ = s = α` | Exact subnormal subtraction |
| E7 | `m = E·(1.5, 1.5α, 1.125, 2α)`, `E` = 2³⁰ / 2⁶⁰, scaled by `1/E` to form the entries of `B` | exact minor of the original `m` entries is 0; the exact minor of the scaled and rounded entries is not, and `ŝ = α` is computed from them | Scaling creates a non-zero |

## 5. Stage 2: determinant (proven by hand)

- **(5.1)** `|d − P| ≤ 1024u`. Half-spacing errors: six products at `32u` each;
  the five sums at `64u, 128u, 128u, 256u, 256u`.
- **(5.2)** `|d − D| ≤ 1792u + 384u²`. (5.1) plus
  `|P − D| ≤ 6·(128u + 64u²)`.
- **(5.3)** `|d − D| ≤ Σk γ(nk)·Pk·Qk + 200η`, with `n = (10,10,9,8,7,6)`. `Pk`
  and `Qk` are the sums of the absolute values of the two exact products in `sk`
  and in `c(5−k)`.
- **(5.4)** `|d − D| ≤ γ10·per(|B|) + 200η`, since `Σk Pk·Qk = per(|B|)`, the
  permanent of `|B|`.
- **(5.5)** `|d − D| ≤ min(1792u + 384u², Σk γ(nk)·Pk·Qk + 200η)`, the smaller
  of (5.2) and (5.3).

**Factor count.** In `fl(fl(A1) − fl(A2))`, `A1` receives its own product
rounding and the subtraction rounding, not the rounding of `A2`. So a monomial
of term `k` receives 2 factors from the first minor, 2 from the second, 1 from
the term product and `mk` from the sums, `m = (5,5,4,3,2,1)`. Twelve roundings
touch the first term, but only ten multiply any one monomial.

**Underflow term.** Each minor has an absolute part of at most `2η(1+u)` and a
size of at most `8(1+γ2)`. With the `η` of the term product, a term adds at most
`33η(1+γ9) + O(η²)`; six terms stay below `200η`.

**Comparison.** (5.4) meets (5.2) at `per(|B|) ≈ 179.2`. (5.3) has no single
crossover: below 179.2 it is smaller than (5.2); above about 298.7 (5.2) is
smaller. The figure 179.2 is approximate, including for binary32; it is not an
exact threshold.

**Exact zero.** `d` is computed as zero whenever rows 0,1 or rows 2,3 of `B` are
linearly dependent, or `B` has a zero column. These conditions are sufficient,
not necessary.

**Limitations.** The bounds are relative to `B`, never to `m`. They do not apply
to an unscaled `determinant(m)`. There is no relative bound.

## 6. Examples X1–X9

Values are binary32 / binary64. `t` = 2⁻³⁰ / 2⁻⁶⁰.

| | Input `m` | `det m` | `det B` | `d` | Shows |
|---|---|---|---|---|---|
| X1 | rows `[1 1 0 0] [0 0 1 t] [1 1 0 0] [0 0 1 1]` | 0 | 0 | `−t` | Singular, non-zero result |
| X2 | family, `g` = 2⁻⁴⁰ / 2⁻⁸⁰ | `g` | `g` | `−t+g` | Wrong sign |
| X3 | family, `g = t` | `t` | `t` | 0 | False zero |
| X4 | family, `g` = 2⁻¹⁰⁰ / 2⁻²⁰⁰ | `g` | `g` | `−t` | Severe cancellation |
| X5 | `diag(1, x, y, y)` | `η` | `η` | 0 | Underflow to zero |
| X6 | `diag(1, x, y, 3y)` | `3η` | `3η` | `2α` | Subnormal rounding |
| X7 | `E·([[1.5, 1.125], [2α, 1.5α]] ⊕ I2)` | 0 | `0.75α` | `α` | Scaling creates a non-zero |
| X8 | `diag(2¹⁰, 2⁻¹⁴⁰, 2¹⁰, 2¹⁰)` / `diag(2⁶⁰, 2⁻¹⁰²⁰, 2⁶⁰, 2⁶⁰)` | 2⁻¹¹⁰ / 2⁻⁸⁴⁰ | 0 | 0 | Scaling destroys a non-zero |
| X9 | see below | 0 | 0 | 2⁻²⁵ / −2⁻⁵⁵ | Rank 2, non-zero result |

- Family: rows `[1 1 0 −g] [0 0 1 t] [1 1 0 0] [0 1 1 1]`.
- X5, X6: `x = y` = 2⁻⁵⁰ (binary32); `x` = 2⁻³⁵⁹, `y` = 2⁻³⁵⁸ (binary64).
- X7: `E` = 2³⁰ / 2⁶⁰.
- X9: rows `r0, r1, r0, r1`.

X9 rows:

    binary32, divided by 2^14:
      r0 = (16384, 26995, 21327, 29321)
      r1 = (0, 18757, 19468, 28366)
    binary64, divided by 2^28:
      r0 = (268435456, 442291847, 349421990, 480404705)
      r1 = (0, 307324390, 318971138, 464763199)

**X9 backward error.** Expanding `det(B+Δ)` by columns, the terms with fewer than
two columns from `Δ` vanish, so `|det(B+Δ)| ≤ C·δ²` for
`δ = max |Δ| ≤ 1/16`. `C = 600` is valid from `|b| < 2` alone; the actual entries
give `C` = 212.044 / 212.051. Hence `det(B+Δ) = d` requires `δ ≥ √(|d|/C)`:
about `199u` / `3.26·10⁶·u`. This is necessary, not sufficient; the minimum `δ`
is unknown. The inequality is stated only for `δ ≤ 1/16`. A perturbation with
`δ > 1/16` is outside that regime; it already exceeds the reported lower bounds,
so for it they are not a useful small-perturbation result. The binary32 figure
is much weaker evidence than the binary64 one. Nothing follows about other
matrices.

## 7. Kinds of evidence

- **Mathematical proof** (by hand, one author, not independently reviewed):
  sections 4 and 5 and the X9 inequality.
- **Exact/rational script checks:** the results of E1–E7, X1–X9, the factor
  counts (symbolic), the X9 bound `C ≤ 600`, and the adjugate identity on 500
  random integer matrices. Not all of these are enforced by exit status (see the
  table in section 9).
- **Printed but not asserted:** the actual X9 coefficients (212.044 / 212.051)
  and the factor counts.
- **Numerical evidence only:** no violation of the determinant bounds on 600
  random matrices per format; the largest observed minor error was `7.70u` /
  `7.64u` on 20000 random inputs per format. The random minor experiment prints
  its worst observed error but does not assert the `8u` bound.

The scripts were written by the author of the derivations (Claude, in the
sessions that produced this record). None of this is independent verification.

## 8. UNVERIFIED

- Sharpness of every bound.
- A uniform determinant backward-error constant.
- Bounds relative to the original matrix `m`.
- Behaviour with FMA, FTZ/DAZ, other rounding modes or `long double`.
- Compiled C++ behaviour, including the platform `ilogb` and `scalbn`.
- Consumer builds: the library is header-only and ARNSF's flags are private to
  its own targets.
- Inverse accuracy.
- Condition-estimation accuracy.
- `tryInverse` acceptance or rejection of singular or near-limit input.

## 9. Scripts

The four scripts are in [`scripts/`](scripts/). They use only the Python
standard library.

**Provenance.** They were written during the analysis in a temporary session
directory and copied here on 2026-12-08. The only change is the SPDX first line
required by `tools/check_sources.py`; in `det_audit.py` it replaces the unused
`#!` line.

**Invocation**, from this directory (do not use `-O`, which disables
assertions):

    python -I -B scripts/det_audit.py            # add --trace for every value
    python -I -B scripts/path_count.py
    python -I -B scripts/consolidate_check.py
    python -I -B scripts/minor_check.py

**Results of the preserved copies**, Python 3.14.7 on Windows 11, 2026-12-08.
All four exited with status 0.

| Script | Checks | Result observed | How a failure shows |
|---|---|---|---|
| `det_audit.py` | X1–X9, determinant bounds, `C ≤ 600` and the lower bounds that follow from 600 | `ALL PASSED (109681 checks)` | Non-zero exit. Actual X9 coefficients: **printed, not asserted** |
| `path_count.py` | Rounding factors per monomial | 10, 10, 9, 8, 7, 6; roundings touching each term 12, 12, 11, 10, 9, 8 | **Only in the printed counts** (it asserts the 24 monomials, not the counts) |
| `consolidate_check.py` | Adjugate identity, X9 coefficient, equal-entry comparison | Identity holds; `C` = 212.043861 / 212.051263 | Identity: non-zero exit. Figures: **printed only** |
| `minor_check.py` | E1–E7, random minors | 14 of 14 `OK`; worst 7.698u / 7.644u | A wrong example prints `MISMATCH` but **still exits 0**. The `8u` bound on random inputs is **not asserted**; the worst value is only printed |

`det_audit.py --trace` output has SHA-256
`6f05874cb23c803535b51bd3d26d8343cfac94f07df0db37497319640111a312`, the same as
the original's on this machine (as captured through a pipe on Windows).

**SHA-256** (LF line endings):

| Script | Preserved copy | Original, before the SPDX line |
|---|---|---|
| `det_audit.py` | `c73b4c3c7f3a7ff44b1501566cb0e2e79a60b34bbe03845c5c1628c4e49e7de4` | `2d1f1e15dc304ee47d5f223458f7b15eda4674808626f57fd145ef060ed487a3` |
| `path_count.py` | `7173c40830d08e86a82e7411cfce089c7f8db9b58336bf071397238e4c4970de` | `126e45bc89354d02cb6faa7fca907fbf3f004aa581997c4103ec972128c79cfa` |
| `consolidate_check.py` | `d9d5a7819c023b1860b19037564ce366ada3edeefda73f90b5568f7cbc045bda` | `a9885c6d4c011355cb02d56ffb4d1447d626cf1bc18fc5bd6d3ecfcece7b2276` |
| `minor_check.py` | `15b1af838b4dcce84c96679b804856a3e3b4e9a6d89e5622ed6c3ff3308ef1c7` | `b1ecb8ba36d1dcdd531e715f3825c42710ea272592622a37b7ca684db10216e0` |

## 10. Owner sign-off

Stages 1–2 closed: Project owner: Matrix4 Numerical Analysis Stages 1–2 are
accepted and closed, with the limitations stated in this record.  Date: 2026-12-08
