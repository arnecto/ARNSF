// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Half-line `{origin + t·direction : t ≥ 0}`; the origin belongs to it (TECHNICAL_SPECIFICATION §8.5.4,
/// §8.5.5.6).
///
/// A `Ray` has a finite origin and a unit direction by construction: values are created only
/// by the default constructor and the factories, which normalize explicitly.

#include <arnsf/core/assert.hpp>
#include <arnsf/geometry/detail/direction.hpp>
#include <arnsf/geometry/detail/rigid.hpp>
#include <arnsf/geometry/detail/scalar.hpp>
#include <arnsf/geometry/point_on_line.hpp>
#include <arnsf/math/quaternion.hpp>
#include <arnsf/math/transform.hpp>
#include <arnsf/math/vector3.hpp>

#include <optional>
#include <type_traits>

namespace arnsf::geometry {

template <class T>
class Ray {
    static_assert(detail::kSupportedScalar<T>, "arnsf::geometry supports float and double only");

public:
    /// The ray through the frame origin along +X.
    constexpr Ray() noexcept = default;

    /// `nullopt` if `origin` is non-finite or `direction` is zero or non-finite.
    [[nodiscard]] static std::optional<Ray> tryNormalizing(const math::Vector3<T>& origin,
                                                           const math::Vector3<T>& direction) noexcept {
        if (!math::isFinite(origin)) {
            return std::nullopt;
        }
        const std::optional<math::Vector3<T>> unit = math::tryNormalize(direction);
        if (!unit) {
            return std::nullopt;
        }
        return Ray{origin, *unit};
    }

    /// As above, and also `nullopt` if `length(direction) < minLength` (absolute, not validated).
    [[nodiscard]] static std::optional<Ray> tryNormalizing(const math::Vector3<T>& origin,
                                                           const math::Vector3<T>& direction, T minLength) noexcept {
        if (!math::isFinite(origin)) {
            return std::nullopt;
        }
        const std::optional<math::Vector3<T>> unit = math::tryNormalize(direction, minLength);
        if (!unit) {
            return std::nullopt;
        }
        return Ray{origin, *unit};
    }

    /// The ray from `origin` through `through`. `nullopt` if `origin == through` or an input is non-finite.
    [[nodiscard]] static std::optional<Ray> tryFromPoints(const math::Vector3<T>& origin,
                                                          const math::Vector3<T>& through) noexcept {
        const std::optional<math::Vector3<T>> unit = detail::tryDirectionBetween(origin, through);
        if (!unit) {
            return std::nullopt;
        }
        return Ray{origin, *unit};
    }

    [[nodiscard]] constexpr math::Vector3<T> origin() const noexcept { return m_origin; }
    [[nodiscard]] constexpr math::Vector3<T> direction() const noexcept { return m_direction; }

    /// Exact member-wise IEEE equality, not geometric equivalence.
    [[nodiscard]] friend constexpr bool operator==(const Ray&, const Ray&) noexcept = default;

private:
    constexpr Ray(const math::Vector3<T>& origin, const math::Vector3<T>& direction) noexcept
        : m_origin(origin), m_direction(direction) {}

    math::Vector3<T> m_origin{};
    math::Vector3<T> m_direction{math::Vector3<T>::unitX()};
};

using Rayf = Ray<float>;
using Rayd = Ray<double>;

static_assert(!std::is_aggregate_v<Rayd>);
static_assert(std::is_trivially_copyable_v<Rayd> && std::is_standard_layout_v<Rayd>);

/// Always `true`: a `Ray` is valid by construction.
template <class T>
[[nodiscard]] constexpr bool isValid(const Ray<T>& /*ray*/) noexcept {
    return true;
}

/// The ray `inB` expressed in frame A (§8.5.5.6). The rotation is renormalized and the
/// direction is normalized again, so the identity need not return a bitwise equal ray.
/// Numerical accuracy: UNVERIFIED.
///
/// Preconditions (asserted): finite translation and `isUnit` rotation; origin and translation
/// components at most `B_T = 2^(emax − p)` in magnitude. With assertions disabled, a violation
/// that makes the result invalid returns the default ray.
template <class T>
[[nodiscard]] Ray<T> transformed(const math::Transform<T>& t_ab, const Ray<T>& inB) {
    ARNSF_ASSERT(detail::isValidTransform(t_ab));
    ARNSF_ASSERT(detail::isWithinMagnitude(t_ab.translation));
    ARNSF_ASSERT(detail::isWithinMagnitude(inB.origin()));
    const math::Quaternion<T> qHat = math::normalize(t_ab.rotation);
    const std::optional<Ray<T>> result = Ray<T>::tryNormalizing(
        detail::transformedPoint(qHat, t_ab.translation, inB.origin()), math::rotate(qHat, inB.direction()));
    return result ? *result : Ray<T>{};
}

/// The closest point of the ray to `p`: the projection of `p` with `t` clamped to `t ≥ 0`
/// (§8.5.5.1). Numerical accuracy and representable range: UNVERIFIED; intermediate overflow or
/// underflow can make the result non-finite or wrong.
///
/// Precondition (expensive assert): `p` is finite. With assertions disabled, the result of a
/// violation is unspecified.
template <class T>
[[nodiscard]] PointOnLine<T> closestPoint(const Ray<T>& ray, const math::Vector3<T>& p) {
    ARNSF_ASSERT_EXPENSIVE(math::isFinite(p));
    const T projection = math::dot(p - ray.origin(), ray.direction());
    // Written so that a NaN projection (after overflow) is not turned into the origin.
    const T t = projection <= T{0} ? T{0} : projection;
    return {ray.origin() + ray.direction() * t, t};
}

/// `‖p − closestPoint(ray, p).point‖` (§8.5.5.2). Accuracy and range UNVERIFIED; precondition
/// as `closestPoint`.
template <class T>
[[nodiscard]] T distance(const Ray<T>& ray, const math::Vector3<T>& p) {
    return math::length(p - closestPoint(ray, p).point);
}

}  // namespace arnsf::geometry
