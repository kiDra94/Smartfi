/**
 * @file    entry_lookup.cpp
 * @brief   Loading an entry that must exist - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/entry_lookup.hpp"

#include "application/errors.hpp"

namespace smartfi::application {

domain::JournalEntry get_entry(UnitOfWork& uow, const domain::Uuid& book_id,
                               const domain::Uuid& id) {
    auto entry = uow.entries().find(book_id, id);
    if (!entry) {
        throw NotFound{"no entry " + id.to_string()};
    }
    return *entry;
}

}  // namespace smartfi::application
