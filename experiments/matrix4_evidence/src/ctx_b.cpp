// SPDX-License-Identifier: Apache-2.0
// Identical expression to ctx_a.cpp. On MSVC the only difference is a fenv_access pragma pair
// earlier in the translation unit (switched on, then off again).
#include "ctx.hpp"
#if defined(_MSC_VER)
#pragma fenv_access(on)
#pragma fenv_access(off)
#endif
float ctx_b_expr(float a, float b, float c, float e, float d) {
    return (a * b + c * e) / d;
}
