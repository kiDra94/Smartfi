/**
 * @file    activate_recurring_entry_test.cpp
 * @brief   Tests for ActivateRecurringEntry
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/activate_recurring_entry.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/ledger/archive_account.hpp"
#include "application/planning/deactivate_recurring_entry.hpp"
#include "application/testing/test_recurring_entries.hpp"
#include "domain/ledger/posting_policy.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestRecurringEntries;
using smartfi::domain::MemberRole;

TEST_CASE("ActivateRecurringEntry: activates a paused order", "[application]") {
    TestRecurringEntries t;
    ActivateRecurringEntry activate{t.transactions};
    // already active: nothing changes
    REQUIRE(activate.execute(t.owner, t.book_id, t.rent, 1) == 1);

    DeactivateRecurringEntry{t.transactions}.execute(t.owner, t.book_id, t.rent,
                                                     1);
    REQUIRE(activate.execute(t.owner, t.book_id, t.rent, 2) == 3);
    REQUIRE(t.stored(t.rent).is_active());
}

TEST_CASE("ActivateRecurringEntry: old version, archived account, viewer",
          "[application]") {
    TestRecurringEntries t;
    ActivateRecurringEntry activate{t.transactions};
    DeactivateRecurringEntry{t.transactions}.execute(t.owner, t.book_id, t.rent,
                                                     1);
    REQUIRE_THROWS_AS(activate.execute(t.owner, t.book_id, t.rent, 1),
                      Conflict);
    REQUIRE_THROWS_AS(
        activate.execute(t.member(MemberRole::Viewer), t.book_id, t.rent, 2),
        Forbidden);
    ArchiveAccount{t.transactions}.execute(t.owner, t.book_id,
                                           t.account_id("Rent"));
    REQUIRE_THROWS_AS(activate.execute(t.owner, t.book_id, t.rent, 2),
                      smartfi::domain::AccountArchived);
    REQUIRE_FALSE(t.stored(t.rent).is_active());
}
