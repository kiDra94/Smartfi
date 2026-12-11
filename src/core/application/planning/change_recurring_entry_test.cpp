/**
 * @file    change_recurring_entry_test.cpp
 * @brief   Tests for ChangeRecurringEntry
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/change_recurring_entry.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/testing/test_recurring_entries.hpp"
#include "domain/ledger/posting_policy.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestRecurringEntries;
using smartfi::domain::Date;
using smartfi::domain::MemberRole;
using smartfi::domain::Posting;

namespace {

struct ChangeTest : TestRecurringEntries {
    ChangeRecurringEntry change{transactions};

    /// Rent goes up to 850 and is split: 800 rent, 50 utilities.
    ChangeRecurringEntryCommand raise(std::int32_t version = 1) {
        return {
            book_id,
            rent,
            version,
            "Rent + operating costs",
            {{1, account_id("Rent"), smartfi::domain::Money::parse("800"), ""},
             {2, account_id("Utilities"), smartfi::domain::Money::parse("50"),
              ""},
             {3, account_id("Bank"), smartfi::domain::Money::parse("-850"),
              ""}},
            monthly("2027-01-01")};
    }
};

}  // namespace

TEST_CASE("ChangeRecurringEntry: replaces all lines", "[application]") {
    ChangeTest t;
    const auto command = t.raise();
    REQUIRE(t.change.execute(t.owner, command) == 2);
    const auto& rent = t.stored(t.rent);
    REQUIRE(rent.description() == "Rent + operating costs");
    REQUIRE(rent.lines() == command.lines);
    REQUIRE(rent.version() == 2);
    REQUIRE(t.database.state().recurring_entries.at(t.rent).sync_seq == 3);
}

TEST_CASE("ChangeRecurringEntry: an old version is a Conflict",
          "[application]") {
    ChangeTest t;
    t.change.execute(t.owner, t.raise(1));
    auto stale = t.raise(1);
    stale.description = "Other";
    REQUIRE_THROWS_AS(t.change.execute(t.owner, stale), Conflict);
    REQUIRE(t.stored(t.rent).description() == "Rent + operating costs");
}

TEST_CASE("ChangeRecurringEntry: invalid lines change nothing",
          "[application]") {
    ChangeTest t;
    auto command = t.raise();
    SECTION("unknown account") {
        command.lines[1].account_id = t.ids.next();
        REQUIRE_THROWS_AS(t.change.execute(t.owner, command),
                          smartfi::domain::UnknownAccount);
    }
    SECTION("unbalanced") {
        command.lines.pop_back();
        REQUIRE_THROWS_AS(t.change.execute(t.owner, command),
                          smartfi::domain::UnbalancedEntry);
    }
    REQUIRE(t.stored(t.rent).version() == 1);
    REQUIRE(t.stored(t.rent).lines() == t.lines("800"));
}

TEST_CASE("ChangeRecurringEntry: unknown entry, viewer", "[application]") {
    ChangeTest t;
    auto command = t.raise();
    REQUIRE_THROWS_AS(t.change.execute(t.member(MemberRole::Viewer), command),
                      Forbidden);
    command.id = t.ids.next();
    REQUIRE_THROWS_AS(t.change.execute(t.owner, command), NotFound);
}
