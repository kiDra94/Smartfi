/**
 * @file    budget_status_test.cpp
 * @brief   Tests for BudgetStatus
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/reporting/budget_status.hpp"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <optional>

#include "application/errors.hpp"
#include "application/ledger/book_entry.hpp"
#include "application/ledger/open_account.hpp"
#include "application/planning/set_budget.hpp"
#include "application/testing/test_book.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestBook;
using smartfi::domain::AccountSubtype;
using smartfi::domain::AccountType;
using smartfi::domain::BudgetPeriod;
using smartfi::domain::Date;
using smartfi::domain::Money;

namespace {

/// Groceries with the children Billa and Spar.
struct StatusTest : TestBook {
    BudgetStatus status{transactions, queries};
    smartfi::domain::Uuid billa = child("Billa");
    smartfi::domain::Uuid spar = child("Spar");

    smartfi::domain::Uuid child(const char* name) {
        OpenAccountCommand command{book_id, name, AccountType::Expense,
                                   AccountSubtype::General};
        command.parent_id = account_id("Groceries");
        return OpenAccount{transactions, ids, clock}
            .execute(owner, command)
            .account_id;
    }

    void spend(const char* date, smartfi::domain::Uuid account,
               const char* amount) {
        BookEntry{transactions}.execute(
            owner, {book_id,
                    ids.next(),
                    Date::parse(date),
                    "x",
                    {{1, account, Money::parse(amount), ""},
                     {2, account_id("Wallet"), -Money::parse(amount), ""}}});
    }

    void budget(smartfi::domain::Uuid account, const char* amount,
                BudgetPeriod period = BudgetPeriod::Monthly,
                const char* from = "2026-01-01",
                std::optional<Date> to = std::nullopt) {
        SetBudget{transactions}.execute(
            owner, {book_id, ids.next(), account, period, Money::parse(amount),
                    Date::parse(from), to});
    }
};

}  // namespace

TEST_CASE("BudgetStatus: a parent budget counts the child accounts",
          "[application]") {
    StatusTest t;
    t.budget(t.account_id("Groceries"), "300");
    t.spend("2026-12-02", t.billa, "120");
    t.spend("2026-12-05", t.spar, "80.50");
    t.spend("2026-12-07", t.account_id("Groceries"), "25");
    t.spend("2026-11-30", t.billa, "500");                 // other month
    t.spend("2026-12-08", t.account_id("Leisure"), "60");  // other account

    const auto lines = t.status.execute(t.owner, t.book_id, 2026, 12);
    REQUIRE(lines.size() == 1);
    const BudgetLine& line = lines[0];
    REQUIRE(line.limit == Money::parse("300"));
    REQUIRE(line.spent == Money::parse("225.50"));
    REQUIRE(line.remaining == Money::parse("74.50"));
    REQUIRE(line.percent == 75);  // 75.16 % rounded down
    REQUIRE(line.range.from == Date::parse("2026-12-01"));
    REQUIRE(line.range.to == Date::parse("2026-12-31"));
}

TEST_CASE("BudgetStatus: exceeded, yearly and not valid budgets",
          "[application]") {
    StatusTest t;
    t.budget(t.billa, "100");
    t.budget(t.account_id("Leisure"), "1200", BudgetPeriod::Yearly);
    t.budget(t.spar, "50", BudgetPeriod::Monthly, "2027-01-01");  // later
    t.spend("2026-12-02", t.billa, "150");
    t.spend("2026-03-10", t.account_id("Leisure"), "300");
    t.spend("2026-12-10", t.account_id("Leisure"), "90");

    const auto lines = t.status.execute(t.owner, t.book_id, 2026, 12);
    REQUIRE(lines.size() == 2);
    // highest limit first
    REQUIRE(lines[0].limit == Money::parse("1200"));
    REQUIRE(lines[0].spent == Money::parse("390"));
    REQUIRE(lines[0].percent == 32);
    REQUIRE(lines[0].range.from == Date::parse("2026-01-01"));
    REQUIRE(lines[1].spent == Money::parse("150"));
    REQUIRE(lines[1].remaining == Money::parse("-50"));
    REQUIRE(lines[1].percent == 150);
}

TEST_CASE("percent_of: integer math", "[application]") {
    REQUIRE(percent_of(Money::parse("0"), Money::parse("300")) == 0);
    REQUIRE(percent_of(Money::parse("299.99"), Money::parse("300")) == 99);
    REQUIRE(percent_of(Money::parse("300"), Money::parse("300")) == 100);
    REQUIRE(percent_of(Money::parse("-30"), Money::parse("300")) == -10);
    // no overflow for amounts where cents * 100 would not fit
    const Money huge = Money::from_cents(INT64_MAX / 2);
    REQUIRE(percent_of(huge, huge) == 100);
}

TEST_CASE("BudgetStatus: strangers are Forbidden", "[application]") {
    StatusTest t;
    REQUIRE_THROWS_AS(
        t.status.execute(UserContext{t.ids.next()}, t.book_id, 2026, 12),
        Forbidden);
}
