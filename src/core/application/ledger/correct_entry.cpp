/**
 * @file    correct_entry.cpp
 * @brief   Use case: correct an entry - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/correct_entry.hpp"

#include "application/books/book_lookup.hpp"
#include "application/errors.hpp"
#include "application/ledger/account_support.hpp"
#include "application/ledger/book_entry.hpp"
#include "application/ledger/entry_lookup.hpp"
#include "domain/ledger/posting_policy.hpp"

namespace smartfi::application {

CorrectEntryResult CorrectEntry::execute(const UserContext& user,
                                         const CorrectEntryCommand& command) {
    auto uow = transactions_.begin();
    require_role(*uow, user, command.book_id, domain::MemberRole::Editor);
    const domain::JournalEntry original =
        get_entry(*uow, command.book_id, command.entry_id);
    const domain::JournalEntry reversal =
        original.make_reversal(command.reversal_id, command.date);
    const domain::JournalEntry correction =
        original.make_correction(command.correction_id, command.date,
                                 command.description, command.postings);

    const auto stored_reversal =
        uow->entries().find(command.book_id, command.reversal_id);
    const auto stored_correction =
        uow->entries().find(command.book_id, command.correction_id);
    if (stored_reversal || stored_correction) {
        if (!stored_reversal || !stored_correction ||
            !same_content(*stored_reversal, reversal) ||
            !same_content(*stored_correction, correction)) {
            throw Conflict{"the entry ids are used with other content"};
        }
        return {*stored_reversal->number(), *stored_correction->number(),
                false};
    }
    if (uow->entries().is_reversed(command.book_id, command.entry_id)) {
        throw domain::AlreadyReversed{"the entry " +
                                      command.entry_id.to_string() +
                                      " is reversed already"};
    }

    const domain::Book book = get_book(*uow, command.book_id);
    AccountCache accounts{*uow, command.book_id};
    domain::PostingPolicy::check(reversal, book, accounts.lookup());
    domain::PostingPolicy::check(correction, book, accounts.lookup());
    const std::int64_t reversal_number = uow->entries().add(reversal);
    const std::int64_t correction_number = uow->entries().add(correction);
    uow->commit();
    return {reversal_number, correction_number, true};
}

}  // namespace smartfi::application
