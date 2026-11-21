// SPDX-License-Identifier: Apache-2.0
// A failed ARNSF_ASSERT calls the custom handler, which returns; the library then aborts.

#include "termination_common.hpp"

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile bool condition = false;
    ARNSF_ASSERT(condition);
    return arnsf_termination::notTerminated();
#endif
}
