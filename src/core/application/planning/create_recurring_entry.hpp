/**
 * @file    create_recurring_entry.hpp
 * @brief   Use case: create a recurring entry (Dauerauftrag)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "application/authorization.hpp"
#include "application/ports/id_generator.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/ledger/posting.hpp"
#include "domain/planning/recurrence_schedule.hpp"

namespace smartfi::application {

struct CreateRecurringEntryCommand {
    domain::Uuid book_id;
    std::string description;
    std::vector<domain::Posting> lines;
    domain::RecurrenceSchedule schedule;
    /// The id from the client; a new one if empty.
    std::optional<domain::Uuid> id = std::nullopt;
};

/// Needs the role editor. The lines follow the rules of journal entries and
/// all their accounts must be active accounts of the book. A used id throws
/// Conflict.
class CreateRecurringEntry {
  public:
    CreateRecurringEntry(UnitOfWorkFactory& transactions, IdGenerator& ids)
        : transactions_{transactions}, ids_{ids} {}

    domain::Uuid execute(const UserContext& user,
                         const CreateRecurringEntryCommand& command);

  private:
    UnitOfWorkFactory& transactions_;
    IdGenerator& ids_;
};

}  // namespace smartfi::application
