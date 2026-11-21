// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Rigid transform without scale (TECHNICAL_SPECIFICATION §8.2, §8.4).
///
/// `T_AB = {rotation, translation}` maps coordinates in frame B to frame A:
/// `p_A = T_AB.apply(p_B) = R_AB · p_B + t_AB`, where `t_AB` is the origin of B
/// expressed in A. Composition: `T_AC = T_AB * T_BC`. Inverse:
/// `inverse(T_AB) = (R_ABᵀ, −R_ABᵀ · t_AB)`.
///
/// `Transform` is an aggregate with public members `rotation, translation` (in
/// that order); a default-constructed transform is the identity.

#include <arnsf/core/assert.hpp>
#include <arnsf/math/quaternion.hpp>
#include <arnsf/math/vector3.hpp>

#include <concepts>
#include <type_traits>

namespace arnsf::math {

template <std::floating_point T>
struct Transform {
    Quaternion<T> rotation{};  ///< Unit quaternion R_AB.
    Vector3<T> translation{};  ///< t_AB: origin of B expressed in A.

    [[nodiscard]] static constexpr Transform identity() noexcept { return {}; }

    /// `R * p + t` (points). Precondition (expensive assert): unit rotation.
    [[nodiscard]] Vector3<T> apply(const Vector3<T>& p) const { return math::rotate(rotation, p) + translation; }

    /// `R * v` (directions; no translation). Precondition (expensive assert): unit rotation.
    [[nodiscard]] Vector3<T> rotate(const Vector3<T>& v) const { return math::rotate(rotation, v); }

    /// Exact component-wise IEEE equality.
    [[nodiscard]] friend constexpr bool operator==(const Transform&, const Transform&) noexcept = default;
};

using Transformf = Transform<float>;
using Transformd = Transform<double>;

static_assert(std::is_aggregate_v<Transformd>);
static_assert(std::is_trivially_copyable_v<Transformd> && std::is_standard_layout_v<Transformd>);

/// Composition `T_AC = T_AB * T_BC`: `(R_AB · R_BC, R_AB · t_BC + t_AB)`.
template <std::floating_point T>
[[nodiscard]] Transform<T> operator*(const Transform<T>& ab, const Transform<T>& bc) {
    return {ab.rotation * bc.rotation, ab.apply(bc.translation)};
}

/// `inverse(T_AB) = T_BA = (R_ABᵀ, −R_ABᵀ · t_AB)`. Precondition (asserted): unit rotation.
template <std::floating_point T>
[[nodiscard]] Transform<T> inverse(const Transform<T>& ab) {
    ARNSF_ASSERT(isUnit(ab.rotation));
    const Quaternion<T> ba = conjugate(ab.rotation);
    return {ba, -math::rotate(ba, ab.translation)};
}

}  // namespace arnsf::math
