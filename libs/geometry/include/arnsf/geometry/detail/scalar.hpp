// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Scalar types of the geometry module (TECHNICAL_SPECIFICATION §8.5.2; ADR-031). Every public
/// geometry template supports `float` and `double` only.

#include <arnsf/geometry/fp_model.hpp>

#include <type_traits>

namespace arnsf::geometry::detail {
template <class T>
inline constexpr bool kSupportedScalar = std::is_same_v<T, float> || std::is_same_v<T, double>;
}  // namespace arnsf::geometry::detail
