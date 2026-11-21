// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Core scalar type (TECHNICAL_SPECIFICATION §8.3, ADR-009).

#include <arnsf/core/config.hpp>

namespace arnsf::core {

/// Scalar type of simulation state. Fixed to `double` in v0.x (ADR-009).
using Real = double;

}  // namespace arnsf::core
