/**
 * @file    recurring_entry.cpp
 * @brief   A template the server books on every due date (aggregate root) -
 *          Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/planning/recurring_entry.hpp"

#include <utility>

namespace smartfi::domain {

namespace {

/// The first due date on or after the date.
std::optional<Date> first_due_from(const RecurrenceSchedule& schedule,
                                   Date date) {
    return schedule.next_after(date.add_days(-1));
}

}  // namespace

RecurringEntry RecurringEntry::create(Uuid id, Uuid book_id,
                                      std::string description,
                                      std::vector<Posting> lines,
                                      RecurrenceSchedule schedule) {
    check_postings(lines);
    return RecurringEntry{id, book_id, std::move(description), std::move(lines),
                          std::move(schedule)};
}

RecurringEntry::RecurringEntry(Uuid id, Uuid book_id, std::string description,
                               std::vector<Posting> lines,
                               RecurrenceSchedule schedule)
    : id_{id},
      book_id_{book_id},
      description_{std::move(description)},
      lines_{std::move(lines)},
      schedule_{std::move(schedule)},
      next_due_{first_due_from(schedule_, schedule_.start_date())} {}

Uuid RecurringEntry::id() const noexcept {
    return id_;
}
Uuid RecurringEntry::book_id() const noexcept {
    return book_id_;
}
const std::string& RecurringEntry::description() const noexcept {
    return description_;
}
const std::vector<Posting>& RecurringEntry::lines() const noexcept {
    return lines_;
}
const RecurrenceSchedule& RecurringEntry::schedule() const noexcept {
    return schedule_;
}
const std::optional<Date>& RecurringEntry::next_due() const noexcept {
    return next_due_;
}
bool RecurringEntry::is_active() const noexcept {
    return active_;
}
bool RecurringEntry::is_deleted() const noexcept {
    return deleted_;
}
std::int32_t RecurringEntry::version() const noexcept {
    return version_;
}

void RecurringEntry::changed() noexcept {
    ++version_;
}

void RecurringEntry::change_terms(std::string description,
                                  std::vector<Posting> lines,
                                  RecurrenceSchedule schedule) {
    check_postings(lines);
    const Date from = next_due_ && *next_due_ > schedule.start_date()
                          ? *next_due_
                          : schedule.start_date();
    description_ = std::move(description);
    lines_ = std::move(lines);
    schedule_ = std::move(schedule);
    next_due_ = first_due_from(schedule_, from);
    changed();
}

void RecurringEntry::activate() {
    if (active_) {
        return;
    }
    active_ = true;
    changed();
}

void RecurringEntry::deactivate() {
    if (!active_) {
        return;
    }
    active_ = false;
    changed();
}

void RecurringEntry::remove() {
    if (deleted_) {
        return;
    }
    deleted_ = true;
    changed();
}

std::vector<Date> RecurringEntry::due_dates_until(Date today) const {
    if (!active_ || deleted_ || !next_due_ || *next_due_ > today) {
        return {};
    }
    return schedule_.occurrences(*next_due_, today);
}

void RecurringEntry::mark_executed(Date date) {
    next_due_ = schedule_.next_after(date);
    if (schedule_.frequency() == Frequency::Once) {
        active_ = false;
    }
    changed();
}

}  // namespace smartfi::domain
