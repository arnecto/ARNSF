// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Platform assumptions checked at compile time (TECHNICAL_SPECIFICATION §12).
/// Included by `config.hpp`, so every translation unit that uses ARNSF checks them.

#include <climits>
#include <cstdint>
#include <limits>

static_assert(CHAR_BIT == 8, "ARNSF requires 8-bit bytes");
static_assert(std::numeric_limits<float>::is_iec559, "ARNSF requires IEEE-754 float");
static_assert(std::numeric_limits<double>::is_iec559, "ARNSF requires IEEE-754 double");
static_assert(sizeof(std::uint32_t) == 4 && sizeof(std::uint64_t) == 8,
              "ARNSF requires exact-width 32- and 64-bit integers");
// Two's-complement representation is guaranteed by C++20 and later.
