// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Rotation quaternion, Hamilton convention (TECHNICAL_SPECIFICATION §8.1, §8.2, §8.4).
///
/// - `i² = j² = k² = ijk = −1`; `q_AC = q_AB * q_BC`;
///   `v_A = q_AB ⊗ (0, v_B) ⊗ conj(q_AB)` (`rotate`).
/// - Not an aggregate: public members `x, y, z, w`, a default constructor
///   (identity) and named factories; there is no positional 4-scalar constructor.
/// - The type does not enforce unit norm; functions that need a unit quaternion
///   state it as a precondition. No automatic sign canonicalization.
/// - `operator==` is exact component equality; use `sameRotation` for rotation
///   equality (`q` and `−q` describe the same rotation).

#include <arnsf/core/assert.hpp>
#include <arnsf/math/matrix3.hpp>
#include <arnsf/math/scalar.hpp>
#include <arnsf/math/vector3.hpp>

#include <cmath>
#include <concepts>
#include <type_traits>

namespace arnsf::math {

template <std::floating_point T>
class Quaternion {
public:
    T x{0};
    T y{0};
    T z{0};
    T w{1};

    /// Identity rotation.
    constexpr Quaternion() noexcept = default;

    [[nodiscard]] static constexpr Quaternion identity() noexcept { return Quaternion{}; }

    [[nodiscard]] static constexpr Quaternion fromXYZW(T qx, T qy, T qz, T qw) noexcept {
        Quaternion q;
        q.x = qx;
        q.y = qy;
        q.z = qz;
        q.w = qw;
        return q;
    }

    [[nodiscard]] static constexpr Quaternion fromWXYZ(T qw, T qx, T qy, T qz) noexcept {
        return fromXYZW(qx, qy, qz, qw);
    }

    /// Rotation by `angle` radians about `axis` (right-hand rule).
    /// Precondition (asserted): `axis` is a unit vector within `√ε`.
    [[nodiscard]] static Quaternion fromAxisAngle(const Vector3<T>& axis, T angle) {
        ARNSF_ASSERT(std::abs(lengthSquared(axis) - T{1}) <= sqrtEpsilon<T>());
        const T half = angle / T{2};
        const T s = std::sin(half);
        return fromXYZW(axis.x * s, axis.y * s, axis.z * s, std::cos(half));
    }

    /// Quaternion of a rotation matrix (Shepperd's method), normalized.
    /// Precondition (expensive assert): `m` is orthonormal with determinant +1.
    [[nodiscard]] static Quaternion fromRotationMatrix(const Matrix3<T>& m);

    /// Exact component-wise IEEE equality; not rotation equality.
    [[nodiscard]] friend constexpr bool operator==(const Quaternion&, const Quaternion&) noexcept = default;
};

using Quaternionf = Quaternion<float>;
using Quaterniond = Quaternion<double>;

static_assert(!std::is_aggregate_v<Quaterniond>);
static_assert(std::is_trivially_copyable_v<Quaterniond> && std::is_standard_layout_v<Quaterniond>);
static_assert(sizeof(Quaternionf) == 4 * sizeof(float) && sizeof(Quaterniond) == 4 * sizeof(double));

/// Hamilton product: `(w₁v₂ + w₂v₁ + v₁×v₂, w₁w₂ − v₁·v₂)`.
/// Terms are grouped as written so that symmetric pairs cancel exactly; in
/// particular `q * conj(q)` and `conj(q) * (−q)` have an exactly zero vector part.
template <std::floating_point T>
[[nodiscard]] constexpr Quaternion<T> operator*(const Quaternion<T>& a, const Quaternion<T>& b) noexcept {
    return Quaternion<T>::fromXYZW(
        (a.w * b.x + b.w * a.x) + (a.y * b.z - a.z * b.y), (a.w * b.y + b.w * a.y) + (a.z * b.x - a.x * b.z),
        (a.w * b.z + b.w * a.z) + (a.x * b.y - a.y * b.x), a.w * b.w - (a.x * b.x + a.y * b.y + a.z * b.z));
}

/// Negated representation (`−q`); describes the same rotation as `q`.
template <std::floating_point T>
[[nodiscard]] constexpr Quaternion<T> operator-(const Quaternion<T>& q) noexcept {
    return Quaternion<T>::fromXYZW(-q.x, -q.y, -q.z, -q.w);
}

template <std::floating_point T>
[[nodiscard]] constexpr Quaternion<T> conjugate(const Quaternion<T>& q) noexcept {
    return Quaternion<T>::fromXYZW(-q.x, -q.y, -q.z, q.w);
}

/// 4-component dot product.
template <std::floating_point T>
[[nodiscard]] constexpr T dot(const Quaternion<T>& a, const Quaternion<T>& b) noexcept {
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

template <std::floating_point T>
[[nodiscard]] constexpr T lengthSquared(const Quaternion<T>& q) noexcept {
    return dot(q, q);
}

template <std::floating_point T>
[[nodiscard]] bool isFinite(const Quaternion<T>& q) noexcept {
    return isFinite(q.x) && isFinite(q.y) && isFinite(q.z) && isFinite(q.w);
}

/// `|‖q‖² − 1| ≤ tol` (default `√ε`).
template <std::floating_point T>
[[nodiscard]] bool isUnit(const Quaternion<T>& q, T tol = sqrtEpsilon<T>()) noexcept {
    return std::abs(lengthSquared(q) - T{1}) <= tol;
}

namespace detail {
template <std::floating_point T>
[[nodiscard]] constexpr Quaternion<T> scaled(const Quaternion<T>& q, T s) noexcept {
    return Quaternion<T>::fromXYZW(q.x * s, q.y * s, q.z * s, q.w * s);
}
template <std::floating_point T>
[[nodiscard]] constexpr Quaternion<T> added(const Quaternion<T>& a, const Quaternion<T>& b) noexcept {
    return Quaternion<T>::fromXYZW(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
}
template <std::floating_point T>
[[nodiscard]] T length4(T x, T y, T z, T w) noexcept {
    return std::sqrt(x * x + y * y + z * z + w * w);
}
}  // namespace detail

/// Unit quaternion with the same direction. Precondition (asserted): `q` finite and non-zero.
template <std::floating_point T>
[[nodiscard]] Quaternion<T> normalize(const Quaternion<T>& q) {
    ARNSF_ASSERT(isFinite(q) && lengthSquared(q) > T{0});
    return detail::scaled(q, T{1} / std::sqrt(lengthSquared(q)));
}

/// Rotates `v` by `q`: `q ⊗ (0, v) ⊗ conj(q)`. Precondition (expensive assert): `isUnit(q)`.
template <std::floating_point T>
[[nodiscard]] Vector3<T> rotate(const Quaternion<T>& q, const Vector3<T>& v) {
    ARNSF_ASSERT_EXPENSIVE(isUnit(q));
    const Vector3<T> u{q.x, q.y, q.z};
    const Vector3<T> t = T{2} * cross(u, v);
    return v + q.w * t + cross(u, t);
}

/// Rotation matrix of `q`. Precondition (expensive assert): `isUnit(q)`.
template <std::floating_point T>
[[nodiscard]] Matrix3<T> toRotationMatrix(const Quaternion<T>& q) {
    ARNSF_ASSERT_EXPENSIVE(isUnit(q));
    const T xx = q.x * q.x;
    const T yy = q.y * q.y;
    const T zz = q.z * q.z;
    const T xy = q.x * q.y;
    const T xz = q.x * q.z;
    const T yz = q.y * q.z;
    const T wx = q.w * q.x;
    const T wy = q.w * q.y;
    const T wz = q.w * q.z;
    const T one{1};
    const T two{2};
    return Matrix3<T>::fromRows(Vector3<T>{one - two * (yy + zz), two * (xy - wz), two * (xz + wy)},
                                Vector3<T>{two * (xy + wz), one - two * (xx + zz), two * (yz - wx)},
                                Vector3<T>{two * (xz - wy), two * (yz + wx), one - two * (xx + yy)});
}

template <std::floating_point T>
Quaternion<T> Quaternion<T>::fromRotationMatrix(const Matrix3<T>& m) {
    ARNSF_ASSERT_EXPENSIVE(approxEqual(transpose(m) * m, Matrix3<T>::identity(), sqrtEpsilon<T>(), T{0}) &&
                           determinant(m) > T{0});
    const T m00 = m(0, 0);
    const T m11 = m(1, 1);
    const T m22 = m(2, 2);
    const T trace = m00 + m11 + m22;
    const T quarter = T(0.25);
    Quaternion q;
    if (trace > T{0}) {
        const T s = std::sqrt(trace + T{1}) * T{2};  // s = 4w
        q = fromXYZW((m(2, 1) - m(1, 2)) / s, (m(0, 2) - m(2, 0)) / s, (m(1, 0) - m(0, 1)) / s, quarter * s);
    } else if (m00 > m11 && m00 > m22) {
        const T s = std::sqrt(T{1} + m00 - m11 - m22) * T{2};  // s = 4x
        q = fromXYZW(quarter * s, (m(0, 1) + m(1, 0)) / s, (m(0, 2) + m(2, 0)) / s, (m(2, 1) - m(1, 2)) / s);
    } else if (m11 > m22) {
        const T s = std::sqrt(T{1} + m11 - m00 - m22) * T{2};  // s = 4y
        q = fromXYZW((m(0, 1) + m(1, 0)) / s, quarter * s, (m(1, 2) + m(2, 1)) / s, (m(0, 2) - m(2, 0)) / s);
    } else {
        const T s = std::sqrt(T{1} + m22 - m00 - m11) * T{2};  // s = 4z
        q = fromXYZW((m(0, 2) + m(2, 0)) / s, (m(1, 2) + m(2, 1)) / s, quarter * s, (m(1, 0) - m(0, 1)) / s);
    }
    return normalize(q);
}

/// Rotation angle (radians, in [0, π]) of `conj(a) ⊗ b`, computed as
/// `2·atan2(‖vec‖, |w|)`: sign-invariant and accurate near zero.
/// Precondition (asserted): `a` and `b` are unit quaternions.
template <std::floating_point T>
[[nodiscard]] T angularDistance(const Quaternion<T>& a, const Quaternion<T>& b) {
    ARNSF_ASSERT(isUnit(a) && isUnit(b));
    const Quaternion<T> d = conjugate(a) * b;
    const T vectorLength = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    return T{2} * std::atan2(vectorLength, std::abs(d.w));
}

/// `angularDistance(a, b) ≤ angleTol` (radians). Precondition: unit quaternions.
template <std::floating_point T>
[[nodiscard]] bool sameRotation(const Quaternion<T>& a, const Quaternion<T>& b, T angleTol) {
    return angularDistance(a, b) <= angleTol;
}

/// Normalized linear interpolation along the shortest path.
/// Preconditions (asserted): unit `a`, `b`; `0 ≤ t ≤ 1`.
template <std::floating_point T>
[[nodiscard]] Quaternion<T> nlerp(const Quaternion<T>& a, const Quaternion<T>& b, T t) {
    ARNSF_ASSERT(isUnit(a) && isUnit(b) && t >= T{0} && t <= T{1});
    const Quaternion<T> target = dot(a, b) < T{0} ? -b : b;
    return normalize(detail::added(detail::scaled(a, T{1} - t), detail::scaled(target, t)));
}

/// Spherical linear interpolation along the shortest path (if `dot(a, b) < 0`,
/// `−b` is used, so the interpolated rotation never exceeds π).
/// `slerp(a, b, 0) == a` exactly. When the 4-D angle between the inputs is below
/// `√ε`, falls back to `nlerp` (the two differ by less than ε there).
/// Preconditions (asserted): unit `a`, `b`; `0 ≤ t ≤ 1`.
template <std::floating_point T>
[[nodiscard]] Quaternion<T> slerp(const Quaternion<T>& a, const Quaternion<T>& b, T t) {
    ARNSF_ASSERT(isUnit(a) && isUnit(b) && t >= T{0} && t <= T{1});
    if (t == T{0}) {
        return a;
    }
    const Quaternion<T> target = dot(a, b) < T{0} ? -b : b;
    // Angle between the unit 4-vectors, accurate for small and large angles.
    const T phi = T{2} * std::atan2(detail::length4(target.x - a.x, target.y - a.y, target.z - a.z, target.w - a.w),
                                    detail::length4(target.x + a.x, target.y + a.y, target.z + a.z, target.w + a.w));
    if (phi < sqrtEpsilon<T>()) {
        return nlerp(a, target, t);
    }
    const T sinPhi = std::sin(phi);
    const T weightA = std::sin((T{1} - t) * phi) / sinPhi;
    const T weightB = std::sin(t * phi) / sinPhi;
    return detail::added(detail::scaled(a, weightA), detail::scaled(target, weightB));
}

}  // namespace arnsf::math
