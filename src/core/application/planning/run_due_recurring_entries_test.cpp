/**
 * @file    run_due_recurring_entries_test.cpp
 * @brief   Tests for RunDueRecurringEntries
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/run_due_recurring_entries.hpp"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

#include "application/books/create_book.hpp"
#include "application/books/set_lock_date.hpp"
#include "application/ledger/archive_account.hpp"
#include "application/planning/deactivate_recurring_entry.hpp"
#include "application/testing/test_recurring_entries.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestRecurringEntries;
using smartfi::domain::Date;
using smartfi::domain::EntrySource;
using smartfi::domain::JournalEntry;
using smartfi::domain::Money;

namespace {

struct RunTest : TestRecurringEntries {
    RunDueRecurringEntries run{transactions, ids, clock};

    /// The booked entries of the order, by date.
    std::vector<JournalEntry> booked(const smartfi::domain::Uuid& order) {
        std::vector<JournalEntry> result;
        for (const auto& [id, row] : database.state().entries) {
            if (row.value.recurring_ref() &&
                row.value.recurring_ref()->recurring_entry_id == order) {
                result.push_back(row.value);
            }
        }
        std::sort(
            result.begin(), result.end(),
            [](const auto& a, const auto& b) { return a.date() < b.date(); });
        return result;
    }
};

}  // namespace

TEST_CASE("RunDueRecurringEntries: nothing is due before next_due",
          "[application]") {
    RunTest t;  // rent from 01.01.2027, today 08.12.2026
    const auto result = t.run.execute();
    REQUIRE(result.booked == 0);
    REQUIRE(result.warnings.empty());
    REQUIRE(t.database.state().entries.empty());
}

TEST_CASE("RunDueRecurringEntries: catches up three months", "[application]") {
    RunTest t;
    t.clock.set(Date::parse("2027-03-15"));
    const auto result = t.run.execute();
    REQUIRE(result.booked == 3);

    const auto entries = t.booked(t.rent);
    REQUIRE(entries.size() == 3);
    const Date dates[] = {Date::parse("2027-01-01"), Date::parse("2027-02-01"),
                          Date::parse("2027-03-01")};
    for (std::size_t i = 0; i < 3; ++i) {
        REQUIRE(entries[i].date() == dates[i]);
        REQUIRE(entries[i].source() == EntrySource::Recurring);
        REQUIRE(entries[i].recurring_ref()->date == dates[i]);
        REQUIRE(entries[i].description() == "Rent");
        REQUIRE(entries[i].postings()[0].amount == Money::parse("800"));
        REQUIRE(entries[i].number());
    }
    REQUIRE(t.stored(t.rent).next_due() == Date::parse("2027-04-01"));
}

TEST_CASE("RunDueRecurringEntries: a second run books nothing new",
          "[application]") {
    RunTest t;
    t.clock.set(Date::parse("2027-03-15"));
    t.run.execute();
    const auto again = t.run.execute();
    REQUIRE(again.booked == 0);
    REQUIRE(again.warnings.empty());
    REQUIRE(t.booked(t.rent).size() == 3);
}

TEST_CASE(
    "RunDueRecurringEntries: a locked date is a warning, the others "
    "are booked",
    "[application]") {
    RunTest t;
    SetLockDate{t.transactions}.execute(t.owner, t.book_id,
                                        Date::parse("2027-01-31"));
    t.clock.set(Date::parse("2027-03-15"));
    const auto result = t.run.execute();

    REQUIRE(result.booked == 2);
    REQUIRE(result.warnings.size() == 1);
    const JobWarning& warning = result.warnings[0];
    REQUIRE(warning.book_id == t.book_id);
    REQUIRE(warning.code == "recurring_entry_skipped");
    REQUIRE(warning.subject_id == t.rent);
    REQUIRE(warning.date == Date::parse("2027-01-01"));

    const auto entries = t.booked(t.rent);
    REQUIRE(entries.size() == 2);
    REQUIRE(entries[0].date() == Date::parse("2027-02-01"));
    // the warning is stored for PullChanges and not repeated
    REQUIRE(t.read().warnings().list(t.book_id) == result.warnings);
    REQUIRE(t.run.execute().warnings.empty());
}

TEST_CASE("RunDueRecurringEntries: an archived account is a warning too",
          "[application]") {
    RunTest t;
    ArchiveAccount{t.transactions}.execute(t.owner, t.book_id,
                                           t.account_id("Rent"));
    t.clock.set(Date::parse("2027-01-05"));
    const auto result = t.run.execute();
    REQUIRE(result.booked == 0);
    REQUIRE(result.warnings.size() == 1);
    REQUIRE(t.stored(t.rent).next_due() == Date::parse("2027-02-01"));
}

TEST_CASE("RunDueRecurringEntries: paused orders and other books",
          "[application]") {
    RunTest t;
    DeactivateRecurringEntry{t.transactions}.execute(t.owner, t.book_id, t.rent,
                                                     1);
    // a second book with its own order
    const UserContext bob{t.ids.next()};
    const auto other = CreateBook{t.transactions, t.ids}.execute(bob, {"Bob"});
    const auto account_of_other = [&](const char* name) {
        for (const auto& [id, row] : t.database.state().accounts) {
            if (row.value.book_id() == other &&
                row.value.name().value() == name) {
                return id;
            }
        }
        throw std::logic_error{"no account"};
    };
    const auto bank = account_of_other("Bank");
    const auto salary = account_of_other("Salary");
    const auto pay = CreateRecurringEntry{t.transactions, t.ids}.execute(
        bob, {other,
              "Salary",
              {{1, bank, Money::parse("2000"), ""},
               {2, salary, Money::parse("-2000"), ""}},
              TestRecurringEntries::monthly("2027-01-01")});

    t.clock.set(Date::parse("2027-01-10"));
    REQUIRE(t.run.execute().booked == 1);
    REQUIRE(t.booked(t.rent).empty());
    REQUIRE(t.booked(pay).size() == 1);
    REQUIRE(t.booked(pay)[0].book_id() == other);
    REQUIRE(t.booked(pay)[0].number() == 1);
}
