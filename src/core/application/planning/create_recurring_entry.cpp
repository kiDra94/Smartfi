/**
 * @file    create_recurring_entry.cpp
 * @brief   Use case: create a recurring entry - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/create_recurring_entry.hpp"

#include "application/errors.hpp"
#include "application/planning/recurring_entry_support.hpp"
#include "domain/planning/recurring_entry.hpp"

namespace smartfi::application {

domain::Uuid CreateRecurringEntry::execute(
    const UserContext& user, const CreateRecurringEntryCommand& command) {
    auto uow = transactions_.begin();
    require_role(*uow, user, command.book_id, domain::MemberRole::Editor);
    const domain::Uuid id = command.id ? *command.id : ids_.next();
    const domain::RecurringEntry entry =
        domain::RecurringEntry::create(id, command.book_id, command.description,
                                       command.lines, command.schedule);
    check_line_accounts(*uow, command.book_id, entry.lines());
    if (uow->recurring_entries().find(command.book_id, id)) {
        throw Conflict{"the recurring entry id " + id.to_string() + " is used"};
    }
    uow->recurring_entries().add(entry);
    uow->commit();
    return id;
}

}  // namespace smartfi::application
