/**
 * @file    reverse_entry.cpp
 * @brief   Use case: reverse an entry - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/reverse_entry.hpp"

#include "application/books/book_lookup.hpp"
#include "application/errors.hpp"
#include "application/ledger/account_support.hpp"
#include "application/ledger/entry_lookup.hpp"
#include "domain/ledger/posting_policy.hpp"

namespace smartfi::application {

BookEntryResult ReverseEntry::execute(const UserContext& user,
                                      const ReverseEntryCommand& command) {
    auto uow = transactions_.begin();
    require_role(*uow, user, command.book_id, domain::MemberRole::Editor);
    const domain::JournalEntry original =
        get_entry(*uow, command.book_id, command.entry_id);
    const domain::JournalEntry reversal =
        original.make_reversal(command.reversal_id, command.date);

    if (const auto existing =
            uow->entries().find(command.book_id, command.reversal_id)) {
        if (!same_content(*existing, reversal)) {
            throw Conflict{"the entry id " + command.reversal_id.to_string() +
                           " is used with other content"};
        }
        return {command.reversal_id, *existing->number(), false};
    }
    if (uow->entries().is_reversed(command.book_id, command.entry_id)) {
        throw domain::AlreadyReversed{"the entry " +
                                      command.entry_id.to_string() +
                                      " is reversed already"};
    }

    const domain::Book book = get_book(*uow, command.book_id);
    AccountCache accounts{*uow, command.book_id};
    domain::PostingPolicy::check(reversal, book, accounts.lookup());
    const std::int64_t number = uow->entries().add(reversal);
    uow->commit();
    return {command.reversal_id, number, true};
}

}  // namespace smartfi::application
