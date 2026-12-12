// SPDX-License-Identifier: Apache-2.0
//
// Configure-time probe for <arnsf/math/matrix4.hpp> (TECHNICAL_SPECIFICATION §8.4.4, §8.4.7).
// It is compiled, never linked or run, by try_compile in HeaderConfigChecks.cmake: once as a
// control with default compiler flags (try_compile does not apply ARNSF's per-target flags),
// and then with fast-math flags, where the header must fail to compile with its own #error.

#include <arnsf/math/matrix4.hpp>

#if defined(ARNSF_PROBE_LONG_DOUBLE)
using Scalar = long double;
#else
using Scalar = double;
#endif

Scalar arnsfMatrix4ConfigProbe() {
    using namespace arnsf::math;
    const auto m = Matrix4<Scalar>::fromTranslation(Vector3<Scalar>{Scalar{1}, Scalar{2}, Scalar{3}});
    const auto inverted = tryInverse(m);
    const auto affine = tryAffineInverse(m);
    return determinant(inverted.value_or(inverse(m))) + determinant(affine.value_or(m));
}
