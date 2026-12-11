# Matrix4 inversion: residual nonsingularity certificate (Option B)

**Status: DRAFT. Written proof; two independent Opus review rounds on
2026-12-11 (hand derivation only, nothing compiled); corrections made after
the second round are not re-reviewed. Not a closure record.** It does not reopen, replace or modify the
[Stages 1–2 closure record](CLOSURE_STAGES_1_2.md), which stays closed and
unchanged. It does not approve T2, does not make any operation order normative
(ADR-036) and does not establish inverse accuracy.

Prepared 2026-12-09 against `a006d4d` with the T2 draft uncommitted. The
derivation was produced and revised during an audit in this repository's
working sessions. It was first checked by the same author; the independent
reviews of 2026-12-11 are described in §9. Nothing here is tested as compiled
C++.

## 1. Purpose and non-claims

The reference sequence of the closure record (§2) can accept an exactly
singular matrix: rounding can make the computed determinant `d` non-zero, the
adjugate numerators can be zero or tiny, and the computed condition estimate
`κ` is then zero or small (audit finding F1, reproduced in emulation: computed
`d ≈ −1.9·10⁻⁶`, adjugate all zero, `κ = 0`, exact `‖BN − I‖∞ = 1`). The
condition test therefore does not by itself protect against singular input.

The residual certificate (Option B, owner-approved 2026-12-09) adds a check that
does not depend on how `N` was computed. It **establishes nonsingularity**:

- of the stored scaled matrix `B` (or of `B′`, `B` with DAZ-flushed elements),
- of the original matrix `m`,
- of the returned matrix `R` in the sense `‖m·R − I‖∞ < 1`,

under the assumptions of §8 and inside the exponent ranges of §6.

It does **not** establish: a forward-error bound; closeness of `R` to `m⁻¹`; a
bound on the left residual `R·m − I`; accuracy of the condition estimate; that
every invertible matrix below `maxCondition` is accepted. `Matrix3::tryInverse`
and `tryAffineInverse` are outside this analysis.

## 2. Notation and floating-point models

- `p` = 24 (`float`) or 53 (`double`); `u = 2⁻ᵖ`; `ε = 2u =
  numeric_limits<T>::epsilon()`; `γₙ = nu/(1 − nu)`.
- `λ = 2^emin` (smallest normal); `η = 2^(emin−p)` (half the smallest
  subnormal): 2⁻¹⁵⁰ (`float`), 2⁻¹⁰⁷⁵ (`double`). This is the closure record's
  η. §8.5.6.1 of the specification uses η for a different quantity.
- Rounding: `fl(x∘y) = (x∘y)(1 + δ) + ξ`, `|δ| ≤ u`, `|ξ| ≤ η` for `×`, `÷`;
  for `+`, `−` there is no `ξ` (a sum or difference in the subnormal range is
  exact). This is *gradual underflow*.
- **M1 (reference evaluation order).** Round-to-nearest-even; every operation
  rounds once, in the order of §3.
- **M2 (stated guarantee).** As M1, but the five terms of each residual entry
  may be added in any association, a product may be fused into an addition
  (FMA), and row sums of the norms may be added in any association. A fused
  product removes a rounding and never adds one.
- **M3 (directed rounding)** is **outside** the model: with overflow saturating
  to the largest finite value the finite test of the final rescale does not
  detect overflow, and the constants change. No M3 statement is made.
- **DAZ**: a subnormal operand is read as zero. **FTZ**: a result of magnitude
  below `λ` becomes zero (error at most `λ`, taking tininess before rounding).
  Whether `ilogb` and `scalbn` honour DAZ/FTZ is implementation-specific; the
  analysis takes the worse case in each.

Exact quantities refer to the stored operands `B` and `N`: `ρ = ‖BN − I‖∞`,
`κ = ‖B‖∞·‖N‖∞`. A hat marks a computed value.

## 3. The certificate

Given the stored `B` (from `scalbn(m, −e)`) and `N` (finite), after the
condition test `κ̂ ≤ maxCondition`:

1. Guard: continue only if `κ̂ ≤ 1/(16ε)` (`2¹⁹` for `float`, `2⁴⁸` for
   `double`; the divisor is a power of two, so the bound is exact).
2. For each `i, j`:
   `R̂ᵢⱼ = ((((bᵢ₀·n₀ⱼ + bᵢ₁·n₁ⱼ) + bᵢ₂·n₂ⱼ) + bᵢ₃·n₃ⱼ) − δᵢⱼ)`, each
   operation rounding once, `δᵢⱼ = 1` on the diagonal, `0` elsewhere.
3. `ρ̂ = max over rows i of (((|R̂ᵢ₀| + |R̂ᵢ₁|) + |R̂ᵢ₂|) + |R̂ᵢ₃|)`, maximum by
   sequential comparison.
4. Continue only if `ρ̂ ≤ 1/2`; a NaN `ρ̂` rejects.

## 4. Derivation

All of §4 is a hand derivation (**[Proof]**) unless marked otherwise.

### 4.1 Residual error

Let `tₖ = bᵢₖ·nₖⱼ` and `pₖ = fl(tₖ) = tₖ(1 + δₖ) + ξₖ`.

**M1.** The sum is `s₁ = (p₀ + p₁)(1 + d₁)`, `s₂ = (s₁ + p₂)(1 + d₂)`,
`s₃ = (s₂ + p₃)(1 + d₃)`, `R̂ = (s₃ − δᵢⱼ)(1 + d₄)`. Terms 0 and 1 carry one
product rounding and three addition roundings (`≤ γ₄`), term 2 `≤ γ₃`, term 3
`≤ γ₂`. Each `ξₖ` is multiplied by at most three later factors `(1 + d)`. Hence
`|s₃ − Σtₖ| ≤ γ₄·Σ|tₖ| + 4(1 + u)³η`. From `s₃ − δ = R̂/(1 + d₄)`,
`|s₃ − δ| ≤ |R̂|/(1 − u)`. Summing over a row and using
`Σⱼ Σₖ |bᵢₖ||nₖⱼ| ≤ ‖B‖∞‖N‖∞ = κ`:

```
ρ ≤ ‖R̂‖∞/(1 − u) + γ₄·κ + 16(1 + u)³η
```

**M2.** The five leaves (four products, `−δ`) lie at depth at most 4 in any
association tree. A product leaf has at most one product rounding and four
addition roundings (`γ₅`); the `δ` leaf at most four (`γ₄`, once per row). At
most four terms per entry carry an underflow `ξ`:

```
ρ ≤ ‖R̂‖∞ + γ₅·κ + γ₄ + 16(1 + u)⁴η
```

**Norm (gradual underflow only; the DAZ/FTZ versions are in §4.5).** `ρ̂` adds
non-negative terms in three additions, so `‖R̂‖∞ ≤ ρ̂/(1 − γ₃)` for any
association. Likewise `κ ≤ (κ̂ + η)/((1 − u)(1 − γ₃)²) ≤ κ_max` (the `η` is
the absolute underflow error of the product `κ̂ = fl(β̂·ν̂)`; without it the
inequality is false when `β̂·ν̂ < λ`, e.g. `B = diag(1.25, 1, 1, 1)` with a single
nonzero element `2⁻¹⁴⁹` in `N`, where such an `N` is rejected anyway), with
`κ_max = 2¹⁹(1 + O(u))` (`float`), `2⁴⁸(1 + O(u))` (`double`), and `‖B‖∞ ≥ 1`
(§4.3) gives `‖N‖∞ ≤ κ`. With DAZ or FTZ these two inequalities are false as
written (every element of `N` subnormal and DAZ: `κ̂ = 0` but `κ > 0`); §4.5
gives the versions that hold.

**No overflow, no NaN.** After the guard every product and partial sum is at
most `κ_max(1 + γ₄)`, about `2²⁰` (`float`). With `B` and `N` finite, no
overflow and no NaN occurs in steps 2–3.

### 4.2 Nonsingularity of `B`

With `ρ̂ ≤ 1/2` and the guard, §4.1 gives `ρ ≤ ρ_M < 1` (table in §5). Then
`BN = I + R`, `‖R‖∞ = ρ < 1`, so `I + R` is invertible (`(I + R)x = 0` gives
`‖x‖ ≤ ρ‖x‖`, so `x = 0`) and `B·[N(I + R)⁻¹] = I`. A right inverse of a square
matrix is the inverse:

```
B⁻¹ = N(I + R)⁻¹,        ‖B⁻¹‖∞ ≤ ‖N‖∞ / (1 − ρ).
```

The factor `N` is on the left. The result does not depend on how `N` was
computed: the minors, determinant, adjugate and divisions can be wrong in any
way, flushed or not, without affecting soundness. Only the stored `B`, `N` and
the evaluation of §3 matter. **The guard is needed for this argument**: without
it `γ₄κ` can exceed 1. (A single column with `κ`-sized products ≈ `4.5·10⁷`
had computed residual 0 and exact residual 3 in an emulation. No full matrix
with `ρ̂ ≤ 1/2` and exact `ρ ≥ 1` was built, so the guard's necessity is not
shown.)

### 4.3 Transition from `B` to the original `m`

Let `ΔB = m·2⁻ᵉ − B`.

- `‖B‖∞ ≥ 1`: the largest element of `m·2⁻ᵉ` has magnitude in `[1, 2)`, is
  normal, and scaling it is exact; a row sum is at least its largest element.
- Elements other than the largest are exact unless they land in the subnormal
  range. Gradual underflow: error `≤ η` each, so `‖ΔB‖∞ ≤ 4η`. FTZ: `≤ 4λ`.
- Define `K = κ_max / (1 − ρ_M − A) ≥ ‖B⁻¹‖∞` (`A`: §4.5).
- `B + ΔB = B(I + B⁻¹ΔB)` is invertible if `K·‖ΔB‖∞ < 1` (Neumann series). Then
  `m·2⁻ᵉ` and `m` are nonsingular.

### 4.4 Returned matrix

`R̃ = scalbn(N, −e) = N·2⁻ᵉ + Ξ`; `m·2⁻ᵉ = B + ΔB`:

```
m·R̃ − I = (BN − I) + ΔB·N + m·Ξ,     ‖m‖∞ < 2^(e+3)
```

Overflow in `scalbn` gives `∞` and is rejected by the finite test (round to
nearest). Gradual underflow: `scalbn` is inexact only for `e > 0`, and
`‖Ξ‖∞ ≤ 4η`. With DAZ or FTZ, per element `|Ξ| ≤ λ·max(1, 2⁻ᵉ)`: a subnormal
element of `N` read as zero loses at most `λ·2⁻ᵉ`, a tiny scaled result loses
at most `λ`, and at most one of the two losses occurs on one element (a
zeroed element has nothing left to flush). Hence `‖Ξ‖∞ ≤ 4λ·max(1, 2⁻ᵉ)` and
`‖m·Ξ‖∞ < 2^(e+3)·4λ·max(1, 2⁻ᵉ) = 32λ·max(1, 2ᵉ)`. For `e ≥ 0` this is the
`2^(e+3)·4λ` used in §6. For `e < 0` it is `32λ` (about `2⁻¹²¹` for `float`),
which an earlier version of this document omitted; it changes no range of §6.
This uses the assumption of §7 item 7 in the form: `scalbn(x, n)` is exact for
a normal `x` with a normal result, and otherwise, for a finite result, errs by
at most `λ·max(1, 2ⁿ)` (here `n = −e`); an overflowing result is `±∞`.
`‖ΔB·N‖∞ ≤ ‖ΔB‖∞·κ_max`. The certificate therefore transfers to `R̃`
(a statement about `m·R̃`, **not** about `R̃·m` and **not** about the distance
to `m⁻¹`).

### 4.5 DAZ and FTZ

Flush errors on the residual, per row (each at most `λ`): flushed `B` operand
`≤ 4λ‖N‖∞`; flushed `N` operand `≤ 32λ` (`|b| < 2`); sixteen products and twelve
partial sums `≤ 28λ`; four final subtractions `≤ 4λ`; the norm `ρ̂` `≤ 5λ`
(below). A flush error passes through the later roundings, which multiplies it
by `μ = (1 + u)⁴/(1 − u)` (M1) or `(1 + u)⁵` (M2), both `1 + 5u + O(u²)`
(not `≤ 1 + 5u`; `≤ 1 + 6u` holds). The total below is unchanged by the
difference, which is far smaller than the unitemized reserve. The total is
`≤ μ(64λ + 4λ‖N‖∞) + 5λ/((1 − γ₃)(1 − u)) < 69.63λ + 4λ‖N‖∞` for `float` and
`double`; the multiplier on `4λ‖N‖∞` alone contributes `4λκ_max·5u = 0.625λ`.
The allowance `A ≤ 96λ + 4λ‖N‖∞ ≈ 2⁻¹⁰⁵` (`float`), `≈ 2⁻⁹⁷²` (`double`) is
added to `ρ_M`. It is a **conservative bound, not a derived constant**: about
`69.63λ` is itemized above and the remaining `≈ 26λ` is an unitemized reserve.
Under DAZ the certified matrix is `B′ = DAZ(B)`.

**Flush losses in the norms.** Round to nearest only. Premise: each operand
read and each arithmetic result is flushed independently, and a flush changes
it to zero; an operand is flushed only if it is a nonzero subnormal, a result
only if its exact value is below `λ` in magnitude (this covers tininess
detected before rounding, where a result that rounds up to `λ` is flushed);
the DAZ/FTZ state may differ between instructions. The arguments below use only
that every lost element is below `λ`. Take four non-negative terms `x_k` added in any
association (three additions, depth at most 3), `S = Σx_k`, computed sum `ŝ`.

1. Rounding to nearest is monotone and `fl(y) = y` for representable `y`, so
   every unflushed node is at least each of its unflushed operands. An element
   lost to a flush (a flushed read, or part of a flushed node) is therefore
   `< λ`, and the lost elements sum to `< 4λ`.
2. An element that is not lost passes through at most three roundings, each
   keeping at least the factor `1 − u`. Hence
   `(1 − γ₃)(S − Σlost) ≤ ŝ ≤ (1 + γ₃)S`, so `ŝ > (1 − γ₃)(S − 4λ)`.
3. The maximum by sequential comparison selects a stored row sum without
   rounding. If the largest computed row sum is `≥ λ` it is returned exactly
   (it is never flushed and no other value exceeds it after a flush); if it is
   `< λ` the result lies between 0 and that value.

For a matrix `X` with computed norm `ν̂` this gives
`(1 − γ₃)‖X‖∞ − 5λ < ν̂ ≤ (1 + γ₃)‖X‖∞`. For `B`, whose largest element is
normal and in `[1, 2)`, also `β̂ ≥ 1` and `β̂ > (1 − γ₃)(‖B‖∞ − 4λ)`. Therefore,
under the premise,

```
‖R̂‖∞ < (ρ̂ + 5λ)/(1 − γ₃)
κ < [ (κ̂ + λ)/(1 − u) + 5λ·β̂ + 4λ·ν̂ + 20λ² ] / (1 − γ₃)²
```

where `β̂`, `ν̂` are the computed norms of `B` and `N`. The second inequality
holds by a case split (the `λ` beside `κ̂` is not a bound on a flushed product:
under DAZ with `ν̂` a nonzero subnormal read as 0 in the multiply, `κ̂ = 0` and
the lost product `β̂·ν̂` can approach `8λ`):

- If `ν̂ < λ`: by step 3 every computed row sum of `N` is below `λ`, so
  `‖N‖∞ < 5λ/(1 − γ₃)` and `κ < (β̂/(1 − γ₃) + 4λ)·5λ/(1 − γ₃)`, which is
  covered by the `5λ·β̂` and `20λ²` terms.
- If `ν̂ ≥ λ`: no operand flush occurs in the product, so `β̂·ν̂ ≤ κ̂/(1 − u)`
  (up to the `λ` of an underflowing or flushed result, which is the `λ` beside
  `κ̂`).

(Case split supplied by the independent review of 2026-12-11; checked by hand
only.) At
`κ̂ ≤ 1/(16ε)` the part of `κ` beyond `κ̂/((1 − u)(1 − γ₃)²)` is below `2²²λ`
for `float` (`2⁻¹⁰⁴`) and below `2⁵¹λ` for `double` (`2⁻⁹⁷¹`; the term
`4λν̂/(1 − γ₃)²` with `ν̂` up to about `2⁴⁸` dominates); `ν̂ ≤ (κ̂ + λ)/(1 − u)`
because `β̂ ≥ 1`. Its **relative** effect on `ρ_M`, `K` and the tables of §5 and
§6 is below `2⁻¹²⁰` (about `2⁻¹²³` for `float`; far smaller for `double`); no
digit shown and no integer endpoint of §6 changes (recomputed by hand in the
review of 2026-12-11; the exact-rational scripts are not preserved). The norm
in these inequalities is that of the matrix the norm computation read; it is
the `N` of the certificate only if all consumers read the same stored `N`
(single-stored premise, §7 item 9).

Flushing earlier in the pipeline (minors, determinant, numerators, division,
norms) changes `N` or which matrices are accepted but not soundness; a
subnormal `d` read as zero produces `∞` or NaN, which the finite test of `N`
rejects.

`ΔB` per element: gradual `η`; FTZ only `λ`; DAZ (with or without FTZ)
`λ·max(1, 2⁻ᵉ)` (a subnormal element of `m` flushed and scaled by `2⁻ᵉ`, or a
subnormal scaled result flushed). So `‖ΔB‖∞ ≤ 4λ·max(1, 2⁻ᵉ)`.

**What requires which condition**

| Statement | Needs |
|---|---|
| `B` (or `B′`) nonsingular | Guard and `ρ̂ ≤ 1/2`; any of gradual, FTZ, DAZ, both |
| `m` nonsingular | No DAZ, or `e ≥ e_lo`. FTZ alone costs nothing (`K·4λ ≈ 2⁻¹⁰³·⁶` and smaller) |
| `‖m·R̃ − I‖∞ < 1` | No FTZ, or `e ≤ e_hi`; no DAZ, or `e ≥ e_lo` |

## 5. Constants (recomputed independently from the formulas above)

| Quantity | `float` M1 | `float` M2 | `double` M1 | `double` M2 |
|---|---|---|---|---|
| `ρ_M` (bound on exact `ρ` when `ρ̂ ≤ 1/2`, guard met; rounded up) | 0.6250003 | 0.6562505 | 0.6250001 | 0.6562501 |
| `K` bound on `‖B⁻¹‖∞` (rounded up) | 2^20.42 | 2^20.55 | 2^49.42 | 2^49.55 |
| `K·‖ΔB‖∞`, gradual (rounded up) | 2^−127.5 | 2^−127.4 | 2^−1023.5 | 2^−1023.4 |
| `K·‖ΔB‖∞`, FTZ (rounded up) | 2^−103.5 | 2^−103.4 | 2^−970.5 | 2^−970.4 |
| `e` for DAZ: `K·4λ·2⁻ᵉ < 1` needs `e ≥` | −103 | −103 | −970 | −970 |

**Justification of the constants.**

- `1/(16ε) = 1/(32u)` makes `γ₄κ ≈ 4u/(32u) = 1/8` (M1) and `γ₅κ ≈ 5/32` (M2).
  It is a design choice, not a unique value.
- The threshold `1/2` has no special derivation. Any `θ` with
  `θ/((1 − γ₃)(1 − u)) + 1/8 + (small terms) < 1` works; `1/2` leaves a margin
  of at least `0.34`.
- The underflow terms `16(1 + u)³η` are about `10⁻⁴⁴` (`float`) and
  `4·10⁻³²³` (`double`) and do not change any digit shown. Values in the table
  are bounds and are rounded **up** (the exact values, to first order in `u`:
  `0.625 + 3.375u` for M1 and `0.65625 + 7.375u` for M2; `log₂K` for M2 is
  about 20.5406).
- Accepted `κ̂` is at most `min(maxCondition, 2¹⁹)` (`float`) or
  `min(maxCondition, 2⁴⁸)` (`double`). The defaults `2896` and `6.7·10⁷` are far
  below, so the guard is inactive by default. The further restriction
  `ρ̂ ≤ 1/2` is not characterised (see §7).

## 6. Exponent ranges

The conservative restriction, applied regardless of the active hardware mode:
`e = ilogb(max |m(r,c)|)` shall satisfy

| `T` | `e_lo ≤ e ≤ e_hi` |
|---|---|
| `float` | `−103 ≤ e ≤ 119` |
| `double` | `−970 ≤ e ≤ 1015` |

Derivation. `e_lo` comes only from DAZ (`‖ΔB·N‖∞` and `K‖ΔB‖∞` grow as `2⁻ᵉ`);
`e_hi` comes only from FTZ (`‖m·Ξ‖∞ ≤ 2^(e+3)·4λ = 2^(e−121)` for `float`,
`2^(e−1017)` for `double`). Inside the range, for **gradual, FTZ, DAZ and both**
the returned-matrix bound `‖m·R̃ − I‖∞ < 1` holds, with the following totals:

| | gradual | at `e_lo` (DAZ) | at `e_hi` (FTZ) |
|---|---|---|---|
| M1 | `< 0.63` | `< 0.876` | `< 0.876` |
| M2 | `< 0.66` | `< 0.907` | `< 0.907` |

The ranges are **sufficient, not necessary**: they cover every `m` with that
`e` in the worst case and may reject matrices that would be certified under
gradual underflow. The library does not and cannot portably detect DAZ or FTZ.
These ranges are the ones recomputed here for M1 and M2; the ranges for
directed rounding (`float` `−102 … 118`, `double` `−969 … 1014`) are not used.

## 7. Limitations and open points

1. **False rejection.** `ρ̂ ≤ 1/2` and the exponent range can reject invertible
   matrices with `κ̂ ≤ maxCondition`. The adjugate-based `N` has no proven
   inverse error bound, so the set of rejected matrices is not characterised.
   No promise is made that matrices below `maxCondition` are accepted.
2. No forward-error, left-residual or accuracy claim.
3. The guard's necessity is not shown by a full counterexample (§4.2).
4. Excess precision (`FLT_EVAL_METHOD ≠ 0`, x87, `long double`) is not
   analysed; the compile-time check excludes it.
5. Directed rounding (M3) is not covered.
6. `Matrix3::tryInverse` and `tryAffineInverse` are not covered.
7. Whether library `ilogb` and `scalbn` are exact up to subnormal rounding is
   assumed (the analogue of FA3 in §8.5.6.1).
8. The derivation had two independent Opus review rounds on 2026-12-11 (hand
   derivation, nothing compiled); it is not reviewed by a person and not
   tested as compiled C++ (§9).
9. **Single stored `N` and `B` (premise; mechanism chosen, not implemented).**
   The identity of §4.2, the norm and condition inequalities of §4.1 and §4.5,
   the rescale of §4.4 and the finite tests all assume that the norm
   computation, the residual, the final rescale and the finite tests consume
   the same stored values of `N` (and the norm and residual the same stored
   `B`). The owner decision D2 (2026-12-11) chose `volatile`-qualified storage
   as an evidence-based, per-configuration guarantee (spec §8.4.4); it is not
   implemented or checked on any compiler. The proof holds for a configuration
   only if the premise holds there. The exponent `e` does not need it: inside
   the range any re-evaluation gives the same `e`.

## 8. Platform assumptions

**Compile-time checks required of `<arnsf/math/matrix4.hpp>`** (precedent:
§8.5.6.1):

- `std::numeric_limits<T>::is_iec559`, `radix == 2` and `digits` equal to 24 or
  53 (excludes `long double` and decimal formats);
- `FLT_EVAL_METHOD == 0`;
- `#error` on `__FAST_MATH__`, a non-zero `__FINITE_MATH_ONLY__`, or
  `_M_FP_FAST`. Without it the finiteness tests (`d`, `N`, `κ̂`, `R`) can be
  removed by the compiler and the proof does not hold.

**Not enforceable by a header (runtime or consumer responsibility)**

- Round-to-nearest-even rounding mode (can be queried at runtime, not
  guaranteed by a compile-time check).
- Gradual underflow versus FTZ/DAZ: the exponent range of §6 covers all
  combinations but is not a detection.
- FMA contraction and association chosen by the consumer's compiler: M2 covers
  contraction and association of the residual and norm evaluation, but the
  reference sequence (M1) and the closure record's analysis assume none.
  ARNSF's own flags are private to ARNSF targets.
- Correctness of the platform's `ilogb`, `scalbn` and basic arithmetic.

A compile-time check cannot guarantee any runtime floating-point environment.

## 9. Evidence and review status

| Kind | Content |
|---|---|
| **Proof** (by hand, this document) | §4.1–§4.5, §5, §6 |
| **Experiment** (emulated binary32 in Python with exact rational checks; scripts **not preserved** in the repository; **not compiled C++**) | F1 reproduction (computed `d ≠ 0`, zero adjugate, `κ = 0`, exact `‖BN − I‖∞ = 1`); both safeguards reject every demonstrated singular case; bounds of §4.1 never exceeded (rounded to nearest, with subnormal operands; near-tight at the underflow allowance under directed rounding, an outside-model check); random acceptance runs (about 2700 accepted per configuration; none exactly singular; residual bound and inverse-norm bound never violated; maximum exact `ρ ≈ 0.5`, which does not probe the tight rounding terms); DAZ counterexample `m = [[2λ, λ], [λ, λ/2]] ⊕ 2λ·I₂` (exactly singular; rejected without DAZ, accepted with DAZ, at `e = −125`, outside §6); FTZ on the returned matrix (exact residual 0.0097 at `e = 119`, 0.049 at 121, 1.02 at 125) |
| **Assumption** | §2 models, §7.4, §7.7, §8 |

**Review 2026-12-11 (independent Opus reviewer, Round 1 of the critical gate;
hand derivation only, nothing compiled or run).** Result: 0 BLOCKER, 1 MAJOR,
6 MINOR. No counterexample to the central argument was found; the constants and
both exponent ranges were recomputed with the same result. The MAJOR finding
(the specification states a guarantee without the single-stored-`N`/`B` premise
and the per-event flush premise that this proof needs) is **open**. MINOR
findings on rounded-down constants, two inequalities, one justification, the
scaling-invariance sentence and the stale handoff note were corrected on
2026-12-11 (constants rounded up, no endpoint or "< 1" conclusion changed); the
corrections were not re-reviewed. This review is not owner approval and does
not satisfy OB-5 alone.

**Review 2026-12-11, Round 2 (final formal Opus round of the gate; hand
derivation only).** Result: 0 BLOCKER, 1 MAJOR, 5 MINOR. The corrected
mathematics, the new case split of §4.5, all rounded-up constants and the
exponent ranges were re-derived and confirmed. The MAJOR finding (the contract
did not state that the single-stored premise holds only for inspected compiler
configurations, while the header is compiled by the consumer) and the five
MINOR findings (a `double` bound of `2⁵¹λ`, `scalbn` overflow, the flush
premise under tininess before rounding, the reason for the assertion order,
stale status sentences) were corrected in the draft and the specification
afterwards. **These last corrections were not reviewed**: the gate's two Opus
rounds are used up.

**Not done, required before T2 approval (owner decision 5):**

- implementation of the single-stored premise and its checks on at least one
  supported configuration (spec §8.4.4 *Supported configuration*);
- implementation tested as compiled C++ on supported configurations, including
  the compile-time checks and the exponent range;
- the platform and floating-point assumptions of §8 checked.

An earlier version of the derivation contained errors found on re-derivation
(exponent values for M3, the effect of DAZ on `m`, an unexplained flush
allowance); the values above are the recomputed ones. That is a reason to
expect that independent review may find more.

**Revision 2026-12-10 (same-author self-review, not independent).** §4.1 (norm
paragraph), §4.4 (final scaling) and §4.5 (flush terms in the norms, itemized
allowance) were corrected, and §7 item 9 was added. The corrections change no
constant, table entry or exponent range; they make three statements true that
were false under DAZ or FTZ.
