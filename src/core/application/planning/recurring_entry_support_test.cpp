/**
 * @file    recurring_entry_support_test.cpp
 * @brief   Tests for the shared steps of the recurring entry use cases
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/recurring_entry_support.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/ledger/archive_account.hpp"
#include "application/testing/test_recurring_entries.hpp"
#include "domain/ledger/posting_policy.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestRecurringEntries;
using smartfi::domain::Money;

TEST_CASE("get_recurring_entry: NotFound for unknown and removed",
          "[application]") {
    TestRecurringEntries t;
    {
        auto uow = t.read();
        REQUIRE(get_recurring_entry(uow, t.book_id, t.rent).description() ==
                "Rent");
        REQUIRE_THROWS_AS(get_recurring_entry(uow, t.book_id, t.ids.next()),
                          NotFound);
        REQUIRE_THROWS_AS(get_recurring_entry(uow, t.ids.next(), t.rent),
                          NotFound);
    }
    auto entry = t.stored(t.rent);
    entry.remove();
    t.database.state().recurring_entries.at(t.rent).value = entry;
    auto uow = t.read();
    REQUIRE_THROWS_AS(get_recurring_entry(uow, t.book_id, t.rent), NotFound);
}

TEST_CASE("check_line_accounts: active accounts of the book", "[application]") {
    TestRecurringEntries t;
    {
        auto uow = t.read();
        REQUIRE_NOTHROW(check_line_accounts(uow, t.book_id, t.lines("1")));
        auto lines = t.lines("1");
        lines[1].account_id = t.ids.next();
        REQUIRE_THROWS_AS(check_line_accounts(uow, t.book_id, lines),
                          smartfi::domain::UnknownAccount);
    }
    ArchiveAccount{t.transactions}.execute(t.owner, t.book_id,
                                           t.account_id("Rent"));
    auto uow = t.read();
    REQUIRE_THROWS_AS(check_line_accounts(uow, t.book_id, t.lines("1")),
                      smartfi::domain::AccountArchived);
}

TEST_CASE("require_version and save_and_commit", "[application]") {
    TestRecurringEntries t;
    auto entry = t.stored(t.rent);
    REQUIRE_NOTHROW(require_version(entry, 1));
    REQUIRE_THROWS_AS(require_version(entry, 2), Conflict);

    {
        // unchanged: nothing is written
        auto uow = t.read();
        save_and_commit(uow, entry, 1);
        REQUIRE(t.database.state().books.at(t.book_id).current_sync_seq == 2);
    }
    entry.deactivate();
    {
        auto uow = t.read();
        save_and_commit(uow, entry, 1);
        REQUIRE_FALSE(t.stored(t.rent).is_active());
    }
    // a second save based on version 1 loses
    entry.activate();
    auto uow = t.read();
    REQUIRE_THROWS_AS(save_and_commit(uow, entry, 1), Conflict);
}
