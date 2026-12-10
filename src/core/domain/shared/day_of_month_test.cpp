/**
 * @file    day_of_month_test.cpp
 * @brief   Tests for DayOfMonth
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/shared/day_of_month.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <string>

using smartfi::domain::Date;
using smartfi::domain::DayOfMonth;
using smartfi::domain::DomainError;
using smartfi::domain::InvalidDate;
using smartfi::domain::InvalidDayOfMonth;

TEST_CASE("DayOfMonth: 1 to 31 are allowed", "[domain]") {
    REQUIRE(DayOfMonth{1}.value() == 1);
    REQUIRE(DayOfMonth{15}.value() == 15);
    REQUIRE(DayOfMonth{31}.value() == 31);
}

TEST_CASE("DayOfMonth: anything outside 1 to 31 throws", "[domain]") {
    const int day = GENERATE(0, 32, -1, 255, 256);
    CAPTURE(day);
    REQUIRE_THROWS_AS(DayOfMonth{day}, InvalidDayOfMonth);
}

TEST_CASE("DayOfMonth: InvalidDayOfMonth is a domain error", "[domain]") {
    REQUIRE_THROWS_AS(DayOfMonth{0}, DomainError);
}

TEST_CASE("DayOfMonth: in a shorter month it is the last day", "[domain]") {
    REQUIRE(DayOfMonth{31}.in(2026, 2) == Date::parse("2026-02-28"));
    REQUIRE(DayOfMonth{31}.in(2028, 2) == Date::parse("2028-02-29"));
    REQUIRE(DayOfMonth{31}.in(2026, 4) == Date::parse("2026-04-30"));
    REQUIRE(DayOfMonth{30}.in(2026, 2) == Date::parse("2026-02-28"));
    REQUIRE(DayOfMonth{29}.in(2100, 2) == Date::parse("2100-02-28"));
    REQUIRE(DayOfMonth{29}.in(2000, 2) == Date::parse("2000-02-29"));
}

TEST_CASE("DayOfMonth: a day that exists stays as it is", "[domain]") {
    const auto [day, month, expected] =
        GENERATE(table<int, unsigned, std::string>({
            {15, 2, "2026-02-15"},
            {1, 1, "2026-01-01"},
            {28, 2, "2026-02-28"},
            {31, 1, "2026-01-31"},
            {31, 12, "2026-12-31"},
            {30, 4, "2026-04-30"},
        }));
    CAPTURE(day, month);
    REQUIRE(DayOfMonth{day}.in(2026, month).to_string() == expected);
}

TEST_CASE("DayOfMonth: in with an invalid month throws InvalidDate",
          "[domain]") {
    REQUIRE_THROWS_AS(DayOfMonth{1}.in(2026, 0), InvalidDate);
    REQUIRE_THROWS_AS(DayOfMonth{1}.in(2026, 13), InvalidDate);
}

TEST_CASE("DayOfMonth: comparisons", "[domain]") {
    REQUIRE(DayOfMonth{5} < DayOfMonth{28});
    REQUIRE(DayOfMonth{28} == DayOfMonth{28});
    REQUIRE(DayOfMonth{28} != DayOfMonth{5});
}
