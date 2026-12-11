/**
 * @file    entry_lookup_test.cpp
 * @brief   Tests for get_entry
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/entry_lookup.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/testing/test_entries.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestEntries;

TEST_CASE("get_entry: the entry of the book or NotFound", "[application]") {
    TestEntries t;
    auto uow = t.read();
    REQUIRE(get_entry(uow, t.book_id, t.billa).number() == 1);
    REQUIRE_THROWS_AS(get_entry(uow, t.book_id, t.ids.next()), NotFound);
    REQUIRE_THROWS_AS(get_entry(uow, t.ids.next(), t.billa), NotFound);
}
