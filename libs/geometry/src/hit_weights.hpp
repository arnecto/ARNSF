// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// The weights of a `TriangleHit` from the three edge values of step T6 (TECHNICAL_SPECIFICATION
/// §8.5.6.8, Lemma W). Private to `arnsf_geometry` and its tests.

#include <arnsf/geometry/triangle.hpp>

#include <cmath>

namespace arnsf::geometry::detail {
namespace {

/// `ab`, `bc`, `ca` are the values of those edges, all with the same scale factor. The weight of
/// the vertex opposite an edge is the absolute edge value divided by the sum `(w₁ + w₂) + w₃`; if
/// the sum is zero, every weight is `fl(1/3)`.
template <class T>
[[nodiscard]] Barycentric<T> hitWeights(T ab, T bc, T ca) noexcept {
    const T first = std::abs(ab);
    const T second = std::abs(bc);
    const T third = std::abs(ca);
    const T sum = (first + second) + third;
    if (!(sum > T{0})) {
        const T equal = T{1} / T{3};
        return {equal, equal, equal};
    }
    return {second / sum, third / sum, first / sum};
}

}  // namespace
}  // namespace arnsf::geometry::detail
