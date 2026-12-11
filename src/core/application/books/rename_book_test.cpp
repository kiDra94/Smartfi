/**
 * @file    rename_book_test.cpp
 * @brief   Tests for RenameBook
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/books/rename_book.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/books/create_book.hpp"
#include "application/errors.hpp"
#include "application/testing/test_context.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestContext;
using smartfi::domain::MemberRole;

TEST_CASE("RenameBook: the owner renames, others are Forbidden",
          "[application]") {
    TestContext app;
    const UserContext anna{app.ids.next()};
    const UserContext bob{app.ids.next()};
    const auto book_id =
        CreateBook{app.transactions, app.ids}.execute(anna, {"Home"});
    app.database.state().members[{book_id, bob.user_id}] = {
        MemberRole::Accountant};

    RenameBook rename{app.transactions};
    rename.execute(anna, book_id, "Family");
    REQUIRE(app.read().books().find(book_id)->name().value() == "Family");
    REQUIRE(app.database.state().books.at(book_id).sync_seq == 2);

    REQUIRE_THROWS_AS(rename.execute(bob, book_id, "Bob's"), Forbidden);
    REQUIRE_THROWS_AS(rename.execute(anna, book_id, ""),
                      smartfi::domain::InvalidAccountName);
    REQUIRE(app.read().books().find(book_id)->name().value() == "Family");
}
