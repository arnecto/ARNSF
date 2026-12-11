# SPDX-License-Identifier: Apache-2.0
"""Scratch check of 2x2 minor examples with exact rationals and explicit RNE rounding."""
from fractions import Fraction as F
import random

FORMATS = {"binary32": (24, -126), "binary64": (53, -1022)}


def two(k):
    return F(2) ** k


def rnd(x, fmt):
    """Round-to-nearest-even with gradual underflow (no overflow in this range)."""
    p, emin = FORMATS[fmt]
    if x == 0:
        return F(0)
    ax = abs(x)
    e = ax.numerator.bit_length() - ax.denominator.bit_length()
    if ax < two(e):
        e -= 1
    q = two(max(e, emin) - (p - 1))
    n = round(ax / q)  # Fraction.__round__ is round-half-even
    return n * q if x > 0 else -n * q


def minor(a, b, c, d, fmt):
    for v in (a, b, c, d):
        assert rnd(v, fmt) == v, ("input not representable", fmt, v)
    p1, p2 = rnd(a * b, fmt), rnd(c * d, fmt)
    return p1, p2, rnd(p1 - p2, fmt)


def show(name, fmt, args, want_s, want_hat):
    p1, p2, sh = minor(*args, fmt)
    a, b, c, d = args
    s = a * b - c * d
    ok = s == want_s and sh == want_hat
    print(f"{fmt:9} {name:28} {'OK' if ok else 'MISMATCH'}")


for fmt, (p, emin) in FORMATS.items():
    u, alpha, lam = two(-p), two(emin - p + 1), two(emin)
    eta = alpha / 2
    one = F(1)

    # False zero, normal range.
    x = one + 2 * u
    show("false zero normal", fmt, (x, x, one + 4 * u, one), 4 * u * u, F(0))

    # False zero, underflow.
    a, b = (two(-75), two(-75)) if p == 24 else (two(-537), two(-538))
    show("false zero underflow", fmt, (a, b, F(0), F(0)), eta, F(0))

    # Large relative error through underflow.
    show("relative error 1/u", fmt, (a * (1 + 2 * u), b, a, b), eta * 2 * u, alpha)

    # Severe cancellation, nonzero result.
    k = 12 if p == 24 else 27
    t = 3 * two(-k)
    w = one + 2 * t
    show("cancellation", fmt, (one + t, one + t, w, one), t * t, 8 * two(-2 * k))

    # One product subnormal and inexact.
    a1 = 3 * two(-76) if p == 24 else 3 * two(-538)
    b1 = two(-74) if p == 24 else two(-537)
    show("one subnormal product", fmt, (a1, b1, one, one), 3 * eta - 1, -one)

    # Exact subnormal subtraction.
    show("subnormal difference", fmt, (one, lam + alpha, one, lam), alpha, alpha)

    # Scaling: exact scaled minor is zero, computed one is not.
    e = 30 if p == 24 else 60
    m = (F(3, 2) * two(e), F(3, 2) * alpha * two(e), F(9, 8) * two(e), 2 * alpha * two(e))
    assert all(rnd(v, fmt) == v for v in m)
    bb = [rnd(v / two(e), fmt) for v in m]
    exact_m = m[0] * m[1] - m[2] * m[3]
    print(f"{fmt:9} {'scaling false nonzero':28}",
          "OK" if exact_m == 0 and minor(*bb, fmt)[2] == alpha else "MISMATCH")

    # Random sanity check (evidence only): bound 8u and no sign reversal.
    random.seed(1)
    worst = F(0)
    for _ in range(20000):
        v = []
        for _ in range(4):
            mant = random.randrange(2 ** (p - 1), 2 ** p)
            v.append(random.choice((-1, 1)) * mant * two(random.choice((0, 0, 0, -1, -3, -40)) - p + 1))
        s = v[0] * v[1] - v[2] * v[3]
        sh = minor(*v, fmt)[2]
        assert sh == 0 or sh * s > 0
        worst = max(worst, abs(sh - s) / u)
    print(f"{fmt:9} random: worst error = {float(worst):.3f} u (bound 8u)")
