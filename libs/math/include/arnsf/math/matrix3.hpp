// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// 3×3 matrix with column-major storage (TECHNICAL_SPECIFICATION §8.1, §8.4).
///
/// - Not an aggregate: storage is private; construct with the named factories.
///   A default-constructed matrix is the zero matrix.
/// - `m(row, col)` accesses an element (zero-based). `data()` returns the 9
///   elements column by column: `data()[col * 3 + row] == m(row, col)`.
/// - Column-vector convention: `M * v`.

#include <arnsf/core/assert.hpp>
#include <arnsf/math/scalar.hpp>
#include <arnsf/math/vector3.hpp>

#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <optional>
#include <type_traits>

namespace arnsf::math {

template <std::floating_point T>
class Matrix3 {
public:
    /// Zero matrix.
    constexpr Matrix3() noexcept = default;

    [[nodiscard]] static constexpr Matrix3 zero() noexcept { return Matrix3{}; }

    [[nodiscard]] static constexpr Matrix3 identity() noexcept { return diagonal(Vector3<T>{T{1}, T{1}, T{1}}); }

    [[nodiscard]] static constexpr Matrix3 diagonal(const Vector3<T>& d) noexcept {
        Matrix3 m;
        m.m_elements[0] = d.x;
        m.m_elements[4] = d.y;
        m.m_elements[8] = d.z;
        return m;
    }

    [[nodiscard]] static constexpr Matrix3 fromColumns(const Vector3<T>& c0, const Vector3<T>& c1,
                                                       const Vector3<T>& c2) noexcept {
        Matrix3 m;
        m.m_elements = {c0.x, c0.y, c0.z, c1.x, c1.y, c1.z, c2.x, c2.y, c2.z};
        return m;
    }

    [[nodiscard]] static constexpr Matrix3 fromRows(const Vector3<T>& r0, const Vector3<T>& r1,
                                                    const Vector3<T>& r2) noexcept {
        Matrix3 m;
        m.m_elements = {r0.x, r1.x, r2.x, r0.y, r1.y, r2.y, r0.z, r1.z, r2.z};
        return m;
    }

    /// Element access. Precondition (asserted): `row < 3 && col < 3`.
    [[nodiscard]] constexpr T& operator()(std::size_t row, std::size_t col) {
        ARNSF_ASSERT(row < 3 && col < 3);
        return m_elements[col * 3 + row];
    }
    /// Element access. Precondition (asserted): `row < 3 && col < 3`.
    [[nodiscard]] constexpr const T& operator()(std::size_t row, std::size_t col) const {
        ARNSF_ASSERT(row < 3 && col < 3);
        return m_elements[col * 3 + row];
    }

    /// Column `i`. Precondition (asserted): `i < 3`.
    [[nodiscard]] constexpr Vector3<T> column(std::size_t i) const {
        ARNSF_ASSERT(i < 3);
        return {m_elements[i * 3], m_elements[i * 3 + 1], m_elements[i * 3 + 2]};
    }

    /// Row `i`. Precondition (asserted): `i < 3`.
    [[nodiscard]] constexpr Vector3<T> row(std::size_t i) const {
        ARNSF_ASSERT(i < 3);
        return {m_elements[i], m_elements[3 + i], m_elements[6 + i]};
    }

    /// Replaces column `i`. Precondition (asserted): `i < 3`.
    constexpr void setColumn(std::size_t i, const Vector3<T>& v) {
        ARNSF_ASSERT(i < 3);
        m_elements[i * 3] = v.x;
        m_elements[i * 3 + 1] = v.y;
        m_elements[i * 3 + 2] = v.z;
    }

    /// The 9 elements in column-major order.
    [[nodiscard]] constexpr T* data() noexcept { return m_elements.data(); }
    /// The 9 elements in column-major order.
    [[nodiscard]] constexpr const T* data() const noexcept { return m_elements.data(); }

    /// Exact element-wise IEEE equality.
    [[nodiscard]] friend constexpr bool operator==(const Matrix3&, const Matrix3&) noexcept = default;

private:
    std::array<T, 9> m_elements{};
};

using Matrix3f = Matrix3<float>;
using Matrix3d = Matrix3<double>;

static_assert(!std::is_aggregate_v<Matrix3d>);
static_assert(std::is_trivially_copyable_v<Matrix3d> && std::is_standard_layout_v<Matrix3d>);
static_assert(sizeof(Matrix3f) == 9 * sizeof(float) && sizeof(Matrix3d) == 9 * sizeof(double));

template <std::floating_point T>
[[nodiscard]] constexpr Vector3<T> operator*(const Matrix3<T>& m, const Vector3<T>& v) noexcept {
    const T* e = m.data();
    return {e[0] * v.x + e[3] * v.y + e[6] * v.z, e[1] * v.x + e[4] * v.y + e[7] * v.z,
            e[2] * v.x + e[5] * v.y + e[8] * v.z};
}

template <std::floating_point T>
[[nodiscard]] constexpr Matrix3<T> operator*(const Matrix3<T>& a, const Matrix3<T>& b) noexcept {
    return Matrix3<T>::fromColumns(a * b.column(0), a * b.column(1), a * b.column(2));
}

template <std::floating_point T>
[[nodiscard]] constexpr Matrix3<T> operator+(const Matrix3<T>& a, const Matrix3<T>& b) noexcept {
    Matrix3<T> r;
    for (std::size_t i = 0; i < 9; ++i) {
        r.data()[i] = a.data()[i] + b.data()[i];
    }
    return r;
}

template <std::floating_point T>
[[nodiscard]] constexpr Matrix3<T> operator-(const Matrix3<T>& a, const Matrix3<T>& b) noexcept {
    Matrix3<T> r;
    for (std::size_t i = 0; i < 9; ++i) {
        r.data()[i] = a.data()[i] - b.data()[i];
    }
    return r;
}

template <std::floating_point T>
[[nodiscard]] constexpr Matrix3<T> operator*(const Matrix3<T>& m, T s) noexcept {
    Matrix3<T> r;
    for (std::size_t i = 0; i < 9; ++i) {
        r.data()[i] = m.data()[i] * s;
    }
    return r;
}

template <std::floating_point T>
[[nodiscard]] constexpr Matrix3<T> operator*(T s, const Matrix3<T>& m) noexcept {
    return m * s;
}

template <std::floating_point T>
[[nodiscard]] constexpr Matrix3<T> transpose(const Matrix3<T>& m) noexcept {
    return Matrix3<T>::fromRows(m.column(0), m.column(1), m.column(2));
}

template <std::floating_point T>
[[nodiscard]] constexpr T determinant(const Matrix3<T>& m) noexcept {
    return dot(m.column(0), cross(m.column(1), m.column(2)));
}

template <std::floating_point T>
[[nodiscard]] bool isFinite(const Matrix3<T>& m) noexcept {
    for (std::size_t i = 0; i < 9; ++i) {
        if (!isFinite(m.data()[i])) {
            return false;
        }
    }
    return true;
}

/// Element-wise `approxEqual` (see scalar.hpp).
template <std::floating_point T>
[[nodiscard]] bool approxEqual(const Matrix3<T>& a, const Matrix3<T>& b, T absTol, T relTol) noexcept {
    for (std::size_t i = 0; i < 9; ++i) {
        if (!approxEqual(a.data()[i], b.data()[i], absTol, relTol)) {
            return false;
        }
    }
    return true;
}

namespace detail {
/// ∞-norm (maximum absolute row sum), used for the condition number κ∞.
template <std::floating_point T>
[[nodiscard]] T infinityNorm(const Matrix3<T>& m) noexcept {
    T best{0};
    for (std::size_t r = 0; r < 3; ++r) {
        const Vector3<T> row = m.row(r);
        best = std::max(best, std::abs(row.x) + std::abs(row.y) + std::abs(row.z));
    }
    return best;
}

/// Adjugate divided by the determinant; no checks.
template <std::floating_point T>
[[nodiscard]] Matrix3<T> inverseUnchecked(const Matrix3<T>& m, T det) noexcept {
    const Vector3<T> c0 = m.column(0);
    const Vector3<T> c1 = m.column(1);
    const Vector3<T> c2 = m.column(2);
    // Rows of the inverse are the cross products of column pairs divided by det.
    return Matrix3<T>::fromRows(cross(c1, c2) / det, cross(c2, c0) / det, cross(c0, c1) / det);
}
}  // namespace detail

/// Inverse, or `std::nullopt` if any of the following holds:
/// - the computed `det(m)` is not a normal number (zero, subnormal, ±∞ or NaN);
/// - an element of the computed inverse is ±∞ or NaN;
/// - the computed `κ∞ = ‖m‖∞ · ‖m⁻¹‖∞` is not `<= maxCondition` (default
///   `1/√ε`); a norm or product that overflows gives ±∞ or NaN here.
///
/// The condition limit is relative, but the determinant test is not: a matrix
/// whose determinant falls below the normal range is rejected even if it is
/// well conditioned (for `s·I`, about `s < 2.3e-13` for `float` and
/// `s < 2.8e-103` for `double`). A returned value is not proof that `m` is
/// invertible, and its accuracy is UNVERIFIED.
template <std::floating_point T>
[[nodiscard]] std::optional<Matrix3<T>> tryInverse(const Matrix3<T>& m,
                                                   T maxCondition = defaultMaxCondition<T>()) noexcept {
    const T det = determinant(m);
    if (!std::isnormal(det)) {  // Subnormal det is rejected: it can be badly rounded.
        return std::nullopt;
    }
    const Matrix3<T> inv = detail::inverseUnchecked(m, det);
    if (!isFinite(inv)) {  // Must precede the norm: std::max in it would drop a NaN.
        return std::nullopt;
    }
    const T condition = detail::infinityNorm(m) * detail::infinityNorm(inv);
    if (!(condition <= maxCondition)) {  // Also rejects NaN.
        return std::nullopt;
    }
    return inv;
}

/// Inverse. Precondition: `tryInverse(m)` accepts `m`. Level 1 asserts that the
/// computed `det(m)` is a normal number; level 2 also asserts that the computed
/// inverse is finite and `κ∞ ≤ 1/√ε`.
template <std::floating_point T>
[[nodiscard]] Matrix3<T> inverse(const Matrix3<T>& m) {
    const T det = determinant(m);
    ARNSF_ASSERT(std::isnormal(det));
    const Matrix3<T> inv = detail::inverseUnchecked(m, det);
    ARNSF_ASSERT_EXPENSIVE(isFinite(inv) &&
                           detail::infinityNorm(m) * detail::infinityNorm(inv) <= defaultMaxCondition<T>());
    return inv;
}

}  // namespace arnsf::math
