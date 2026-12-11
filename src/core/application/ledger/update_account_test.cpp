/**
 * @file    update_account_test.cpp
 * @brief   Tests for UpdateAccount
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/update_account.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/testing/test_book.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestBook;
using smartfi::domain::MemberRole;

namespace {

struct UpdateTest : TestBook {
    UpdateAccount update{transactions};
    smartfi::domain::Uuid groceries = account_id("Groceries");

    UpdateAccountCommand command(std::int32_t version = 1) {
        return {book_id, groceries, version};
    }
};

}  // namespace

TEST_CASE("UpdateAccount: changes only the given fields", "[application]") {
    UpdateTest t;
    auto command = t.command();
    command.name = "Food";
    command.favorite = true;
    REQUIRE(t.update.execute(t.owner, command) == 3);

    const auto food = t.account("Food");
    REQUIRE(food.id() == t.groceries);
    REQUIRE(food.is_favorite());
    REQUIRE_FALSE(food.parent_id());
    REQUIRE(food.version() == 3);
}

TEST_CASE("UpdateAccount: an old version is a Conflict", "[application]") {
    UpdateTest t;
    auto first = t.command(1);
    first.favorite = true;
    t.update.execute(t.owner, first);

    auto stale = t.command(1);
    stale.name = "Food";
    REQUIRE_THROWS_AS(t.update.execute(t.owner, stale), Conflict);
    REQUIRE_NOTHROW(t.account("Groceries"));
}

TEST_CASE("UpdateAccount: nothing to change keeps the version",
          "[application]") {
    UpdateTest t;
    auto command = t.command();
    command.favorite = false;
    REQUIRE(t.update.execute(t.owner, command) == 1);
    REQUIRE(t.database.state().accounts.at(t.groceries).sync_seq == 1);
}

TEST_CASE("UpdateAccount: a name of another account is a Conflict",
          "[application]") {
    UpdateTest t;
    auto command = t.command();
    command.name = "rent";
    REQUIRE_THROWS_AS(t.update.execute(t.owner, command), Conflict);
}

TEST_CASE("UpdateAccount: move under a parent and back to the top",
          "[application]") {
    UpdateTest t;
    auto command = t.command();
    command.parent_id = t.account_id("Other Expenses");
    REQUIRE(t.update.execute(t.owner, command) == 2);
    REQUIRE(t.account("Groceries").parent_id() ==
            t.account_id("Other Expenses"));

    command = t.command(2);
    command.parent_id = std::optional<smartfi::domain::Uuid>{};
    t.update.execute(t.owner, command);
    REQUIRE_FALSE(t.account("Groceries").parent_id());

    command = t.command(3);
    command.parent_id = t.account_id("Salary");
    REQUIRE_THROWS_AS(t.update.execute(t.owner, command),
                      smartfi::domain::InvalidParentAccount);
}

TEST_CASE("UpdateAccount: unknown account, viewer", "[application]") {
    UpdateTest t;
    auto command = t.command();
    command.favorite = true;
    REQUIRE_THROWS_AS(t.update.execute(t.member(MemberRole::Viewer), command),
                      Forbidden);
    command.id = t.ids.next();
    REQUIRE_THROWS_AS(t.update.execute(t.owner, command), NotFound);
}
