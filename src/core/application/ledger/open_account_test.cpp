/**
 * @file    open_account_test.cpp
 * @brief   Tests for OpenAccount
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/open_account.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <string>

#include "application/books/chart_template.hpp"
#include "application/books/set_lock_date.hpp"
#include "application/errors.hpp"
#include "application/testing/test_book.hpp"
#include "domain/ledger/posting_policy.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestBook;
using smartfi::domain::AccountSubtype;
using smartfi::domain::AccountType;
using smartfi::domain::CreditCardTerms;
using smartfi::domain::Date;
using smartfi::domain::DayOfMonth;
using smartfi::domain::EntrySource;
using smartfi::domain::JournalEntry;
using smartfi::domain::MemberRole;
using smartfi::domain::Money;

namespace {

struct OpenTest : TestBook {
    OpenAccount open{transactions, ids, clock};

    const JournalEntry& only_entry() {
        REQUIRE(database.state().entries.size() == 1);
        return database.state().entries.begin()->second.value;
    }

    CreditCardTerms terms(smartfi::domain::Uuid settlement) {
        return {DayOfMonth{20}, DayOfMonth{28}, settlement,
                Money::parse("3000")};
    }
};

}  // namespace

TEST_CASE("OpenAccount: opens the account", "[application]") {
    OpenTest t;
    const auto result = t.open.execute(
        t.owner,
        {t.book_id, "Savings", AccountType::Asset, AccountSubtype::Savings});
    REQUIRE_FALSE(result.opening_entry_number);
    const auto savings = t.account("Savings");
    REQUIRE(savings.id() == result.account_id);
    REQUIRE(savings.subtype() == AccountSubtype::Savings);
    REQUIRE(t.database.state().entries.empty());
}

TEST_CASE("OpenAccount: the client id is kept, a used id is a Conflict",
          "[application]") {
    OpenTest t;
    const auto id = t.ids.next();
    OpenAccountCommand command{t.book_id, "Savings", AccountType::Asset,
                               AccountSubtype::Savings};
    command.id = id;
    REQUIRE(t.open.execute(t.owner, command).account_id == id);
    command.name = "Other";
    REQUIRE_THROWS_AS(t.open.execute(t.owner, command), Conflict);
}

TEST_CASE(
    "OpenAccount: an opening balance is booked against Opening "
    "Balances",
    "[application]") {
    OpenTest t;
    OpenAccountCommand command{t.book_id, "Savings", AccountType::Asset,
                               AccountSubtype::Savings};
    command.opening_balance = Money::parse("1000");
    command.opening_date = Date::parse("2026-12-01");
    const auto result = t.open.execute(t.owner, command);
    REQUIRE(result.opening_entry_number == 1);

    const JournalEntry& entry = t.only_entry();
    REQUIRE(entry.source() == EntrySource::OpeningBalance);
    REQUIRE(entry.date() == Date::parse("2026-12-01"));
    REQUIRE(entry.number() == 1);
    REQUIRE(entry.postings().size() == 2);
    REQUIRE(entry.postings()[0].account_id == result.account_id);
    REQUIRE(entry.postings()[0].amount == Money::parse("1000"));
    REQUIRE(entry.postings()[1].account_id ==
            t.account_id(kOpeningBalancesName));
    REQUIRE(entry.postings()[1].amount == Money::parse("-1000"));
}

TEST_CASE("OpenAccount: a card debt is a credit, the date defaults to today",
          "[application]") {
    OpenTest t;
    OpenAccountCommand command{t.book_id, "Visa", AccountType::Liability,
                               AccountSubtype::CreditCard,
                               t.terms(t.account_id("Bank"))};
    command.opening_balance = Money::parse("200");  // owed
    t.open.execute(t.owner, command);
    const JournalEntry& entry = t.only_entry();
    REQUIRE(entry.date() == t.clock.today());
    REQUIRE(entry.postings()[0].amount == Money::parse("-200"));
    REQUIRE(entry.postings()[1].amount == Money::parse("200"));
}

TEST_CASE("OpenAccount: a balance of 0 books nothing", "[application]") {
    OpenTest t;
    OpenAccountCommand command{t.book_id, "Savings", AccountType::Asset,
                               AccountSubtype::Savings};
    command.opening_balance = Money::from_cents(0);
    REQUIRE_FALSE(t.open.execute(t.owner, command).opening_entry_number);
    REQUIRE(t.database.state().entries.empty());
}

TEST_CASE("OpenAccount: opening balance in a locked period stores nothing",
          "[application]") {
    OpenTest t;
    SetLockDate{t.transactions}.execute(t.owner, t.book_id,
                                        Date::parse("2026-11-30"));
    OpenAccountCommand command{t.book_id, "Savings", AccountType::Asset,
                               AccountSubtype::Savings};
    command.opening_balance = Money::parse("10");
    command.opening_date = Date::parse("2026-11-01");
    REQUIRE_THROWS_AS(t.open.execute(t.owner, command),
                      smartfi::domain::PeriodLocked);
    REQUIRE_THROWS_AS(t.account("Savings"), std::logic_error);
}

TEST_CASE("OpenAccount: the settlement account must be an Asset of the book",
          "[application]") {
    OpenTest t;
    const auto settlement =
        GENERATE_COPY(std::string{"Groceries"}, std::string{"unknown"});
    const auto id =
        settlement == "unknown" ? t.ids.next() : t.account_id(settlement);
    REQUIRE_THROWS_AS(
        t.open.execute(t.owner, {t.book_id, "Visa", AccountType::Liability,
                                 AccountSubtype::CreditCard, t.terms(id)}),
        smartfi::domain::InvalidCreditCardTerms);
}

TEST_CASE("OpenAccount: a used name is a Conflict", "[application]") {
    OpenTest t;
    REQUIRE_THROWS_AS(
        t.open.execute(t.owner, {t.book_id, "BANK", AccountType::Asset,
                                 AccountSubtype::Bank}),
        Conflict);
}

TEST_CASE("OpenAccount: the parent is checked", "[application]") {
    OpenTest t;
    OpenAccountCommand command{t.book_id, "Billa", AccountType::Expense,
                               AccountSubtype::General};
    command.parent_id = t.account_id("Bank");
    REQUIRE_THROWS_AS(t.open.execute(t.owner, command),
                      smartfi::domain::InvalidParentAccount);
    command.parent_id = t.account_id("Groceries");
    REQUIRE(t.account(command.name).id() ==
            t.open.execute(t.owner, command).account_id);
}

TEST_CASE("OpenAccount: a viewer is Forbidden", "[application]") {
    OpenTest t;
    REQUIRE_THROWS_AS(t.open.execute(t.member(MemberRole::Viewer),
                                     {t.book_id, "Savings", AccountType::Asset,
                                      AccountSubtype::Savings}),
                      Forbidden);
}
