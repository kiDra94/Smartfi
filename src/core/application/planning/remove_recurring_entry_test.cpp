/**
 * @file    remove_recurring_entry_test.cpp
 * @brief   Tests for RemoveRecurringEntry
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/remove_recurring_entry.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/testing/test_recurring_entries.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestRecurringEntries;
using smartfi::domain::MemberRole;

TEST_CASE("RemoveRecurringEntry: sets the tombstone", "[application]") {
    TestRecurringEntries t;
    RemoveRecurringEntry remove{t.transactions};
    REQUIRE(remove.execute(t.owner, t.book_id, t.rent, 1) == 2);

    // still stored, with a new sync_seq, so other devices learn about it
    REQUIRE(t.stored(t.rent).is_deleted());
    REQUIRE(t.database.state().recurring_entries.at(t.rent).sync_seq == 3);
    // but gone for the user
    REQUIRE(t.read().recurring_entries().list(t.book_id).empty());
    REQUIRE_THROWS_AS(remove.execute(t.owner, t.book_id, t.rent, 2), NotFound);
}

TEST_CASE("RemoveRecurringEntry: old version and viewer", "[application]") {
    TestRecurringEntries t;
    RemoveRecurringEntry remove{t.transactions};
    REQUIRE_THROWS_AS(remove.execute(t.owner, t.book_id, t.rent, 0), Conflict);
    REQUIRE_THROWS_AS(
        remove.execute(t.member(MemberRole::Viewer), t.book_id, t.rent, 1),
        Forbidden);
    REQUIRE_FALSE(t.stored(t.rent).is_deleted());
}
