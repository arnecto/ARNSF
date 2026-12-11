# SPDX-License-Identifier: Apache-2.0
"""Symbolic trace of the frozen determinant: which rounding factors (1+delta) multiply
each exact monomial. A value is {monomial: set of rounding-operation names}."""
PAIRS = ((0, 1), (0, 2), (0, 3), (1, 2), (1, 3), (2, 3))


def leaf(r, c):
    return {((r, c),): frozenset()}


def mul(x, y, name):
    out = {}
    for mx, fx in x.items():
        for my, fy in y.items():
            key = tuple(sorted(mx + my))
            assert key not in out
            out[key] = fx | fy | {name}
    return out


def add(x, y, name):  # signs do not affect which factors apply
    assert not set(x) & set(y), "monomial would be merged"
    return {m: f | {name} for m, f in list(x.items()) + list(y.items())}


def minor(i, j, k, tag):
    a, b = PAIRS[k]
    p1 = mul(leaf(i, a), leaf(j, b), f"{tag}{k}.p1")
    p2 = mul(leaf(j, a), leaf(i, b), f"{tag}{k}.p2")
    return add(p1, p2, f"{tag}{k}.sub")


s = [minor(0, 1, k, "s") for k in range(6)]
c = [minor(2, 3, k, "c") for k in range(6)]
t = [mul(s[k], c[5 - k], f"t{k}") for k in range(6)]
q = add(t[0], t[1], "q0")
q = add(q, t[2], "q1")
q = add(q, t[3], "q2")
q = add(q, t[4], "q3")
d = add(q, t[5], "d")

assert len(d) == 24
for k in range(6):
    monos = list(t[k])
    per_path = sorted({len(d[m]) for m in monos})
    whole_term = len(set().union(*(d[m] for m in monos)))
    print(f"t{k}: monomials={len(monos)} factors per monomial={per_path} "
          f"distinct roundings touching the term={whole_term}")
example = next(iter(t[0]))
print("example monomial", example, "->", sorted(d[example]))
