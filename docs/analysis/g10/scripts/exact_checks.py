# SPDX-License-Identifier: Apache-2.0
"""Exact-arithmetic checks for the G-10 review record (non-normative).

Every geometric quantity is a Python Fraction. The examples are built from
Fraction values with integer or power-of-two arguments. Floating-point numbers
appear only as sampler inputs (random.uniform and float literals such as 1e-3)
and are converted exactly by Fraction(float); no floating-point arithmetic
enters any computation. Equalities are exact Fraction equalities. Comparisons
that involve a square root are made in Decimal at 80 digits: the approved bound
and bound B with a 1e-60 absolute slack, and the root comparison in E(i) and the
symmetric-family and near-parallel-D checks without slack. They are
high-precision comparisons, not exact ones.
This script models the exact-arithmetic procedure R2 of
TECHNICAL_SPECIFICATION section 8.5.6.13; it does not model rounding, D2,
SS-A, the S5 scaling groups, MS, QC or CQ, and it is not C++.

Run from this directory, without -O (-O disables assert):

    python -I -B scripts/exact_checks.py

Exit status 0 means every assertion held; any failure raises AssertionError.
"""

from __future__ import annotations

import random
from decimal import Decimal, getcontext
from fractions import Fraction as F

getcontext().prec = 80
TOL = Decimal(10) ** -60

Vec = tuple[F, F, F]


def v3(x, y=0, z=0) -> Vec:
    return (F(x), F(y), F(z))


def sub(a: Vec, b: Vec) -> Vec:
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def dot(a: Vec, b: Vec) -> F:
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def cross(a: Vec, b: Vec) -> Vec:
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def dec(x: F) -> Decimal:
    return Decimal(x.numerator) / Decimal(x.denominator)


def root(x: F) -> Decimal:
    return dec(x).sqrt()


def clamp01(x: F) -> F:
    return F(0) if x < 0 else (F(1) if x > 1 else x)


class Pair:
    """Two segments P0->P1 and Q0->Q1 (both of nonzero length)."""

    def __init__(self, p0: Vec, p1: Vec, q0: Vec, q1: Vec) -> None:
        self.p0, self.p1, self.q0, self.q1 = p0, p1, q0, q1
        self.u, self.v, self.r = sub(p1, p0), sub(q1, q0), sub(p0, q0)
        u, v, r = self.u, self.v, self.r
        self.a, self.b, self.c = dot(u, u), dot(u, v), dot(v, v)
        self.d, self.e = dot(u, r), dot(v, r)
        self.delta = self.a * self.c - self.b ** 2  # = |u x v|^2

    def f(self, s: F, t: F) -> F:
        w = tuple(self.r[i] + s * self.u[i] - t * self.v[i] for i in range(3))
        return dot(w, w)

    def exact_min(self) -> tuple[F, F, F]:
        """(D*^2, s*, t*): exact minimizer over the box (unique if delta > 0)."""
        a, b, c, d, e = self.a, self.b, self.c, self.d, self.e
        cands = []
        for s in (F(0), F(1)):
            cands.append((s, clamp01((b * s + e) / c)))
        for t in (F(0), F(1)):
            cands.append((clamp01((b * t - d) / a), t))
        if self.delta != 0:
            s0 = (b * e - c * d) / self.delta
            t0 = (a * e - b * d) / self.delta
            if 0 <= s0 <= 1 and 0 <= t0 <= 1:
                cands.append((s0, t0))
        best = min(cands, key=lambda st: self.f(*st))
        return self.f(*best), best[0], best[1]

    def r2(self) -> dict:
        """Exact-arithmetic R2 (spec 8.5.6.13): midpoint of the clamped projections."""
        a, b, c, d, e = self.a, self.b, self.c, self.d, self.e
        c0 = clamp01(-d / a)
        c1 = clamp01((b - d) / a)
        s = (c0 + c1) / 2
        t = clamp01((b * s + e) / c)
        return {"s": s, "t": t, "d2": self.f(s, t), "c0": c0, "c1": c1}

    def sigma2(self) -> F:
        return self.delta / (self.a * self.c)


def check_approved_bound_and_B_C(samples: int = 3000) -> None:
    """Claims A (exactness), B and C, plus the approved bound, on seeded pairs."""
    rng = random.Random(20261210)
    worst_b = Decimal(0)
    n = 0
    for _ in range(samples):
        sc = F(rng.choice([1, 1000, 1 / 1000]))

        def rp() -> Vec:
            return tuple(F(rng.uniform(-1, 1)) * sc for _ in range(3))  # type: ignore[return-value]

        p0, p1 = rp(), rp()
        if rng.random() < 0.7:
            u = sub(p1, p0)
            k0, k1 = F(rng.uniform(-1, 1)), F(rng.uniform(-0.5, 2))
            sh = tuple(F(rng.choice([0, 1e-3, 1e-9])) * F(rng.uniform(-1, 1)) for _ in range(3))
            pert = F(rng.choice([1e-3, 1e-6, 1e-12]))
            w = tuple(F(rng.uniform(-1, 1)) for _ in range(3))
            q0 = tuple(p0[i] + k0 * u[i] + sh[i] for i in range(3))
            q1 = tuple(p0[i] + k1 * u[i] + sh[i] + pert * w[i] for i in range(3))
        else:
            q0, q1 = rp(), rp()
        pr = Pair(p0, p1, q0, q1)
        # Skipped: delta = 0 (sigma = 0, covered by check_exactly_parallel) and b = 0.
        if pr.a == 0 or pr.c == 0 or pr.delta == 0 or pr.b == 0:
            continue
        n += 1
        d2s, ss, ts = pr.exact_min()
        r = pr.r2()
        dstar, dr2 = root(d2s), root(r["d2"])
        sig_v = root(pr.delta / pr.a)  # sigma * |v|
        # D* <= d_R2 <= D* + 2 sigma |v|   (approved contract, ADR-034)
        assert dstar - TOL <= dr2 <= dstar + 2 * sig_v + TOL
        # B:  d_R2 - D* <= (tan(theta)/2) * ell_ov <= sigma |v| / 2
        ov = abs(r["c1"] - r["c0"])  # |I|, in s-units
        ell_ov = root(pr.a) * dec(ov)
        tan_theta = root(pr.delta) / abs(dec(pr.b))
        assert dr2 - dstar <= tan_theta * ell_ov / 2 + TOL
        assert tan_theta * ell_ov / 2 <= sig_v / 2 + TOL
        worst_b = max(worst_b, (dr2 - dstar) / sig_v)
        # C:  |s_R - s*| <= |I|/2 <= 1/2 ;  |t_R - t*| <= cos^2(theta)/2 <= 1/2
        # (a minimizer is unique here because delta > 0)
        assert abs(r["s"] - ss) <= ov / 2 <= F(1, 2)
        cos2 = pr.b ** 2 / (pr.a * pr.c)
        assert abs(r["t"] - ts) <= cos2 / 2 <= F(1, 2)
        # A: exact  <=>  |I| = 0 or s_R is the minimizing s
        assert (r["d2"] == d2s) == (ov == 0 or r["s"] == ss)
    print(f"B, C and the approved bound hold on {n} seeded pairs; "
          f"max (d_R2 - D*)/(sigma|v|) observed = {float(worst_b):.6f} (bound 0.5)")


def check_exactly_parallel(samples: int = 600) -> None:
    """sigma = 0: R2 attains D*; M, the set of minimizing s, is found by evaluation.

    Inputs have integer or quarter-integer coordinates, seeded. Includes
    antiparallel pairs (k1 < k0) and, forced every 20th draw, collinear pairs.
    M is determined independently of R2's formula: its ends are tested by
    evaluating f, and points just outside M are checked to be strictly worse.
    Checks, for the non-unique-minimizer case of C, |s_R - s| <= |M|/2 and
    |t_R - t| <= 1/2 for the minimizers at the two ends and the middle of M.
    """
    rng = random.Random(20261211)
    n = overlaps = collinear = anti = 0
    eta = F(1, 10 ** 6)
    for i in range(samples):
        p0 = tuple(F(rng.randint(-8, 8)) for _ in range(3))
        u = tuple(F(rng.randint(-4, 4)) for _ in range(3))
        if u == (0, 0, 0):
            continue
        k0, k1 = F(rng.randint(-6, 10), 4), F(rng.randint(-6, 10), 4)
        if k0 == k1:
            continue
        w = (F(0), F(0), F(0)) if i % 20 == 0 else tuple(F(rng.randint(-3, 3)) for _ in range(3))
        p1 = tuple(p0[j] + u[j] for j in range(3))
        q0 = tuple(p0[j] + k0 * u[j] + w[j] for j in range(3))
        q1 = tuple(p0[j] + k1 * u[j] + w[j] for j in range(3))
        pr = Pair(p0, p1, q0, q1)
        assert pr.delta == 0
        d2s = pr.exact_min()[0]
        r = pr.r2()
        assert r["d2"] == d2s  # R2 attains D* for exactly parallel segments

        def best(s: F) -> F:  # distance^2 from P(s) to the second segment
            return pr.f(s, clamp01((pr.b * s + pr.e) / pr.c))

        # M, from the geometry of the two projections (unclamped k(0), k(1)), verified by evaluation
        ka, kb = -pr.d / pr.a, (pr.b - pr.d) / pr.a
        kmin, kmax = min(ka, kb), max(ka, kb)
        lo, hi = (F(0), F(0)) if kmax < 0 else ((F(1), F(1)) if kmin > 1 else (max(F(0), kmin), min(F(1), kmax)))
        mid = (lo + hi) / 2
        for s_in in (lo, mid, hi):
            assert best(s_in) == d2s
        for s_out in (lo - eta, hi + eta):
            if 0 <= s_out <= 1:
                assert best(s_out) > d2s  # strictly worse outside M
        assert r["s"] == mid  # R2 returns the midpoint of M
        for s_in in (lo, mid, hi):  # C for a non-unique minimizer set (cos^2 theta = 1 here)
            assert abs(r["s"] - s_in) <= (hi - lo) / 2
            assert abs(r["t"] - clamp01((pr.b * s_in + pr.e) / pr.c)) <= F(1, 2)
        n += 1
        overlaps += hi > lo
        collinear += dot(cross(pr.r, pr.u), cross(pr.r, pr.u)) == 0  # r x u = 0: the lines coincide
        anti += pr.b < 0
    assert overlaps > 0 and collinear > 0 and anti > 0
    print(f"sigma = 0: R2 attains D*, returns the midpoint of M, on {n} seeded pairs "
          f"({overlaps} with positive-length M, {collinear} collinear, {anti} antiparallel)")


def check_endpoint_examples() -> None:
    """Claim A examples, delta = 2**-40, u = (1,0,0)."""
    dl = F(1, 2 ** 40)
    cases = {
        "P0=Q0, b>0 (CE-1 family)": (Pair(v3(0), v3(1), v3(0), v3(1, dl)), False),
        "P0=Q0, b<0": (Pair(v3(0), v3(1), v3(0), v3(-1, dl)), True),
        "P1=Q0, b>0": (Pair(v3(0), v3(1), v3(1), v3(2, dl)), True),
        "P1=Q0, b<0, sigma>0": (Pair(v3(0), v3(1), v3(1), v3(0, dl)), False),
        "P1=Q0, b<0, collinear": (Pair(v3(0), v3(1), v3(1), v3(0)), True),
    }
    for name, (pr, want_exact) in cases.items():
        d2s, _, _ = pr.exact_min()
        r = pr.r2()
        assert d2s == 0
        assert (r["d2"] == d2s) is want_exact, name
        print(f"A: {name}: exact={want_exact}, D*=0, R2 distance^2 = {r['d2']}")


def check_claim_D_counterexample() -> None:
    """P0=Q0=0, P1=(2,0,0), Q1=(1,3/4,0), s1=45/64: value-branch pair beats sigma|v|."""
    pr = Pair(v3(0), v3(2), v3(0), v3(1, F(3, 4)))
    s1 = F(45, 64)
    t1 = (pr.b * s1 + pr.e) / pr.c
    assert t1 == F(9, 10) and 0 < t1 < 1
    dist2 = pr.f(s1, t1)
    assert dist2 == F(27, 32) ** 2
    sigma_v2 = pr.delta / pr.a  # (sigma |v|)^2
    assert sigma_v2 == F(3, 4) ** 2
    assert pr.exact_min()[0] == 0  # D* = 0
    assert F(27, 32) > F(3, 4)
    # A near-parallel instance (sigma ~ 2^-20): u = (2,0,0), v = (1,delta,0), P0 = Q0,
    # s1 = (1+delta^2)/2 gives t1 = 1; d^2 = delta^2 (1 + delta^2) > delta^2 = (sigma |v|)^2.
    dl = F(1, 2 ** 20)
    nq = Pair(v3(0), v3(2), v3(0), v3(1, dl))
    s1n = (1 + dl ** 2) / 2
    t1n = (nq.b * s1n + nq.e) / nq.c
    assert t1n == 1 and nq.exact_min()[0] == 0
    assert nq.f(s1n, t1n) == dl ** 2 * (1 + dl ** 2)
    assert nq.delta / nq.a == dl ** 2  # (sigma |v|)^2
    assert nq.f(s1n, t1n) > nq.delta / nq.a
    print("D: s1=45/64, t1=9/10, distance 27/32 > sigma|v| = 3/4, D* = 0 (sigma = 3/5, not near-parallel);"
          " near-parallel instance delta = 2^-20: d^2 = delta^2(1+delta^2) > (sigma|v|)^2")


def check_claim_E_counterexamples() -> None:
    # (i) P=(0,0,0)-(1,0,0), Q=(1,0,0)-(0,2^-53,0)
    h = F(1, 2 ** 53)
    pr = Pair(v3(0), v3(1), v3(1), v3(0, h))
    d2s = pr.exact_min()[0]
    r = pr.r2()
    assert d2s == 0  # every Q1-perturbed problem keeps Q0 = P1, so D* = 0 for all of them
    assert r["d2"] == F(1, 2 ** 108) / (1 + F(1, 2 ** 106))  # d = 2^-54 / sqrt(1 + 2^-106)
    assert r["s"] == F(1, 2)
    assert r["d2"] > 0
    assert root(pr.delta / pr.a) * 2 >= root(r["d2"])  # within the approved 2 sigma |v|
    # The pair (s, t) alone IS backward-exact for a small Q1-perturbation: Q1'' = (-h^2, 0, 0)
    # (collinear with u, so the overlap is all of P) gives exactly the same (s_R, t_R).
    q1pp = v3(-h * h)
    alt = Pair(v3(0), v3(1), v3(1), q1pp)
    ra = alt.r2()
    assert (ra["s"], ra["t"]) == (r["s"], r["t"]) and ra["d2"] == 0
    # |Q1 - Q1''|^2 = h^2 (1 + h^2) < (2 eps)^2 with eps = 2^-52; since |v| >= 1 this is well inside 6.83 eps |v|.
    assert h ** 2 * (1 + h ** 2) < (2 * F(1, 2 ** 52)) ** 2
    # ... but the returned POINTS and distance are not exact for any Q1-perturbed problem (D* = 0 for all).
    print("E(i): D* = 0, s_R = 1/2, d_R2 = 2^-54/sqrt(1+2^-106) > 0; (s,t) equals exact R2 of Q1'' = (-h^2,0,0)")
    # (ii) P=(0,0,0)-(1,2^-60,0), Q=(0,2^58,0)-(1,2^58,0)
    pr = Pair(v3(0), v3(1, F(1, 2 ** 60)), v3(0, 2 ** 58), v3(1, 2 ** 58))
    r = pr.r2()
    assert F(6, 10) < r["s"] < F(65, 100) and r["t"] == r["s"]
    pp = tuple(pr.p0[i] + r["s"] * pr.u[i] for i in range(3))
    # t at which the connector from P(s_R) to Q(t) is perpendicular to u (KKT for interior s)
    t_perp = dot(sub(pp, pr.q0), pr.u) / dot(pr.v, pr.u)
    gap = abs(t_perp - r["t"])
    assert F(2, 10) < gap < F(3, 10)
    print(f"E(ii): s_R = t_R = {float(r['s']):.6f}; KKT-consistent t = {float(t_perp):.6f}; gap {float(gap):.6f} (|v| = 1)")


def check_sharpness_family() -> None:
    """P1 = Q0, b < 0: u = (A,0,0), v = (-B, B*delta, 0). d_R2 = min(A,B)*delta/(2 sqrt(1+delta^2)).

    For B <= A this equals (sigma|v|/2) cos(theta); for B > A it equals sigma|u|/2.
    """
    dl = F(1, 2 ** 20)
    for a_len, b_len in ((1, 1), (2, 1), (1, 2), (1, 3)):
        pr = Pair(v3(0), v3(a_len), v3(a_len), v3(a_len - b_len, b_len * dl))
        assert pr.exact_min()[0] == 0
        r = pr.r2()
        assert r["d2"] * 4 * (1 + dl ** 2) == (min(a_len, b_len) * dl) ** 2
    print("Sharpness family: d_R2 = min(A,B)*delta/(2 sqrt(1+delta^2)); (sigma|v|/2)cos(theta) only when B <= A")


def check_symmetry_counterexample() -> None:
    dl = F(1, 2 ** 20)
    pq = Pair(v3(0), v3(2), v3(2), v3(1, dl))
    qp = Pair(v3(2), v3(1, dl), v3(0), v3(2))
    d_pq, d_qp = pq.r2()["d2"], qp.r2()["d2"]
    assert d_pq != d_qp
    assert d_qp == dl ** 2 / 4  # distance(Q,P) = delta/2
    assert d_pq * (1 + dl ** 2) == dl ** 2 / 4  # distance(P,Q) = (delta/2)/sqrt(1+delta^2)
    print("Symmetry: distance(P,Q) = (delta/2)/sqrt(1+delta^2) != delta/2 = distance(Q,P), delta = 2^-20")


def check_ce_values_exact() -> None:
    d = F(1, 2 ** 53)
    pr = Pair(v3(0), v3(1), v3(0), v3(1, d))
    r = pr.r2()
    assert r["s"] == F(1, 2)
    assert r["t"] == F(1, 2) / (1 + F(1, 2 ** 106))  # exact t_R, not 0.5
    assert r["d2"] == F(1, 2 ** 108) / (1 + F(1, 2 ** 106))  # exact d_R2^2
    print("CE-1 exact R2: t_R = 0.5/(1+2^-106), d_R2^2 = 2^-108/(1+2^-106); D* = 0")
    e = F(1, 2 ** 55)
    pr = Pair(v3(0), v3(1), v3(0, -e), v3(1, 3 * e))
    r = pr.r2()
    d2s, ss, ts = pr.exact_min()
    assert d2s == 0 and ss == F(1, 4) and ts == F(1, 4)
    assert r["s"] == F(1, 2) and r["d2"] > 0
    assert r["d2"] * (1 + (4 * e) ** 2) == e ** 2  # d_R2 = 2^-55 * cos(theta)
    print("CE-2 exact R2: D* = 0 at s* = t* = 1/4; s_R = 1/2; d_R2 = 2^-55*cos(theta)")


if __name__ == "__main__":
    check_exactly_parallel()
    check_endpoint_examples()
    check_claim_D_counterexample()
    check_claim_E_counterexamples()
    check_sharpness_family()
    check_symmetry_counterexample()
    check_ce_values_exact()
    check_approved_bound_and_B_C()
    print("ALL PASSED")
