/**
 * @file    errors_test.cpp
 * @brief   Tests for the application errors
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/errors.hpp"

#include <catch2/catch_test_macros.hpp>
#include <string>
#include <type_traits>

#include "domain/shared/domain_error.hpp"

using namespace smartfi::application;

TEST_CASE("errors: every application error is an ApplicationError",
          "[application]") {
    STATIC_REQUIRE(std::is_base_of_v<ApplicationError, NotFound>);
    STATIC_REQUIRE(std::is_base_of_v<ApplicationError, Conflict>);
    STATIC_REQUIRE(std::is_base_of_v<ApplicationError, Forbidden>);
    STATIC_REQUIRE(std::is_base_of_v<ApplicationError, InvalidCredentials>);
    STATIC_REQUIRE(std::is_base_of_v<std::runtime_error, ApplicationError>);
}

TEST_CASE("errors: application errors are no domain errors", "[application]") {
    STATIC_REQUIRE_FALSE(
        std::is_base_of_v<smartfi::domain::DomainError, ApplicationError>);
}

TEST_CASE("errors: keep the message", "[application]") {
    REQUIRE(std::string{Conflict{"version 3 expected"}.what()} ==
            "version 3 expected");
}
