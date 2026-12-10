/**
 * @file    date.cpp
 * @brief   A calendar date without time of day - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/shared/date.hpp"

#include <cstdint>

namespace smartfi::domain {

namespace {

constexpr int kMinYear = 1;
constexpr int kMaxYear = 9999;

bool year_in_range(int year) noexcept {
    return year >= kMinYear && year <= kMaxYear;
}

bool is_digit(char c) noexcept {
    return c >= '0' && c <= '9';
}

[[noreturn]] void invalid(const std::string& what) {
    throw InvalidDate{"not a valid date: " + what};
}

std::string pad(long value, std::size_t width) {
    std::string text = std::to_string(value);
    if (text.size() < width) {
        text.insert(0, width - text.size(), '0');
    }
    return text;
}

}  // namespace

Date::Date(std::chrono::year_month_day ymd) noexcept : ymd_{ymd} {}

Date Date::from_ymd(int year, unsigned month, unsigned day) {
    const std::chrono::year_month_day ymd{std::chrono::year{year},
                                          std::chrono::month{month},
                                          std::chrono::day{day}};
    if (!year_in_range(year) || !ymd.ok()) {
        invalid(pad(year, 4) + "-" + pad(month, 2) + "-" + pad(day, 2));
    }
    return Date{ymd};
}

Date Date::parse(std::string_view text) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') {
        invalid("\"" + std::string{text} + "\"");
    }
    auto number = [&](std::size_t from, std::size_t length) {
        unsigned value = 0;
        for (std::size_t i = from; i < from + length; ++i) {
            if (!is_digit(text[i])) {
                invalid("\"" + std::string{text} + "\"");
            }
            value = value * 10 + static_cast<unsigned>(text[i] - '0');
        }
        return value;
    };
    return from_ymd(static_cast<int>(number(0, 4)), number(5, 2), number(8, 2));
}

unsigned Date::days_in_month(int year, unsigned month) {
    if (!year_in_range(year) || month < 1 || month > 12) {
        invalid(pad(year, 4) + "-" + pad(month, 2));
    }
    const std::chrono::year_month_day_last last{
        std::chrono::year{year},
        std::chrono::month_day_last{std::chrono::month{month}}};
    return static_cast<unsigned>(last.day());
}

int Date::year() const noexcept {
    return static_cast<int>(ymd_.year());
}

unsigned Date::month() const noexcept {
    return static_cast<unsigned>(ymd_.month());
}

unsigned Date::day() const noexcept {
    return static_cast<unsigned>(ymd_.day());
}

std::chrono::year_month_day Date::ymd() const noexcept {
    return ymd_;
}

std::string Date::to_string() const {
    return pad(year(), 4) + "-" + pad(month(), 2) + "-" + pad(day(), 2);
}

Date Date::add_days(int days) const {
    const std::chrono::year_month_day result{std::chrono::sys_days{ymd_} +
                                             std::chrono::days{days}};
    if (!year_in_range(static_cast<int>(result.year()))) {
        invalid(to_string() + " + " + std::to_string(days) + " days");
    }
    return Date{result};
}

Date Date::add_months(int months) const {
    // months since year 0, so the division below never sees a negative value
    const std::int64_t total =
        std::int64_t{year()} * 12 + (month() - 1) + months;
    const std::int64_t new_year = total / 12;
    if (total < 0 || new_year < kMinYear || new_year > kMaxYear) {
        invalid(to_string() + " + " + std::to_string(months) + " months");
    }
    const int y = static_cast<int>(new_year);
    const auto m = static_cast<unsigned>(total % 12 + 1);
    const unsigned last = days_in_month(y, m);
    return from_ymd(y, m, day() < last ? day() : last);
}

int Date::days_until(Date other) const noexcept {
    return static_cast<int>(
        (std::chrono::sys_days{other.ymd_} - std::chrono::sys_days{ymd_})
            .count());
}

}  // namespace smartfi::domain
