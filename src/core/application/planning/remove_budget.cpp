/**
 * @file    remove_budget.cpp
 * @brief   Use case: remove a budget - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/remove_budget.hpp"

#include <string>

#include "application/errors.hpp"

namespace smartfi::application {

void RemoveBudget::execute(const UserContext& user, const domain::Uuid& book_id,
                           const domain::Uuid& id, std::int32_t version) {
    auto uow = transactions_.begin();
    require_role(*uow, user, book_id, domain::MemberRole::Editor);
    auto budget = uow->budgets().find(book_id, id);
    if (!budget || budget->is_deleted()) {
        throw NotFound{"no budget " + id.to_string()};
    }
    if (budget->version() != version) {
        throw Conflict{"the budget was changed in the meantime (version " +
                       std::to_string(budget->version()) + ")"};
    }
    budget->remove();
    if (!uow->budgets().save(*budget, version)) {
        throw Conflict{"the budget was changed in the meantime"};
    }
    uow->commit();
}

}  // namespace smartfi::application
