/**
 * @file    deactivate_recurring_entry.cpp
 * @brief   Use case: pause a recurring entry - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/deactivate_recurring_entry.hpp"

#include "application/planning/recurring_entry_support.hpp"

namespace smartfi::application {

std::int32_t DeactivateRecurringEntry::execute(const UserContext& user,
                                               const domain::Uuid& book_id,
                                               const domain::Uuid& id,
                                               std::int32_t version) {
    auto uow = transactions_.begin();
    require_role(*uow, user, book_id, domain::MemberRole::Editor);
    domain::RecurringEntry entry = get_recurring_entry(*uow, book_id, id);
    require_version(entry, version);
    entry.deactivate();
    save_and_commit(*uow, entry, version);
    return entry.version();
}

}  // namespace smartfi::application
