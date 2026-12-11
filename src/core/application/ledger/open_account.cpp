/**
 * @file    open_account.cpp
 * @brief   Use case: open an account - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/open_account.hpp"

#include "application/books/book_lookup.hpp"
#include "application/errors.hpp"
#include "application/ledger/account_support.hpp"
#include "domain/ledger/journal_entry.hpp"
#include "domain/ledger/posting_policy.hpp"

namespace smartfi::application {

OpenAccountResult OpenAccount::execute(const UserContext& user,
                                       const OpenAccountCommand& command) {
    auto uow = transactions_.begin();
    require_role(*uow, user, command.book_id, domain::MemberRole::Editor);
    const domain::Book book = get_book(*uow, command.book_id);

    const domain::Uuid id = command.id ? *command.id : ids_.next();
    const domain::Account account = domain::Account::open(
        id, book.id(), domain::AccountName{command.name}, command.type,
        command.subtype, command.card_terms, command.parent_id, command.number);
    if (uow->accounts().find(book.id(), id)) {
        throw Conflict{"the account id " + id.to_string() + " is used"};
    }
    check_name_is_free(*uow, account);
    check_parent(*uow, account);
    check_settlement_account(*uow, account);
    uow->accounts().add(account);

    OpenAccountResult result{id, std::nullopt};
    if (command.opening_balance && !command.opening_balance->is_zero()) {
        // the shown balance back to debit (+) / credit (-)
        domain::Money amount = *command.opening_balance;
        if (domain::display_sign(account.type()) < 0) {
            amount = -amount;
        }
        const domain::Account equity =
            opening_balances_account(*uow, ids_, book.id());
        const domain::JournalEntry entry = domain::JournalEntry::create(
            ids_.next(), book.id(),
            command.opening_date.value_or(clock_.today()),
            "Opening balance " + account.name().value(),
            {{1, account.id(), amount, ""}, {2, equity.id(), -amount, ""}},
            domain::EntrySource::OpeningBalance);
        AccountCache accounts{*uow, book.id()};
        domain::PostingPolicy::check(entry, book, accounts.lookup());
        result.opening_entry_number = uow->entries().add(entry);
    }
    uow->commit();
    return result;
}

}  // namespace smartfi::application
