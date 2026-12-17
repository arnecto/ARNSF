// SPDX-License-Identifier: Apache-2.0
//
// Seeds of the benchmark input generators, recorded in the benchmark context by
// benchmark_main.cpp (TECHNICAL_SPECIFICATION §9.8 metadata).

#pragma once

#include <cstdint>

namespace arnsf_bench {

/// The seed of every input generator in geometry_benchmarks.cpp (context key
/// `arnsf_geometry_input_seed`).
inline constexpr std::uint64_t kGeometryInputSeed = 20261216U;

}  // namespace arnsf_bench
