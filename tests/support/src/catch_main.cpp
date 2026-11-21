// SPDX-License-Identifier: Apache-2.0

#include <arnsf_test/crash_handling.hpp>

#include <catch2/catch_session.hpp>

int main(int argc, char* argv[]) {
    arnsf_test::suppressCrashDialogs();
    return Catch::Session().run(argc, argv);
}
