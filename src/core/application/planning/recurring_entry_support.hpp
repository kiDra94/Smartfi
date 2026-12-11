/**
 * @file    recurring_entry_support.hpp
 * @brief   Shared steps of the recurring entry use cases
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <vector>

#include "application/ports/unit_of_work.hpp"
#include "domain/ledger/posting.hpp"
#include "domain/planning/recurring_entry.hpp"

namespace smartfi::application {

/// The recurring entry of the book, or NotFound (also for a removed one).
domain::RecurringEntry get_recurring_entry(UnitOfWork& uow,
                                           const domain::Uuid& book_id,
                                           const domain::Uuid& id);

/// Every account of the lines belongs to the book (UnknownAccount) and is not
/// archived (AccountArchived).
void check_line_accounts(UnitOfWork& uow, const domain::Uuid& book_id,
                         const std::vector<domain::Posting>& lines);

/// Throws Conflict if the client saw an older version than the stored one.
void require_version(const domain::RecurringEntry& entry,
                     std::int32_t expected_version);

/// Saves a changed entry and commits; Conflict if someone saved it first.
/// Does nothing if the entry was not changed.
void save_and_commit(UnitOfWork& uow, const domain::RecurringEntry& entry,
                     std::int32_t loaded_version);

}  // namespace smartfi::application
