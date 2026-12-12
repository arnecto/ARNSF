// SPDX-License-Identifier: Apache-2.0
//
// Configure-time probe for <arnsf/math/euler.hpp> (TECHNICAL_SPECIFICATION §8.4.5, §8.4.7).
// It is compiled, never linked or run, by try_compile in HeaderConfigChecks.cmake: once as a
// control with default compiler flags (try_compile does not apply ARNSF's per-target flags),
// and then with fast-math flags, where the header must fail to compile with its own #error.

#include <arnsf/math/euler.hpp>

#if defined(ARNSF_PROBE_LONG_DOUBLE)
using Scalar = long double;
#else
using Scalar = double;
#endif

Scalar arnsfEulerConfigProbe() {
    using namespace arnsf::math;
    const auto q = quaternionFromEuler(EulerOrder::IntrinsicXYZ, EulerAngles<Scalar>{});
    return eulerFromQuaternion(EulerOrder::ExtrinsicZYX, q).first;
}
