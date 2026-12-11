# SPDX-License-Identifier: Apache-2.0
"""Checks made for the consolidation report: adjugate formulas, X9 coefficient by a
second method, and the equal-entry comparison."""
from fractions import Fraction as F
from itertools import permutations
import random

# adj(i,j) as written in the report: three (sign, row, col, minor-name) terms, in order.
TABLE = """
00 +11c5 -12c4 +13c3
01 -01c5 +02c4 -03c3
02 +31s5 -32s4 +33s3
03 -21s5 +22s4 -23s3
10 -10c5 +12c2 -13c1
11 +00c5 -02c2 +03c1
12 -30s5 +32s2 -33s1
13 +20s5 -22s2 +23s1
20 +10c4 -11c2 +13c0
21 -00c4 +01c2 -03c0
22 +30s4 -31s2 +33s0
23 -20s4 +21s2 -23s0
30 -10c3 +11c1 -12c0
31 +00c3 -01c1 +02c0
32 -30s3 +31s1 -32s0
33 +20s3 -21s1 +22s0
"""
PAIRS = ((0, 1), (0, 2), (0, 3), (1, 2), (1, 3), (2, 3))


def det(M):
    total = 0
    for p in permutations(range(4)):
        v = -1 if sum(p[i] > p[j] for i in range(4) for j in range(i + 1, 4)) % 2 else 1
        for r in range(4):
            v *= M[r][p[r]]
        total += v
    return total


random.seed(5)
for _ in range(500):
    A = [[random.randint(-10**6, 10**6) for _ in range(4)] for _ in range(4)]
    mn = {f"s{k}": A[0][a] * A[1][b] - A[1][a] * A[0][b] for k, (a, b) in enumerate(PAIRS)}
    mn |= {f"c{k}": A[2][a] * A[3][b] - A[3][a] * A[2][b] for k, (a, b) in enumerate(PAIRS)}
    adj = [[0] * 4 for _ in range(4)]
    for row in TABLE.split("\n"):
        if row:
            ij, *terms = row.split()
            adj[int(ij[0])][int(ij[1])] = sum(
                int(t[0] + "1") * A[int(t[1])][int(t[2])] * mn[t[3:]] for t in terms)
    d = det(A)
    for i in range(4):
        for j in range(4):
            assert sum(adj[i][k] * A[k][j] for k in range(4)) == (d if i == j else 0)
print("adjugate table: adj*A = det*I on 500 random integer matrices")

# X9 coefficient: expand per(|B| + x*J) as a polynomial in x.
for name, w, r0, r1 in (
        ("binary32", 14, (16384, 26995, 21327, 29321), (0, 18757, 19468, 28366)),
        ("binary64", 28, (268435456, 442291847, 349421990, 480404705),
         (0, 307324390, 318971138, 464763199))):
    B = [[F(v, 2**w) for v in r] for r in (r0, r1, r0, r1)]
    assert all(0 <= v < 2 for r in B for v in r)
    total = [F(0)] * 5
    for p in permutations(range(4)):
        poly = [F(1)]
        for r in range(4):
            b = abs(B[r][p[r]])
            poly = [(poly[k] * b if k < len(poly) else 0) + (poly[k - 1] if k else 0)
                    for k in range(len(poly) + 1)]
        total = [x + y for x, y in zip(total, poly)]
    C = total[2] + total[3] / 16 + total[4] / 256
    prec = 24 if w == 14 else 53
    d = F(1, 2**25) if w == 14 else F(1, 2**55)
    low = float(d / C) ** 0.5
    print(f"{name}: C = {float(C):.6f}  sqrt(|d|/C) = {low:.6e} = {low * 2**prec:.6g} u")

for a in (1.5, 1.7, 1.75):
    per, weighted = 24 * a**4, 4 * a**4 * (10 + 10 + 9 + 8 + 7 + 6)
    print(f"a={a}: per={per:.4f} gamma10*per={10 * per:.1f}u weighted={weighted:.1f}u")
print("equal-entry weighted crossover a =", (1792 / 200) ** 0.25, " per range:", 1792 / 10, 1792 / 6)
