/**
 * @file    domain_error_test.cpp
 * @brief   Tests for DomainError
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/shared/domain_error.hpp"

#include <catch2/catch_test_macros.hpp>
#include <string>
#include <type_traits>

namespace {

class SomeRuleBroken : public smartfi::domain::DomainError {
  public:
    using DomainError::DomainError;
};

}  // namespace

TEST_CASE("DomainError: is a std::runtime_error", "[domain]") {
    STATIC_REQUIRE(
        std::is_base_of_v<std::runtime_error, smartfi::domain::DomainError>);
}

TEST_CASE("DomainError: keeps the message", "[domain]") {
    const smartfi::domain::DomainError error{"something is wrong"};
    REQUIRE(std::string{error.what()} == "something is wrong");
}

TEST_CASE("DomainError: subclasses can be caught as DomainError", "[domain]") {
    bool caught = false;
    try {
        throw SomeRuleBroken{"rule"};
    } catch (const smartfi::domain::DomainError& e) {
        caught = std::string{e.what()} == "rule";
    }
    REQUIRE(caught);
}
