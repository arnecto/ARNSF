// SPDX-License-Identifier: Apache-2.0
// inverse(m) uses the default limit of tryInverse: no less restrictive path (ADR-037).

#include "termination_common.hpp"

#include <arnsf/math/matrix4.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double last = 0x1p-27;  // kappa 2^27: above 1/sqrt(eps) = 2^26, below the guard
    auto m = arnsf::math::Matrix4d::identity();
    m(3, 3) = last;
    const auto inv = arnsf::math::inverse(m);
    static_cast<void>(inv);
    return arnsf_termination::notTerminated();
#endif
}
