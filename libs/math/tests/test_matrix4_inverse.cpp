// SPDX-License-Identifier: Apache-2.0
//
// Matrix4 inversion: tryInverse, inverse and tryAffineInverse (TECHNICAL_SPECIFICATION §8.4.4,
// §8.4.7; ADR-037). This file is built twice: with contraction off (arnsf_math_tests) and with
// contraction effective (arnsf_math_contraction_tests, ARNSF_TEST_CONTRACTION_EFFECTIVE).
// Exact equality between two separate calls is asserted with contraction off; with contraction
// effective only for inputs whose arithmetic is exact. Inverse accuracy and condition-estimate
// accuracy are UNVERIFIED (ADR-035): tolerances are checks, not guarantees.

#include <arnsf/math/matrix4.hpp>

#include "matrix4_fusion_case.hpp"

#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

#if defined(__x86_64__) || defined(_M_X64)
#include <xmmintrin.h>
#define ARNSF_TEST_HAS_MXCSR 1
#endif

using namespace arnsf::math;
using arnsf_test::epsilons;

static_assert(noexcept(tryInverse(Matrix4d{})) && noexcept(tryAffineInverse(Matrix4d{})));
static_assert(!noexcept(inverse(Matrix4d{})));  // narrow contract (§6.4)
static_assert(std::is_same_v<decltype(tryInverse(Matrix4f{})), std::optional<Matrix4f>>);
static_assert(std::is_same_v<decltype(tryAffineInverse(Matrix4f{})), std::optional<Matrix4f>>);

namespace {

template <class T>
constexpr T kMax = std::numeric_limits<T>::max();

template <class T>
Matrix4<T> scaledBy(const Matrix4<T>& m, int k) {
    Matrix4<T> r;
    for (std::size_t i = 0; i < 16; ++i) {
        r.data()[i] = std::scalbn(m.data()[i], k);
    }
    return r;
}

template <class T>
Matrix4<T> powerOfTwoIdentity(int k) {
    return scaledBy(Matrix4<T>::identity(), k);
}

template <class T>
Matrix4<T> diagonalWithLast(T d) {
    return Matrix4<T>::diagonal({T{1}, T{1}, T{1}, d});
}

// A unimodular integer matrix (det 1) whose inverse is also integer. All 48 products of the
// adjugate numerators are non-zero, so a wrong index or sign changes an element of the inverse.
// All arithmetic of the procedure is exact for it, with or without contraction.
template <class T>
Matrix4<T> unimodular() {
    return Matrix4<T>::fromRows({T{1}, T{2}, T{1}, T{2}}, {T{1}, T{3}, T{3}, T{1}}, {T{-1}, T{-3}, T{-2}, T{-2}},
                                {T{1}, T{1}, T{-2}, T{5}});
}
template <class T>
Matrix4<T> unimodularInverse() {
    return Matrix4<T>::fromRows({T{5}, T{-1}, T{2}, T{-1}}, {T{1}, T{-3}, T{-3}, T{-1}}, {T{-2}, T{3}, T{2}, T{1}},
                                {T{-2}, T{2}, T{1}, T{1}});
}

// ---- Exact arithmetic for the residual of an accepted result ----------------------------------

// Exact sum of doubles as a non-overlapping expansion (Shewchuk's grow-expansion with the
// two-sum of Knuth). Only additions, so contraction cannot change it.
class ExactSum {
public:
    void add(double x) {
        std::vector<double> next;
        for (const double y : m_parts) {
            const double high = x + y;
            const double bv = high - x;
            const double low = (x - (high - bv)) + (y - bv);
            if (low != 0.0) {
                next.push_back(low);
            }
            x = high;
        }
        next.push_back(x);
        m_parts = std::move(next);
    }
    // Exact while the error term of the product does not underflow.
    void addProduct(double a, double b) {
        volatile double stored = a * b;  // keeps the rounded product out of any fusion
        const double product = stored;
        add(std::fma(a, b, -product));
        add(product);
    }
    [[nodiscard]] int sign() const {
        for (auto it = m_parts.rbegin(); it != m_parts.rend(); ++it) {
            if (*it != 0.0) {
                return *it > 0.0 ? 1 : -1;
            }
        }
        return 0;
    }
    [[nodiscard]] const std::vector<double>& parts() const { return m_parts; }

private:
    std::vector<double> m_parts;
};

// True iff the exact ||a·b - I||_inf is below 1.
template <class T>
bool exactResidualBelowOne(const Matrix4<T>& a, const Matrix4<T>& b) {
    for (std::size_t row = 0; row < 4; ++row) {
        ExactSum rowSum;
        for (std::size_t col = 0; col < 4; ++col) {
            ExactSum element;
            for (std::size_t k = 0; k < 4; ++k) {
                element.addProduct(static_cast<double>(a(row, k)), static_cast<double>(b(k, col)));
            }
            element.add(row == col ? -1.0 : 0.0);
            const double sign = element.sign() < 0 ? -1.0 : 1.0;
            for (const double part : element.parts()) {
                rowSum.add(sign * part);
            }
        }
        rowSum.add(-1.0);
        if (rowSum.sign() >= 0) {
            return false;
        }
    }
    return true;
}

// Requires the accepted-result property for m·R and for B·N, B = m·2^-e and N = R·2^e.
template <class T>
void requireExactResidual(const Matrix4<T>& m, const Matrix4<T>& inv) {
    REQUIRE(exactResidualBelowOne(m, inv));
    T largest{0};
    for (std::size_t i = 0; i < 16; ++i) {
        largest = std::fmax(largest, std::abs(m.data()[i]));
    }
    const int e = std::ilogb(largest);
    REQUIRE(exactResidualBelowOne(scaledBy(m, -e), scaledBy(inv, e)));
}

// Sum of `rank` outer products of integer vectors: exactly representable and exactly singular.
template <class T>
Matrix4<T> singularIntegers(arnsf_test::DeterministicRng& rng, int rank) {
    // Entries of one vector are at most 2^11 (float) or 2^25 (double), so that sums of three
    // products stay below 2^24 or 2^53.
    const double range = std::is_same_v<T, float> ? 2048.0 : 33554432.0;
    std::array<std::array<double, 4>, 4> sum{};
    for (int l = 0; l < rank; ++l) {
        std::array<double, 4> u{};
        std::array<double, 4> v{};
        for (std::size_t i = 0; i < 4; ++i) {
            u[i] = std::trunc(rng.uniform(-range, range));
            v[i] = std::trunc(rng.uniform(-range, range));
        }
        for (std::size_t r = 0; r < 4; ++r) {
            for (std::size_t c = 0; c < 4; ++c) {
                sum[r][c] += u[r] * v[c];
            }
        }
    }
    Matrix4<T> m;
    for (std::size_t r = 0; r < 4; ++r) {
        for (std::size_t c = 0; c < 4; ++c) {
            m(r, c) = static_cast<T>(sum[r][c]);
        }
    }
    return m;
}

template <class T>
Matrix4<T> diagonallyDominant(arnsf_test::DeterministicRng& rng) {
    Matrix4<T> m;
    for (std::size_t i = 0; i < 16; ++i) {
        m.data()[i] = static_cast<T>(rng.uniform(-1.0, 1.0));
    }
    for (std::size_t i = 0; i < 4; ++i) {
        m(i, i) += m(i, i) < T{0} ? T{-4} : T{4};
    }
    return m;
}

}  // namespace

// ---- tryInverse and inverse --------------------------------------------------------------------

TEMPLATE_TEST_CASE("Matrix4 inverse: integer matrix with an integer inverse (exact, every adjugate term)",
                   "[matrix4][inverse]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const M m = unimodular<T>();
    const M expected = unimodularInverse<T>();
    REQUIRE(m * expected == M::identity());  // the fixture itself
    REQUIRE(tryInverse(m) == std::optional<M>{expected});
    REQUIRE(tryInverse(expected) == std::optional<M>{m});
    REQUIRE(tryInverse(transpose(m)) == std::optional<M>{transpose(expected)});
    REQUIRE(inverse(m) == expected);
    requireExactResidual(m, expected);
    REQUIRE(tryInverse(M::identity()) == std::optional<M>{M::identity()});
}

TEMPLATE_TEST_CASE("Matrix4 tryInverse(m)*m == I on diagonally dominant matrices (empirical sanity check)",
                   "[matrix4][inverse]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    arnsf_test::DeterministicRng rng(501U);
    for (int i = 0; i < 500; ++i) {
        const M m = diagonallyDominant<T>(rng);
        const std::optional<M> inv = tryInverse(m);
        REQUIRE(inv.has_value());
        // An empirical check of the left residual R·m, which the certificate does not bound.
        // The condition numbers here are small; 256 eps is not derived and not a guarantee.
        REQUIRE(approxEqual(*inv * m, M::identity(), epsilons(T{256}), T{0}));
        requireExactResidual(m, *inv);
#if !defined(ARNSF_TEST_CONTRACTION_EFFECTIVE)
        REQUIRE(inverse(m) == *inv);
#endif
    }
}

TEMPLATE_TEST_CASE("Matrix4 tryInverse rejects zero, rank-deficient and non-finite matrices", "[matrix4][inverse]",
                   float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const std::array<T, 2> limits{defaultMaxCondition<T>(), kMax<T>};
    const M rank1 = M::fromRows({T{1}, T{2}, T{3}, T{4}}, {T{2}, T{4}, T{6}, T{8}}, {T{3}, T{6}, T{9}, T{12}},
                                {T{4}, T{8}, T{12}, T{16}});
    const M rank2 = M::fromRows({T{1}, T{2}, T{3}, T{4}}, {T{5}, T{6}, T{7}, T{8}}, {T{9}, T{10}, T{11}, T{12}},
                                {T{13}, T{14}, T{15}, T{16}});
    const M rank3 = M::fromRows({T{1}, T{2}, T{3}, T{4}}, {T{5}, T{6}, T{7}, T{8}}, {T{2}, T{0}, T{1}, T{3}},
                                {T{6}, T{8}, T{10}, T{12}});
    for (const T limit : limits) {
        REQUIRE_FALSE(tryInverse(M::zero(), limit).has_value());
        REQUIRE_FALSE(tryInverse(M::zero() * T{-1}, limit).has_value());  // all -0
        REQUIRE_FALSE(tryInverse(rank1, limit).has_value());
        REQUIRE_FALSE(tryInverse(rank2, limit).has_value());
        REQUIRE_FALSE(tryInverse(rank3, limit).has_value());
        for (std::size_t i = 0; i < 16; ++i) {
            for (const T bad : {std::numeric_limits<T>::quiet_NaN(), std::numeric_limits<T>::infinity(),
                                -std::numeric_limits<T>::infinity()}) {
                M m = M::identity();
                m.data()[i] = bad;
                REQUIRE_FALSE(tryInverse(m, limit).has_value());
            }
        }
    }
}

TEMPLATE_TEST_CASE("Matrix4 tryInverse: exactly singular matrices with a non-zero computed determinant",
                   "[matrix4][inverse]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    arnsf_test::DeterministicRng rng(502U);
    std::array<int, 3> nonZeroDeterminant{};
    for (int rank = 1; rank <= 3; ++rank) {
        for (int i = 0; i < 2000; ++i) {
            const M m = singularIntegers<T>(rng, rank);
            if (determinant(m) != T{0}) {
                ++nonZeroDeterminant[static_cast<std::size_t>(rank - 1)];
            }
            REQUIRE_FALSE(tryInverse(m).has_value());
            REQUIRE_FALSE(tryInverse(m, kMax<T>).has_value());  // the guard and residual alone
        }
    }
    CAPTURE(nonZeroDeterminant[0], nonZeroDeterminant[1], nonZeroDeterminant[2]);
    // The cases are meaningful only if rounding does produce non-zero determinants. For rank 1
    // the two products of every minor have the same exact value, so without contraction the
    // computed determinant is always 0.
    REQUIRE(nonZeroDeterminant[1] > 0);
    REQUIRE(nonZeroDeterminant[2] > 0);
#if defined(ARNSF_TEST_CONTRACTION_EFFECTIVE)
    // With fusion one product of a minor is left unrounded, so the minor is the rounding error of
    // the other: non-zero unless that product is exact. The language permits fusion without
    // requiring it here; this fails if the rank-1 case would be vacuous.
    REQUIRE(nonZeroDeterminant[0] > 0);
#else
    REQUIRE(nonZeroDeterminant[0] == 0);
    // ARNSF's own compile flags leave the minors unfused (the fusion probe shows the opposite).
    REQUIRE(determinant(arnsf_test::fusionMatrix<T>()) == T{0});
#endif
    REQUIRE_FALSE(tryInverse(arnsf_test::fusionMatrix<T>(), kMax<T>).has_value());
}

TEMPLATE_TEST_CASE("Matrix4 tryInverse: every accepted result has an exact residual below 1", "[matrix4][inverse]",
                   float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    arnsf_test::DeterministicRng rng(503U);
    int accepted = 0;
    int rejected = 0;
    for (int i = 0; i < 4000; ++i) {
        // Row 3 is a combination of rows 0 and 1 plus a perturbation of size 2^-k: from well
        // conditioned to numerically singular.
        M m = diagonallyDominant<T>(rng);
        const int k = i % (std::is_same_v<T, float> ? 30 : 60);
        const T delta = std::ldexp(T{1}, -k);
        for (std::size_t c = 0; c < 4; ++c) {
            m(3, c) = (m(0, c) + m(1, c)) + delta * static_cast<T>(rng.uniform(-1.0, 1.0));
        }
        for (const T limit : {defaultMaxCondition<T>(), kMax<T>}) {
            const std::optional<M> inv = tryInverse(m, limit);
            if (inv.has_value()) {
                ++accepted;
                requireExactResidual(m, *inv);
            } else {
                ++rejected;
            }
        }
    }
    REQUIRE(accepted > 100);
    REQUIRE(rejected > 100);
}

TEMPLATE_TEST_CASE("Matrix4 tryInverse: the condition limit, default and caller", "[matrix4][inverse]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    // For diag(1,1,1,d), d a power of two, the computed condition number is exactly 1/d.
    // Default limit 1/sqrt(eps): about 2896 (float, between 2^11 and 2^12), 2^26 (double).
    const int lastAccepted = std::is_same_v<T, float> ? 11 : 26;
    REQUIRE(tryInverse(diagonalWithLast(std::ldexp(T{1}, -lastAccepted))).has_value());
    REQUIRE_FALSE(tryInverse(diagonalWithLast(std::ldexp(T{1}, -lastAccepted - 1))).has_value());
    // A caller limit, on each side of kappa = 8.
    const M m = diagonalWithLast(T(0.125));
    REQUIRE(tryInverse(m, T{8}).has_value());
    REQUIRE(tryInverse(m, T{16}).has_value());
    REQUIRE_FALSE(tryInverse(m, std::nextafter(T{8}, T{0})).has_value());
    REQUIRE_FALSE(tryInverse(m, T{4}).has_value());
    // Kappa of the identity is 1: a limit of 0.5 rejects it, the largest finite value accepts it.
    REQUIRE_FALSE(tryInverse(M::identity(), T(0.5)).has_value());
    REQUIRE(tryInverse(M::identity(), kMax<T>) == std::optional<M>{M::identity()});
}

TEMPLATE_TEST_CASE("Matrix4 inversion: invalid maxCondition gives nullopt on the identity", "[matrix4][inverse]", float,
                   double) {
    using T = TestType;
    using M = Matrix4<T>;
    const T inf = std::numeric_limits<T>::infinity();
    for (const T limit : {std::numeric_limits<T>::quiet_NaN(), inf, -inf, T{0}, -T{0}, T{-1}, -kMax<T>}) {
        REQUIRE_FALSE(tryInverse(M::identity(), limit).has_value());
        REQUIRE_FALSE(tryAffineInverse(M::identity(), limit).has_value());
    }
    // Every finite positive value is a valid argument.
    REQUIRE(tryInverse(M::identity(), kMax<T>).has_value());
    REQUIRE(tryAffineInverse(M::identity(), kMax<T>).has_value());
    REQUIRE_FALSE(tryInverse(M::identity(), std::numeric_limits<T>::denorm_min()).has_value());
}

TEMPLATE_TEST_CASE("Matrix4 tryInverse: scaling m by 2^k scales the inverse by 2^-k", "[matrix4][inverse]", float,
                   double) {
    using T = TestType;
    using M = Matrix4<T>;
    // Includes magnitudes where determinant(m·2^k) is zero or infinite.
    const std::array<int, 4> exponents =
        std::is_same_v<T, float> ? std::array<int, 4>{-100, -3, 5, 110} : std::array<int, 4>{-960, -3, 5, 1000};
    for (const int k : exponents) {
        INFO("k = " << k);
        const M scaled = scaledBy(unimodular<T>(), k);
        REQUIRE(tryInverse(scaled) == std::optional<M>{scaledBy(unimodularInverse<T>(), -k)});
#if !defined(ARNSF_TEST_CONTRACTION_EFFECTIVE)
        // A matrix whose determinant is not a power of two, so the divisions round.
        const M g = M::fromRows({T{2}, T{1}, T{3}, T{1}}, {T{1}, T{4}, T{2}, T{3}}, {T{3}, T{2}, T{5}, T{1}},
                                {T{1}, T{3}, T{1}, T{6}});
        const std::optional<M> base = tryInverse(g);
        REQUIRE(base.has_value());
        REQUIRE(tryInverse(scaledBy(g, k)) == std::optional<M>{scaledBy(*base, -k)});
#endif
    }
    REQUIRE(determinant(powerOfTwoIdentity<T>(exponents[0])) == T{0});
    REQUIRE(std::isinf(determinant(powerOfTwoIdentity<T>(exponents[3]))));
}

TEMPLATE_TEST_CASE("Matrix4 tryInverse: the exponent range of OB-3", "[matrix4][inverse]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const int low = std::is_same_v<T, float> ? -103 : -970;
    const int high = std::is_same_v<T, float> ? 119 : 1015;
    REQUIRE(tryInverse(powerOfTwoIdentity<T>(low)) == std::optional<M>{powerOfTwoIdentity<T>(-low)});
    REQUIRE(tryInverse(powerOfTwoIdentity<T>(high)) == std::optional<M>{powerOfTwoIdentity<T>(-high)});
    REQUIRE_FALSE(tryInverse(powerOfTwoIdentity<T>(low - 1), kMax<T>).has_value());
    REQUIRE_FALSE(tryInverse(powerOfTwoIdentity<T>(high + 1), kMax<T>).has_value());
    // The largest element decides: a smaller one does not.
    M mixed = powerOfTwoIdentity<T>(high);
    mixed(3, 3) = std::ldexp(T{1}, high - 2);
    REQUIRE(tryInverse(mixed).has_value());
    REQUIRE_FALSE(tryInverse(M::identity() * std::numeric_limits<T>::denorm_min(), kMax<T>).has_value());
    REQUIRE_FALSE(tryInverse(M::identity() * kMax<T>, kMax<T>).has_value());
}

TEMPLATE_TEST_CASE("Matrix4 tryInverse: a non-finite adjugate quotient rejects", "[matrix4][inverse]", float, double) {
    using T = TestType;
    // 1/d overflows: d is subnormal.
    const T d = std::ldexp(T{1}, std::is_same_v<T, float> ? -140 : -1060);
    REQUIRE_FALSE(tryInverse(diagonalWithLast(d), kMax<T>).has_value());
}

// ---- The shared tail, by injection of B and N --------------------------------------------------

TEMPLATE_TEST_CASE("Matrix4 residual certificate rejects an F1-type matrix (injected B and N)", "[matrix4][inverse]",
                   float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    // F1-type: a singular B whose adjugate is computed as zero. The condition estimate is then
    // 0, so every earlier test of the tail passes; only the residual (B·0 - I, norm 1) rejects.
    // This tests the wiring, not that the compiled adjugate reproduces F1.
    const M singular = M::fromRows({T{1}, T{1}, T{1}, T{1}}, {T{1}, T{1}, T{1}, T{1}}, {T{1}, T{1}, T{1}, T{1}},
                                   {T{1}, T{1}, T{1}, T{1}});
    REQUIRE(detail::infinityNorm(singular) * detail::infinityNorm(M::zero()) == T{0});
    REQUIRE_FALSE(detail::inverseTail(singular, M::zero(), 0, kMax<T>).has_value());
    // Controls: the same function accepts a correct pair and applies the exponent.
    REQUIRE(detail::inverseTail(M::identity(), M::identity(), 0, kMax<T>) == std::optional<M>{M::identity()});
    REQUIRE(detail::inverseTail(M::identity(), M::identity(), 3, kMax<T>) ==
            std::optional<M>{powerOfTwoIdentity<T>(-3)});
    REQUIRE(detail::inverseTail(M::identity(), M::identity(), -3, kMax<T>) ==
            std::optional<M>{powerOfTwoIdentity<T>(3)});
    REQUIRE_FALSE(detail::inverseTail(M::identity(), M::identity(), 0, T(0.5)).has_value());
    // A NaN in any row of B rejects, not only in row 0.
    for (std::size_t row = 0; row < 4; ++row) {
        INFO("row " << row);
        M withNan = M::identity();
        withNan(row, row) = std::numeric_limits<T>::quiet_NaN();
        REQUIRE(std::isnan(detail::infinityNorm(withNan)));
        REQUIRE_FALSE(detail::inverseTail(withNan, M::identity(), 0, kMax<T>).has_value());
    }
    // A result that overflows in the final rescaling is rejected (step 20).
    REQUIRE_FALSE(detail::inverseTail(M::identity(), M::identity(), -2000, kMax<T>).has_value());
}

TEMPLATE_TEST_CASE("Matrix4 residual certificate: each side of rho = 1/2 (injected B and N)", "[matrix4][inverse]",
                   float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const M b = M::identity();
    const auto accepts = [&b](const M& n) { return detail::inverseTail(b, n, 0, kMax<T>).has_value(); };
    const T eps = std::numeric_limits<T>::epsilon();
    // R̂ = N - I, exact for these values.
    REQUIRE(accepts(diagonalWithLast(T(0.5))));
    REQUIRE_FALSE(accepts(diagonalWithLast(T(0.5) - eps / T{2})));
    REQUIRE(accepts(diagonalWithLast(T(1.5))));
    REQUIRE_FALSE(accepts(diagonalWithLast(T(1.5) + eps)));
    // The norm is the maximum row sum: two elements of 0.3 in one row reject (0.6), in one
    // column accept (0.3). The deciding row is tried first and last.
    for (const std::size_t row : {std::size_t{0}, std::size_t{3}}) {
        INFO("row " << row);
        const std::size_t first = row == 0 ? 1 : 0;
        M n = M::identity();
        n(row, first) = T(0.25);
        n(row, 2) = T(0.25);
        REQUIRE(accepts(n));  // exactly 0.5
        n(row, first) = T(0.3);
        n(row, 2) = T(0.3);
        REQUIRE_FALSE(accepts(n));
    }
    M column = M::identity();
    column(0, 1) = T(0.3);
    column(2, 1) = T(0.3);
    REQUIRE(accepts(column));
}

TEMPLATE_TEST_CASE("Matrix4 condition guard: each side of kappa = 1/(16 eps); a larger limit does not widen it",
                   "[matrix4][inverse]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const int guardExponent = std::is_same_v<T, float> ? 19 : 48;
    const T atGuard = std::ldexp(T{1}, -guardExponent);  // kappa = 1/(16 eps) exactly
    const std::optional<M> inv = tryInverse(diagonalWithLast(atGuard), kMax<T>);
    REQUIRE(inv.has_value());
    requireExactResidual(diagonalWithLast(atGuard), *inv);
    const T beyond = atGuard * (T{1} - std::ldexp(T{1}, std::is_same_v<T, float> ? -20 : -40));
    REQUIRE_FALSE(tryInverse(diagonalWithLast(beyond), kMax<T>).has_value());
    REQUIRE_FALSE(tryInverse(diagonalWithLast(atGuard / T{2}), kMax<T>).has_value());
    REQUIRE_FALSE(tryInverse(diagonalWithLast(atGuard / T{2}), T(1e30)).has_value());
}

// ---- tryAffineInverse ---------------------------------------------------------------------------

TEMPLATE_TEST_CASE("Matrix4 tryAffineInverse: exact inverse of a non-symmetric affine matrix", "[matrix4][affine]",
                   float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const M m = M::fromAffine(Matrix3<T>::fromRows({T{1}, T{1}, T{0}}, {T{0}, T{1}, T{1}}, {T{0}, T{0}, T{1}}),
                              {T{1}, T{2}, T{3}});
    const M expected = M::fromRows({T{1}, T{-1}, T{1}, T{-2}}, {T{0}, T{1}, T{-1}, T{1}}, {T{0}, T{0}, T{1}, T{-3}},
                                   {T{0}, T{0}, T{0}, T{1}});
    REQUIRE(tryAffineInverse(m) == std::optional<M>{expected});
    REQUIRE(m * expected == M::identity());
    // Scaling A by 2^k scales the inverse linear part and translation by 2^-k (same exponent sign).
    const M scaled = M::fromAffine(linearPart(m) * T{8}, translationPart(m));
    const M scaledExpected = M::fromAffine(linearPart(expected) * T(0.125), translationPart(expected) * T(0.125));
    REQUIRE(tryAffineInverse(scaled) == std::optional<M>{scaledExpected});
}

TEMPLATE_TEST_CASE("Matrix4 tryAffineInverse succeeds for a large translation where tryInverse rejects",
                   "[matrix4][affine]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const T length = std::is_same_v<T, float> ? T(1e3) : T(1e6);  // kappa about length^2
    const M m = M::fromTranslation({length, T{0}, T{0}});
    REQUIRE_FALSE(tryInverse(m).has_value());
    REQUIRE(tryAffineInverse(m) == std::optional<M>{M::fromTranslation({-length, T{0}, T{0}})});
}

TEMPLATE_TEST_CASE("Matrix4 tryAffineInverse rejects zero, singular, non-affine and non-finite input",
                   "[matrix4][affine]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const T inf = std::numeric_limits<T>::infinity();
    const T nan = std::numeric_limits<T>::quiet_NaN();
    REQUIRE_FALSE(tryAffineInverse(M::fromAffine(Matrix3<T>::zero(), {T{1}, T{2}, T{3}})).has_value());
    REQUIRE_FALSE(tryAffineInverse(M::zero()).has_value());  // not affine
    // Singular A with small integers: all intermediates are exact, so det is exactly 0 with and
    // without contraction. A general singular A is not promised to be rejected (§8.4.4).
    const Matrix3<T> singular = Matrix3<T>::fromRows({T{1}, T{2}, T{3}}, {T{4}, T{5}, T{6}}, {T{5}, T{7}, T{9}});
    REQUIRE_FALSE(tryAffineInverse(M::fromAffine(singular, Vector3<T>{}), kMax<T>).has_value());
    for (std::size_t col = 0; col < 4; ++col) {
        M m = M::identity();
        m(3, col) = col == 3 ? T{2} : T{1};
        REQUIRE_FALSE(tryAffineInverse(m).has_value());
    }
    for (std::size_t i = 0; i < 16; ++i) {
        for (const T bad : {nan, inf, -inf}) {
            M m = M::identity();
            m.data()[i] = bad;
            REQUIRE_FALSE(tryAffineInverse(m).has_value());
        }
    }
    // The condition limit applies to the scaled A.
    const M illConditioned = M::fromScale({T{1}, T{1}, std::ldexp(T{1}, std::is_same_v<T, float> ? -13 : -28)});
    REQUIRE_FALSE(tryAffineInverse(illConditioned).has_value());
    REQUIRE(tryAffineInverse(illConditioned, kMax<T>).has_value());
}

TEMPLATE_TEST_CASE("Matrix4 tryAffineInverse: A = 2^k I is inverted exactly", "[matrix4][affine]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const int small = std::is_same_v<T, float> ? -50 : -400;  // det(A) is 0 unscaled
    const int large = std::is_same_v<T, float> ? 43 : 400;    // det(A) is infinite unscaled
    for (const int k : {small, -1, 0, 7, large}) {
        INFO("k = " << k);
        const T s = std::ldexp(T{1}, k);
        const T r = std::ldexp(T{1}, -k);
        REQUIRE(tryAffineInverse(M::fromScale({s, s, s})) == std::optional<M>{M::fromScale({r, r, r})});
    }
    const T s = std::ldexp(T{1}, small);
    REQUIRE(determinant(linearPart(M::fromScale({s, s, s}))) == T{0});
    // Elements of A below the range of the Matrix4 exponent check are accepted here.
    const T tiny = std::numeric_limits<T>::min() * T{2};
    REQUIRE(tryAffineInverse(M::fromScale({tiny, tiny, tiny})).has_value());
}

TEMPLATE_TEST_CASE("Matrix4 tryAffineInverse: a non-finite result gives nullopt", "[matrix4][affine]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const int k = std::is_same_v<T, float> ? 100 : 600;
    const T small = std::ldexp(T{1}, -k);
    const T big = std::ldexp(T{1}, k);
    // u = -(R t) = -(2^k · 2^k) overflows.
    const M overflowingTranslation = M::fromAffine(Matrix3<T>::diagonal({small, small, small}), {big, T{0}, T{0}});
    REQUIRE_FALSE(tryAffineInverse(overflowingTranslation).has_value());
    REQUIRE(tryAffineInverse(M::fromScale({small, small, small})).has_value());
    // R = 1/denorm_min overflows.
    const T d = std::numeric_limits<T>::denorm_min();
    REQUIRE_FALSE(tryAffineInverse(M::fromScale({d, d, d}), kMax<T>).has_value());
}

TEMPLATE_TEST_CASE("Matrix4 tryAffineInverse of rigid transforms (property)", "[matrix4][affine]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    arnsf_test::DeterministicRng rng(504U);
    for (int i = 0; i < 500; ++i) {
        const Transform<T> t{arnsf_test::randomUnitQuaternion<T>(rng), arnsf_test::randomVector<T>(rng, 10.0)};
        const M m = M::fromTransform(t);
        const std::optional<M> inv = tryAffineInverse(m);
        REQUIRE(inv.has_value());
        REQUIRE(isAffine(*inv));
        // A is a rotation (condition about 1) and |t| is at most about 17: 64 eps * 30 absolute,
        // as in test_conventions.cpp. A check, not a bound.
        const T tol = epsilons(T{64}) * T{30};
        REQUIRE(approxEqual(*inv * m, M::identity(), tol, T{0}));
        REQUIRE(approxEqual(*inv, M::fromTransform(inverse(t)), tol, T{0}));
    }
}

// ---- Flush modes --------------------------------------------------------------------------------

#if defined(ARNSF_TEST_HAS_MXCSR)
TEMPLATE_TEST_CASE("Matrix4 inversion returns under FTZ and DAZ (no decision or value is claimed)",
                   "[matrix4][inverse]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const T denorm = std::numeric_limits<T>::denorm_min();
    M allSubnormal;
    for (std::size_t i = 0; i < 16; ++i) {
        allSubnormal.data()[i] = denorm * static_cast<T>(i + 1);
    }
    M mixed = M::identity() * std::numeric_limits<T>::min();
    mixed(0, 1) = denorm;
    const std::array<M, 6> inputs{allSubnormal,
                                  M::identity() * denorm,
                                  mixed,
                                  M::identity(),
                                  M::identity() * std::numeric_limits<T>::min(),
                                  M::fromScale({denorm, denorm, denorm})};
    // Inputs are read and results written through volatile, so that no call can be evaluated at
    // compile time or removed.
    const auto opaque = [](const M& m) {
        M copy;
        for (std::size_t i = 0; i < 16; ++i) {
            volatile T element = m.data()[i];
            copy.data()[i] = element;
        }
        return copy;
    };
    volatile T sink = T{0};
    const auto consume = [&sink](const std::optional<M>& r) { sink = r.has_value() ? r->data()[0] : T{0}; };
    const unsigned saved = _mm_getcsr();
    int calls = 0;
    // 0x8000: flush to zero; 0x0040: denormals are zero; 0: the default environment.
    for (const unsigned mode : {0U, 0x8000U, 0x0040U, 0x8040U}) {
        for (const M& m : inputs) {
            _mm_setcsr(saved | mode);
            consume(tryInverse(opaque(m)));
            consume(tryInverse(opaque(m), kMax<T>));
            consume(tryAffineInverse(opaque(m), kMax<T>));
            _mm_setcsr(saved);
            ++calls;
        }
    }
    REQUIRE(calls == 24);  // every call returned; the sanitizer configuration checks for UB
}
#endif

TEMPLATE_TEST_CASE("tryAffineInverse rejects a subnormal determinant of the scaled linear part", "[matrix4]", float,
                   double) {
    using T = TestType;
    const T u = std::numeric_limits<T>::denorm_min();
    // Exactly singular: columns 0 and 2 are equal and column 1 is subnormal. No scaling takes
    // place (the largest element is in [1, 2)).
    const std::array<T, 3> v{T(1.0625), T(1.21875), T(1.765625)};
    const std::array<T, 3> c1{T{-15} * u, T{-5} * u, T{39} * u};
    auto m = Matrix4<T>::identity();
    for (std::size_t r = 0; r < 3; ++r) {
        volatile T a = v[r];
        volatile T b = c1[r];
        m(r, 0) = a;
        m(r, 1) = b;
        m(r, 2) = a;
    }
    REQUIRE_FALSE(tryAffineInverse(m).has_value());
}
