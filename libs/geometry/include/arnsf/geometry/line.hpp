// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Infinite line `{origin + t·direction : t ∈ ℝ}` (TECHNICAL_SPECIFICATION §8.5.4, §8.5.5.6).
///
/// A `Line` has a finite origin and a unit direction by construction: values are created only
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
class Line {
    static_assert(detail::kSupportedScalar<T>, "arnsf::geometry supports float and double only");

public:
    /// The line through the frame origin along +X.
    constexpr Line() noexcept = default;

    /// `nullopt` if `origin` is non-finite or `direction` is zero or non-finite.
    [[nodiscard]] static std::optional<Line> tryNormalizing(const math::Vector3<T>& origin,
                                                            const math::Vector3<T>& direction) noexcept {
        if (!math::isFinite(origin)) {
            return std::nullopt;
        }
        const std::optional<math::Vector3<T>> unit = math::tryNormalize(direction);
        if (!unit) {
            return std::nullopt;
        }
        return Line{origin, *unit};
    }

    /// As above, and also `nullopt` if `length(direction) < minLength` (absolute, not validated).
    [[nodiscard]] static std::optional<Line> tryNormalizing(const math::Vector3<T>& origin,
                                                            const math::Vector3<T>& direction, T minLength) noexcept {
        if (!math::isFinite(origin)) {
            return std::nullopt;
        }
        const std::optional<math::Vector3<T>> unit = math::tryNormalize(direction, minLength);
        if (!unit) {
            return std::nullopt;
        }
        return Line{origin, *unit};
    }

    /// The line through `a` and `b`, with origin `a`. `nullopt` if `a == b` or an input is non-finite.
    [[nodiscard]] static std::optional<Line> tryFromPoints(const math::Vector3<T>& a,
                                                           const math::Vector3<T>& b) noexcept {
        const std::optional<math::Vector3<T>> unit = detail::tryDirectionBetween(a, b);
        if (!unit) {
            return std::nullopt;
        }
        return Line{a, *unit};
    }

    [[nodiscard]] constexpr math::Vector3<T> origin() const noexcept { return m_origin; }
    [[nodiscard]] constexpr math::Vector3<T> direction() const noexcept { return m_direction; }

    /// Exact member-wise IEEE equality, not geometric equivalence.
    [[nodiscard]] friend constexpr bool operator==(const Line&, const Line&) noexcept = default;

private:
    constexpr Line(const math::Vector3<T>& origin, const math::Vector3<T>& direction) noexcept
        : m_origin(origin), m_direction(direction) {}

    math::Vector3<T> m_origin{};
    math::Vector3<T> m_direction{math::Vector3<T>::unitX()};
};

using Linef = Line<float>;
using Lined = Line<double>;

static_assert(!std::is_aggregate_v<Lined>);
static_assert(std::is_trivially_copyable_v<Lined> && std::is_standard_layout_v<Lined>);

/// Always `true`: a `Line` is valid by construction.
template <class T>
[[nodiscard]] constexpr bool isValid(const Line<T>& /*line*/) noexcept {
    return true;
}

/// The line `inB` expressed in frame A (§8.5.5.6). The rotation is renormalized and the
/// direction is normalized again, so the identity need not return a bitwise equal line.
/// Numerical accuracy: UNVERIFIED.
///
/// Preconditions (asserted): finite translation and `isUnit` rotation; origin and translation
/// components at most `B_T = 2^(emax − p)` in magnitude. With assertions disabled, a violation
/// that makes the result invalid returns the default line.
template <class T>
[[nodiscard]] Line<T> transformed(const math::Transform<T>& t_ab, const Line<T>& inB) {
    ARNSF_ASSERT(detail::isValidTransform(t_ab));
    ARNSF_ASSERT(detail::isWithinMagnitude(t_ab.translation));
    ARNSF_ASSERT(detail::isWithinMagnitude(inB.origin()));
    const math::Quaternion<T> qHat = math::normalize(t_ab.rotation);
    const std::optional<Line<T>> result = Line<T>::tryNormalizing(
        detail::transformedPoint(qHat, t_ab.translation, inB.origin()), math::rotate(qHat, inB.direction()));
    return result ? *result : Line<T>{};
}

/// The orthogonal projection of `p` onto the line, with `t = dot(p − origin, direction)`
/// (§8.5.5.1). Numerical accuracy and representable range: UNVERIFIED; intermediate overflow or
/// underflow can make the result non-finite or wrong.
///
/// Precondition (expensive assert): `p` is finite. With assertions disabled, the result of a
/// violation is unspecified.
template <class T>
[[nodiscard]] PointOnLine<T> closestPoint(const Line<T>& line, const math::Vector3<T>& p) {
    ARNSF_ASSERT_EXPENSIVE(math::isFinite(p));
    const T t = math::dot(p - line.origin(), line.direction());
    return {line.origin() + line.direction() * t, t};
}

/// `‖p − closestPoint(line, p).point‖` (§8.5.5.2). Accuracy and range UNVERIFIED; precondition
/// as `closestPoint`.
template <class T>
[[nodiscard]] T distance(const Line<T>& line, const math::Vector3<T>& p) {
    return math::length(p - closestPoint(line, p).point);
}

}  // namespace arnsf::geometry
