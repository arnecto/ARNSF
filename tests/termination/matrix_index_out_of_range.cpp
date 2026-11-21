// SPDX-License-Identifier: Apache-2.0
// Matrix3::operator() asserts its precondition row < 3 && col < 3.

#include "termination_common.hpp"

#include <arnsf/math/matrix3.hpp>

#include <cstddef>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    const arnsf::math::Matrix3d m = arnsf::math::Matrix3d::identity();
    volatile std::size_t row = 3;
    const double value = m(row, 0);
    static_cast<void>(value);
    return arnsf_termination::notTerminated();
#endif
}
