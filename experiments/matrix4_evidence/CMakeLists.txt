# SPDX-License-Identifier: Apache-2.0
#
# EXPERIMENTAL EVIDENCE HARNESS. Not part of the ARNSF build: the root
# CMakeLists.txt does not add this directory. It contains no Matrix4
# implementation and nothing here is production code. See README.md.
cmake_minimum_required(VERSION 3.28)
project(matrix4_evidence LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(ME_CONFIG_NAME "default" CACHE STRING "Label printed in every test banner")
set(ME_EXTRA_FLAGS "" CACHE STRING "Extra compile flags (semicolon-separated)")
set(ME_EXTRA_LINK_FLAGS "" CACHE STRING "Extra link flags (semicolon-separated)")

# The flag strings are recorded in the banner so that every raw output file
# states how its executable was built. No fast-math flag is ever added here.
string(REPLACE ";" " " ME_EXTRA_FLAGS_STR "${ME_EXTRA_FLAGS}")
configure_file(src/build_info.hpp.in ${CMAKE_CURRENT_BINARY_DIR}/build_info.hpp @ONLY)
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/asm)

set(ssn_probe_SOURCES src/ssn_probe.cpp src/ctx_a.cpp src/ctx_b.cpp)
set(fpenv_probe_SOURCES src/fpenv_probe.cpp)
foreach(tgt ssn_probe fpenv_probe)
  add_executable(${tgt} ${${tgt}_SOURCES})
  target_include_directories(${tgt} PRIVATE src ${CMAKE_CURRENT_BINARY_DIR})
  if(ME_EXTRA_FLAGS)
    target_compile_options(${tgt} PRIVATE ${ME_EXTRA_FLAGS})
  endif()
  if(ME_EXTRA_LINK_FLAGS)
    target_link_options(${tgt} PRIVATE ${ME_EXTRA_LINK_FLAGS})
  endif()
  if(MSVC)
    # /FAs: assembly with source; one listing per translation unit.
    target_compile_options(${tgt} PRIVATE /W4 /FAs "/Fa${CMAKE_CURRENT_BINARY_DIR}/asm/")
  else()
    target_compile_options(${tgt} PRIVATE -Wall -Wextra)
  endif()
endforeach()
