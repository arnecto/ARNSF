// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// 4×4 matrix with column-major storage (TECHNICAL_SPECIFICATION §8.1, §8.4.1, §8.4.4).
///
/// Storage, algebra, the determinant, the affine helpers and the inversion (`tryInverse`,
/// `inverse`, `tryAffineInverse`).
///
/// - Mathematical convention: column vectors, `v' = M · v`. In `A · B`, `B` is applied
///   first. An affine matrix holds its translation in the last **column**:
///   `m(0,3), m(1,3), m(2,3)`.
/// - Storage: column-major. `data()` points to 16 contiguous `T` with
///   `data()[col * 4 + row] == m(row, col)`; the translation is `data()[12..14]`.
/// - Not an aggregate: storage is private. A default-constructed matrix is the zero matrix.
///
/// No numerical error bound is stated for any operation (accuracy is UNVERIFIED, ADR-035).
/// The determinant and the inversion have a fixed evaluation order and no fused multiply-add
/// in the source; as header-only code this does not bind a consumer's compiler flags (§8.4.1).
///
/// Environment of the inversion (ADR-037 item 6). Two separate statements:
/// - *To return at all:* floating-point exceptions are masked. The procedures reject through
///   non-stop IEEE overflow, so a host that enables overflow, divide-by-zero or invalid traps
///   can terminate on ordinary rejected input. Such hosts are not supported. This is a
///   condition of use, not a call precondition checked by the library.
/// - *For the tested nonsingularity property of `tryInverse` and `inverse`:* round-to-nearest-even
///   (a documented consumer precondition, not detected), gradual underflow (no FTZ or DAZ),
///   conforming `ilogb` and `scalbn` (`scalbn` as IEEE 754 `scaleB` under round-to-nearest), the
///   one-evaluation rule holding in the compiled code, and no other deviation by the consumer's
///   compiler than fused multiply-add and any association of the residual terms and norm sums.
///   In another environment the result is unspecified: a wrong accept, including of a singular
///   matrix, or a reject.

#include <arnsf/core/assert.hpp>
#include <arnsf/math/matrix3.hpp>
#include <arnsf/math/quaternion.hpp>
#include <arnsf/math/scalar.hpp>
#include <arnsf/math/transform.hpp>
#include <arnsf/math/vector3.hpp>
#include <arnsf/math/vector4.hpp>

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <limits>
#include <optional>
#include <type_traits>

// Compile-time configuration checks (§8.4.4, owner decision 2026-12-11). They apply to
// the whole header: a consumer compiled with fast-math cannot include it.
#if defined(__FAST_MATH__) || defined(_M_FP_FAST) || (defined(__FINITE_MATH_ONLY__) && (__FINITE_MATH_ONLY__ != 0))
#error "arnsf/math/matrix4.hpp requires IEEE arithmetic: fast-math and finite-math-only are not supported"
#endif
#if !defined(FLT_EVAL_METHOD) || (FLT_EVAL_METHOD != 0)
#error "arnsf/math/matrix4.hpp requires FLT_EVAL_METHOD == 0 (no excess floating-point precision)"
#endif

namespace arnsf::math {

namespace detail {
/// `T` is an IEEE-754 binary32 or binary64 type (`float`, or a `double`-like type).
template <class T>
inline constexpr bool isMatrix4Scalar = std::numeric_limits<T>::is_iec559 && std::numeric_limits<T>::radix == 2 &&
                                        (std::numeric_limits<T>::digits == 24 || std::numeric_limits<T>::digits == 53);
}  // namespace detail

static_assert(detail::isMatrix4Scalar<float> && detail::isMatrix4Scalar<double>,
              "arnsf/math/matrix4.hpp requires IEEE-754 binary32 and binary64 float and double");

template <std::floating_point T>
class Matrix4 {
    static_assert(detail::isMatrix4Scalar<T>, "arnsf/math/matrix4.hpp requires IEEE-754 binary32 or binary64");

public:
    /// Zero matrix.
    constexpr Matrix4() noexcept = default;

    [[nodiscard]] static constexpr Matrix4 zero() noexcept { return Matrix4{}; }

    [[nodiscard]] static constexpr Matrix4 identity() noexcept { return diagonal(Vector4<T>{T{1}, T{1}, T{1}, T{1}}); }

    [[nodiscard]] static constexpr Matrix4 diagonal(const Vector4<T>& d) noexcept {
        Matrix4 m;
        m.m_elements[0] = d.x;
        m.m_elements[5] = d.y;
        m.m_elements[10] = d.z;
        m.m_elements[15] = d.w;
        return m;
    }

    [[nodiscard]] static constexpr Matrix4 fromColumns(const Vector4<T>& c0, const Vector4<T>& c1, const Vector4<T>& c2,
                                                       const Vector4<T>& c3) noexcept {
        Matrix4 m;
        m.m_elements = {c0.x, c0.y, c0.z, c0.w, c1.x, c1.y, c1.z, c1.w, c2.x, c2.y, c2.z, c2.w, c3.x, c3.y, c3.z, c3.w};
        return m;
    }

    [[nodiscard]] static constexpr Matrix4 fromRows(const Vector4<T>& r0, const Vector4<T>& r1, const Vector4<T>& r2,
                                                    const Vector4<T>& r3) noexcept {
        Matrix4 m;
        m.m_elements = {r0.x, r1.x, r2.x, r3.x, r0.y, r1.y, r2.y, r3.y, r0.z, r1.z, r2.z, r3.z, r0.w, r1.w, r2.w, r3.w};
        return m;
    }

    /// The block matrix `[A t; 0 1]`; any `A`, `t`.
    [[nodiscard]] static constexpr Matrix4 fromAffine(const Matrix3<T>& a, const Vector3<T>& t) noexcept {
        const T* e = a.data();
        Matrix4 m;
        m.m_elements = {e[0], e[1], e[2], T{0}, e[3], e[4], e[5], T{0}, e[6], e[7], e[8], T{0}, t.x, t.y, t.z, T{1}};
        return m;
    }

    /// `fromAffine(I, t)`.
    [[nodiscard]] static constexpr Matrix4 fromTranslation(const Vector3<T>& t) noexcept {
        return fromAffine(Matrix3<T>::identity(), t);
    }

    /// `diagonal({s.x, s.y, s.z, 1})`; zero and negative factors are allowed.
    [[nodiscard]] static constexpr Matrix4 fromScale(const Vector3<T>& s) noexcept {
        return diagonal(Vector4<T>{s.x, s.y, s.z, T{1}});
    }

    /// `fromAffine(toRotationMatrix(q), 0)`. Precondition (expensive assert): `isUnit(q)`.
    /// No normalization.
    [[nodiscard]] static Matrix4 fromRotation(const Quaternion<T>& q) {
        return fromAffine(toRotationMatrix(q), Vector3<T>{});
    }

    /// `fromAffine(toRotationMatrix(T_AB.rotation), T_AB.translation)`. Same precondition.
    [[nodiscard]] static Matrix4 fromTransform(const Transform<T>& transform) {
        return fromAffine(toRotationMatrix(transform.rotation), transform.translation);
    }

    /// Element access. Precondition (asserted): `row < 4 && col < 4`.
    [[nodiscard]] constexpr T& operator()(std::size_t row, std::size_t col) {
        ARNSF_ASSERT(row < 4 && col < 4);
        return m_elements[col * 4 + row];
    }
    /// Element access. Precondition (asserted): `row < 4 && col < 4`.
    [[nodiscard]] constexpr const T& operator()(std::size_t row, std::size_t col) const {
        ARNSF_ASSERT(row < 4 && col < 4);
        return m_elements[col * 4 + row];
    }

    /// Column `i`. Precondition (asserted): `i < 4`.
    [[nodiscard]] constexpr Vector4<T> column(std::size_t i) const {
        ARNSF_ASSERT(i < 4);
        return {m_elements[i * 4], m_elements[i * 4 + 1], m_elements[i * 4 + 2], m_elements[i * 4 + 3]};
    }

    /// Row `i`. Precondition (asserted): `i < 4`.
    [[nodiscard]] constexpr Vector4<T> row(std::size_t i) const {
        ARNSF_ASSERT(i < 4);
        return {m_elements[i], m_elements[4 + i], m_elements[8 + i], m_elements[12 + i]};
    }

    /// Replaces column `i`. Precondition (asserted): `i < 4`.
    constexpr void setColumn(std::size_t i, const Vector4<T>& v) {
        ARNSF_ASSERT(i < 4);
        m_elements[i * 4] = v.x;
        m_elements[i * 4 + 1] = v.y;
        m_elements[i * 4 + 2] = v.z;
        m_elements[i * 4 + 3] = v.w;
    }

    /// The 16 elements in column-major order.
    [[nodiscard]] constexpr T* data() noexcept { return m_elements.data(); }
    /// The 16 elements in column-major order.
    [[nodiscard]] constexpr const T* data() const noexcept { return m_elements.data(); }

    /// Exact element-wise IEEE equality (`-0 == +0`; NaN is unequal to everything).
    [[nodiscard]] friend constexpr bool operator==(const Matrix4&, const Matrix4&) noexcept = default;

private:
    std::array<T, 16> m_elements{};
};

using Matrix4f = Matrix4<float>;
using Matrix4d = Matrix4<double>;

static_assert(!std::is_aggregate_v<Matrix4f> && !std::is_aggregate_v<Matrix4d>);
static_assert(std::is_trivially_copyable_v<Matrix4f> && std::is_standard_layout_v<Matrix4f>);
static_assert(std::is_trivially_copyable_v<Matrix4d> && std::is_standard_layout_v<Matrix4d>);
static_assert(sizeof(Matrix4f) == 16 * sizeof(float));
static_assert(sizeof(Matrix4d) == 16 * sizeof(double));

/// `M · v`: row `r` is `((m(r,0)·x + m(r,1)·y) + m(r,2)·z) + m(r,3)·w`.
template <std::floating_point T>
[[nodiscard]] constexpr Vector4<T> operator*(const Matrix4<T>& m, const Vector4<T>& v) noexcept {
    const T* e = m.data();
    return {((e[0] * v.x + e[4] * v.y) + e[8] * v.z) + e[12] * v.w,
            ((e[1] * v.x + e[5] * v.y) + e[9] * v.z) + e[13] * v.w,
            ((e[2] * v.x + e[6] * v.y) + e[10] * v.z) + e[14] * v.w,
            ((e[3] * v.x + e[7] * v.y) + e[11] * v.z) + e[15] * v.w};
}

/// `A · B`: column `j` is `a * b.column(j)`; `B` is applied first.
template <std::floating_point T>
[[nodiscard]] constexpr Matrix4<T> operator*(const Matrix4<T>& a, const Matrix4<T>& b) noexcept {
    const T* e = b.data();
    return Matrix4<T>::fromColumns(a * Vector4<T>{e[0], e[1], e[2], e[3]}, a * Vector4<T>{e[4], e[5], e[6], e[7]},
                                   a * Vector4<T>{e[8], e[9], e[10], e[11]},
                                   a * Vector4<T>{e[12], e[13], e[14], e[15]});
}

template <std::floating_point T>
[[nodiscard]] constexpr Matrix4<T> operator+(const Matrix4<T>& a, const Matrix4<T>& b) noexcept {
    Matrix4<T> r;
    for (std::size_t i = 0; i < 16; ++i) {
        r.data()[i] = a.data()[i] + b.data()[i];
    }
    return r;
}

template <std::floating_point T>
[[nodiscard]] constexpr Matrix4<T> operator-(const Matrix4<T>& a, const Matrix4<T>& b) noexcept {
    Matrix4<T> r;
    for (std::size_t i = 0; i < 16; ++i) {
        r.data()[i] = a.data()[i] - b.data()[i];
    }
    return r;
}

template <std::floating_point T>
[[nodiscard]] constexpr Matrix4<T> operator*(const Matrix4<T>& m, T s) noexcept {
    Matrix4<T> r;
    for (std::size_t i = 0; i < 16; ++i) {
        r.data()[i] = m.data()[i] * s;
    }
    return r;
}

template <std::floating_point T>
[[nodiscard]] constexpr Matrix4<T> operator*(T s, const Matrix4<T>& m) noexcept {
    return m * s;
}

/// `transpose(m)(r, c) == m(c, r)`. Exact.
template <std::floating_point T>
[[nodiscard]] constexpr Matrix4<T> transpose(const Matrix4<T>& m) noexcept {
    const T* e = m.data();
    return Matrix4<T>::fromColumns(Vector4<T>{e[0], e[4], e[8], e[12]}, Vector4<T>{e[1], e[5], e[9], e[13]},
                                   Vector4<T>{e[2], e[6], e[10], e[14]}, Vector4<T>{e[3], e[7], e[11], e[15]});
}

namespace detail {
/// The twelve 2×2 minors of rows 0–1 (`s0…s5`) and of rows 2–3 (`c0…c5`), §8.4.4.
template <std::floating_point T>
struct Minors4 {
    T s0, s1, s2, s3, s4, s5;
    T c0, c1, c2, c3, c4, c5;
};

/// Each minor is two products and one subtraction.
template <std::floating_point T>
[[nodiscard]] constexpr Minors4<T> minors4(const Matrix4<T>& m) noexcept {
    const T* e = m.data();
    // aRC = m(R, C) = e[C * 4 + R].
    const T a00 = e[0], a10 = e[1], a20 = e[2], a30 = e[3];
    const T a01 = e[4], a11 = e[5], a21 = e[6], a31 = e[7];
    const T a02 = e[8], a12 = e[9], a22 = e[10], a32 = e[11];
    const T a03 = e[12], a13 = e[13], a23 = e[14], a33 = e[15];

    return {a00 * a11 - a10 * a01, a00 * a12 - a10 * a02, a00 * a13 - a10 * a03, a01 * a12 - a11 * a02,
            a01 * a13 - a11 * a03, a02 * a13 - a12 * a03, a20 * a31 - a30 * a21, a20 * a32 - a30 * a22,
            a20 * a33 - a30 * a23, a21 * a32 - a31 * a22, a21 * a33 - a31 * a23, a22 * a33 - a32 * a23};
}

template <std::floating_point T>
[[nodiscard]] constexpr T determinantFromMinors(const Minors4<T>& k) noexcept {
    return (((((k.s0 * k.c5 - k.s1 * k.c4) + k.s2 * k.c3) + k.s3 * k.c2) - k.s4 * k.c1) + k.s5 * k.c0);
}
}  // namespace detail

/// Determinant by the six 2×2 minors of rows 0–1 (`s0…s5`) and of rows 2–3 (`c0…c5`):
///
/// `det = (((((s0·c5 − s1·c4) + s2·c3) + s3·c2) − s4·c1) + s5·c0)`.
///
/// Each minor is two products and one subtraction. Every arithmetic operation rounds
/// once to `T`: no `std::fma`, no reassociation and no compensated evaluation in the source
/// (§8.4.4). It may overflow or underflow (it scales as `s⁴` under `m → s·m`), and for finite
/// input the result can be `±∞`, `0` or NaN although the exact determinant is representable.
/// No accuracy, sign or finiteness guarantee is given (UNVERIFIED, ADR-035).
template <std::floating_point T>
[[nodiscard]] constexpr T determinant(const Matrix4<T>& m) noexcept {
    return detail::determinantFromMinors(detail::minors4(m));
}

template <std::floating_point T>
[[nodiscard]] bool isFinite(const Matrix4<T>& m) noexcept {
    for (std::size_t i = 0; i < 16; ++i) {
        if (!isFinite(m.data()[i])) {
            return false;
        }
    }
    return true;
}

/// Element-wise `approxEqual` (see scalar.hpp).
template <std::floating_point T>
[[nodiscard]] bool approxEqual(const Matrix4<T>& a, const Matrix4<T>& b, T absTol, T relTol) noexcept {
    for (std::size_t i = 0; i < 16; ++i) {
        if (!approxEqual(a.data()[i], b.data()[i], absTol, relTol)) {
            return false;
        }
    }
    return true;
}

/// True iff the last row equals `(0, 0, 0, 1)` exactly: each of the four elements is compared
/// with IEEE `==` (so `-0` counts as `0`). Does not test the linear part or the translation.
template <std::floating_point T>
[[nodiscard]] constexpr bool isAffine(const Matrix4<T>& m) noexcept {
    const T* e = m.data();
    return e[3] == T{0} && e[7] == T{0} && e[11] == T{0} && e[15] == T{1};
}

/// The upper-left 3×3 block, for any `m`.
template <std::floating_point T>
[[nodiscard]] constexpr Matrix3<T> linearPart(const Matrix4<T>& m) noexcept {
    const T* e = m.data();
    return Matrix3<T>::fromColumns(Vector3<T>{e[0], e[1], e[2]}, Vector3<T>{e[4], e[5], e[6]},
                                   Vector3<T>{e[8], e[9], e[10]});
}

/// The upper three elements of column 3, for any `m`.
template <std::floating_point T>
[[nodiscard]] constexpr Vector3<T> translationPart(const Matrix4<T>& m) noexcept {
    const T* e = m.data();
    return {e[12], e[13], e[14]};
}

/// `A·p + t` (`w = 1`), `A·p` as the `Matrix3` product. No perspective divide.
/// Precondition (asserted, level 1): `isAffine(m)`.
template <std::floating_point T>
[[nodiscard]] constexpr Vector3<T> transformPoint(const Matrix4<T>& m, const Vector3<T>& p) {
    ARNSF_ASSERT(isAffine(m));
    return linearPart(m) * p + translationPart(m);
}

/// `A·v` as the `Matrix3` product of `linearPart(m)` and `v`. Column 3 is not read, so a
/// non-finite translation has no effect. No normalization; this is not the transformation
/// rule for surface normals. Precondition (asserted, level 1): `isAffine(m)`.
template <std::floating_point T>
[[nodiscard]] constexpr Vector3<T> transformDirection(const Matrix4<T>& m, const Vector3<T>& v) {
    ARNSF_ASSERT(isAffine(m));
    return linearPart(m) * v;
}

// ---- Inversion (§8.4.4) ------------------------------------------------------------------------

namespace detail {
/// `maxCondition` is valid only if it is finite and strictly positive.
template <std::floating_point T>
[[nodiscard]] bool isValidMaxCondition(T maxCondition) noexcept {
    return isFinite(maxCondition) && maxCondition > T{0};
}

template <std::floating_point T>
[[nodiscard]] T maxAbsElement(const Matrix4<T>& m) noexcept {
    T best{0};
    for (std::size_t i = 0; i < 16; ++i) {
        best = std::max(best, std::abs(m.data()[i]));
    }
    return best;
}

template <std::floating_point T>
[[nodiscard]] T maxAbsElement(const Matrix3<T>& m) noexcept {
    T best{0};
    for (std::size_t i = 0; i < 9; ++i) {
        best = std::max(best, std::abs(m.data()[i]));
    }
    return best;
}

/// `scalbn(m, n)`, element by element.
template <std::floating_point T>
[[nodiscard]] Matrix4<T> scaleByPowerOfTwo(const Matrix4<T>& m, int n) noexcept {
    Matrix4<T> r;
    for (std::size_t i = 0; i < 16; ++i) {
        r.data()[i] = std::scalbn(m.data()[i], n);
    }
    return r;
}

template <std::floating_point T>
[[nodiscard]] Matrix3<T> scaleByPowerOfTwo(const Matrix3<T>& m, int n) noexcept {
    Matrix3<T> r;
    for (std::size_t i = 0; i < 9; ++i) {
        r.data()[i] = std::scalbn(m.data()[i], n);
    }
    return r;
}

/// ∞-norm: each row sum of absolute values left to right, the maximum by sequential
/// comparison over rows 0 to 3. A NaN row sum makes the result NaN.
template <std::floating_point T>
[[nodiscard]] T infinityNorm(const Matrix4<T>& m) noexcept {
    const T* e = m.data();
    T best{0};
    for (std::size_t r = 0; r < 4; ++r) {
        const T sum = ((std::abs(e[r]) + std::abs(e[4 + r])) + std::abs(e[8 + r])) + std::abs(e[12 + r]);
        if (r == 0 || sum > best || std::isnan(sum)) {
            best = sum;
        }
    }
    return best;
}

/// The adjugate numerators of §8.4.4 divided by `d` (sixteen separate divisions).
template <std::floating_point T>
[[nodiscard]] Matrix4<T> adjugateOverDeterminant(const Matrix4<T>& m, const Minors4<T>& k, T d) noexcept {
    const T* e = m.data();
    const T b00 = e[0], b10 = e[1], b20 = e[2], b30 = e[3];
    const T b01 = e[4], b11 = e[5], b21 = e[6], b31 = e[7];
    const T b02 = e[8], b12 = e[9], b22 = e[10], b32 = e[11];
    const T b03 = e[12], b13 = e[13], b23 = e[14], b33 = e[15];
    return Matrix4<T>::fromRows(
        {(b11 * k.c5 - b12 * k.c4 + b13 * k.c3) / d, (-(b01 * k.c5) + b02 * k.c4 - b03 * k.c3) / d,
         (b31 * k.s5 - b32 * k.s4 + b33 * k.s3) / d, (-(b21 * k.s5) + b22 * k.s4 - b23 * k.s3) / d},
        {(-(b10 * k.c5) + b12 * k.c2 - b13 * k.c1) / d, (b00 * k.c5 - b02 * k.c2 + b03 * k.c1) / d,
         (-(b30 * k.s5) + b32 * k.s2 - b33 * k.s1) / d, (b20 * k.s5 - b22 * k.s2 + b23 * k.s1) / d},
        {(b10 * k.c4 - b11 * k.c2 + b13 * k.c0) / d, (-(b00 * k.c4) + b01 * k.c2 - b03 * k.c0) / d,
         (b30 * k.s4 - b31 * k.s2 + b33 * k.s0) / d, (-(b20 * k.s4) + b21 * k.s2 - b23 * k.s0) / d},
        {(-(b10 * k.c3) + b11 * k.c1 - b12 * k.c0) / d, (b00 * k.c3 - b01 * k.c1 + b02 * k.c0) / d,
         (-(b30 * k.s3) + b31 * k.s1 - b32 * k.s0) / d, (b20 * k.s3 - b21 * k.s1 + b22 * k.s0) / d});
}

/// Steps 12–21 of the `tryInverse` sequence, shared by `tryInverse` and `inverse` (§8.4.4,
/// *Shared tail*): condition test, internal guard, residual certificate and rescale. `b` is the
/// scaled matrix, `n` the stored adjugate over determinant and `e` the exponent with
/// `b = m · 2^(−e)`. `maxCondition` must be valid. Internal; tests inject `b` and `n` here.
template <std::floating_point T>
[[nodiscard]] std::optional<Matrix4<T>> inverseTail(const Matrix4<T>& b, const Matrix4<T>& n, int e,
                                                    T maxCondition) noexcept {
    const T condition = infinityNorm(b) * infinityNorm(n);
    if (!(isFinite(condition) && condition <= maxCondition)) {
        return std::nullopt;
    }
    const T guard = T{1} / (T{16} * std::numeric_limits<T>::epsilon());
    if (!(condition <= guard)) {
        return std::nullopt;
    }
    // Residual certificate: R̂ = B·N − I from the stored B and N. `b * n` sums each element
    // left to right, as §8.4.4 step 16 requires.
    const T residual = infinityNorm(b * n - Matrix4<T>::identity());
    if (!(residual <= T{1} / T{2})) {  // Also rejects NaN.
        return std::nullopt;
    }
    const Matrix4<T> r = scaleByPowerOfTwo(n, -e);
    if (!isFinite(r)) {
        return std::nullopt;
    }
    return r;
}
}  // namespace detail

/// Returns an inverse candidate `R` only if the procedure accepts `m`: `m` finite, non-zero and
/// inside the exponent range, `κ̂ ≤ min(maxCondition, 1/(16·ε))`, and the computed residual of
/// the scaled matrix satisfies `ρ̂ ≤ 1/2`. In the default environment (see the file comment) an
/// accepted `R` has been found to satisfy `‖m·R − I‖∞ < 1`, so `m` is nonsingular; this is a
/// tested property, not a proof, and no property is stated for other environments. No bound on
/// the forward error or on the accuracy of `R` is given. `nullopt` does not imply that `m` is
/// singular; an invertible matrix, in particular one with a condition number below
/// `maxCondition`, may be rejected. Every finite, strictly positive `maxCondition` is a valid
/// argument.
///
/// The accepted range of `max |m|` is `2^−103 ≤ max |m| < 2^120` (`float`) and
/// `2^−970 ≤ max |m| < 2^1016` (`double`); outside it the matrix is rejected (a defence in depth, with no guarantee
/// under FTZ or DAZ).
template <std::floating_point T>
[[nodiscard]] std::optional<Matrix4<T>> tryInverse(const Matrix4<T>& m,
                                                   T maxCondition = defaultMaxCondition<T>()) noexcept {
    if (!detail::isValidMaxCondition(maxCondition)) {
        return std::nullopt;
    }
    if (!isFinite(m) || m == Matrix4<T>::zero()) {
        return std::nullopt;
    }
    constexpr bool isBinary32 = std::numeric_limits<T>::digits == 24;
    constexpr int exponentLow = isBinary32 ? -103 : -970;
    constexpr int exponentHigh = isBinary32 ? 119 : 1015;
    const int e = std::ilogb(detail::maxAbsElement(m));
    if (e < exponentLow || e > exponentHigh) {  // Before -e is formed.
        return std::nullopt;
    }
    // One evaluation: b and n are computed once and every consumer reads this storage.
    const Matrix4<T> b = detail::scaleByPowerOfTwo(m, -e);
    const detail::Minors4<T> minors = detail::minors4(b);
    const T d = detail::determinantFromMinors(minors);
    if (d == T{0}) {
        return std::nullopt;
    }
    const Matrix4<T> n = detail::adjugateOverDeterminant(b, minors, d);
    if (!isFinite(n)) {
        return std::nullopt;
    }
    return detail::inverseTail(b, n, e, maxCondition);
}

/// Inverse. Precondition (asserted, level 1): the procedure of `tryInverse(m)` accepts `m` at
/// this call; the result is the value that procedure computes. Under floating-point
/// contraction two separate calls may differ in value, and in decision near a rejection
/// threshold.
template <std::floating_point T>
[[nodiscard]] Matrix4<T> inverse(const Matrix4<T>& m) {
    const std::optional<Matrix4<T>> result = tryInverse(m);
    ARNSF_ASSERT(result.has_value());
    return result.value_or(Matrix4<T>{});
}

/// Inverse candidate of an affine matrix: power-of-two scaling of the linear part `A`, then the
/// `Matrix3` `tryInverse`; the translation is `−(R·t)`. `nullopt` for an invalid `maxCondition`,
/// a non-affine or non-finite `m`, a zero or rejected `A`, or a non-finite result.
///
/// **No nonsingularity certificate** (documented limit): the zero-determinant test sees a rounded
/// determinant and there is no residual check, so an exactly singular `A` can be accepted, even
/// at the default limit. A returned value is not evidence that `A` is invertible. The condition
/// limit applies to the scaled `A` only; nothing is said about the accuracy of the translation.
/// No equivalence with `tryInverse(Matrix3)` or with `tryInverse(Matrix4)` is claimed.
template <std::floating_point T>
[[nodiscard]] std::optional<Matrix4<T>> tryAffineInverse(const Matrix4<T>& m,
                                                         T maxCondition = defaultMaxCondition<T>()) noexcept {
    if (!detail::isValidMaxCondition(maxCondition)) {
        return std::nullopt;
    }
    if (!isAffine(m) || !isFinite(m)) {
        return std::nullopt;
    }
    const Matrix3<T> a = linearPart(m);
    const Vector3<T> t = translationPart(m);
    if (a == Matrix3<T>::zero()) {
        return std::nullopt;
    }
    constexpr bool isBinary32 = std::numeric_limits<T>::digits == 24;
    constexpr int exponentLow = isBinary32 ? -149 : -1074;
    constexpr int exponentHigh = isBinary32 ? 127 : 1023;
    const int e = std::ilogb(detail::maxAbsElement(a));
    if (e < exponentLow || e > exponentHigh) {  // Before -e is formed.
        return std::nullopt;
    }
    const std::optional<Matrix3<T>> n = math::tryInverse(detail::scaleByPowerOfTwo(a, -e), maxCondition);
    if (!n.has_value()) {
        return std::nullopt;
    }
    // A = S·2^e, so A⁻¹ = S⁻¹·2^(−e): the same sign as for S.
    const Matrix3<T> r = detail::scaleByPowerOfTwo(*n, -e);
    if (!isFinite(r)) {
        return std::nullopt;
    }
    const Vector3<T> u = -(r * t);
    if (!isFinite(u)) {
        return std::nullopt;
    }
    return Matrix4<T>::fromAffine(r, u);
}

}  // namespace arnsf::math
