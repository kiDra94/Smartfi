/**
 * @file    date_test.cpp
 * @brief   Tests for Date
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/shared/date.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <chrono>
#include <string>

using smartfi::domain::Date;
using smartfi::domain::DomainError;
using smartfi::domain::InvalidDate;

namespace {

Date d(const char* text) {
    return Date::parse(text);
}

}  // namespace

TEST_CASE("Date: parse reads an ISO date", "[domain]") {
    const Date date = d("2026-12-08");
    REQUIRE(date.year() == 2026);
    REQUIRE(date.month() == 12);
    REQUIRE(date.day() == 8);
    REQUIRE(date.ymd() == std::chrono::year_month_day{std::chrono::year{2026},
                                                      std::chrono::December,
                                                      std::chrono::day{8}});
}

TEST_CASE("Date: parse accepts the first and the last date", "[domain]") {
    REQUIRE(d("0001-01-01").year() == 1);
    REQUIRE(d("9999-12-31").year() == 9999);
    REQUIRE(d("2024-02-29").day() == 29);
}

TEST_CASE("Date: parse rejects anything else", "[domain]") {
    const std::string text = GENERATE(
        "2026-02-30", "2026-2-3", "08.12.2026", "", "2026-13-01", "2026-00-10",
        "2026-12-00", "2026-04-31", "2026-02-29", "2100-02-29", "0000-01-01",
        "2026/12/08", "2026-12-08 ", " 2026-12-08", "20261208", "2026-12-8",
        "+026-12-08", "2026-1a-08", "-001-01-01");
    CAPTURE(text);
    REQUIRE_THROWS_AS(Date::parse(text), InvalidDate);
}

TEST_CASE("Date: InvalidDate is a domain error", "[domain]") {
    REQUIRE_THROWS_AS(Date::parse("nope"), DomainError);
}

TEST_CASE("Date: from_ymd checks the date", "[domain]") {
    REQUIRE(Date::from_ymd(2026, 12, 8) == d("2026-12-08"));
    REQUIRE_THROWS_AS(Date::from_ymd(2026, 2, 30), InvalidDate);
    REQUIRE_THROWS_AS(Date::from_ymd(2026, 13, 1), InvalidDate);
    REQUIRE_THROWS_AS(Date::from_ymd(0, 1, 1), InvalidDate);
    REQUIRE_THROWS_AS(Date::from_ymd(10000, 1, 1), InvalidDate);
}

TEST_CASE("Date: to_string is ISO with leading zeros", "[domain]") {
    const std::string text =
        GENERATE("2026-12-08", "2026-01-05", "0001-01-01", "9999-12-31");
    REQUIRE(d(text.c_str()).to_string() == text);
    REQUIRE(Date::from_ymd(42, 3, 7).to_string() == "0042-03-07");
}

TEST_CASE("Date: add_days across month and year ends", "[domain]") {
    const auto [from, days, to] =
        GENERATE(table<std::string, int, std::string>({
            {"2026-12-31", 1, "2027-01-01"},
            {"2027-01-01", -1, "2026-12-31"},
            {"2026-01-31", 1, "2026-02-01"},
            {"2026-02-28", 1, "2026-03-01"},
            {"2024-02-28", 1, "2024-02-29"},
            {"2026-12-08", 0, "2026-12-08"},
            {"2026-12-08", 365, "2027-12-08"},
            {"2024-01-01", 366, "2025-01-01"},
            {"2026-03-01", -1, "2026-02-28"},
        }));
    CAPTURE(from, days);
    REQUIRE(d(from.c_str()).add_days(days).to_string() == to);
}

TEST_CASE("Date: add_days outside 0001 to 9999 throws", "[domain]") {
    REQUIRE_THROWS_AS(d("9999-12-31").add_days(1), InvalidDate);
    REQUIRE_THROWS_AS(d("0001-01-01").add_days(-1), InvalidDate);
}

TEST_CASE("Date: add_months clamps to the end of the month", "[domain]") {
    const auto [from, months, to] =
        GENERATE(table<std::string, int, std::string>({
            {"2026-01-31", 1, "2026-02-28"},
            {"2028-01-31", 1, "2028-02-29"},
            {"2026-03-31", 1, "2026-04-30"},
            {"2026-01-15", 1, "2026-02-15"},
            {"2026-12-15", 1, "2027-01-15"},
            {"2026-01-15", -1, "2025-12-15"},
            {"2026-03-31", -1, "2026-02-28"},
            {"2026-01-31", 12, "2027-01-31"},
            {"2024-02-29", 12, "2025-02-28"},
            {"2026-05-20", 0, "2026-05-20"},
            {"2026-05-20", -29, "2023-12-20"},
        }));
    CAPTURE(from, months);
    REQUIRE(d(from.c_str()).add_months(months).to_string() == to);
}

TEST_CASE("Date: add_months outside 0001 to 9999 throws", "[domain]") {
    REQUIRE_THROWS_AS(d("9999-12-01").add_months(1), InvalidDate);
    REQUIRE_THROWS_AS(d("0001-01-01").add_months(-1), InvalidDate);
    REQUIRE_THROWS_AS(d("2026-01-01").add_months(-30000), InvalidDate);
}

TEST_CASE("Date: days_in_month, including leap years", "[domain]") {
    REQUIRE(Date::days_in_month(2024, 2) == 29);  // divisible by 4
    REQUIRE(Date::days_in_month(2000, 2) == 29);  // divisible by 400
    REQUIRE(Date::days_in_month(2026, 2) == 28);
    REQUIRE(Date::days_in_month(2100, 2) == 28);  // divisible by 100 only
    REQUIRE(Date::days_in_month(2026, 1) == 31);
    REQUIRE(Date::days_in_month(2026, 4) == 30);
    REQUIRE(Date::days_in_month(2026, 12) == 31);
    REQUIRE_THROWS_AS(Date::days_in_month(2026, 0), InvalidDate);
    REQUIRE_THROWS_AS(Date::days_in_month(2026, 13), InvalidDate);
}

TEST_CASE("Date: comparisons", "[domain]") {
    REQUIRE(d("2026-12-08") < d("2026-12-09"));
    REQUIRE(d("2026-12-31") < d("2027-01-01"));
    REQUIRE(d("2026-11-30") < d("2026-12-01"));
    REQUIRE(d("2026-12-08") == d("2026-12-08"));
    REQUIRE(d("2026-12-08") != d("2026-12-09"));
    REQUIRE(d("2026-12-09") >= d("2026-12-08"));
    REQUIRE_FALSE(d("2026-12-09") < d("2026-12-08"));
}

TEST_CASE("Date: days_until", "[domain]") {
    REQUIRE(d("2026-12-08").days_until(d("2026-12-12")) == 4);
    REQUIRE(d("2026-12-12").days_until(d("2026-12-08")) == -4);
    REQUIRE(d("2026-12-08").days_until(d("2026-12-08")) == 0);
    REQUIRE(d("2026-12-31").days_until(d("2027-01-01")) == 1);
    REQUIRE(d("2024-01-01").days_until(d("2025-01-01")) == 366);
    REQUIRE(d("2026-01-01").days_until(d("2027-01-01")) == 365);
}
