// SPDX-License-Identifier: Apache-2.0
#pragma once

// A matrix that tells whether a*b - c*d was fused inside <arnsf/math/matrix4.hpp>
// (TECHNICAL_SPECIFICATION §8.4.7, contraction effective and off).

#include <arnsf/math/matrix4.hpp>

#include <limits>

namespace arnsf_test {

/// Rows 0 and 1 are identical, `(1 + ε, 1 − ε, 0, 0)`, so the matrix is exactly singular. The
/// minor `s0 = a00·a11 − a10·a01` subtracts two equal products that both round to 1: it is 0
/// without contraction and `∓ε²` when either product is fused. Each element of the two rows is
/// read separately through `volatile`: if the compiler can see that the rows are equal it
/// merges the two products into one, `x − x`, and there is nothing left to fuse.
template <class T>
[[nodiscard]] arnsf::math::Matrix4<T> fusionMatrix() {
    const T eps = std::numeric_limits<T>::epsilon();
    volatile T stored[4] = {T{1} + eps, T{1} - eps, T{1} + eps, T{1} - eps};
    const T a00 = stored[0];
    const T a01 = stored[1];
    const T a10 = stored[2];
    const T a11 = stored[3];
    return arnsf::math::Matrix4<T>::fromRows({a00, a01, T{0}, T{0}}, {a10, a11, T{0}, T{0}}, {T{0}, T{0}, T{1}, T{0}},
                                             {T{0}, T{0}, T{0}, T{1}});
}

}  // namespace arnsf_test
