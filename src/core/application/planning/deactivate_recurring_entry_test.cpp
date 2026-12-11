/**
 * @file    deactivate_recurring_entry_test.cpp
 * @brief   Tests for DeactivateRecurringEntry
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/deactivate_recurring_entry.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/testing/test_recurring_entries.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestRecurringEntries;
using smartfi::domain::MemberRole;

TEST_CASE("DeactivateRecurringEntry: pauses the order", "[application]") {
    TestRecurringEntries t;
    DeactivateRecurringEntry deactivate{t.transactions};
    REQUIRE(deactivate.execute(t.owner, t.book_id, t.rent, 1) == 2);
    REQUIRE_FALSE(t.stored(t.rent).is_active());
    // paused already: nothing changes
    REQUIRE(deactivate.execute(t.owner, t.book_id, t.rent, 2) == 2);
}

TEST_CASE("DeactivateRecurringEntry: old version, unknown entry, viewer",
          "[application]") {
    TestRecurringEntries t;
    DeactivateRecurringEntry deactivate{t.transactions};
    REQUIRE_THROWS_AS(deactivate.execute(t.owner, t.book_id, t.rent, 5),
                      Conflict);
    REQUIRE_THROWS_AS(deactivate.execute(t.owner, t.book_id, t.ids.next(), 1),
                      NotFound);
    REQUIRE_THROWS_AS(
        deactivate.execute(t.member(MemberRole::Viewer), t.book_id, t.rent, 1),
        Forbidden);
    REQUIRE(t.stored(t.rent).is_active());
}
