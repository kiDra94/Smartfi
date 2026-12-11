/**
 * @file    push_changes_test.cpp
 * @brief   Tests for PushChanges
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/sync/push_changes.hpp"

#include <catch2/catch_test_macros.hpp>
#include <vector>

#include "application/books/set_lock_date.hpp"
#include "application/errors.hpp"
#include "application/testing/test_book.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestBook;
using smartfi::domain::AccountSubtype;
using smartfi::domain::AccountType;
using smartfi::domain::BudgetPeriod;
using smartfi::domain::Date;
using smartfi::domain::DayOfMonth;
using smartfi::domain::Frequency;
using smartfi::domain::MemberRole;
using smartfi::domain::Money;
using smartfi::domain::Uuid;

namespace {

struct PushTest : TestBook {
    PushChanges push{transactions, ids, clock};

    BookEntryCommand entry(const char* date, const char* amount = "10") {
        return {book_id,
                ids.next(),
                Date::parse(date),
                "Billa",
                {{1, account_id("Groceries"), Money::parse(amount), ""},
                 {2, account_id("Wallet"), -Money::parse(amount), ""}}};
    }

    /// A typical offline batch: two entries, a new account, an order and a
    /// budget.
    std::vector<PushItem> batch() {
        OpenAccountCommand savings{book_id, "Savings", AccountType::Asset,
                                   AccountSubtype::Savings};
        savings.id = ids.next();
        CreateRecurringEntryCommand gym{
            book_id,
            "Gym",
            {{1, account_id("Leisure"), Money::parse("30"), ""},
             {2, account_id("Bank"), Money::parse("-30"), ""}},
            {Frequency::Monthly, Date::parse("2027-01-01"), std::nullopt, 1,
             DayOfMonth{1}},
            ids.next()};
        SetBudgetCommand food{book_id,
                              ids.next(),
                              account_id("Groceries"),
                              BudgetPeriod::Monthly,
                              Money::parse("300"),
                              Date::parse("2027-01-01")};
        return {entry("2026-12-06"), entry("2026-12-07", "5"), savings, gym,
                food};
    }

    std::size_t entries() { return database.state().entries.size(); }
};

std::vector<PushStatus> statuses(const std::vector<PushResult>& results) {
    std::vector<PushStatus> result;
    for (const auto& r : results) {
        result.push_back(r.status);
    }
    return result;
}

}  // namespace

TEST_CASE("PushChanges: every item gets its own result", "[application]") {
    PushTest t;
    const auto items = t.batch();
    const auto results = t.push.execute(t.owner, t.book_id, items);
    REQUIRE(results.size() == 5);
    REQUIRE(statuses(results) ==
            std::vector<PushStatus>(5, PushStatus::Created));
    REQUIRE(results[0].kind == "entry");
    REQUIRE(results[0].id == std::get<BookEntryCommand>(items[0]).id);
    REQUIRE(results[0].number == 1);
    REQUIRE(results[1].number == 2);
    REQUIRE(results[2].kind == "account");
    REQUIRE(results[2].version == 1);
    REQUIRE(results[3].kind == "recurring_entry");
    REQUIRE(results[4].kind == "budget");
    REQUIRE(t.entries() == 2);
    REQUIRE_NOTHROW(t.account("Savings"));
}

TEST_CASE("PushChanges: a rejected item does not stop the others",
          "[application]") {
    PushTest t;
    SetLockDate{t.transactions}.execute(t.owner, t.book_id,
                                        Date::parse("2026-11-30"));
    auto unbalanced = t.entry("2026-12-03");
    unbalanced.postings[1].amount = Money::parse("-9");
    const std::vector<PushItem> items{t.entry("2026-12-01"),
                                      t.entry("2026-11-15"),  // locked
                                      unbalanced, t.entry("2026-12-02")};
    const auto results = t.push.execute(t.owner, t.book_id, items);
    REQUIRE(statuses(results) ==
            std::vector<PushStatus>{PushStatus::Created, PushStatus::Rejected,
                                    PushStatus::Rejected, PushStatus::Created});
    REQUIRE(results[1].error_code == "period_locked");
    REQUIRE_FALSE(results[1].message.empty());
    REQUIRE(results[1].id == std::get<BookEntryCommand>(items[1]).id);
    REQUIRE(results[2].error_code == "unbalanced_entry");
    // no gap in the Belegnummern
    REQUIRE(results[3].number == 2);
    REQUIRE(t.entries() == 2);
}

TEST_CASE("PushChanges: the same batch twice changes nothing",
          "[application]") {
    PushTest t;
    const auto items = t.batch();
    t.push.execute(t.owner, t.book_id, items);
    const auto seq = t.database.state().books.at(t.book_id).current_sync_seq;

    const auto again = t.push.execute(t.owner, t.book_id, items);
    REQUIRE(statuses(again) ==
            std::vector<PushStatus>(5, PushStatus::Duplicate));
    REQUIRE(again[0].number == 1);
    REQUIRE(again[1].number == 2);
    REQUIRE(t.entries() == 2);
    REQUIRE(t.database.state().books.at(t.book_id).current_sync_seq == seq);
}

TEST_CASE("PushChanges: reversal, correction and reconciliation",
          "[application]") {
    PushTest t;
    const auto billa = t.entry("2026-12-06");
    t.push.execute(t.owner, t.book_id, {billa});
    const Uuid reversal = t.ids.next();
    const std::vector<PushItem> items{
        ReconcilePostingCommand{t.book_id, billa.id, 2,
                                Date::parse("2026-12-07")},
        ReverseEntryCommand{t.book_id, billa.id, reversal,
                            Date::parse("2026-12-08")},
        CorrectEntryCommand{t.book_id, billa.id, t.ids.next(), t.ids.next(),
                            Date::parse("2026-12-08"), "Billa",
                            billa.postings}};
    const auto results = t.push.execute(t.owner, t.book_id, items);
    REQUIRE(statuses(results) == std::vector<PushStatus>{PushStatus::Created,
                                                         PushStatus::Created,
                                                         PushStatus::Rejected});
    REQUIRE(results[0].kind == "reconciliation");
    REQUIRE(results[1].kind == "reversal");
    REQUIRE(results[1].id == reversal);
    REQUIRE(results[2].kind == "correction");
    REQUIRE(results[2].error_code == "already_reversed");

    const auto again = t.push.execute(t.owner, t.book_id, items);
    REQUIRE(again[0].status == PushStatus::Duplicate);
    REQUIRE(again[1].status == PushStatus::Duplicate);
}

TEST_CASE("PushChanges: versioned changes", "[application]") {
    PushTest t;
    auto items = t.batch();
    t.push.execute(t.owner, t.book_id, items);
    const auto gym = *std::get<CreateRecurringEntryCommand>(items[3]).id;
    const auto food = std::get<SetBudgetCommand>(items[4]).id;

    UpdateAccountCommand favorite{t.book_id, t.account_id("Bank"), 1};
    favorite.favorite = true;
    const std::vector<PushItem> changes{
        favorite, ArchiveAccountItem{t.account_id("Wallet")},
        RecurringEntryStateItem{gym, 1,
                                RecurringEntryStateItem::Action::Deactivate},
        RemoveBudgetItem{food, 1}};
    const auto results = t.push.execute(t.owner, t.book_id, changes);
    REQUIRE(statuses(results) ==
            std::vector<PushStatus>(4, PushStatus::Created));
    REQUIRE(results[0].version == 2);
    REQUIRE(results[2].version == 2);
    REQUIRE(results[3].version == 2);
    REQUIRE(t.account("Wallet").is_archived());

    // the same changes again: the versions are old now
    const auto again = t.push.execute(t.owner, t.book_id, changes);
    REQUIRE(again[0].status == PushStatus::Rejected);
    REQUIRE(again[0].error_code == "conflict");
    REQUIRE(again[1].status == PushStatus::Duplicate);  // archived already
    REQUIRE(again[3].error_code == "not_found");        // removed already
}

TEST_CASE("PushChanges: the book of the batch counts", "[application]") {
    PushTest t;
    auto entry = t.entry("2026-12-06");
    entry.book_id = t.ids.next();  // ignored
    const auto results = t.push.execute(t.owner, t.book_id, {entry});
    REQUIRE(results[0].status == PushStatus::Created);
    REQUIRE(t.database.state().entries.at(entry.id).value.book_id() ==
            t.book_id);
}

TEST_CASE("PushChanges: a viewer may not push", "[application]") {
    PushTest t;
    REQUIRE_THROWS_AS(t.push.execute(t.member(MemberRole::Viewer), t.book_id,
                                     {t.entry("2026-12-06")}),
                      Forbidden);
    REQUIRE(t.entries() == 0);
}
