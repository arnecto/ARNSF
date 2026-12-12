// SPDX-License-Identifier: Apache-2.0
// inverse(m) for Matrix3 asserts a finite inverse (level 2).

#include "termination_common.hpp"

#include <arnsf/math/matrix3.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double h = 1e200;
    volatile double d = 1e-300;
    const double big = h;
    const auto m = arnsf::math::Matrix3d::fromColumns({big, big, big}, {d, 0.0, 0.0}, {big, 2.0 * big, 3.0 * big});
    const auto inv = arnsf::math::inverse(m);
    static_cast<void>(inv);
    return arnsf_termination::notTerminated();
#endif
}
