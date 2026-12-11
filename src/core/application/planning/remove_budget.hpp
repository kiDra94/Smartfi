/**
 * @file    remove_budget.hpp
 * @brief   Use case: remove a budget
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>

#include "application/authorization.hpp"
#include "application/ports/unit_of_work.hpp"

namespace smartfi::application {

/// Needs the role editor. Sets the tombstone: the budget is gone for the user
/// but other devices still learn about the removal. An old version throws
/// Conflict, an unknown or removed budget NotFound.
class RemoveBudget {
  public:
    explicit RemoveBudget(UnitOfWorkFactory& transactions)
        : transactions_{transactions} {}

    void execute(const UserContext& user, const domain::Uuid& book_id,
                 const domain::Uuid& id, std::int32_t version);

  private:
    UnitOfWorkFactory& transactions_;
};

}  // namespace smartfi::application
