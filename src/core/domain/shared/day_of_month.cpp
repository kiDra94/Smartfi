/**
 * @file    day_of_month.cpp
 * @brief   A day of the month from 1 to 31 - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/shared/day_of_month.hpp"

#include <string>

namespace smartfi::domain {

namespace {

std::uint8_t checked(int day) {
    if (day < 1 || day > 31) {
        throw InvalidDayOfMonth{"not a day of the month: " +
                                std::to_string(day)};
    }
    return static_cast<std::uint8_t>(day);
}

}  // namespace

DayOfMonth::DayOfMonth(int day) : day_{checked(day)} {}

unsigned DayOfMonth::value() const noexcept {
    return day_;
}

Date DayOfMonth::in(int year, unsigned month) const {
    const unsigned last = Date::days_in_month(year, month);
    return Date::from_ymd(year, month, day_ < last ? day_ : last);
}

}  // namespace smartfi::domain
