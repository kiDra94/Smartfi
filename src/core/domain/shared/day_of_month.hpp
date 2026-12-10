/**
 * @file    day_of_month.hpp
 * @brief   A day of the month from 1 to 31, e.g. a Stichtag
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <compare>
#include <cstdint>

#include "domain/shared/date.hpp"
#include "domain/shared/domain_error.hpp"

namespace smartfi::domain {

/// The number is not a day of the month (1 to 31).
class InvalidDayOfMonth : public DomainError {
  public:
    using DomainError::DomainError;
};

/// A day of the month such as the Stichtag or the Abbuchungstag of a credit
/// card, or the day a recurring entry is due. In a shorter month it means the
/// last day: the 31st in April is April 30th.
class DayOfMonth {
  public:
    /// Throws InvalidDayOfMonth unless 1 <= day <= 31.
    explicit DayOfMonth(int day);

    unsigned value() const noexcept;

    /// The real date in the given month, at most the month's last day.
    Date in(int year, unsigned month) const;

    auto operator<=>(const DayOfMonth&) const = default;

  private:
    std::uint8_t day_;
};

}  // namespace smartfi::domain
