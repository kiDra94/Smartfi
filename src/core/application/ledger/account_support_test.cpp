/**
 * @file    account_support_test.cpp
 * @brief   Tests for the account lookups and rules
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/account_support.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/books/chart_template.hpp"
#include "application/errors.hpp"
#include "application/testing/test_book.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestBook;
using smartfi::domain::Account;
using smartfi::domain::AccountName;
using smartfi::domain::AccountSubtype;
using smartfi::domain::AccountType;
using smartfi::domain::CreditCardTerms;
using smartfi::domain::DayOfMonth;
using smartfi::domain::InvalidParentAccount;
using smartfi::domain::Money;

namespace {

Account expense(TestBook& t, const char* name,
                std::optional<smartfi::domain::Uuid> parent = std::nullopt) {
    return Account::open(t.ids.next(), t.book_id, AccountName{name},
                         AccountType::Expense, AccountSubtype::General,
                         std::nullopt, parent);
}

Account card(TestBook& t, smartfi::domain::Uuid settlement) {
    return Account::open(t.ids.next(), t.book_id, AccountName{"Visa"},
                         AccountType::Liability, AccountSubtype::CreditCard,
                         CreditCardTerms{DayOfMonth{20}, DayOfMonth{28},
                                         settlement, Money::parse("3000")});
}

}  // namespace

TEST_CASE("get_account: the account of the book or NotFound", "[application]") {
    TestBook t;
    auto uow = t.read();
    REQUIRE(get_account(uow, t.book_id, t.account_id("Bank")).name().value() ==
            "Bank");
    REQUIRE_THROWS_AS(get_account(uow, t.book_id, t.ids.next()), NotFound);
    REQUIRE_THROWS_AS(get_account(uow, t.ids.next(), t.account_id("Bank")),
                      NotFound);
}

TEST_CASE("AccountCache: loads each account once and keeps pointers",
          "[application]") {
    TestBook t;
    auto uow = t.read();
    AccountCache cache{uow, t.book_id};
    const Account* bank = cache.find(t.account_id("Bank"));
    REQUIRE(bank != nullptr);
    REQUIRE(cache.find(t.account_id("Wallet")) != nullptr);
    REQUIRE(cache.find(t.account_id("Bank")) == bank);
    REQUIRE(cache.lookup()(t.ids.next()) == nullptr);
}

TEST_CASE("check_parent: same book, same type, active, no cycle",
          "[application]") {
    TestBook t;
    auto uow = t.read();
    const auto groceries = t.account_id("Groceries");
    REQUIRE_NOTHROW(check_parent(uow, expense(t, "Food")));
    REQUIRE_NOTHROW(check_parent(uow, expense(t, "Billa", groceries)));
    // unknown, other type
    REQUIRE_THROWS_AS(check_parent(uow, expense(t, "X", t.ids.next())),
                      InvalidParentAccount);
    REQUIRE_THROWS_AS(check_parent(uow, expense(t, "X", t.account_id("Bank"))),
                      InvalidParentAccount);
    // archived
    Account leisure = t.account("Leisure");
    leisure.archive();
    REQUIRE(uow.accounts().save(leisure, 1));
    REQUIRE_THROWS_AS(check_parent(uow, expense(t, "X", leisure.id())),
                      InvalidParentAccount);
    // cycle: Billa under Groceries, then Groceries under Billa
    const Account billa = expense(t, "Billa", groceries);
    uow.accounts().add(billa);
    Account moved = t.account("Groceries");
    moved.move_under(billa.id());
    REQUIRE_THROWS_AS(check_parent(uow, moved), InvalidParentAccount);
}

TEST_CASE("check_settlement_account: an active Asset of the book",
          "[application]") {
    TestBook t;
    auto uow = t.read();
    REQUIRE_NOTHROW(
        check_settlement_account(uow, card(t, t.account_id("Bank"))));
    REQUIRE_NOTHROW(check_settlement_account(uow, expense(t, "No card")));
    REQUIRE_THROWS_AS(
        check_settlement_account(uow, card(t, t.account_id("Groceries"))),
        smartfi::domain::InvalidCreditCardTerms);
    REQUIRE_THROWS_AS(check_settlement_account(uow, card(t, t.ids.next())),
                      smartfi::domain::InvalidCreditCardTerms);
}

TEST_CASE("check_name_is_free: active accounts, case ignored",
          "[application]") {
    TestBook t;
    auto uow = t.read();
    REQUIRE_THROWS_AS(check_name_is_free(uow, expense(t, "groceries")),
                      Conflict);
    REQUIRE_NOTHROW(check_name_is_free(uow, expense(t, "Restaurants")));
    // the account itself does not count
    REQUIRE_NOTHROW(check_name_is_free(uow, t.account("Groceries")));
    // archived accounts free their name
    Account groceries = t.account("Groceries");
    groceries.archive();
    REQUIRE(uow.accounts().save(groceries, 1));
    REQUIRE_NOTHROW(check_name_is_free(uow, expense(t, "Groceries")));
}

TEST_CASE("opening_balances_account: found, or opened again", "[application]") {
    TestBook t;
    auto uow = t.read();
    const auto existing = t.account_id(kOpeningBalancesName);
    REQUIRE(opening_balances_account(uow, t.ids, t.book_id).id() == existing);

    Account renamed = t.account(kOpeningBalancesName);
    renamed.rename(AccountName{"Start"});
    REQUIRE(uow.accounts().save(renamed, 1));
    const Account opened = opening_balances_account(uow, t.ids, t.book_id);
    REQUIRE(opened.id() != existing);
    REQUIRE(opened.type() == AccountType::Equity);
    REQUIRE(opening_balances_account(uow, t.ids, t.book_id).id() ==
            opened.id());
}
