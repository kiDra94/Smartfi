/**
 * @file    reverse_entry_test.cpp
 * @brief   Tests for ReverseEntry
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/reverse_entry.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/books/set_lock_date.hpp"
#include "application/errors.hpp"
#include "application/testing/test_entries.hpp"
#include "domain/ledger/posting_policy.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestEntries;
using smartfi::domain::Date;
using smartfi::domain::MemberRole;
using smartfi::domain::Money;

namespace {

struct ReverseTest : TestEntries {
    ReverseEntry reverse{transactions};

    ReverseEntryCommand command(smartfi::domain::Uuid entry_id) {
        return {book_id, entry_id, ids.next(), Date::parse("2026-12-08")};
    }
};

}  // namespace

TEST_CASE("ReverseEntry: books the Storno", "[application]") {
    ReverseTest t;
    const auto command = t.command(t.billa);
    const auto result = t.reverse.execute(t.owner, command);
    REQUIRE(result.created);
    REQUIRE(result.number == 2);

    const auto& storno = t.entry(command.reversal_id);
    REQUIRE(storno.reverses() == t.billa);
    REQUIRE(storno.date() == Date::parse("2026-12-08"));
    REQUIRE(storno.postings()[0].amount == Money::parse("-12.50"));
    REQUIRE(storno.postings()[1].amount == Money::parse("12.50"));
}

TEST_CASE("ReverseEntry: a second reversal is AlreadyReversed",
          "[application]") {
    ReverseTest t;
    t.reverse.execute(t.owner, t.command(t.billa));
    REQUIRE_THROWS_AS(t.reverse.execute(t.owner, t.command(t.billa)),
                      smartfi::domain::AlreadyReversed);
    REQUIRE(t.stored() == 2);
}

TEST_CASE("ReverseEntry: the same reversal again is no new entry",
          "[application]") {
    ReverseTest t;
    auto command = t.command(t.billa);
    t.reverse.execute(t.owner, command);
    const auto again = t.reverse.execute(t.owner, command);
    REQUIRE_FALSE(again.created);
    REQUIRE(again.number == 2);
    command.date = Date::parse("2026-12-09");
    REQUIRE_THROWS_AS(t.reverse.execute(t.owner, command), Conflict);
    REQUIRE(t.stored() == 2);
}

TEST_CASE("ReverseEntry: a reversal cannot be reversed", "[application]") {
    ReverseTest t;
    const auto first = t.command(t.billa);
    t.reverse.execute(t.owner, first);
    REQUIRE_THROWS_AS(t.reverse.execute(t.owner, t.command(first.reversal_id)),
                      smartfi::domain::CannotReverseReversal);
}

TEST_CASE("ReverseEntry: locked period, unknown entry, viewer",
          "[application]") {
    ReverseTest t;
    SECTION("the reversal date is locked") {
        SetLockDate{t.transactions}.execute(t.owner, t.book_id,
                                            Date::parse("2026-12-08"));
        REQUIRE_THROWS_AS(t.reverse.execute(t.owner, t.command(t.billa)),
                          smartfi::domain::PeriodLocked);
    }
    SECTION("unknown entry") {
        REQUIRE_THROWS_AS(t.reverse.execute(t.owner, t.command(t.ids.next())),
                          NotFound);
    }
    SECTION("viewer") {
        REQUIRE_THROWS_AS(
            t.reverse.execute(t.member(MemberRole::Viewer), t.command(t.billa)),
            Forbidden);
    }
    REQUIRE(t.stored() == 1);
}
