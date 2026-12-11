/**
 * @file    recurring_entry_support.cpp
 * @brief   Shared steps of the recurring entry use cases - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/recurring_entry_support.hpp"

#include <string>

#include "application/errors.hpp"
#include "application/ledger/account_support.hpp"
#include "domain/ledger/posting_policy.hpp"

namespace smartfi::application {

domain::RecurringEntry get_recurring_entry(UnitOfWork& uow,
                                           const domain::Uuid& book_id,
                                           const domain::Uuid& id) {
    auto entry = uow.recurring_entries().find(book_id, id);
    if (!entry || entry->is_deleted()) {
        throw NotFound{"no recurring entry " + id.to_string()};
    }
    return *entry;
}

void check_line_accounts(UnitOfWork& uow, const domain::Uuid& book_id,
                         const std::vector<domain::Posting>& lines) {
    AccountCache accounts{uow, book_id};
    for (const domain::Posting& line : lines) {
        const domain::Account* account = accounts.find(line.account_id);
        const std::string where = "line " + std::to_string(line.line_no);
        if (account == nullptr) {
            throw domain::UnknownAccount{where + ": unknown account " +
                                         line.account_id.to_string()};
        }
        if (account->is_archived()) {
            throw domain::AccountArchived{where + ": the account " +
                                          account->name().value() +
                                          " is archived"};
        }
    }
}

void require_version(const domain::RecurringEntry& entry,
                     std::int32_t expected_version) {
    if (entry.version() != expected_version) {
        throw Conflict{
            "the recurring entry was changed in the meantime "
            "(version " +
            std::to_string(entry.version()) + ")"};
    }
}

void save_and_commit(UnitOfWork& uow, const domain::RecurringEntry& entry,
                     std::int32_t loaded_version) {
    if (entry.version() == loaded_version) {
        return;
    }
    if (!uow.recurring_entries().save(entry, loaded_version)) {
        throw Conflict{"the recurring entry was changed in the meantime"};
    }
    uow.commit();
}

}  // namespace smartfi::application
