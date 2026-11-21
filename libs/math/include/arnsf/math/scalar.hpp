// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Scalar utilities used by the math types (TECHNICAL_SPECIFICATION §8.4).
/// There is no global epsilon (ADR-010): tolerances are explicit parameters, and
/// the only built-in defaults are the relative quantities defined here.

#include <arnsf/core/config.hpp>

#include <algorithm>
#include <cmath>
#include <concepts>
#include <limits>

namespace arnsf::math {

/// `v * v`.
template <std::floating_point T>
[[nodiscard]] constexpr T square(T v) noexcept {
    return v * v;
}

/// True if `v` is neither NaN nor infinite.
template <std::floating_point T>
[[nodiscard]] bool isFinite(T v) noexcept {
    return std::isfinite(v);
}

/// `|a − b| ≤ max(absTol, relTol · max(|a|, |b|))`, or `a == b` (so equal
/// infinities compare equal). NaN never compares equal.
template <std::floating_point T>
[[nodiscard]] bool approxEqual(T a, T b, T absTol, T relTol) noexcept {
    if (a == b) {
        return true;
    }
    const T scale = std::max(std::abs(a), std::abs(b));
    return std::abs(a - b) <= std::max(absTol, relTol * scale);
}

/// `√ε` of `T` (≈ 1.49e-8 for double, ≈ 3.45e-4 for float). Default tolerance of
/// `isUnit` and threshold of the `slerp` small-angle fallback.
template <std::floating_point T>
[[nodiscard]] T sqrtEpsilon() noexcept {
    return std::sqrt(std::numeric_limits<T>::epsilon());
}

/// `1/√ε` of `T` (≈ 6.7e7 for double, ≈ 2.9e3 for float). Default condition-number
/// limit of `tryInverse` (TECHNICAL_SPECIFICATION §8.4).
template <std::floating_point T>
[[nodiscard]] T defaultMaxCondition() noexcept {
    return T{1} / sqrtEpsilon<T>();
}

}  // namespace arnsf::math
