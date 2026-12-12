// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Floating-point model guards of the geometry module (TECHNICAL_SPECIFICATION §8.5.6.1).
///
/// Every public geometry header includes this file directly or indirectly. It checks exactly:
/// the macros `__FAST_MATH__`, a nonzero `__FINITE_MATH_ONLY__` and `_M_FP_FAST`; `is_iec559`
/// of `float` and `double`; and `FLT_EVAL_METHOD == 0` (TECHNICAL_SPECIFICATION §8.5.6.1).
///
/// Passing these checks does not establish FA1 and FA2. Not detected, for example: partial
/// fast-math settings that define none of these macros (`-fassociative-math`,
/// `-funsafe-math-optimizations`, `-ffast-math -fno-finite-math-only`, Clang
/// `-fno-honor-nans`), flush-to-zero modes and the rounding mode.

#include <arnsf/core/config.hpp>

#include <cfloat>
#include <limits>

#if defined(__FAST_MATH__) || defined(_M_FP_FAST) || (defined(__FINITE_MATH_ONLY__) && (__FINITE_MATH_ONLY__ != 0))
#error "arnsf/geometry/fp_model.hpp requires IEEE arithmetic: fast-math and finite-math-only are not supported"
#endif

static_assert(std::numeric_limits<float>::is_iec559 && std::numeric_limits<double>::is_iec559,
              "arnsf/geometry/fp_model.hpp requires IEEE-754 (is_iec559) float and double");
static_assert(FLT_EVAL_METHOD == 0, "arnsf/geometry/fp_model.hpp requires FLT_EVAL_METHOD == 0");

namespace arnsf::geometry::detail {
/// `FLT_EVAL_METHOD` as compiled into `arnsf_geometry` (used by build tests).
[[nodiscard]] int compiledFltEvalMethod() noexcept;
}  // namespace arnsf::geometry::detail
