// SPDX-License-Identifier: Apache-2.0
// Matrix4::operator() asserts its precondition row < 4 && col < 4.

#include "termination_common.hpp"

#include <arnsf/math/matrix4.hpp>

#include <cstddef>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    const arnsf::math::Matrix4d m = arnsf::math::Matrix4d::identity();
    volatile std::size_t row = 4;
    const double value = m(row, 0);
    static_cast<void>(value);
    return arnsf_termination::notTerminated();
#endif
}
