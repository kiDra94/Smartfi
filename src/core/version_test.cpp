/**
 * @file    version_test.cpp
 * @brief   Tests for the SmartFi core library version
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-12-10
 */

#include "version.hpp"

#include <catch2/catch_test_macros.hpp>
#include <regex>
#include <string>

TEST_CASE("version: is the CMake project version", "[core]") {
    REQUIRE(smartfi::version() == SMARTFI_VERSION);
}

TEST_CASE("version: has the form major.minor", "[core]") {
    const std::string v{smartfi::version()};
    REQUIRE(std::regex_match(v, std::regex{R"(\d+\.\d+(\.\d+)?)"}));
}
