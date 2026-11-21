// SPDX-License-Identifier: Apache-2.0
// A failed ARNSF_ASSERT with the default handler writes its line to stderr and aborts.

#include "termination_common.hpp"

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(false);
    volatile int value = 1;
    ARNSF_ASSERT(value == 2);
    return arnsf_termination::notTerminated();
#endif
}
