/**
 * @file    pull_changes_test.cpp
 * @brief   Tests for PullChanges
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/sync/pull_changes.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/books/create_book.hpp"
#include "application/books/rename_book.hpp"
#include "application/books/set_lock_date.hpp"
#include "application/errors.hpp"
#include "application/planning/remove_recurring_entry.hpp"
#include "application/planning/run_due_recurring_entries.hpp"
#include "application/planning/set_budget.hpp"
#include "application/sync/push_changes.hpp"
#include "application/testing/test_recurring_entries.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestRecurringEntries;
using smartfi::domain::BudgetPeriod;
using smartfi::domain::Date;
using smartfi::domain::MemberRole;
using smartfi::domain::Money;

namespace {

/// A book with its default accounts and the rent order (TestRecurringEntries).
struct PullTest : TestRecurringEntries {
    PullChanges pull{transactions, sync_queries};

    BookEntryCommand entry(const char* date) {
        return {book_id,
                ids.next(),
                Date::parse(date),
                "Billa",
                {{1, account_id("Groceries"), Money::parse("10"), "milk"},
                 {2, account_id("Wallet"), Money::parse("-10"), ""}}};
    }
};

}  // namespace

TEST_CASE("PullChanges: cursor 0 returns the whole book", "[application]") {
    PullTest t;
    const ChangeSet all = t.pull.execute(t.owner, t.book_id, 0);
    REQUIRE(all.book);
    REQUIRE(all.book->id() == t.book_id);
    REQUIRE(all.members ==
            std::vector<MemberRow>{{t.owner.user_id, MemberRole::Owner}});
    REQUIRE(all.accounts.size() == t.read().accounts().list(t.book_id).size());
    REQUIRE(all.recurring_entries.size() == 1);
    REQUIRE(all.recurring_entries[0].lines().size() == 2);
    REQUIRE(all.cursor == 2);  // CreateBook, CreateRecurringEntry
}

TEST_CASE("PullChanges: only rows after the cursor", "[application]") {
    PullTest t;
    const auto cursor = t.pull.execute(t.owner, t.book_id, 0).cursor;
    const auto billa = t.entry("2026-12-06");
    PushChanges{t.transactions, t.ids, t.clock}.execute(t.owner, t.book_id,
                                                        {billa});
    RenameBook{t.transactions}.execute(t.owner, t.book_id, "Family");

    const ChangeSet changes = t.pull.execute(t.owner, t.book_id, cursor);
    REQUIRE(changes.cursor == cursor + 2);
    REQUIRE(changes.entries.size() == 1);
    REQUIRE(changes.entries[0].id() == billa.id);
    REQUIRE(changes.entries[0].postings() == billa.postings);
    REQUIRE(changes.book->name().value() == "Family");
    REQUIRE(changes.accounts.empty());
    REQUIRE(changes.recurring_entries.empty());
    REQUIRE(changes.members.empty());

    // nothing new
    const ChangeSet none = t.pull.execute(t.owner, t.book_id, changes.cursor);
    REQUIRE(none.cursor == changes.cursor);
    REQUIRE_FALSE(none.book);
    REQUIRE(none.entries.empty());
}

TEST_CASE("PullChanges: tombstones are sent", "[application]") {
    PullTest t;
    const auto budget = t.ids.next();
    SetBudget{t.transactions}.execute(
        t.owner,
        {t.book_id, budget, t.account_id("Groceries"), BudgetPeriod::Monthly,
         Money::parse("300"), Date::parse("2027-01-01")});
    const auto cursor = t.pull.execute(t.owner, t.book_id, 0).cursor;
    RemoveRecurringEntry{t.transactions}.execute(t.owner, t.book_id, t.rent, 1);
    PushChanges{t.transactions, t.ids, t.clock}.execute(
        t.owner, t.book_id, {RemoveBudgetItem{budget, 1}});

    const ChangeSet changes = t.pull.execute(t.owner, t.book_id, cursor);
    REQUIRE(changes.recurring_entries.size() == 1);
    REQUIRE(changes.recurring_entries[0].is_deleted());
    REQUIRE(changes.budgets.size() == 1);
    REQUIRE(changes.budgets[0].is_deleted());
}

TEST_CASE("PullChanges: warnings of the server jobs are included",
          "[application]") {
    PullTest t;
    SetLockDate{t.transactions}.execute(t.owner, t.book_id,
                                        Date::parse("2027-01-31"));
    const auto cursor = t.pull.execute(t.owner, t.book_id, 0).cursor;
    t.clock.set(Date::parse("2027-02-05"));
    RunDueRecurringEntries{t.transactions, t.ids, t.clock}.execute();

    const ChangeSet changes = t.pull.execute(t.owner, t.book_id, cursor);
    REQUIRE(changes.warnings.size() == 1);
    REQUIRE(changes.warnings[0].code == "recurring_entry_skipped");
    REQUIRE(changes.warnings[0].date == Date::parse("2027-01-01"));
    // the February rent was booked, the order moved on
    REQUIRE(changes.entries.size() == 1);
    REQUIRE(changes.recurring_entries.size() == 1);
}

TEST_CASE("PullChanges: rows of other books never appear", "[application]") {
    PullTest t;
    const UserContext bob{t.ids.next()};
    const auto other = CreateBook{t.transactions, t.ids}.execute(bob, {"Bob"});
    const ChangeSet mine = t.pull.execute(t.owner, t.book_id, 0);
    for (const auto& account : mine.accounts) {
        REQUIRE(account.book_id() == t.book_id);
    }
    const ChangeSet bobs = t.pull.execute(bob, other, 0);
    REQUIRE(bobs.book->id() == other);
    REQUIRE(bobs.recurring_entries.empty());
    REQUIRE(bobs.cursor == 1);
    REQUIRE_THROWS_AS(t.pull.execute(bob, t.book_id, 0), Forbidden);
}
