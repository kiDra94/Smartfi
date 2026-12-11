/**
 * @file    recurrence_schedule.cpp
 * @brief   When a recurring entry is due - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/planning/recurrence_schedule.hpp"

#include <algorithm>
#include <string>

namespace smartfi::domain {

namespace {

long months_since_year_zero(Date date) {
    return static_cast<long>(date.year()) * 12 +
           static_cast<long>(date.month()) - 1;
}

}  // namespace

RecurrenceSchedule::RecurrenceSchedule(Frequency frequency, Date start_date,
                                       std::optional<Date> end_date,
                                       int repeat_every,
                                       std::optional<DayOfMonth> day_of_month)
    : frequency_{frequency},
      start_date_{start_date},
      end_date_{end_date},
      repeat_every_{repeat_every},
      day_of_month_{day_of_month.value_or(
          DayOfMonth{static_cast<int>(start_date.day())})} {
    if (repeat_every < 1) {
        throw InvalidRecurrence{"repeat_every must be 1 or more, not " +
                                std::to_string(repeat_every)};
    }
    if (end_date && *end_date < start_date) {
        throw InvalidRecurrence{"the end " + end_date->to_string() +
                                " is before the start " +
                                start_date.to_string()};
    }
    if (frequency == Frequency::Once) {
        if (end_date && *end_date != start_date) {
            throw InvalidRecurrence{
                "a one-time schedule ends on its start date"};
        }
        end_date_ = start_date;
    }
}

Frequency RecurrenceSchedule::frequency() const noexcept {
    return frequency_;
}

Date RecurrenceSchedule::start_date() const noexcept {
    return start_date_;
}

const std::optional<Date>& RecurrenceSchedule::end_date() const noexcept {
    return end_date_;
}

int RecurrenceSchedule::repeat_every() const noexcept {
    return repeat_every_;
}

DayOfMonth RecurrenceSchedule::day_of_month() const noexcept {
    return day_of_month_;
}

Date RecurrenceSchedule::nth(long k) const {
    switch (frequency_) {
        case Frequency::Once:
            return start_date_;
        case Frequency::Weekly:
            return start_date_.add_days(
                static_cast<int>(k * 7 * repeat_every_));
        case Frequency::Monthly: {
            const Date month =
                Date::from_ymd(start_date_.year(), start_date_.month(), 1)
                    .add_months(static_cast<int>(k * repeat_every_));
            return day_of_month_.in(month.year(), month.month());
        }
        case Frequency::Yearly:
            return day_of_month_.in(
                start_date_.year() + static_cast<int>(k * repeat_every_),
                start_date_.month());
    }
    return start_date_;
}

long RecurrenceSchedule::first_index_near(Date date) const {
    if (date <= start_date_) {
        return 0;
    }
    long period = 1;
    long distance = 0;
    switch (frequency_) {
        case Frequency::Once:
            return 0;
        case Frequency::Weekly:
            period = 7L * repeat_every_;
            distance = start_date_.days_until(date);
            break;
        case Frequency::Monthly:
            period = repeat_every_;
            distance = months_since_year_zero(date) -
                       months_since_year_zero(start_date_);
            break;
        case Frequency::Yearly:
            period = repeat_every_;
            distance = date.year() - start_date_.year();
            break;
    }
    // one period earlier than the estimate, so no due date is skipped
    return std::max(0L, distance / period - 1);
}

std::vector<Date> RecurrenceSchedule::occurrences(Date from, Date to) const {
    std::vector<Date> result;
    const Date last = end_date_ && *end_date_ < to ? *end_date_ : to;
    for (long k = first_index_near(from);; ++k) {
        if (frequency_ == Frequency::Once && k > 0) {
            break;
        }
        const Date date = nth(k);
        if (date > last) {
            break;
        }
        if (date >= from && date >= start_date_) {
            result.push_back(date);
        }
    }
    return result;
}

std::optional<Date> RecurrenceSchedule::next_after(Date date) const {
    for (long k = first_index_near(date);; ++k) {
        if (frequency_ == Frequency::Once && k > 0) {
            return std::nullopt;
        }
        const Date due = nth(k);
        if (end_date_ && due > *end_date_) {
            return std::nullopt;
        }
        if (due > date && due >= start_date_) {
            return due;
        }
    }
}

}  // namespace smartfi::domain
