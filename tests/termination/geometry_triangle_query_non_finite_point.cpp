// SPDX-License-Identifier: Apache-2.0
// A compiled triangle query asserts a finite point (TECHNICAL_SPECIFICATION §8.5.5).

#include "termination_common.hpp"

#include <arnsf/geometry/triangle.hpp>

#include <limits>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double bad = std::numeric_limits<double>::quiet_NaN();
    const auto result =
        arnsf::geometry::closestPoint(arnsf::geometry::Triangled{}, arnsf::math::Vector3d{bad, 0.0, 0.0});
    static_cast<void>(result);
    return arnsf_termination::notTerminated();
#endif
}
