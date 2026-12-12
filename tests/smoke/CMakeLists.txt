# SPDX-License-Identifier: Apache-2.0
#
# Framework-free smoke executable (TECHNICAL_SPECIFICATION §6.5, M0-AC-09).
# With ARNSF_DISABLE_EXCEPTIONS=ON it is compiled with -fno-exceptions, together
# with libs/*; it never links Catch2.

add_executable(arnsf_smoke_no_exceptions no_exceptions/main.cpp)
target_link_libraries(arnsf_smoke_no_exceptions PRIVATE arnsf::core arnsf::math arnsf::geometry)
arnsf_apply_build_flags(arnsf_smoke_no_exceptions)
add_test(NAME smoke.no_exceptions COMMAND arnsf_smoke_no_exceptions)
set_tests_properties(smoke.no_exceptions PROPERTIES TIMEOUT 60 LABELS smoke)
