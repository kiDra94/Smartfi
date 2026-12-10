/**
 * @file    date.hpp
 * @brief   A calendar date without time of day
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <chrono>
#include <compare>
#include <string>
#include <string_view>

#include "domain/shared/domain_error.hpp"

namespace smartfi::domain {

/// The text or the numbers are not a valid date between 0001-01-01 and
/// 9999-12-31.
class InvalidDate : public DomainError {
  public:
    using DomainError::DomainError;
};

/// A valid date between 0001-01-01 and 9999-12-31. A wrapper around
/// std::chrono::year_month_day, so the domain never handles dates as strings.
class Date {
  public:
    /// Throws InvalidDate if the day does not exist (e.g. 2026-02-30).
    static Date from_ymd(int year, unsigned month, unsigned day);

    /// Only the ISO form "YYYY-MM-DD" with leading zeros.
    static Date parse(std::string_view text);

    /// Number of days of the month, 28 to 31. Throws InvalidDate for a month
    /// outside 1-12 or a year outside 1-9999.
    static unsigned days_in_month(int year, unsigned month);

    int year() const noexcept;
    unsigned month() const noexcept;
    unsigned day() const noexcept;
    std::chrono::year_month_day ymd() const noexcept;

    /// ISO "YYYY-MM-DD".
    std::string to_string() const;

    /// Moves by whole days, also across month and year ends.
    Date add_days(int days) const;

    /// Moves by whole months. A day that does not exist in the target month
    /// becomes its last day: 2026-01-31 + 1 month = 2026-02-28.
    Date add_months(int months) const;

    /// Days from this date to the other one, negative if the other is earlier.
    int days_until(Date other) const noexcept;

    auto operator<=>(const Date&) const = default;

  private:
    explicit Date(std::chrono::year_month_day ymd) noexcept;

    std::chrono::year_month_day ymd_;
};

}  // namespace smartfi::domain
