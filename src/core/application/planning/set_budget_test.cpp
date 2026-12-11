/**
 * @file    set_budget_test.cpp
 * @brief   Tests for SetBudget
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/set_budget.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/ledger/archive_account.hpp"
#include "application/planning/remove_budget.hpp"
#include "application/testing/test_book.hpp"
#include "domain/ledger/posting_policy.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestBook;
using smartfi::domain::BudgetPeriod;
using smartfi::domain::Date;
using smartfi::domain::MemberRole;
using smartfi::domain::Money;

namespace {

struct BudgetTest : TestBook {
    SetBudget set_budget{transactions};

    /// Groceries: 300 per month from January 2027, open end.
    SetBudgetCommand groceries(const char* from = "2027-01-01",
                               std::optional<Date> to = std::nullopt) {
        return {book_id,
                ids.next(),
                account_id("Groceries"),
                BudgetPeriod::Monthly,
                Money::parse("300"),
                Date::parse(from),
                to};
    }

    const smartfi::domain::Budget& stored(const smartfi::domain::Uuid& id) {
        return database.state().budgets.at(id).value;
    }
};

}  // namespace

TEST_CASE("SetBudget: a new id creates the budget", "[application]") {
    BudgetTest t;
    const auto command = t.groceries();
    REQUIRE(t.set_budget.execute(t.owner, command) == 1);
    const auto& budget = t.stored(command.id);
    REQUIRE(budget.account_id() == t.account_id("Groceries"));
    REQUIRE(budget.amount() == Money::parse("300"));
    REQUIRE(budget.valid_from() == Date::parse("2027-01-01"));
    REQUIRE_FALSE(budget.valid_to());
}

TEST_CASE("SetBudget: a known id changes the budget", "[application]") {
    BudgetTest t;
    auto command = t.groceries();
    t.set_budget.execute(t.owner, command);
    command.amount = Money::parse("350");
    command.version = 1;
    REQUIRE(t.set_budget.execute(t.owner, command) == 2);
    REQUIRE(t.stored(command.id).amount() == Money::parse("350"));

    SECTION("without or with an old version") {
        command.version = std::nullopt;
        REQUIRE_THROWS_AS(t.set_budget.execute(t.owner, command), Conflict);
        command.version = 1;
        REQUIRE_THROWS_AS(t.set_budget.execute(t.owner, command), Conflict);
    }
    SECTION("account or period cannot change") {
        command.version = 2;
        command.period = BudgetPeriod::Yearly;
        REQUIRE_THROWS_AS(t.set_budget.execute(t.owner, command), Conflict);
    }
    SECTION("a removed budget") {
        RemoveBudget{t.transactions}.execute(t.owner, t.book_id, command.id, 2);
        command.version = 3;
        REQUIRE_THROWS_AS(t.set_budget.execute(t.owner, command), NotFound);
    }
}

TEST_CASE("SetBudget: only on active Expense accounts", "[application]") {
    BudgetTest t;
    auto command = t.groceries();
    SECTION("an asset") {
        command.account_id = t.account_id("Bank");
        REQUIRE_THROWS_AS(t.set_budget.execute(t.owner, command),
                          smartfi::domain::BudgetRequiresExpenseAccount);
    }
    SECTION("an income account") {
        command.account_id = t.account_id("Salary");
        REQUIRE_THROWS_AS(t.set_budget.execute(t.owner, command),
                          smartfi::domain::BudgetRequiresExpenseAccount);
    }
    SECTION("unknown") {
        command.account_id = t.ids.next();
        REQUIRE_THROWS_AS(t.set_budget.execute(t.owner, command),
                          smartfi::domain::UnknownAccount);
    }
    SECTION("archived") {
        ArchiveAccount{t.transactions}.execute(t.owner, t.book_id,
                                               t.account_id("Groceries"));
        REQUIRE_THROWS_AS(t.set_budget.execute(t.owner, command),
                          smartfi::domain::AccountArchived);
    }
    REQUIRE(t.database.state().budgets.empty());
}

TEST_CASE("SetBudget: overlapping ranges of the same account and period",
          "[application]") {
    BudgetTest t;
    // 2027-01-01 .. 2027-06-30
    t.set_budget.execute(t.owner,
                         t.groceries("2027-01-01", Date::parse("2027-06-30")));

    // overlaps
    REQUIRE_THROWS_AS(t.set_budget.execute(t.owner, t.groceries("2027-06-30")),
                      Conflict);
    REQUIRE_THROWS_AS(
        t.set_budget.execute(
            t.owner, t.groceries("2026-01-01", Date::parse("2027-01-01"))),
        Conflict);
    // right after it, open end: fine
    REQUIRE_NOTHROW(t.set_budget.execute(t.owner, t.groceries("2027-07-01")));
    // another period or account: fine
    auto yearly = t.groceries("2027-01-01");
    yearly.period = BudgetPeriod::Yearly;
    REQUIRE_NOTHROW(t.set_budget.execute(t.owner, yearly));
    auto rent = t.groceries("2027-01-01");
    rent.account_id = t.account_id("Rent");
    REQUIRE_NOTHROW(t.set_budget.execute(t.owner, rent));
    REQUIRE(t.database.state().budgets.size() == 4);
}

TEST_CASE("SetBudget: a removed budget frees its range, viewer",
          "[application]") {
    BudgetTest t;
    const auto first = t.groceries();
    t.set_budget.execute(t.owner, first);
    RemoveBudget{t.transactions}.execute(t.owner, t.book_id, first.id, 1);
    REQUIRE_NOTHROW(t.set_budget.execute(t.owner, t.groceries()));
    REQUIRE_THROWS_AS(t.set_budget.execute(t.member(MemberRole::Viewer),
                                           t.groceries("2030-01-01")),
                      Forbidden);
}
