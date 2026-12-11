/**
 * @file    account_support.cpp
 * @brief   Account lookups and rules - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/account_support.hpp"

#include <set>
#include <string>
#include <string_view>

#include "application/books/chart_template.hpp"
#include "application/errors.hpp"

namespace smartfi::application {

using domain::Account;
using domain::Uuid;

namespace {

bool same_name(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        const auto lower = [](char c) {
            return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
        };
        if (lower(a[i]) != lower(b[i])) {
            return false;
        }
    }
    return true;
}

}  // namespace

Account get_account(UnitOfWork& uow, const Uuid& book_id, const Uuid& id) {
    auto account = uow.accounts().find(book_id, id);
    if (!account) {
        throw NotFound{"no account " + id.to_string()};
    }
    return *account;
}

const Account* AccountCache::find(const Uuid& id) {
    if (const auto it = accounts_.find(id); it != accounts_.end()) {
        return &it->second;
    }
    auto account = uow_.accounts().find(book_id_, id);
    if (!account) {
        return nullptr;
    }
    return &accounts_.emplace(id, std::move(*account)).first->second;
}

void check_parent(UnitOfWork& uow, const Account& account) {
    if (!account.parent_id()) {
        return;
    }
    const auto parent =
        uow.accounts().find(account.book_id(), *account.parent_id());
    if (!parent || parent->is_archived() || parent->type() != account.type()) {
        throw domain::InvalidParentAccount{
            "the parent must be an active account of the same book and type"};
    }
    // walk up: the account must not be above its new parent
    std::set<Uuid> seen{account.id()};
    std::optional<Uuid> next = parent->id();
    while (next) {
        if (!seen.insert(*next).second) {
            throw domain::InvalidParentAccount{
                "the parent is below the account itself"};
        }
        const auto above = uow.accounts().find(account.book_id(), *next);
        next = above ? above->parent_id() : std::nullopt;
    }
}

void check_settlement_account(UnitOfWork& uow, const Account& account) {
    if (!account.credit_card_terms()) {
        return;
    }
    const auto settlement = uow.accounts().find(
        account.book_id(), account.credit_card_terms()->settlement_account());
    if (!settlement || settlement->is_archived() ||
        settlement->type() != domain::AccountType::Asset) {
        throw domain::InvalidCreditCardTerms{
            "the settlement account must be an active Asset of the same book"};
    }
}

void check_name_is_free(UnitOfWork& uow, const Account& account) {
    for (const Account& other : uow.accounts().list(account.book_id())) {
        if (other.id() != account.id() && !other.is_archived() &&
            same_name(other.name().value(), account.name().value())) {
            throw Conflict{"an account named \"" +
                           std::string{account.name().value()} +
                           "\" exists already"};
        }
    }
}

Account opening_balances_account(UnitOfWork& uow, IdGenerator& ids,
                                 const Uuid& book_id) {
    for (const Account& account : uow.accounts().list(book_id)) {
        if (account.type() == domain::AccountType::Equity &&
            !account.is_archived() &&
            account.name().value() == kOpeningBalancesName) {
            return account;
        }
    }
    Account account = Account::open(
        ids.next(), book_id, domain::AccountName{kOpeningBalancesName},
        domain::AccountType::Equity, domain::AccountSubtype::General);
    uow.accounts().add(account);
    return account;
}

}  // namespace smartfi::application
