/**
 * @file    change_recurring_entry.hpp
 * @brief   Use case: change description, lines and schedule of a recurring
 *          entry
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "application/authorization.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/ledger/posting.hpp"
#include "domain/planning/recurrence_schedule.hpp"

namespace smartfi::application {

struct ChangeRecurringEntryCommand {
    domain::Uuid book_id;
    domain::Uuid id;
    /// The version the client has seen.
    std::int32_t version;
    std::string description;
    /// Replace all lines.
    std::vector<domain::Posting> lines;
    domain::RecurrenceSchedule schedule;
};

/// Needs the role editor. Replaces description, all lines and the schedule
/// (RecurringEntry::change_terms). An old version throws Conflict. Returns
/// the new version.
class ChangeRecurringEntry {
  public:
    explicit ChangeRecurringEntry(UnitOfWorkFactory& transactions)
        : transactions_{transactions} {}

    std::int32_t execute(const UserContext& user,
                         const ChangeRecurringEntryCommand& command);

  private:
    UnitOfWorkFactory& transactions_;
};

}  // namespace smartfi::application
