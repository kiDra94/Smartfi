/**
 * @file    get_account_balances_test.cpp
 * @brief   Tests for GetAccountBalances
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/reporting/get_account_balances.hpp"

#include <catch2/catch_test_macros.hpp>
#include <stdexcept>
#include <string>

#include "application/errors.hpp"
#include "application/ledger/book_entry.hpp"
#include "application/ledger/open_account.hpp"
#include "application/testing/test_book.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestBook;
using smartfi::domain::AccountSubtype;
using smartfi::domain::AccountType;
using smartfi::domain::Date;
using smartfi::domain::MemberRole;
using smartfi::domain::Money;

namespace {

struct BalanceTest : TestBook {
    GetAccountBalances balances{transactions, queries, clock};
    smartfi::domain::Uuid visa =
        OpenAccount{transactions, ids, clock}
            .execute(owner, {book_id, "Visa", AccountType::Liability,
                             AccountSubtype::CreditCard,
                             smartfi::domain::CreditCardTerms{
                                 smartfi::domain::DayOfMonth{20},
                                 smartfi::domain::DayOfMonth{28},
                                 account_id("Bank"), Money::parse("3000")}})
            .account_id;

    void book(const char* date, const char* debit, const char* credit,
              const char* amount) {
        BookEntry{transactions}.execute(
            owner, {book_id,
                    ids.next(),
                    Date::parse(date),
                    "x",
                    {{1, account_id(debit), Money::parse(amount), ""},
                     {2, account_id(credit), -Money::parse(amount), ""}}});
    }

    Money balance_of(const std::vector<AccountBalance>& all,
                     const std::string& name) {
        for (const auto& row : all) {
            if (row.account.name().value() == name) {
                return row.balance;
            }
        }
        throw std::logic_error{"no account " + name};
    }
};

}  // namespace

TEST_CASE("GetAccountBalances: balances with the display sign",
          "[application]") {
    BalanceTest t;
    t.book("2026-12-01", "Bank", "Salary", "2000");
    t.book("2026-12-03", "Groceries", "Visa", "59.99");
    t.book("2026-12-04", "Rent", "Bank", "800");

    const auto all = t.balances.execute(t.owner, t.book_id);
    REQUIRE(all.size() == t.read().accounts().list(t.book_id).size());
    REQUIRE(t.balance_of(all, "Bank") == Money::parse("1200"));
    REQUIRE(t.balance_of(all, "Salary") == Money::parse("2000"));
    REQUIRE(t.balance_of(all, "Visa") == Money::parse("59.99"));  // owed
    REQUIRE(t.balance_of(all, "Groceries") == Money::parse("59.99"));
    REQUIRE(t.balance_of(all, "Rent") == Money::parse("800"));
    REQUIRE(t.balance_of(all, "Wallet") == Money::parse("0"));
}

TEST_CASE("GetAccountBalances: as_of ignores later postings", "[application]") {
    BalanceTest t;
    t.book("2026-12-01", "Bank", "Salary", "2000");
    t.book("2026-12-04", "Rent", "Bank", "800");
    t.book("2026-12-20", "Groceries", "Bank", "100");  // after today

    REQUIRE(t.balance_of(t.balances.execute(t.owner, t.book_id), "Bank") ==
            Money::parse("1200"));  // today = 08.12.
    REQUIRE(t.balance_of(t.balances.execute(t.owner, t.book_id,
                                            Date::parse("2026-12-03")),
                         "Bank") == Money::parse("2000"));
    REQUIRE(t.balance_of(t.balances.execute(t.owner, t.book_id,
                                            Date::parse("2026-12-31")),
                         "Bank") == Money::parse("1100"));
}

TEST_CASE("GetAccountBalances: viewer may read, strangers not",
          "[application]") {
    BalanceTest t;
    REQUIRE_FALSE(
        t.balances.execute(t.member(MemberRole::Viewer), t.book_id).empty());
    REQUIRE_THROWS_AS(t.balances.execute(UserContext{t.ids.next()}, t.book_id),
                      Forbidden);
}
