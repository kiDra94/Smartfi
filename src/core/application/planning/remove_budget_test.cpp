/**
 * @file    remove_budget_test.cpp
 * @brief   Tests for RemoveBudget
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/remove_budget.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/planning/set_budget.hpp"
#include "application/testing/test_book.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestBook;
using smartfi::domain::MemberRole;

namespace {

struct RemoveTest : TestBook {
    smartfi::domain::Uuid budget = ids.next();
    RemoveBudget remove{transactions};

    RemoveTest() {
        SetBudget{transactions}.execute(
            owner, {book_id, budget, account_id("Groceries"),
                    smartfi::domain::BudgetPeriod::Monthly,
                    smartfi::domain::Money::parse("300"),
                    smartfi::domain::Date::parse("2027-01-01")});
    }

    bool deleted() {
        return database.state().budgets.at(budget).value.is_deleted();
    }
};

}  // namespace

TEST_CASE("RemoveBudget: sets the tombstone", "[application]") {
    RemoveTest t;
    t.remove.execute(t.owner, t.book_id, t.budget, 1);
    REQUIRE(t.deleted());
    REQUIRE(t.database.state().budgets.at(t.budget).sync_seq == 3);
    REQUIRE(t.read().budgets().list(t.book_id).empty());
    REQUIRE_THROWS_AS(t.remove.execute(t.owner, t.book_id, t.budget, 2),
                      NotFound);
}

TEST_CASE("RemoveBudget: old version, unknown budget, viewer",
          "[application]") {
    RemoveTest t;
    REQUIRE_THROWS_AS(t.remove.execute(t.owner, t.book_id, t.budget, 7),
                      Conflict);
    REQUIRE_THROWS_AS(t.remove.execute(t.owner, t.book_id, t.ids.next(), 1),
                      NotFound);
    REQUIRE_THROWS_AS(
        t.remove.execute(t.member(MemberRole::Viewer), t.book_id, t.budget, 1),
        Forbidden);
    REQUIRE_FALSE(t.deleted());
}
