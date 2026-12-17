// SPDX-License-Identifier: Apache-2.0
//
// Benchmark entry point: records the metadata required by TECHNICAL_SPECIFICATION
// §9.8 in the JSON context via benchmark::AddCustomContext.

#include "benchmark_seeds.hpp"

#include <arnsf/core/config.hpp>

#include <arnsf_bench_metadata.hpp>

#include <benchmark/benchmark.h>

#include <string>

int main(int argc, char** argv) {
    benchmark::AddCustomContext("arnsf_git_commit", arnsf_bench::kGitCommit);
    benchmark::AddCustomContext("arnsf_git_dirty", arnsf_bench::kGitDirty);
    benchmark::AddCustomContext("arnsf_compiler", arnsf_bench::kCompiler);
    benchmark::AddCustomContext("arnsf_compiler_version", arnsf_bench::kCompilerVersion);
    benchmark::AddCustomContext("arnsf_build_type", arnsf_bench::kBuildType);
    benchmark::AddCustomContext("arnsf_preset", arnsf_bench::kPreset);
    benchmark::AddCustomContext("arnsf_cxx_flags", arnsf_bench::kCxxFlags);
    benchmark::AddCustomContext("arnsf_compile_options", arnsf_bench::kCompileOptions);
    benchmark::AddCustomContext("arnsf_assert_level", std::to_string(ARNSF_ASSERT_LEVEL));
    benchmark::AddCustomContext("arnsf_geometry_input_seed", std::to_string(arnsf_bench::kGeometryInputSeed));

    benchmark::Initialize(&argc, argv);
    if (benchmark::ReportUnrecognizedArguments(argc, argv)) {
        return 1;
    }
    benchmark::RunSpecifiedBenchmarks();
    benchmark::Shutdown();
    return 0;
}
