/**
 * @file    create_book_test.cpp
 * @brief   Tests for CreateBook
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/books/create_book.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/books/chart_template.hpp"
#include "application/testing/test_context.hpp"
#include "domain/ledger/account.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestContext;
using smartfi::domain::BookKind;
using smartfi::domain::MemberRole;

TEST_CASE("CreateBook: owner membership and the personal accounts",
          "[application]") {
    TestContext app;
    const UserContext anna{app.ids.next()};
    const auto book_id =
        CreateBook{app.transactions, app.ids}.execute(anna, {" Household "});

    auto uow = app.read();
    const auto book = uow.books().find(book_id);
    REQUIRE(book);
    REQUIRE(book->name().value() == "Household");
    REQUIRE(book->kind() == BookKind::Personal);
    REQUIRE(uow.books().role_of(book_id, anna.user_id) == MemberRole::Owner);

    const auto accounts = uow.accounts().list(book_id);
    const auto expected = chart_template(BookKind::Personal);
    REQUIRE(accounts.size() == expected.size());
    bool has_opening_balances = false;
    for (const auto& account : accounts) {
        REQUIRE(account.book_id() == book_id);
        if (account.name().value() == kOpeningBalancesName) {
            has_opening_balances = true;
            REQUIRE(account.type() == smartfi::domain::AccountType::Equity);
        }
    }
    REQUIRE(has_opening_balances);
    // book, member and accounts are one commit
    REQUIRE(app.database.state().books.at(book_id).current_sync_seq == 1);
}

TEST_CASE("CreateBook: a business book gets the business template",
          "[application]") {
    TestContext app;
    const auto book_id = CreateBook{app.transactions, app.ids}.execute(
        UserContext{app.ids.next()}, {"Photography", BookKind::Business});
    auto uow = app.read();
    REQUIRE(uow.books().find(book_id)->kind() == BookKind::Business);
    REQUIRE(uow.accounts().list(book_id).size() ==
            chart_template(BookKind::Business).size());
}

TEST_CASE("CreateBook: an invalid name stores nothing", "[application]") {
    TestContext app;
    CreateBook create_book{app.transactions, app.ids};
    const UserContext anna{app.ids.next()};
    REQUIRE_THROWS_AS(create_book.execute(anna, {"   "}),
                      smartfi::domain::InvalidAccountName);
    REQUIRE(app.database.state().books.empty());
    REQUIRE(app.database.state().accounts.empty());
}
