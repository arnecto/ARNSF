// SPDX-License-Identifier: Apache-2.0
//
// Procedure DEG and the triangle normal (TECHNICAL_SPECIFICATION §8.5.6.6, Lemma U).

#include <arnsf/geometry/triangle.hpp>

#include "scaling.hpp"

#include <arnsf/core/assert.hpp>

#include <cmath>
#include <limits>

namespace arnsf::geometry {
namespace {

/// The scaled cross product `Ĉs`, its norm `N̂` and whether DEG finds the triangle degenerate.
template <class T>
struct Deg {
    math::Vector3<T> cross{};
    T norm{};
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
    math::Vector3<T> e1 = detail::subtracted(b, a);
    math::Vector3<T> e2 = detail::subtracted(c, a);
    math::Vector3<T> e3 = detail::subtracted(c, b);
    if (!detail::allFinite(e1) || !detail::allFinite(e2) || !detail::allFinite(e3)) {
        a = detail::times(a, T(0.5));
        b = detail::times(b, T(0.5));
        c = detail::times(c, T(0.5));
        e1 = detail::subtracted(b, a);
        e2 = detail::subtracted(c, a);
        e3 = detail::subtracted(c, b);
    }
    // Reached only by non-finite input with expensive assertions disabled. Without this check a
    // NaN that `larger` drops reaches a norm, where negating ilogb(NaN) can overflow an int
    // (§8.5.6.0: unspecified result, never UB).
    if (!detail::allFinite(e1) || !detail::allFinite(e2) || !detail::allFinite(e3)) {
        return {};
    }

    // Step 2: one exponent for the three edges.
    const T m = detail::larger(detail::larger(detail::maxAbs(e1), detail::maxAbs(e2)), detail::maxAbs(e3));
    if (m == T{0}) {
        return {};
    }
    const int k = std::ilogb(m);
    e1 = detail::scaledBy(e1, -k);
    e2 = detail::scaledBy(e2, -k);
    e3 = detail::scaledBy(e3, -k);

    // Steps 3 and 4.
    Deg<T> result;
    result.cross = detail::crossProduct(e1, e2);
    result.norm = detail::scaledNorm(result.cross);
    const T longest = detail::larger(detail::larger(detail::dotProduct(e1, e1), detail::dotProduct(e2, e2)),
                                     detail::dotProduct(e3, e3));
    constexpr T kEps = std::numeric_limits<T>::epsilon();
    result.degenerate = result.norm <= (degeneracy + T{4} * kEps) * longest;
    return result;
}

}  // namespace

template <class T>
bool isDegenerate(const Triangle<T>& triangle, T degeneracy) {
    return evaluateDeg(triangle, degeneracy).degenerate;
}

template <class T>
std::optional<math::Vector3<T>> tryNormal(const Triangle<T>& triangle, T degeneracy) {
    const Deg<T> deg = evaluateDeg(triangle, degeneracy);
    if (deg.degenerate) {
        return std::nullopt;
    }
    return math::Vector3<T>{deg.cross.x / deg.norm, deg.cross.y / deg.norm, deg.cross.z / deg.norm};
}

template bool isDegenerate<float>(const Triangle<float>&, float);
template bool isDegenerate<double>(const Triangle<double>&, double);
template std::optional<math::Vector3<float>> tryNormal<float>(const Triangle<float>&, float);
template std::optional<math::Vector3<double>> tryNormal<double>(const Triangle<double>&, double);

}  // namespace arnsf::geometry
