/**
 * @file    recurring_entry.hpp
 * @brief   A template the server books on every due date (aggregate root)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "domain/ledger/posting.hpp"
#include "domain/planning/recurrence_schedule.hpp"
#include "domain/shared/date.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

/// Dauerauftrag. A template with fixed amounts that the server books on every
/// due date, e.g. rent on the 1st. Its lines follow the same rules as the
/// postings of a journal entry. Bills whose amount changes are booked by
/// hand instead.
class RecurringEntry {
  public:
    /// Throws like check_postings for invalid lines. next_due is the first
    /// due date of the schedule.
    static RecurringEntry create(Uuid id, Uuid book_id, std::string description,
                                 std::vector<Posting> lines,
                                 RecurrenceSchedule schedule);

    Uuid id() const noexcept;
    Uuid book_id() const noexcept;
    const std::string& description() const noexcept;
    const std::vector<Posting>& lines() const noexcept;
    const RecurrenceSchedule& schedule() const noexcept;

    /// The next date that has not been booked yet; empty when the schedule
    /// has ended.
    const std::optional<Date>& next_due() const noexcept;

    bool is_active() const noexcept;
    bool is_deleted() const noexcept;
    std::int32_t version() const noexcept;

    /// Replaces the description, all lines and the schedule. next_due becomes
    /// the first due date of the new schedule that is not before the old
    /// next_due. Increases the version.
    void change_terms(std::string description, std::vector<Posting> lines,
                      RecurrenceSchedule schedule);

    void activate();
    void deactivate();

    /// Tombstone: the entry stays stored but is gone for the user. Later
    /// calls change nothing.
    void remove();

    /// Every due date from next_due up to and including today, so missed days
    /// are caught up. Empty when inactive or deleted.
    std::vector<Date> due_dates_until(Date today) const;

    /// The entry for this date was booked: next_due moves to the next due
    /// date after it. A one-time entry becomes inactive.
    void mark_executed(Date date);

  private:
    RecurringEntry(Uuid id, Uuid book_id, std::string description,
                   std::vector<Posting> lines, RecurrenceSchedule schedule);

    void changed() noexcept;

    Uuid id_;
    Uuid book_id_;
    std::string description_;
    std::vector<Posting> lines_;
    RecurrenceSchedule schedule_;
    std::optional<Date> next_due_;
    bool active_ = true;
    bool deleted_ = false;
    std::int32_t version_ = 1;
};

}  // namespace smartfi::domain
