# SPDX-License-Identifier: Apache-2.0
"""Standalone verification of the Matrix4 determinant examples X1-X9 (steps 2-6 of the
frozen sequence: input checks, scaling, 12 minors, determinant).

Usage:  python -I det_audit.py            summary
        python -I det_audit.py --trace    summary plus every intermediate value
Exit status is non-zero if any check fails. Standard library only.

Two independent rounding implementations are compared at every operation:
  R (rational): round-to-nearest-even written here over fractions.Fraction.
  N (native):   the CPU's IEEE arithmetic. binary64 = Python float; binary32 = one
                binary64 operation followed by a struct 'f' conversion (double rounding
                is harmless for + - * because 53 >= 2*24 + 2).
Signed zero: no check or classification depends on the sign of a zero (R has none).
Overflow: both implementations raise.
"""
import math
import random
import struct
import sys
from fractions import Fraction as F
from itertools import combinations, permutations

FORMATS = {"binary32": (24, -126, 127), "binary64": (53, -1022, 1023)}  # p, emin, emax
PAIRS = ((0, 1), (0, 2), (0, 3), (1, 2), (1, 3), (2, 3))
SIGN = (1, -1, 1, 1, -1, 1)
CHECKS = 0


def check(cond, msg):
    global CHECKS
    CHECKS += 1
    if not cond:
        print("FAIL:", msg)
        sys.exit(1)


def p2(k):
    return F(2) ** k


def exponent(x):  # floor(log2 |x|) for non-zero rational x
    a = abs(x)
    e = a.numerator.bit_length() - a.denominator.bit_length()
    return e if a >= p2(e) else e - 1


def rnd(x, fmt):
    p, emin, emax = FORMATS[fmt]
    if x == 0:
        return F(0)
    q = p2(max(exponent(x), emin) - (p - 1))       # spacing at |x|
    n, rem = divmod(abs(x) / q, 1)
    if rem > F(1, 2) or (rem == F(1, 2) and n % 2 == 1):
        n += 1
    r = n * q
    if r >= p2(emax + 1):
        raise OverflowError("rounded result exceeds the format")
    return r if x > 0 else -r


def nat(x, fmt):  # round a Python float to the format
    if fmt == "binary32":
        x = struct.unpack("<f", struct.pack("<f", x))[0]
    if math.isinf(x) or math.isnan(x):
        raise OverflowError("non-finite native result")
    return x


class Op:
    """One rounded operation, performed both ways and compared."""

    def __init__(self, fmt):
        self.fmt = fmt

    def _both(self, r, n):
        check(r == F(n), f"{self.fmt}: rational {r} != native {n!r}")
        return r

    def mul(self, a, b):
        return self._both(rnd(a * b, self.fmt), nat(float(a) * float(b), self.fmt))

    def add(self, a, b):
        return self._both(rnd(a + b, self.fmt), nat(float(a) + float(b), self.fmt))

    def sub(self, a, b):
        return self._both(rnd(a - b, self.fmt), nat(float(a) - float(b), self.fmt))

    def scale(self, a, e):  # scalbn(a, -e); 2^-e is itself representable here
        return self._both(rnd(a / p2(e), self.fmt), nat(float(a) * math.ldexp(1.0, -e), self.fmt))


def perm_sign(s):
    return -1 if sum(s[i] > s[j] for i in range(4) for j in range(i + 1, 4)) % 2 else 1


def det24(M):
    return sum(perm_sign(s) * M[0][s[0]] * M[1][s[1]] * M[2][s[2]] * M[3][s[3]]
               for s in permutations(range(4)))


def permanent(M):
    return sum(M[0][s[0]] * M[1][s[1]] * M[2][s[2]] * M[3][s[3]] for s in permutations(range(4)))


def eliminate(M):  # exact Gaussian elimination: (rank, determinant)
    A = [row[:] for row in M]
    rank, det = 0, F(1)
    for col in range(4):
        piv = next((r for r in range(rank, 4) if A[r][col] != 0), None)
        if piv is None:
            det = F(0)
            continue
        if piv != rank:
            A[rank], A[piv] = A[piv], A[rank]
            det = -det
        det *= A[rank][col]
        for r in range(rank + 1, 4):
            f = A[r][col] / A[rank][col]
            A[r] = [x - f * y for x, y in zip(A[r], A[rank])]
        rank += 1
    return rank, det


def exact_minors(B, i, j):
    return [B[i][a] * B[j][b] - B[j][a] * B[i][b] for a, b in PAIRS]


def run(m, fmt):
    op = Op(fmt)
    for row in m:
        for v in row:
            check(rnd(v, fmt) == v and F(nat(float(v), fmt)) == v, "input not representable")
    mu = max(abs(v) for row in m for v in row)
    check(mu != 0, "zero matrix")
    e = exponent(mu)
    B = [[op.scale(v, e) for v in row] for row in m]
    check(1 <= max(abs(v) for row in B for v in row) < 2, "scaled maximum outside [1,2)")

    def computed(i, j):
        return [op.sub(op.mul(B[i][a], B[j][b]), op.mul(B[j][a], B[i][b])) for a, b in PAIRS]

    sh, ch = computed(0, 1), computed(2, 3)
    t = [op.mul(sh[k], ch[5 - k]) for k in range(6)]
    q = [op.sub(t[0], t[1])]
    q.append(op.add(q[0], t[2]))
    q.append(op.add(q[1], t[3]))
    q.append(op.sub(q[2], t[4]))
    q.append(op.add(q[3], t[5]))  # q[4] = d
    s, c = exact_minors(B, 0, 1), exact_minors(B, 2, 3)
    D, Dm = det24(B), det24(m)
    for M, value in ((B, D), (m, Dm)):  # three independent exact determinants
        check(eliminate(M)[1] == value, "elimination disagrees with permutation expansion")
        sm, cm = exact_minors(M, 0, 1), exact_minors(M, 2, 3)
        check(sum(SIGN[k] * sm[k] * cm[5 - k] for k in range(6)) == value, "Laplace disagrees")
    P = sum(SIGN[k] * sh[k] * ch[5 - k] for k in range(6))
    return {"e": e, "B": B, "s": s, "c": c, "sh": sh, "ch": ch, "t": t, "q": q,
            "d": q[4], "P": P, "D": D, "Dm": Dm}


def check_bounds(o, fmt):
    p, emin, _ = FORMATS[fmt]
    u, eta = p2(-p), p2(emin - p)

    def gamma(n):
        return n * u / (1 - n * u)

    B, d = o["B"], o["d"]
    absB = [[abs(v) for v in row] for row in B]
    per = permanent(absB)
    Pk = [absB[0][a] * absB[1][b] + absB[1][a] * absB[0][b] for a, b in PAIRS]
    Qk = [absB[2][a] * absB[3][b] + absB[3][a] * absB[2][b] for a, b in PAIRS]
    check(sum(Pk[k] * Qk[5 - k] for k in range(6)) == per, "permanent split")
    weighted = sum(gamma(n) * Pk[k] * Qk[5 - k] for k, n in enumerate((10, 10, 9, 8, 7, 6)))
    err = abs(d - o["D"])
    check(abs(d - o["P"]) <= 1024 * u, "bound |d-P|")
    check(err <= 1792 * u + 384 * u * u, "uniform bound |d-D|")
    check(err <= weighted + 200 * eta, "weighted componentwise bound")
    check(err <= gamma(10) * per + 200 * eta, "gamma_10 componentwise bound")


def diag(v):
    return [[v[i] if i == j else F(0) for j in range(4)] for i in range(4)]


X9_ROWS = {
    "binary32": (14, (16384, 26995, 21327, 29321), (0, 18757, 19468, 28366)),
    "binary64": (28, (268435456, 442291847, 349421990, 480404705),
                 (0, 307324390, 318971138, 464763199)),
}


def examples(fmt):
    p, emin, _ = FORMATS[fmt]
    single = fmt == "binary32"
    t = p2(-30 if single else -60)
    g2 = p2(-40 if single else -80)
    g4 = p2(-100 if single else -200)
    alpha = p2(emin - p + 1)
    E = p2(30 if single else 60)
    x = p2(-50 if single else -359)
    y = p2(-50 if single else -358)
    O, I = F(0), F(1)
    w, n0, n1 = X9_ROWS[fmt]
    r0, r1 = [F(n, 2 ** w) for n in n0], [F(n, 2 ** w) for n in n1]

    def family(g):
        return [[I, I, O, -g], [O, O, I, t], [I, I, O, O], [O, I, I, I]]

    # name -> (matrix, classification, expected exact det m, expected exact det B, expected d)
    return {
        "X1": ([[I, I, O, O], [O, O, I, t], [I, I, O, O], [O, O, I, I]],
               "det B = 0, d != 0 (summation order)", O, O, -t),
        "X2": (family(g2), "wrong sign (summation order)", g2, g2, -t + g2),
        "X3": (family(t), "det B != 0, d = 0 (summation order)", t, t, O),
        "X4": (family(g4), "severe cancellation", g4, g4, -t),
        "X5": (diag([I, x, y, y]), "det B != 0, d = 0 (underflow)", x * y * y, x * y * y, O),
        "X6": (diag([I, x, y, 3 * y]), "subnormal product, inexact", 3 * x * y * y,
               3 * x * y * y, 2 * alpha),
        "X7": ([[F(3, 2) * E, F(9, 8) * E, O, O], [2 * alpha * E, F(3, 2) * alpha * E, O, O],
                [O, O, E, O], [O, O, O, E]],
               "det m = 0, det B != 0 (scaling)", O, F(3, 4) * alpha, alpha),
        "X8": (diag([p2(10), p2(-140), p2(10), p2(10)]) if single else
               diag([p2(60), p2(-1020), p2(60), p2(60)]),
               "det m != 0, det B = 0 (scaling)", p2(-110) if single else p2(-840), O, O),
        "X9": ([r0, r1, r0[:], r1[:]], "rank 2, d != 0", O, O, p2(-25) if single else -p2(-55)),
    }


def show(x):  # exact dyadic rational: odd integer times a power of two
    if x == 0:
        return "0"
    n, den, k = x.numerator, x.denominator, 0
    while n % 2 == 0:
        n //= 2
        k += 1
    k -= den.bit_length() - 1
    return str(n) if k == 0 else f"{n}p{k}"


def line(values):
    return " ".join(show(v) for v in values)


def x9_constant(B):
    """C with |det(B+Delta)| <= C*delta^2 for rank(B) <= 2 and delta = max|Delta| <= 1/16."""
    absB = [[abs(v) for v in row] for row in B]
    total = F(0)
    for k in (2, 3, 4):
        for S in combinations(range(4), k):
            M = [[F(1) if col in S else absB[r][col] for col in range(4)] for r in range(4)]
            total += permanent(M) * F(1, 16) ** (k - 2)
    return total


def main():
    trace = "--trace" in sys.argv[1:]
    check(float.fromhex("0x1p-1074") * 1.0 != 0.0, "subnormals are flushed")
    for fmt, (p, emin, _) in FORMATS.items():
        for name, (m, label, want_Dm, want_D, want_d) in examples(fmt).items():
            o = run(m, fmt)
            check_bounds(o, fmt)
            check(o["Dm"] == want_Dm, f"{fmt} {name} det m")
            check(o["D"] == want_D, f"{fmt} {name} det B")
            check(o["d"] == want_d, f"{fmt} {name} d = {show(o['d'])}")
            rank = eliminate(o["B"])[0]
            print(f"{fmt} {name} e={o['e']:<3} rank(B)={rank} detm={show(o['Dm'])} "
                  f"detB={show(o['D'])} P={show(o['P'])} d={show(o['d'])}  [{label}]")
            if trace:
                for r in range(4):
                    print("    m  ", line(m[r]), "   |   B", line(o["B"][r]))
                for key, title in (("s", "s exact"), ("c", "c exact"), ("sh", "s comp"),
                                   ("ch", "c comp"), ("t", "t0..t5"), ("q", "q0..q3,d")):
                    print(f"    {title:9}", line(o[key]))
            if name == "X9":
                B = o["B"]
                check(rank == 2, "X9 rank")
                C = x9_constant(B)
                check(C <= 600, "constant 600")
                u = 2.0 ** -p
                for const in (float(C), 600.0):
                    low = math.sqrt(float(abs(o["d"])) / const)
                    print(f"    C={const:.2f}: max|Delta| >= {low:.4e} = {low / u:.4g} u")
                # exact confirmation that the quoted figure is a valid lower bound
                quoted = F(118, 1) * p2(-p) if fmt == "binary32" else F(1936000) * p2(-p)
                check(600 * quoted ** 2 < abs(o["d"]), "quoted lower bound")

    # Supplementary evidence only: random matrices, including underflow-heavy ones.
    for fmt, (p, emin, _) in FORMATS.items():
        random.seed(11)
        deep = -70 if fmt == "binary32" else -530
        for trial in range(600):
            choices = (0, 0, -2, -30) if trial % 2 else (deep, deep - 4, deep // 2, -1)
            m = [[random.choice((-1, 1)) * random.randrange(2 ** (p - 1), 2 ** p)
                  * p2(random.choice(choices) - p + 1) for _ in range(4)] for _ in range(4)]
            m[random.randrange(4)][random.randrange(4)] = F(3, 2)
            check_bounds(run(m, fmt), fmt)
        print(f"{fmt}: 600 random matrices within all bounds (evidence, not proof)")
    print(f"ALL PASSED ({CHECKS} checks)")


if __name__ == "__main__":
    main()
