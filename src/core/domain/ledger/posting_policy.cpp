/**
 * @file    posting_policy.cpp
 * @brief   Checks an entry against its accounts and book before booking -
 *          Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/ledger/posting_policy.hpp"

#include <string>

namespace smartfi::domain {

void PostingPolicy::check(const JournalEntry& entry, const Book& book,
                          const AccountLookup& find_account) {
    for (const Posting& posting : entry.postings()) {
        const std::string line = "line " + std::to_string(posting.line_no);
        const Account* account = find_account(posting.account_id);
        if (account == nullptr) {
            throw UnknownAccount{line + ": unknown account " +
                                 posting.account_id.to_string()};
        }
        if (account->book_id() != book.id()) {
            throw AccountFromOtherBook{line + ": the account " +
                                       account->name().value() +
                                       " belongs to another book"};
        }
        if (account->is_archived()) {
            throw AccountArchived{line + ": the account " +
                                  account->name().value() + " is archived"};
        }
    }
    if (book.is_locked(entry.date())) {
        throw PeriodLocked{"the book is locked until " +
                           book.locked_until()->to_string() +
                           ", the entry is on " + entry.date().to_string()};
    }
}

}  // namespace smartfi::domain
