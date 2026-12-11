/**
 * @file    entry_lookup.hpp
 * @brief   Loading an entry that must exist
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include "application/ports/unit_of_work.hpp"
#include "domain/ledger/journal_entry.hpp"

namespace smartfi::application {

/// The entry of the book, or NotFound.
domain::JournalEntry get_entry(UnitOfWork& uow, const domain::Uuid& book_id,
                               const domain::Uuid& id);

}  // namespace smartfi::application
