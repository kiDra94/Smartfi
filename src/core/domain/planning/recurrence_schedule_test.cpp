/**
 * @file    recurrence_schedule_test.cpp
 * @brief   Tests for RecurrenceSchedule
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/planning/recurrence_schedule.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <optional>
#include <string>
#include <vector>

using smartfi::domain::Date;
using smartfi::domain::DayOfMonth;
using smartfi::domain::DomainError;
using smartfi::domain::Frequency;
using smartfi::domain::InvalidRecurrence;
using smartfi::domain::RecurrenceSchedule;

namespace {

Date d(const std::string& text) {
    return Date::parse(text);
}

std::vector<std::string> dates(const std::vector<Date>& list) {
    std::vector<std::string> result;
    for (const Date& date : list) {
        result.push_back(date.to_string());
    }
    return result;
}

using Strings = std::vector<std::string>;

}  // namespace

TEST_CASE("RecurrenceSchedule: monthly on the 31st", "[domain]") {
    const RecurrenceSchedule schedule{Frequency::Monthly, d("2026-01-31")};
    REQUIRE(dates(schedule.occurrences(d("2026-01-01"), d("2026-04-30"))) ==
            Strings{"2026-01-31", "2026-02-28", "2026-03-31", "2026-04-30"});
}

TEST_CASE("RecurrenceSchedule: monthly in a leap year", "[domain]") {
    const RecurrenceSchedule schedule{Frequency::Monthly, d("2028-01-31")};
    REQUIRE(dates(schedule.occurrences(d("2028-02-01"), d("2028-03-31"))) ==
            Strings{"2028-02-29", "2028-03-31"});
}

TEST_CASE("RecurrenceSchedule: monthly with another day than the start",
          "[domain]") {
    // starts on the 20th, due on the 15th: January's 15th is before the start
    const RecurrenceSchedule schedule{Frequency::Monthly, d("2026-01-20"),
                                      std::nullopt, 1, DayOfMonth{15}};
    REQUIRE(dates(schedule.occurrences(d("2026-01-01"), d("2026-03-31"))) ==
            Strings{"2026-02-15", "2026-03-15"});
}

TEST_CASE("RecurrenceSchedule: quarterly with repeat_every 3", "[domain]") {
    const RecurrenceSchedule schedule{Frequency::Monthly, d("2026-01-15"),
                                      std::nullopt, 3};
    REQUIRE(dates(schedule.occurrences(d("2026-01-01"), d("2027-01-31"))) ==
            Strings{"2026-01-15", "2026-04-15", "2026-07-15", "2026-10-15",
                    "2027-01-15"});
    // a range that starts later still finds the right months
    REQUIRE(dates(schedule.occurrences(d("2026-05-01"), d("2026-10-31"))) ==
            Strings{"2026-07-15", "2026-10-15"});
}

TEST_CASE("RecurrenceSchedule: weekly on the weekday of start_date",
          "[domain]") {
    // 2026-12-07 is a Monday
    const RecurrenceSchedule schedule{Frequency::Weekly, d("2026-12-07")};
    REQUIRE(dates(schedule.occurrences(d("2026-12-01"), d("2027-01-04"))) ==
            Strings{"2026-12-07", "2026-12-14", "2026-12-21", "2026-12-28",
                    "2027-01-04"});
    REQUIRE(dates(schedule.occurrences(d("2026-12-15"), d("2026-12-27"))) ==
            Strings{"2026-12-21"});
}

TEST_CASE("RecurrenceSchedule: every second week", "[domain]") {
    const RecurrenceSchedule schedule{Frequency::Weekly, d("2026-12-07"),
                                      std::nullopt, 2};
    REQUIRE(dates(schedule.occurrences(d("2026-12-08"), d("2027-01-31"))) ==
            Strings{"2026-12-21", "2027-01-04", "2027-01-18"});
}

TEST_CASE("RecurrenceSchedule: yearly from 29 February", "[domain]") {
    const RecurrenceSchedule schedule{Frequency::Yearly, d("2028-02-29")};
    REQUIRE(dates(schedule.occurrences(d("2028-01-01"), d("2032-12-31"))) ==
            Strings{"2028-02-29", "2029-02-28", "2030-02-28", "2031-02-28",
                    "2032-02-29"});
    REQUIRE(dates(schedule.occurrences(d("2029-01-01"), d("2029-12-31"))) ==
            Strings{"2029-02-28"});
}

TEST_CASE("RecurrenceSchedule: once has exactly one occurrence", "[domain]") {
    const RecurrenceSchedule schedule{Frequency::Once, d("2026-12-15")};
    REQUIRE(schedule.end_date() == d("2026-12-15"));
    REQUIRE(dates(schedule.occurrences(d("2026-01-01"), d("2027-12-31"))) ==
            Strings{"2026-12-15"});
    REQUIRE(schedule.occurrences(d("2026-12-16"), d("2027-12-31")).empty());
    REQUIRE(schedule.occurrences(d("2026-01-01"), d("2026-12-14")).empty());
}

TEST_CASE("RecurrenceSchedule: end_date is respected", "[domain]") {
    const RecurrenceSchedule schedule{Frequency::Monthly, d("2026-01-10"),
                                      d("2026-03-10")};
    REQUIRE(dates(schedule.occurrences(d("2026-01-01"), d("2026-12-31"))) ==
            Strings{"2026-01-10", "2026-02-10", "2026-03-10"});
    const RecurrenceSchedule ends_before{Frequency::Monthly, d("2026-01-10"),
                                         d("2026-03-09")};
    REQUIRE(dates(ends_before.occurrences(d("2026-01-01"), d("2026-12-31"))) ==
            Strings{"2026-01-10", "2026-02-10"});
}

TEST_CASE("RecurrenceSchedule: nothing before start_date", "[domain]") {
    const RecurrenceSchedule schedule{Frequency::Monthly, d("2026-06-15")};
    REQUIRE(schedule.occurrences(d("2026-01-01"), d("2026-06-14")).empty());
    REQUIRE(dates(schedule.occurrences(d("2026-01-01"), d("2026-07-31"))) ==
            Strings{"2026-06-15", "2026-07-15"});
}

TEST_CASE("RecurrenceSchedule: a range far after the start", "[domain]") {
    const RecurrenceSchedule schedule{Frequency::Monthly, d("2001-01-31")};
    REQUIRE(dates(schedule.occurrences(d("2026-02-01"), d("2026-02-28"))) ==
            Strings{"2026-02-28"});
}

TEST_CASE("RecurrenceSchedule: next_after", "[domain]") {
    const RecurrenceSchedule monthly{Frequency::Monthly, d("2026-01-31"),
                                     d("2026-04-30")};
    REQUIRE(monthly.next_after(d("2025-12-01")) == d("2026-01-31"));
    REQUIRE(monthly.next_after(d("2026-01-31")) == d("2026-02-28"));
    REQUIRE(monthly.next_after(d("2026-02-28")) == d("2026-03-31"));
    REQUIRE(monthly.next_after(d("2026-03-31")) == d("2026-04-30"));
    REQUIRE_FALSE(monthly.next_after(d("2026-04-30")));

    const RecurrenceSchedule once{Frequency::Once, d("2026-12-15")};
    REQUIRE(once.next_after(d("2026-12-14")) == d("2026-12-15"));
    REQUIRE_FALSE(once.next_after(d("2026-12-15")));

    const RecurrenceSchedule weekly{Frequency::Weekly, d("2026-12-07")};
    REQUIRE(weekly.next_after(d("2026-12-07")) == d("2026-12-14"));
    REQUIRE(weekly.next_after(d("2026-12-10")) == d("2026-12-14"));
}

TEST_CASE("RecurrenceSchedule: next_after agrees with occurrences",
          "[domain]") {
    const RecurrenceSchedule schedule = GENERATE(
        RecurrenceSchedule{Frequency::Monthly, d("2026-01-31")},
        RecurrenceSchedule{Frequency::Monthly, d("2026-01-05"), std::nullopt, 2,
                           DayOfMonth{30}},
        RecurrenceSchedule{Frequency::Weekly, d("2026-01-01"), std::nullopt, 3},
        RecurrenceSchedule{Frequency::Yearly, d("2024-02-29")});
    const std::vector<Date> all =
        schedule.occurrences(d("2026-01-01"), d("2030-12-31"));
    REQUIRE_FALSE(all.empty());
    for (std::size_t i = 0; i + 1 < all.size(); ++i) {
        REQUIRE(schedule.next_after(all[i]) == all[i + 1]);
    }
}

TEST_CASE("RecurrenceSchedule: invalid schedules throw", "[domain]") {
    REQUIRE_THROWS_AS((RecurrenceSchedule{Frequency::Monthly, d("2026-01-01"),
                                          std::nullopt, 0}),
                      InvalidRecurrence);
    REQUIRE_THROWS_AS((RecurrenceSchedule{Frequency::Monthly, d("2026-02-01"),
                                          d("2026-01-31")}),
                      InvalidRecurrence);
    REQUIRE_THROWS_AS(
        (RecurrenceSchedule{Frequency::Once, d("2026-02-01"), d("2026-02-02")}),
        InvalidRecurrence);
    REQUIRE_THROWS_AS((RecurrenceSchedule{Frequency::Weekly, d("2026-01-01"),
                                          std::nullopt, -1}),
                      DomainError);
}

TEST_CASE("RecurrenceSchedule: day_of_month defaults to the start day",
          "[domain]") {
    REQUIRE(RecurrenceSchedule{Frequency::Monthly, d("2026-01-17")}
                .day_of_month() == DayOfMonth{17});
    REQUIRE(RecurrenceSchedule{Frequency::Monthly, d("2026-01-17"),
                               std::nullopt, 1, DayOfMonth{3}}
                .day_of_month() == DayOfMonth{3});
}

TEST_CASE(
    "RecurrenceSchedule: any range gives the same dates as the full "
    "list",
    "[domain]") {
    const RecurrenceSchedule schedule = GENERATE(
        RecurrenceSchedule{Frequency::Monthly, d("2025-01-31")},
        RecurrenceSchedule{Frequency::Monthly, d("2025-03-10"), std::nullopt, 5,
                           DayOfMonth{29}},
        RecurrenceSchedule{Frequency::Weekly, d("2025-01-01"), std::nullopt, 2},
        RecurrenceSchedule{Frequency::Yearly, d("2024-02-29"), std::nullopt,
                           2});
    const Date end = d("2029-12-31");
    const std::vector<Date> all =
        schedule.occurrences(schedule.start_date(), end);
    for (Date from = d("2025-01-01"); from <= end; from = from.add_days(13)) {
        std::vector<Date> expected;
        for (const Date& date : all) {
            if (date >= from) {
                expected.push_back(date);
            }
        }
        REQUIRE(schedule.occurrences(from, end) == expected);
    }
}
