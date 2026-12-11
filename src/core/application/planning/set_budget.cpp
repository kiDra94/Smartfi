/**
 * @file    set_budget.cpp
 * @brief   Use case: create or change a budget - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/set_budget.hpp"

#include <string>

#include "application/errors.hpp"
#include "domain/ledger/posting_policy.hpp"

namespace smartfi::application {

namespace {

void check_account(UnitOfWork& uow, const domain::Budget& budget) {
    const auto account =
        uow.accounts().find(budget.book_id(), budget.account_id());
    if (!account) {
        throw domain::UnknownAccount{"unknown account " +
                                     budget.account_id().to_string()};
    }
    if (account->type() != domain::AccountType::Expense) {
        throw domain::BudgetRequiresExpenseAccount{
            "a budget needs an Expense account, " + account->name().value() +
            " is none"};
    }
    if (account->is_archived()) {
        throw domain::AccountArchived{"the account " + account->name().value() +
                                      " is archived"};
    }
}

/// Two validity ranges overlap; an empty end means "open".
bool overlaps(const domain::Budget& a, const domain::Budget& b) {
    const bool a_ends_before_b = a.valid_to() && *a.valid_to() < b.valid_from();
    const bool b_ends_before_a = b.valid_to() && *b.valid_to() < a.valid_from();
    return !a_ends_before_b && !b_ends_before_a;
}

void check_no_overlap(UnitOfWork& uow, const domain::Budget& budget) {
    for (const domain::Budget& other : uow.budgets().list(budget.book_id())) {
        if (other.id() != budget.id() &&
            other.account_id() == budget.account_id() &&
            other.period() == budget.period() && overlaps(other, budget)) {
            throw Conflict{"the budget overlaps budget " +
                           other.id().to_string() +
                           " of the same account and period"};
        }
    }
}

}  // namespace

std::int32_t SetBudget::execute(const UserContext& user,
                                const SetBudgetCommand& command) {
    auto uow = transactions_.begin();
    require_role(*uow, user, command.book_id, domain::MemberRole::Editor);

    auto stored = uow->budgets().find(command.book_id, command.id);
    if (!stored) {
        const domain::Budget budget = domain::Budget::create(
            command.id, command.book_id, command.account_id, command.period,
            command.amount, command.valid_from, command.valid_to);
        check_account(*uow, budget);
        check_no_overlap(*uow, budget);
        uow->budgets().add(budget);
        uow->commit();
        return budget.version();
    }

    domain::Budget budget = *stored;
    if (budget.is_deleted()) {
        throw NotFound{"the budget " + command.id.to_string() + " was removed"};
    }
    if (!command.version || *command.version != budget.version()) {
        throw Conflict{"the budget was changed in the meantime (version " +
                       std::to_string(budget.version()) + ")"};
    }
    if (budget.account_id() != command.account_id ||
        budget.period() != command.period) {
        throw Conflict{"account and period of a budget cannot change"};
    }
    const std::int32_t loaded = budget.version();
    budget.change(command.amount, command.valid_from, command.valid_to);
    check_account(*uow, budget);
    check_no_overlap(*uow, budget);
    if (!uow->budgets().save(budget, loaded)) {
        throw Conflict{"the budget was changed in the meantime"};
    }
    uow->commit();
    return budget.version();
}

}  // namespace smartfi::application
