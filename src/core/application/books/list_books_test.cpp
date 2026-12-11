/**
 * @file    list_books_test.cpp
 * @brief   Tests for ListBooks
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/books/list_books.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/books/create_book.hpp"
#include "application/testing/test_context.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestContext;

TEST_CASE("ListBooks: only books the user is a member of", "[application]") {
    TestContext app;
    const UserContext anna{app.ids.next()};
    const UserContext bob{app.ids.next()};
    CreateBook create_book{app.transactions, app.ids};
    const auto home = create_book.execute(anna, {"Home"});
    create_book.execute(anna, {"Holidays"});
    const auto bobs = create_book.execute(bob, {"Bob"});

    ListBooks list{app.transactions};
    REQUIRE(list.execute(anna).size() == 2);
    const auto bob_books = list.execute(bob);
    REQUIRE(bob_books.size() == 1);
    REQUIRE(bob_books[0].id() == bobs);

    // a member that is not the owner sees the book as well
    app.database.state().members[{home, bob.user_id}] = {
        smartfi::domain::MemberRole::Viewer};
    REQUIRE(list.execute(bob).size() == 2);
    REQUIRE(list.execute(UserContext{app.ids.next()}).empty());
}
