/**
 * @file    recurrence_schedule.hpp
 * @brief   When a recurring entry is due: once, weekly, monthly or yearly
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <optional>
#include <vector>

#include "domain/shared/date.hpp"
#include "domain/shared/day_of_month.hpp"
#include "domain/shared/domain_error.hpp"

namespace smartfi::domain {

/// repeat_every is below 1, the end is before the start, or a one-time
/// schedule has a different end date.
class InvalidRecurrence : public DomainError {
  public:
    using DomainError::DomainError;
};

/// Spelled like the database enum recurrence_frequency.
enum class Frequency { Once, Weekly, Monthly, Yearly };

/// The dates a recurring entry is due on.
///
/// - Once: only start_date (a planned one-time payment).
/// - Weekly: start_date and every repeat_every weeks after it, so always the
///   same weekday.
/// - Monthly: the day_of_month every repeat_every months, starting with the
///   month of start_date. The 31st is the last day in shorter months.
/// - Yearly: the day_of_month in the month of start_date every repeat_every
///   years (29 February is 28 February in other years).
///
/// day_of_month defaults to the day of start_date. Nothing before start_date
/// or after end_date is ever returned.
class RecurrenceSchedule {
  public:
    /// Throws InvalidRecurrence if repeat_every < 1, end_date < start_date,
    /// or a Once schedule has an end_date other than start_date.
    RecurrenceSchedule(Frequency frequency, Date start_date,
                       std::optional<Date> end_date = std::nullopt,
                       int repeat_every = 1,
                       std::optional<DayOfMonth> day_of_month = std::nullopt);

    Frequency frequency() const noexcept;
    Date start_date() const noexcept;
    const std::optional<Date>& end_date() const noexcept;
    int repeat_every() const noexcept;
    DayOfMonth day_of_month() const noexcept;

    /// All due dates d with from <= d <= to, in order.
    std::vector<Date> occurrences(Date from, Date to) const;

    /// The first due date after the date, if there is one.
    std::optional<Date> next_after(Date date) const;

    bool operator==(const RecurrenceSchedule&) const = default;

  private:
    /// The k-th due date, counted from 0, before the end_date check.
    Date nth(long k) const;

    /// A k from which on nth(k) is not before the date.
    long first_index_near(Date date) const;

    Frequency frequency_;
    Date start_date_;
    std::optional<Date> end_date_;
    int repeat_every_;
    DayOfMonth day_of_month_;
};

}  // namespace smartfi::domain
