/**
 * @file    create_recurring_entry_test.cpp
 * @brief   Tests for CreateRecurringEntry
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/create_recurring_entry.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/ledger/archive_account.hpp"
#include "application/testing/test_recurring_entries.hpp"
#include "domain/ledger/posting_policy.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestRecurringEntries;
using smartfi::domain::Date;
using smartfi::domain::MemberRole;

TEST_CASE("CreateRecurringEntry: stores the order", "[application]") {
    TestRecurringEntries t;
    const auto& rent = t.stored(t.rent);
    REQUIRE(rent.book_id() == t.book_id);
    REQUIRE(rent.description() == "Rent");
    REQUIRE(rent.lines() == t.lines("800"));
    REQUIRE(rent.next_due() == Date::parse("2027-01-01"));
    REQUIRE(rent.is_active());
    REQUIRE(rent.version() == 1);
}

TEST_CASE("CreateRecurringEntry: client id kept, used id is a Conflict",
          "[application]") {
    TestRecurringEntries t;
    CreateRecurringEntry create{t.transactions, t.ids};
    CreateRecurringEntryCommand command{
        t.book_id, "Netflix", t.lines("13.99", "Leisure"),
        TestRecurringEntries::monthly("2027-01-01"), t.ids.next()};
    REQUIRE(create.execute(t.owner, command) == *command.id);
    REQUIRE_THROWS_AS(create.execute(t.owner, command), Conflict);
}

TEST_CASE("CreateRecurringEntry: line rules and accounts are checked",
          "[application]") {
    TestRecurringEntries t;
    CreateRecurringEntry create{t.transactions, t.ids};
    CreateRecurringEntryCommand command{
        t.book_id, "Gym", t.lines("30", "Leisure"),
        TestRecurringEntries::monthly("2027-01-01")};
    SECTION("unbalanced") {
        command.lines[1].amount = smartfi::domain::Money::parse("-29");
        REQUIRE_THROWS_AS(create.execute(t.owner, command),
                          smartfi::domain::UnbalancedEntry);
    }
    SECTION("account of another book") {
        command.lines[0].account_id = t.ids.next();
        REQUIRE_THROWS_AS(create.execute(t.owner, command),
                          smartfi::domain::UnknownAccount);
    }
    SECTION("archived account") {
        ArchiveAccount{t.transactions}.execute(t.owner, t.book_id,
                                               t.account_id("Leisure"));
        REQUIRE_THROWS_AS(create.execute(t.owner, command),
                          smartfi::domain::AccountArchived);
    }
    SECTION("viewer") {
        REQUIRE_THROWS_AS(create.execute(t.member(MemberRole::Viewer), command),
                          Forbidden);
    }
    REQUIRE(t.database.state().recurring_entries.size() == 1);
}
