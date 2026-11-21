# SPDX-License-Identifier: Apache-2.0
#
# arnsf::core (ARCHITECTURE §2; TECHNICAL_SPECIFICATION §4.2, §6, §7.1, §11.3).

arnsf_add_module(core
    SOURCES
        src/assert.cpp
        src/config_check.cpp
        src/log.cpp)

# Header-affecting configuration values (TECHNICAL_SPECIFICATION §11.3). They are
# PUBLIC compile definitions of arnsf_core, so every target linking any ARNSF
# target compiles with identical values. Consumers must not define them.
if(ARNSF_ASSERT_LEVEL STREQUAL "")
    # Evaluated per configuration; works with multi-config generators.
    set(_arnsf_assert_level "$<IF:$<CONFIG:Debug>,2,0>")
else()
    set(_arnsf_assert_level "${ARNSF_ASSERT_LEVEL}")
endif()
if(ARNSF_ENABLE_PROFILING)
    set(_arnsf_profiling 1)
else()
    set(_arnsf_profiling 0)
endif()

target_compile_definitions(arnsf_core PUBLIC
    ARNSF_ASSERT_LEVEL=${_arnsf_assert_level}
    ARNSF_ENABLE_PROFILING=${_arnsf_profiling})

unset(_arnsf_assert_level)
unset(_arnsf_profiling)
