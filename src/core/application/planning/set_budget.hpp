/**
 * @file    set_budget.hpp
 * @brief   Use case: create or change a budget
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <optional>

#include "application/authorization.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/planning/budget.hpp"

namespace smartfi::application {

struct SetBudgetCommand {
    domain::Uuid book_id;
    /// Created by the client. A new id creates the budget, a known id
    /// changes it.
    domain::Uuid id;
    domain::Uuid account_id;
    domain::BudgetPeriod period;
    domain::Money amount;
    domain::Date valid_from;
    std::optional<domain::Date> valid_to = std::nullopt;
    /// Required to change a budget: the version the client has seen.
    std::optional<std::int32_t> version = std::nullopt;
};

/// Needs the role editor.
///
/// - The account must be an active Expense account of the book
///   (UnknownAccount, AccountArchived, BudgetRequiresExpenseAccount).
/// - Another budget of the same account and period whose validity overlaps
///   throws Conflict, so there is never more than one limit for a month.
/// - Changing needs the current version (Conflict otherwise); account and
///   period cannot be changed (Conflict, create a new budget instead).
///
/// Returns the version after the call.
class SetBudget {
  public:
    explicit SetBudget(UnitOfWorkFactory& transactions)
        : transactions_{transactions} {}

    std::int32_t execute(const UserContext& user,
                         const SetBudgetCommand& command);

  private:
    UnitOfWorkFactory& transactions_;
};

}  // namespace smartfi::application
