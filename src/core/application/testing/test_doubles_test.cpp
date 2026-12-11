/**
 * @file    test_doubles_test.cpp
 * @brief   Tests for FixedClock, SequentialIdGenerator,
 *          PlainTextPasswordHasher and PredictableTokenService
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include <catch2/catch_test_macros.hpp>

#include "application/testing/fixed_clock.hpp"
#include "application/testing/plain_text_password_hasher.hpp"
#include "application/testing/predictable_token_service.hpp"
#include "application/testing/sequential_id_generator.hpp"

using namespace smartfi::application::testing;
using smartfi::domain::Date;

TEST_CASE("FixedClock: says the day it was given", "[application]") {
    FixedClock clock{Date::parse("2026-12-08")};
    REQUIRE(clock.today() == Date::parse("2026-12-08"));
    clock.set(Date::parse("2027-03-01"));
    REQUIRE(clock.today() == Date::parse("2027-03-01"));
}

TEST_CASE("SequentialIdGenerator: counts up with readable version 7 ids",
          "[application]") {
    SequentialIdGenerator ids{1};
    REQUIRE(ids.next().to_string() == "00000000-0000-7000-8000-000000000001");
    REQUIRE(ids.next().to_string() == "00000000-0000-7000-8000-000000000002");
    REQUIRE(SequentialIdGenerator::id(0xabc).to_string() ==
            "00000000-0000-7000-8000-000000000abc");
    REQUIRE(SequentialIdGenerator::id(5).version() == 7);
}

TEST_CASE("PlainTextPasswordHasher: verifies only the right password",
          "[application]") {
    const PlainTextPasswordHasher hasher;
    const std::string hash = hasher.hash("secret");
    REQUIRE(hash == "plain:secret");
    REQUIRE(hasher.verify("secret", hash));
    REQUIRE_FALSE(hasher.verify("Secret", hash));
}

TEST_CASE("PredictableTokenService: new tokens and their hashes",
          "[application]") {
    PredictableTokenService tokens;
    REQUIRE(tokens.new_token() == "token-1");
    REQUIRE(tokens.new_token() == "token-2");
    REQUIRE(tokens.hash("token-1") == "hash:token-1");
}
