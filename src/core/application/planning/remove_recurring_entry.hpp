/**
 * @file    remove_recurring_entry.hpp
 * @brief   Use case: remove a recurring entry
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>

#include "application/authorization.hpp"
#include "application/ports/unit_of_work.hpp"

namespace smartfi::application {

/// Needs the role editor. Sets the tombstone, so the entry is gone for the user but other devices still learn about the removal. An old version throws Conflict.
class RemoveRecurringEntry {
  public:
    explicit RemoveRecurringEntry(UnitOfWorkFactory& transactions)
        : transactions_{transactions} {}

    /// Returns the new version.
    std::int32_t execute(const UserContext& user, const domain::Uuid& book_id,
                         const domain::Uuid& id, std::int32_t version);

  private:
    UnitOfWorkFactory& transactions_;
};

}  // namespace smartfi::application
