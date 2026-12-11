/**
 * @file    book_lookup_test.cpp
 * @brief   Tests for get_book
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/books/book_lookup.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/testing/test_context.hpp"

using smartfi::application::get_book;
using smartfi::application::NotFound;
using smartfi::application::testing::TestContext;

TEST_CASE("get_book: the book or NotFound", "[application]") {
    TestContext app;
    const auto book_id = app.ids.next();
    {
        auto uow = app.read();
        uow.books().add(smartfi::domain::Book::create(
                            book_id, smartfi::domain::AccountName{"Home"}),
                        app.ids.next());
        uow.commit();
    }
    auto uow = app.read();
    REQUIRE(get_book(uow, book_id).name().value() == "Home");
    REQUIRE_THROWS_AS(get_book(uow, app.ids.next()), NotFound);
}
