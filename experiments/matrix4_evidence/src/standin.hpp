// SPDX-License-Identifier: Apache-2.0
// EXPERIMENTAL (not production). Stand-in producers for the stored B and N, used only to give
// the single-stored-N/B experiment a producer whose evaluation the compiler could contract,
// repeat or rematerialize. They are NOT an inverse algorithm: N(i) = (a*b + c*e)/d is a
// stand-in for "adjugate numerator / determinant", B(i) = scalbn(m(i), -e) is step 5.
#pragma once
#include <cmath>

namespace cert {

template <class T>
struct ProbeIn {
    T a[16], b[16], c[16], e2[16];  // numerator terms of the stand-in N
    T d;                            // divisor of the stand-in N
    T m[16];                        // stand-in input matrix
    int e;                          // exponent
};

template <class T>
struct StandInB {
    const ProbeIn<T>* in;
    T operator()(int i) const { return std::scalbn(in->m[i], -in->e); }
};
template <class T>
struct StandInN {
    const ProbeIn<T>* in;
    T operator()(int i) const { return (in->a[i] * in->b[i] + in->c[i] * in->e2[i]) / in->d; }
};

}  // namespace cert
