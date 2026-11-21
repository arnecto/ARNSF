// SPDX-License-Identifier: Apache-2.0
// Fixture for the static checker self-test: every marked line is a violation.
#include <arnsf/math/vector3.hpp>  // include rule: core may not include math

#include <cstdlib>

int fixture(int v) {
    if (v < 0) {
        throw v;  // forbidden: throw
    }
    void* p = std::malloc(4);  // forbidden: malloc family
    std::free(p);              // forbidden: malloc family
    const char* text = "throw try catch .value() in a string literal is fine";
    static_cast<void>(text);
    // throw in a comment is fine
    return v;  // arnsf-check: allow throw — marker without a violation is harmless
}
