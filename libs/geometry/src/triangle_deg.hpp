// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Procedure DEG (TECHNICAL_SPECIFICATION §8.5.6.6), shared by the triangle queries and the
/// triangle intersections. Private to `arnsf_geometry`; internal linkage as in scaling.hpp.

#include <arnsf/geometry/triangle.hpp>

#include "scaling.hpp"

#include <arnsf/core/assert.hpp>

#include <cmath>
#include <limits>

namespace arnsf::geometry::detail {
namespace {

/// The values of DEG: the edges `b − a`, `c − a`, `c − b` scaled with the exponent `k`, their cross
/// product `Ĉs`, its norm `N̂`, `L̂s²` (the largest squared scaled edge) and whether the triangle is degenerate. `halved`
/// tells that the vertices were halved in step 1. The edges, `cross`, `norm` and `k` are zero in the zero branch.
template <class T>
struct Deg {
    math::Vector3<T> e1{};
    math::Vector3<T> e2{};
    math::Vector3<T> e3{};
    math::Vector3<T> cross{};
    T norm{};
    T longestSquared{};
    int k = 0;
    bool halved = false;
    bool degenerate = true;
};

template <class T>
[[nodiscard]] Deg<T> evaluateDeg(const Triangle<T>& triangle, T degeneracy) {
    ARNSF_ASSERT_EXPENSIVE(isValid(triangle));
    ARNSF_ASSERT(degeneracy >= T{0} && degeneracy <= T{1});

    // Step 1: edges; halved vertices if a difference overflows.
    math::Vector3<T> a = triangle.a;
    math::Vector3<T> b = triangle.b;
    math::Vector3<T> c = triangle.c;
    math::Vector3<T> e1 = subtracted(b, a);
    math::Vector3<T> e2 = subtracted(c, a);
    math::Vector3<T> e3 = subtracted(c, b);
    Deg<T> result;
    if (!allFinite(e1) || !allFinite(e2) || !allFinite(e3)) {
        result.halved = true;
        a = times(a, T(0.5));
        b = times(b, T(0.5));
        c = times(c, T(0.5));
        e1 = subtracted(b, a);
        e2 = subtracted(c, a);
        e3 = subtracted(c, b);
    }
    // Reached only by non-finite input with expensive assertions disabled. Without this check a
    // NaN that `larger` drops reaches a norm, where negating ilogb(NaN) can overflow an int
    // (§8.5.6.0: unspecified result, never UB).
    if (!allFinite(e1) || !allFinite(e2) || !allFinite(e3)) {
        return result;
    }

    // Step 2: one exponent for the three edges.
    const T m = larger(larger(maxAbs(e1), maxAbs(e2)), maxAbs(e3));
    if (m == T{0}) {
        return result;
    }
    const int k = std::ilogb(m);
    e1 = scaledBy(e1, -k);
    e2 = scaledBy(e2, -k);
    e3 = scaledBy(e3, -k);

    // Steps 3 and 4.
    result.e1 = e1;
    result.e2 = e2;
    result.e3 = e3;
    result.k = k;
    result.cross = crossProduct(e1, e2);
    result.norm = scaledNorm(result.cross);
    const T longest = larger(larger(dotProduct(e1, e1), dotProduct(e2, e2)), dotProduct(e3, e3));
    result.longestSquared = longest;
    constexpr T kEps = std::numeric_limits<T>::epsilon();
    result.degenerate = result.norm <= (degeneracy + T{4} * kEps) * longest;
    return result;
}

}  // namespace
}  // namespace arnsf::geometry::detail
