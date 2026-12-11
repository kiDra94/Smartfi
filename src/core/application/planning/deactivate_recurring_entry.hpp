/**
 * @file    deactivate_recurring_entry.hpp
 * @brief   Use case: pause a recurring entry
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>

#include "application/authorization.hpp"
#include "application/ports/unit_of_work.hpp"

namespace smartfi::application {

/// Needs the role editor. A paused entry is not booked until it is activated again. An old version throws Conflict; a paused entry stays as it is.
class DeactivateRecurringEntry {
  public:
    explicit DeactivateRecurringEntry(UnitOfWorkFactory& transactions)
        : transactions_{transactions} {}

    /// Returns the new version.
    std::int32_t execute(const UserContext& user, const domain::Uuid& book_id,
                         const domain::Uuid& id, std::int32_t version);

  private:
    UnitOfWorkFactory& transactions_;
};

}  // namespace smartfi::application
