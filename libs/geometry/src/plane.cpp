// SPDX-License-Identifier: Apache-2.0
//
// Plane factories, the factor k̂ and the plane point queries (TECHNICAL_SPECIFICATION §8.5.4,
// §8.5.6.5).

#include <arnsf/geometry/plane.hpp>

#include "plane_access.hpp"
#include "scaling.hpp"

#include <arnsf/core/assert.hpp>

#include <cmath>
#include <limits>

namespace arnsf::geometry {
namespace {

/// The `isUnit` rule of §8.4 for vectors: `|‖v‖² − 1| ≤ √ε` (false for NaN and infinities).
template <class T>
[[nodiscard]] bool isUnitVector(const math::Vector3<T>& v) noexcept {
    return std::abs(detail::dotProduct(v, v) - T{1}) <= std::sqrt(std::numeric_limits<T>::epsilon());
}

/// The point `p` and the plane offset scaled together by `2^−e` (S5: group {x, dist}).
template <class T>
struct PointGroup {
    math::Vector3<T> point{};
    T signedDistance{};  // ŝd_s
    int exponent = 0;
};

template <class T>
[[nodiscard]] PointGroup<T> evaluate(const Plane<T>& plane, const math::Vector3<T>& p) {
    ARNSF_ASSERT_EXPENSIVE(detail::allFinite(p));
    const T dist = plane.distance();
    const T m = detail::larger(detail::maxAbs(p), std::abs(dist));
    if (m == T{0}) {
        return {p, T{0}, 0};  // Zero branch: signed distance 0, closest point p.
    }
    if (!std::isfinite(m)) {  // Only with assertions disabled: ilogb must not see it.
        return {p, std::numeric_limits<T>::quiet_NaN(), 0};
    }
    const int e = std::ilogb(m);
    const math::Vector3<T> scaled = detail::scaledBy(p, -e);
    const T scaledDist = std::scalbn(dist, -e);
    const T sd = (detail::dotProduct(plane.normal(), scaled) - scaledDist) * detail::PlaneAccess::factor(plane);
    return {scaled, sd, e};
}

}  // namespace

template <class T>
Plane<T> Plane<T>::make(const math::Vector3<T>& normal, T distance) noexcept {
    return Plane{normal, distance, T{1} / std::sqrt(detail::dotProduct(normal, normal))};
}

template <class T>
std::optional<Plane<T>> Plane<T>::tryFromNormalDistance(const math::Vector3<T>& normal, T distance) noexcept {
    if (!isUnitVector(normal) || !std::isfinite(distance)) {
        return std::nullopt;
    }
    return make(normal, distance);
}

template <class T>
std::optional<Plane<T>> Plane<T>::tryFromPointNormal(const math::Vector3<T>& point,
                                                     const math::Vector3<T>& normal) noexcept {
    if (!detail::allFinite(point) || !isUnitVector(normal)) {
        return std::nullopt;
    }
    return tryFromNormalDistance(normal, detail::dotProduct(normal, point));
}

template <class T>
std::optional<Plane<T>> Plane<T>::tryNormalizingFromPointNormal(const math::Vector3<T>& point,
                                                                const math::Vector3<T>& normal) noexcept {
    const std::optional<math::Vector3<T>> unit = math::tryNormalize(normal);
    if (!unit) {
        return std::nullopt;
    }
    return tryFromPointNormal(point, *unit);
}

template <class T>
std::optional<Plane<T>> Plane<T>::tryNormalizingFromPointNormal(const math::Vector3<T>& point,
                                                                const math::Vector3<T>& normal, T minLength) noexcept {
    const std::optional<math::Vector3<T>> unit = math::tryNormalize(normal, minLength);
    if (!unit) {
        return std::nullopt;
    }
    return tryFromPointNormal(point, *unit);
}

template <class T>
std::optional<Plane<T>> Plane<T>::tryFromPoints(const math::Vector3<T>& a, const math::Vector3<T>& b,
                                                const math::Vector3<T>& c, T degeneracy) {
    ARNSF_ASSERT(degeneracy >= T{0} && degeneracy <= T{1});
    if (!detail::allFinite(a) || !detail::allFinite(b) || !detail::allFinite(c)) {
        return std::nullopt;
    }
    const std::optional<math::Vector3<T>> normal = tryNormal(Triangle<T>{a, b, c}, degeneracy);
    if (!normal) {
        return std::nullopt;
    }
    const T distance = detail::dotProduct(*normal, a);
    if (!std::isfinite(distance)) {
        return std::nullopt;
    }
    return make(*normal, distance);  // tryNormal returns an isUnit vector (§8.5.6.6).
}

template <class T>
std::optional<Plane<T>> Plane<T>::tryFromPoints(const math::Vector3<T>& a, const math::Vector3<T>& b,
                                                const math::Vector3<T>& c) noexcept {
    return tryFromPoints(a, b, c, T{0});
}

template <class T>
T signedDistance(const Plane<T>& plane, const math::Vector3<T>& p) {
    const PointGroup<T> group = evaluate(plane, p);
    return std::scalbn(group.signedDistance, group.exponent);
}

template <class T>
T distance(const Plane<T>& plane, const math::Vector3<T>& p) {
    return std::abs(signedDistance(plane, p));
}

template <class T>
math::Vector3<T> closestPoint(const Plane<T>& plane, const math::Vector3<T>& p) {
    const PointGroup<T> group = evaluate(plane, p);
    const math::Vector3<T> nk = detail::times(plane.normal(), detail::PlaneAccess::factor(plane));
    const math::Vector3<T> q = detail::subtracted(group.point, detail::times(nk, group.signedDistance));
    return detail::scaledBy(q, group.exponent);
}

template class Plane<float>;
template class Plane<double>;
template float signedDistance<float>(const Plane<float>&, const math::Vector3<float>&);
template double signedDistance<double>(const Plane<double>&, const math::Vector3<double>&);
template float distance<float>(const Plane<float>&, const math::Vector3<float>&);
template double distance<double>(const Plane<double>&, const math::Vector3<double>&);
template math::Vector3<float> closestPoint<float>(const Plane<float>&, const math::Vector3<float>&);
template math::Vector3<double> closestPoint<double>(const Plane<double>&, const math::Vector3<double>&);

}  // namespace arnsf::geometry
