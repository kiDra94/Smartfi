/**
 * @file    money_test.cpp
 * @brief   Tests for Money
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/shared/money.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <cstdint>
#include <limits>
#include <string>

using smartfi::domain::DomainError;
using smartfi::domain::InvalidMoney;
using smartfi::domain::Money;
using smartfi::domain::MoneyOverflow;

namespace {

constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();
constexpr std::int64_t kMin = std::numeric_limits<std::int64_t>::min();

}  // namespace

TEST_CASE("Money: from_cents keeps the cents", "[domain]") {
    REQUIRE(Money::from_cents(1234).cents() == 1234);
    REQUIRE(Money::from_cents(-1).cents() == -1);
    REQUIRE(Money::from_cents(kMax).cents() == kMax);
    REQUIRE(Money::from_cents(kMin).cents() == kMin);
}

TEST_CASE("Money: parse accepts amounts", "[domain]") {
    const auto [text, cents] = GENERATE(table<std::string, std::int64_t>({
        {"12.34", 1234},
        {"-5", -500},
        {"0.5", 50},
        {"0", 0},
        {"-0.01", -1},
        {"-0", 0},
        {"100.00", 10000},
        {"007.10", 710},
        {"92233720368547758.07", kMax},
        {"-92233720368547758.08", kMin},
    }));
    CAPTURE(text);
    REQUIRE(Money::parse(text).cents() == cents);
}

TEST_CASE("Money: parse rejects text that is not an amount", "[domain]") {
    const std::string text =
        GENERATE("", "abc", "1.234", "1e5", "12,34", " 1", "1 ", "--1", "-",
                 "+1", ".5", "1.", "1.-5", "0x10", "1.2.3", "12.3a",
                 // outside the int64 range
                 "92233720368547758.08", "-92233720368547758.09",
                 "99999999999999999999", "-100000000000000000000.00");
    CAPTURE(text);
    REQUIRE_THROWS_AS(Money::parse(text), InvalidMoney);
}

TEST_CASE("Money: InvalidMoney and MoneyOverflow are domain errors",
          "[domain]") {
    REQUIRE_THROWS_AS(Money::parse("abc"), DomainError);
    REQUIRE_THROWS_AS(-Money::from_cents(kMin), DomainError);
}

TEST_CASE("Money: format always shows two decimals", "[domain]") {
    const auto [cents, text] = GENERATE(table<std::int64_t, std::string>({
        {1234, "12.34"},
        {-50, "-0.50"},
        {0, "0.00"},
        {-1, "-0.01"},
        {5, "0.05"},
        {-500, "-5.00"},
        {kMax, "92233720368547758.07"},
        {kMin, "-92233720368547758.08"},
    }));
    CAPTURE(cents);
    REQUIRE(Money::from_cents(cents).format() == text);
}

TEST_CASE("Money: parse and format round trip", "[domain]") {
    const std::string text =
        GENERATE("12.34", "-0.50", "0.00", "92233720368547758.07");
    REQUIRE(Money::parse(text).format() == text);
}

TEST_CASE("Money: plus and minus", "[domain]") {
    const Money a = Money::parse("12.34");
    const Money b = Money::parse("-5.50");
    REQUIRE((a + b).cents() == 684);
    REQUIRE((a - b).cents() == 1784);
    REQUIRE((-a).cents() == -1234);
    REQUIRE((-b).cents() == 550);
    REQUIRE((Money::from_cents(kMax) + Money::from_cents(kMin)).cents() == -1);
    REQUIRE((Money::from_cents(kMin) - Money::from_cents(kMin)).cents() == 0);
}

TEST_CASE("Money: plus throws MoneyOverflow at the int64 limits", "[domain]") {
    const Money max = Money::from_cents(kMax);
    const Money min = Money::from_cents(kMin);
    const Money one = Money::from_cents(1);
    REQUIRE_THROWS_AS(max + one, MoneyOverflow);
    REQUIRE_THROWS_AS(one + max, MoneyOverflow);
    REQUIRE_THROWS_AS(min + -one, MoneyOverflow);
    REQUIRE_THROWS_AS(min + min, MoneyOverflow);
    REQUIRE((max + Money::from_cents(0)).cents() == kMax);
    REQUIRE((min + Money::from_cents(0)).cents() == kMin);
}

TEST_CASE("Money: minus throws MoneyOverflow at the int64 limits", "[domain]") {
    const Money max = Money::from_cents(kMax);
    const Money min = Money::from_cents(kMin);
    const Money one = Money::from_cents(1);
    REQUIRE_THROWS_AS(max - -one, MoneyOverflow);
    REQUIRE_THROWS_AS(min - one, MoneyOverflow);
    REQUIRE_THROWS_AS(Money::from_cents(0) - min, MoneyOverflow);
    REQUIRE((Money::from_cents(-1) - min).cents() == kMax);
    REQUIRE((min - -one).cents() == kMin + 1);
}

TEST_CASE("Money: unary minus throws MoneyOverflow for INT64_MIN", "[domain]") {
    REQUIRE_THROWS_AS(-Money::from_cents(kMin), MoneyOverflow);
    REQUIRE((-Money::from_cents(kMax)).cents() == kMin + 1);
    REQUIRE((-Money::from_cents(0)).cents() == 0);
}

TEST_CASE("Money: comparisons", "[domain]") {
    const Money small = Money::parse("-1.00");
    const Money big = Money::parse("2.50");
    REQUIRE(small < big);
    REQUIRE(small <= big);
    REQUIRE(big > small);
    REQUIRE(big >= small);
    REQUIRE(small != big);
    REQUIRE(Money::parse("2.5") == big);
    REQUIRE(big <= Money::parse("2.50"));
    REQUIRE(big >= Money::parse("2.50"));
    REQUIRE_FALSE(big < Money::parse("2.50"));
}

TEST_CASE("Money: is_zero", "[domain]") {
    REQUIRE(Money::from_cents(0).is_zero());
    REQUIRE(Money::parse("-0").is_zero());
    REQUIRE_FALSE(Money::from_cents(1).is_zero());
    REQUIRE_FALSE(Money::from_cents(-1).is_zero());
}
