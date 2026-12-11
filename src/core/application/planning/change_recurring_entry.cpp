/**
 * @file    change_recurring_entry.cpp
 * @brief   Use case: change a recurring entry - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/change_recurring_entry.hpp"

#include "application/planning/recurring_entry_support.hpp"

namespace smartfi::application {

std::int32_t ChangeRecurringEntry::execute(
    const UserContext& user, const ChangeRecurringEntryCommand& command) {
    auto uow = transactions_.begin();
    require_role(*uow, user, command.book_id, domain::MemberRole::Editor);
    domain::RecurringEntry entry =
        get_recurring_entry(*uow, command.book_id, command.id);
    require_version(entry, command.version);
    entry.change_terms(command.description, command.lines, command.schedule);
    check_line_accounts(*uow, command.book_id, entry.lines());
    save_and_commit(*uow, entry, command.version);
    return entry.version();
}

}  // namespace smartfi::application
