// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Euler-angle conversions (TECHNICAL_SPECIFICATION §8.1, §8.4.1, §8.4.5, §8.4.6).
///
/// Euler angles are a transport type only; ARNSF state never stores them. The
/// complete convention (12 axis sequences, each intrinsic or extrinsic) is one
/// `EulerOrder` value, and there is no default order (MC-5, MC-6). Angles are in
/// order of application, in radians. The result of `quaternionFromEuler` is `q_AB`
/// of §8.2.
///
/// The decomposition is the direct quaternion method of Bernardes and Viollet
/// (PLOS ONE 17(11), 2022) with the singular-branch rule MC-7. Accuracy is
/// UNVERIFIED (ADR-035): the singularity band `τ = 64·ε` is an engineering
/// tolerance, not a proven error bound.

#include <arnsf/core/assert.hpp>
#include <arnsf/math/quaternion.hpp>
#include <arnsf/math/scalar.hpp>
#include <arnsf/math/vector3.hpp>

#include <cfloat>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <limits>
#include <numbers>

// Compile-time configuration checks (§8.4.5, owner decision 2026-12-11). The
// singular-branch detection assumes IEEE arithmetic of `T` without excess
// precision and without fast-math. They apply to the whole header.
#if defined(__FAST_MATH__) || defined(_M_FP_FAST) || (defined(__FINITE_MATH_ONLY__) && (__FINITE_MATH_ONLY__ != 0))
#error "arnsf/math/euler.hpp requires IEEE arithmetic: fast-math and finite-math-only are not supported"
#endif
#if !defined(FLT_EVAL_METHOD) || (FLT_EVAL_METHOD != 0)
#error "arnsf/math/euler.hpp requires FLT_EVAL_METHOD == 0 (no excess floating-point precision)"
#endif

namespace arnsf::math {

namespace detail {
/// `T` is an IEEE-754 binary32 or binary64 type (`float`, `double`).
template <class T>
inline constexpr bool isEulerScalar = std::numeric_limits<T>::is_iec559 && std::numeric_limits<T>::radix == 2 &&
                                      (std::numeric_limits<T>::digits == 24 || std::numeric_limits<T>::digits == 53);
}  // namespace detail

static_assert(detail::isEulerScalar<float> && detail::isEulerScalar<double>,
              "arnsf/math/euler.hpp requires IEEE-754 binary32 and binary64 float and double");

/// Complete Euler convention: axis sequence and intrinsic/extrinsic frame kind.
/// Intrinsic: rotations about the axes of the already rotated frame,
/// `R = R_A(α) · R_B(β) · R_C(γ)`. Extrinsic: about the fixed reference axes,
/// `R = R_C(γ) · R_B(β) · R_A(α)`.
enum class EulerOrder : std::uint8_t {
    IntrinsicXYZ,
    IntrinsicXZY,
    IntrinsicYXZ,
    IntrinsicYZX,
    IntrinsicZXY,
    IntrinsicZYX,
    IntrinsicXYX,
    IntrinsicXZX,
    IntrinsicYXY,
    IntrinsicYZY,
    IntrinsicZXZ,
    IntrinsicZYZ,
    ExtrinsicXYZ,
    ExtrinsicXZY,
    ExtrinsicYXZ,
    ExtrinsicYZX,
    ExtrinsicZXY,
    ExtrinsicZYX,
    ExtrinsicXYX,
    ExtrinsicXZX,
    ExtrinsicYXY,
    ExtrinsicYZY,
    ExtrinsicZXZ,
    ExtrinsicZYZ,
};

/// Three angles in radians, in order of application (the letters of the order).
/// Members are deliberately not named after axes, roll, pitch or yaw. The type does
/// not carry its order. `operator==` is exact.
template <std::floating_point T>
struct EulerAngles {
    T first{};
    T second{};
    T third{};

    [[nodiscard]] friend constexpr bool operator==(const EulerAngles&, const EulerAngles&) noexcept = default;
};

using EulerAnglesf = EulerAngles<float>;
using EulerAnglesd = EulerAngles<double>;

namespace detail {

inline constexpr int kEulerOrderCount = 24;

/// True iff `order` is one of the 24 listed enumerators. The underlying type is
/// fixed, so any other value of the enum is well-defined and is rejected here
/// before anything is indexed.
[[nodiscard]] constexpr bool isListed(EulerOrder order) noexcept {
    return static_cast<unsigned>(order) < static_cast<unsigned>(kEulerOrderCount);
}

/// Axis numbers (X = 0, Y = 1, Z = 2) of the sequence as written, for the
/// 12 sequences in enumerator order. Precondition: `sequence < 12`.
[[nodiscard]] constexpr int sequenceAxis(unsigned sequence, int position) noexcept {
    constexpr int table[12][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0},
                                  {0, 1, 0}, {0, 2, 0}, {1, 0, 1}, {1, 2, 1}, {2, 0, 2}, {2, 1, 2}};
    return table[sequence][position];
}

template <std::floating_point T>
[[nodiscard]] Vector3<T> unitAxis(int axis) noexcept {
    return axis == 0 ? Vector3<T>::unitX() : (axis == 1 ? Vector3<T>::unitY() : Vector3<T>::unitZ());
}

/// Wraps into `(−π, π]` by adding or subtracting `2π` once (input in `[−2π, 2π]`).
template <std::floating_point T>
[[nodiscard]] T wrapToPi(T angle) noexcept {
    constexpr T pi = std::numbers::pi_v<T>;
    if (angle > pi) {
        return angle - T{2} * pi;
    }
    if (angle <= -pi) {
        return angle + T{2} * pi;
    }
    return angle;
}

}  // namespace detail

/// Rotation of `angles` in the convention `order` (`q_AB`, §8.2). With
/// `qₐ = fromAxisAngle(unit axis A, α)` and so on: intrinsic `(q_A ⊗ q_B) ⊗ q_C`,
/// extrinsic `(q_C ⊗ q_B) ⊗ q_A`. The result is not renormalized or
/// sign-canonicalized; all-zero angles give the identity exactly. Very large angles
/// are accepted, but their reduction is limited by the spacing of `T` at that
/// magnitude.
///
/// Preconditions (asserted): `order` is a listed enumerator; angles are finite. At
/// assertion level 0 an unlisted `order` returns the identity (no undefined
/// behaviour).
template <std::floating_point T>
[[nodiscard]] Quaternion<T> quaternionFromEuler(EulerOrder order, EulerAngles<T> angles) {
    static_assert(detail::isEulerScalar<T>, "arnsf/math/euler.hpp requires IEEE-754 binary32 or binary64");
    ARNSF_ASSERT(detail::isListed(order));
    ARNSF_ASSERT(isFinite(angles.first) && isFinite(angles.second) && isFinite(angles.third));
    if (!detail::isListed(order)) {
        return Quaternion<T>::identity();
    }
    const unsigned index = static_cast<unsigned>(order);
    const bool intrinsic = index < 12U;
    const unsigned sequence = index % 12U;
    const Quaternion<T> qa =
        Quaternion<T>::fromAxisAngle(detail::unitAxis<T>(detail::sequenceAxis(sequence, 0)), angles.first);
    const Quaternion<T> qb =
        Quaternion<T>::fromAxisAngle(detail::unitAxis<T>(detail::sequenceAxis(sequence, 1)), angles.second);
    const Quaternion<T> qc =
        Quaternion<T>::fromAxisAngle(detail::unitAxis<T>(detail::sequenceAxis(sequence, 2)), angles.third);
    return intrinsic ? (qa * qb) * qc : (qc * qb) * qa;
}

/// Euler angles of the unit quaternion `q` in the convention `order` (§8.4.6).
/// Canonical ranges: `first`, `third` in `(−π, π]`; `second` in `[−π/2, π/2]`
/// (Tait–Bryan) or `[0, π]` (proper Euler). At gimbal lock (within `τ = 64·ε` of a
/// singular `second`) `second` is snapped to the exact singular value and
/// `third == 0`; all of the remaining angle is in `first`. The output reproduces
/// the rotation, not necessarily any input angles. Reconstruction accuracy is
/// UNVERIFIED.
///
/// Preconditions (asserted): `order` is a listed enumerator; `isUnit(q)`. At
/// assertion level 0 an unlisted `order` returns zero angles (no undefined
/// behaviour); a zero quaternion gives finite angles and NaN propagates.
template <std::floating_point T>
[[nodiscard]] EulerAngles<T> eulerFromQuaternion(EulerOrder order, Quaternion<T> q) {
    static_assert(detail::isEulerScalar<T>, "arnsf/math/euler.hpp requires IEEE-754 binary32 or binary64");
    ARNSF_ASSERT(detail::isListed(order));
    ARNSF_ASSERT(isUnit(q));
    if (!detail::isListed(order)) {
        return EulerAngles<T>{};
    }
    constexpr T pi = std::numbers::pi_v<T>;
    const unsigned index = static_cast<unsigned>(order);
    const bool extrinsic = index >= 12U;
    const unsigned sequence = index % 12U;

    // Steps 1 and 2: extrinsic axis triple (i, j, k), properness, sign σ.
    int i = detail::sequenceAxis(sequence, 0);
    const int j = detail::sequenceAxis(sequence, 1);
    int k = detail::sequenceAxis(sequence, 2);
    if (!extrinsic) {
        const int swap = i;
        i = k;
        k = swap;
    }
    const bool proper = (i == k);
    if (proper) {
        k = 3 - i - j;
    }
    const T sigma = (j == (i + 1) % 3) ? T{1} : T{-1};

    // Step 3.
    const T vec[3] = {q.x, q.y, q.z};
    const T w = q.w;
    const T qi = vec[i];
    const T qj = vec[j];
    const T qk = vec[k];
    T a;
    T b;
    T c;
    T d;
    if (proper) {
        a = w;
        b = qi;
        c = qj;
        d = sigma * qk;
    } else {
        a = w - qj;
        b = qi + sigma * qk;
        c = qj + w;
        d = sigma * qk - qi;
    }

    // Step 4.
    T mu = T{2} * std::atan2(std::hypot(c, d), std::hypot(a, b));
    const T p = std::atan2(b, a);
    const T m = std::atan2(d, c);

    // Step 5: singularity test, τ = 64·ε in radians.
    const T tau = T{64} * std::numeric_limits<T>::epsilon();
    const bool lower = mu <= tau;
    const bool upper = !lower && (pi - mu <= tau);

    T outFirst;
    T outThird;
    if (lower || upper) {
        // Step 7 (MC-7): snap μ, `third = 0` in the caller's order.
        mu = lower ? T{0} : pi;
        if (extrinsic) {
            outFirst = lower ? T{2} * p : -(T{2} * m);
        } else {
            outFirst = lower ? T{2} * p : T{2} * m;
            if (!proper) {
                outFirst = sigma * outFirst;
            }
        }
        outThird = T{0};
    } else {
        // Step 6.
        const T theta1 = p - m;
        T theta3 = p + m;
        if (!proper) {
            theta3 = sigma * theta3;
        }
        outFirst = extrinsic ? theta1 : theta3;
        outThird = extrinsic ? theta3 : theta1;
    }

    // Step 8.
    const T second = proper ? mu : mu - pi / T{2};
    return EulerAngles<T>{detail::wrapToPi(outFirst), second, detail::wrapToPi(outThird)};
}

}  // namespace arnsf::math
