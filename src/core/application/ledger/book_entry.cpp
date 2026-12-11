/**
 * @file    book_entry.cpp
 * @brief   Use case: book a manual entry - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/book_entry.hpp"

#include "application/books/book_lookup.hpp"
#include "application/errors.hpp"
#include "application/ledger/account_support.hpp"
#include "domain/ledger/posting_policy.hpp"

namespace smartfi::application {

namespace {

bool same_lines(const std::vector<domain::Posting>& a,
                const std::vector<domain::Posting>& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].line_no != b[i].line_no ||
            a[i].account_id != b[i].account_id || a[i].amount != b[i].amount ||
            a[i].memo != b[i].memo) {
            return false;
        }
    }
    return true;
}

}  // namespace

bool same_content(const domain::JournalEntry& a,
                  const domain::JournalEntry& b) {
    return a.id() == b.id() && a.book_id() == b.book_id() &&
           a.date() == b.date() && a.description() == b.description() &&
           a.source() == b.source() && same_lines(a.postings(), b.postings()) &&
           a.reverses() == b.reverses() && a.corrects() == b.corrects() &&
           a.recurring_ref() == b.recurring_ref() &&
           a.external_ref() == b.external_ref();
}

BookEntryResult BookEntry::execute(const UserContext& user,
                                   const BookEntryCommand& command) {
    auto uow = transactions_.begin();
    require_role(*uow, user, command.book_id, domain::MemberRole::Editor);

    const domain::JournalEntry entry =
        domain::JournalEntry::create(command.id, command.book_id, command.date,
                                     command.description, command.postings);
    if (const auto existing =
            uow->entries().find(command.book_id, command.id)) {
        if (!same_content(*existing, entry)) {
            throw Conflict{"the entry id " + command.id.to_string() +
                           " is used with other content"};
        }
        return {command.id, *existing->number(), false};
    }

    const domain::Book book = get_book(*uow, command.book_id);
    AccountCache accounts{*uow, command.book_id};
    domain::PostingPolicy::check(entry, book, accounts.lookup());
    const std::int64_t number = uow->entries().add(entry);
    uow->commit();
    return {command.id, number, true};
}

}  // namespace smartfi::application
