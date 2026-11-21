// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Helpers for math tests: seeded random inputs (TECHNICAL_SPECIFICATION §10.5) and
/// tolerances expressed as multiples of the type's machine epsilon.

#include <arnsf/math/quaternion.hpp>
#include <arnsf/math/vector3.hpp>
#include <arnsf_test/rng.hpp>

#include <cmath>
#include <limits>

namespace arnsf_test {

/// `k · ε` of `T`.
template <class T>
[[nodiscard]] T epsilons(T k) {
    return k * std::numeric_limits<T>::epsilon();
}

/// Vector with components uniform in [-range, range).
template <class T>
[[nodiscard]] arnsf::math::Vector3<T> randomVector(DeterministicRng& rng, double range) {
    return {static_cast<T>(rng.uniform(-range, range)), static_cast<T>(rng.uniform(-range, range)),
            static_cast<T>(rng.uniform(-range, range))};
}

/// Unit quaternion from 4 uniform components, rejecting near-zero samples.
template <class T>
[[nodiscard]] arnsf::math::Quaternion<T> randomUnitQuaternion(DeterministicRng& rng) {
    for (;;) {
        const auto q = arnsf::math::Quaternion<T>::fromXYZW(
            static_cast<T>(rng.uniform(-1.0, 1.0)), static_cast<T>(rng.uniform(-1.0, 1.0)),
            static_cast<T>(rng.uniform(-1.0, 1.0)), static_cast<T>(rng.uniform(-1.0, 1.0)));
        if (arnsf::math::lengthSquared(q) > T{0.01}) {
            return arnsf::math::normalize(q);
        }
    }
}

/// Unit vector, rejecting near-zero samples.
template <class T>
[[nodiscard]] arnsf::math::Vector3<T> randomUnitVector(DeterministicRng& rng) {
    for (;;) {
        const auto v = randomVector<T>(rng, 1.0);
        if (arnsf::math::lengthSquared(v) > T{0.01}) {
            return arnsf::math::normalize(v);
        }
    }
}

}  // namespace arnsf_test
