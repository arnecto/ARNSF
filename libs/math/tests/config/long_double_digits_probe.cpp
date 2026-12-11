// SPDX-License-Identifier: Apache-2.0
// Compiles iff `long double` is an IEEE binary with 53 digits (as on MSVC).

#include <limits>

static_assert(std::numeric_limits<long double>::is_iec559 && std::numeric_limits<long double>::radix == 2 &&
              std::numeric_limits<long double>::digits == 53);

int arnsfLongDoubleDigitsProbe() {
    return 0;
}
