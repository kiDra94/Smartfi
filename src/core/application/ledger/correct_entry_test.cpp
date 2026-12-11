/**
 * @file    correct_entry_test.cpp
 * @brief   Tests for CorrectEntry
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/correct_entry.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/ledger/archive_account.hpp"
#include "application/ledger/reverse_entry.hpp"
#include "application/testing/test_entries.hpp"
#include "domain/ledger/posting_policy.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestEntries;
using smartfi::domain::Date;
using smartfi::domain::MemberRole;
using smartfi::domain::Money;

namespace {

struct CorrectTest : TestEntries {
    CorrectEntry correct{transactions};

    /// Billa was 21.50, not 12.50.
    CorrectEntryCommand command() {
        return {book_id,
                billa,
                ids.next(),
                ids.next(),
                Date::parse("2026-12-08"),
                "Billa (corrected)",
                {{1, account_id("Groceries"), Money::parse("21.50"), ""},
                 {2, account_id("Wallet"), Money::parse("-21.50"), ""}}};
    }
};

}  // namespace

TEST_CASE("CorrectEntry: reversal and replacement in one commit",
          "[application]") {
    CorrectTest t;
    const auto command = t.command();
    const auto result = t.correct.execute(t.owner, command);
    REQUIRE(result.created);
    REQUIRE(result.reversal_number == 2);
    REQUIRE(result.correction_number == 3);

    REQUIRE(t.entry(command.reversal_id).reverses() == t.billa);
    const auto& correction = t.entry(command.correction_id);
    REQUIRE(correction.corrects() == t.billa);
    REQUIRE(correction.description() == "Billa (corrected)");
    REQUIRE(correction.postings()[0].amount == Money::parse("21.50"));
    // both new entries have the same sync_seq
    REQUIRE(t.database.state().entries.at(command.reversal_id).sync_seq ==
            t.database.state().entries.at(command.correction_id).sync_seq);
}

TEST_CASE("CorrectEntry: an invalid replacement stores neither entry",
          "[application]") {
    CorrectTest t;
    auto command = t.command();
    SECTION("unbalanced") {
        command.postings[1].amount = Money::parse("-20");
        REQUIRE_THROWS_AS(t.correct.execute(t.owner, command),
                          smartfi::domain::UnbalancedEntry);
    }
    SECTION("unknown account") {
        command.postings[1].account_id = t.ids.next();
        REQUIRE_THROWS_AS(t.correct.execute(t.owner, command),
                          smartfi::domain::UnknownAccount);
    }
    SECTION("archived account in the replacement only") {
        ArchiveAccount{t.transactions}.execute(t.owner, t.book_id,
                                               t.account_id("Bank"));
        command.postings[1].account_id = t.account_id("Bank");
        REQUIRE_THROWS_AS(t.correct.execute(t.owner, command),
                          smartfi::domain::AccountArchived);
    }
    REQUIRE(t.stored() == 1);
    REQUIRE(t.database.state().books.at(t.book_id).next_entry_number == 2);
}

TEST_CASE("CorrectEntry: a reversed entry cannot be corrected",
          "[application]") {
    CorrectTest t;
    ReverseEntry{t.transactions}.execute(
        t.owner, {t.book_id, t.billa, t.ids.next(), Date::parse("2026-12-08")});
    REQUIRE_THROWS_AS(t.correct.execute(t.owner, t.command()),
                      smartfi::domain::AlreadyReversed);
    REQUIRE(t.stored() == 2);
}

TEST_CASE("CorrectEntry: the same correction again is no new entry",
          "[application]") {
    CorrectTest t;
    auto command = t.command();
    t.correct.execute(t.owner, command);
    const auto again = t.correct.execute(t.owner, command);
    REQUIRE_FALSE(again.created);
    REQUIRE(again.reversal_number == 2);
    REQUIRE(again.correction_number == 3);
    command.description = "Spar";
    REQUIRE_THROWS_AS(t.correct.execute(t.owner, command), Conflict);
    REQUIRE(t.stored() == 3);
}

TEST_CASE("CorrectEntry: viewer is Forbidden", "[application]") {
    CorrectTest t;
    REQUIRE_THROWS_AS(
        t.correct.execute(t.member(MemberRole::Viewer), t.command()),
        Forbidden);
}
