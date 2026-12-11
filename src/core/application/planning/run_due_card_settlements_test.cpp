/**
 * @file    run_due_card_settlements_test.cpp
 * @brief   Tests for RunDueCardSettlements
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/run_due_card_settlements.hpp"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>

#include "application/books/set_lock_date.hpp"
#include "application/ledger/book_entry.hpp"
#include "application/ledger/open_account.hpp"
#include "application/testing/test_book.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestBook;
using smartfi::domain::AccountSubtype;
using smartfi::domain::AccountType;
using smartfi::domain::CreditCardTerms;
using smartfi::domain::Date;
using smartfi::domain::DayOfMonth;
using smartfi::domain::EntrySource;
using smartfi::domain::JournalEntry;
using smartfi::domain::Money;

namespace {

/// Visa with Stichtag 20 and Abbuchung 28, paid from Bank.
struct CardTest : TestBook {
    RunDueCardSettlements run{transactions, ids, clock};
    smartfi::domain::Uuid visa =
        OpenAccount{transactions, ids, clock}
            .execute(owner, {book_id, "Visa", AccountType::Liability,
                             AccountSubtype::CreditCard,
                             CreditCardTerms{DayOfMonth{20}, DayOfMonth{28},
                                             account_id("Bank"),
                                             Money::parse("3000")}})
            .account_id;

    /// A purchase on the card.
    void buy(const char* date, const char* amount) {
        BookEntry{transactions}.execute(
            owner, {book_id,
                    ids.next(),
                    Date::parse(date),
                    "Shopping",
                    {{1, account_id("Leisure"), Money::parse(amount), ""},
                     {2, visa, -Money::parse(amount), ""}}});
    }

    std::vector<JournalEntry> settlements() {
        std::vector<JournalEntry> result;
        for (const auto& [id, row] : database.state().entries) {
            if (row.value.source() == EntrySource::CardSettlement) {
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

TEST_CASE("RunDueCardSettlements: books the bill on the payment day",
          "[application]") {
    CardTest t;
    t.buy("2026-12-05", "342.50");
    t.buy("2026-12-22", "40");  // after the Stichtag: next bill

    t.clock.set(Date::parse("2026-12-27"));
    REQUIRE(t.run.execute().booked == 0);

    t.clock.set(Date::parse("2026-12-28"));
    const auto result = t.run.execute();
    REQUIRE(result.booked == 1);
    REQUIRE(result.warnings.empty());

    const auto booked = t.settlements();
    REQUIRE(booked.size() == 1);
    const JournalEntry& entry = booked[0];
    REQUIRE(entry.date() == Date::parse("2026-12-28"));
    REQUIRE(entry.external_ref() ==
            "card-settlement:" + t.visa.to_string() + ":2026-12-20");
    REQUIRE(entry.description() == "Visa statement 2026-12-20");
    REQUIRE(entry.postings()[0].account_id == t.visa);
    REQUIRE(entry.postings()[0].amount == Money::parse("342.50"));
    REQUIRE(entry.postings()[1].account_id == t.account_id("Bank"));
    REQUIRE(entry.postings()[1].amount == Money::parse("-342.50"));
}

TEST_CASE("RunDueCardSettlements: a second run books nothing new",
          "[application]") {
    CardTest t;
    t.buy("2026-12-05", "342.50");
    t.clock.set(Date::parse("2026-12-28"));
    t.run.execute();
    t.clock.set(Date::parse("2026-12-30"));
    REQUIRE(t.run.execute().booked == 0);
    REQUIRE(t.settlements().size() == 1);
}

TEST_CASE("RunDueCardSettlements: amount 0 books nothing", "[application]") {
    CardTest t;
    t.buy("2026-12-21", "50");  // only after the Stichtag
    t.clock.set(Date::parse("2026-12-28"));
    REQUIRE(t.run.execute().booked == 0);
    REQUIRE(t.settlements().empty());
}

TEST_CASE("RunDueCardSettlements: missed payment days are caught up",
          "[application]") {
    CardTest t;
    t.buy("2026-12-05", "342.50");
    t.buy("2027-01-10", "100");
    // the server was down from December to the end of February
    t.clock.set(Date::parse("2027-02-28"));
    const auto result = t.run.execute();
    REQUIRE(result.booked == 2);

    const auto booked = t.settlements();
    REQUIRE(booked.size() == 2);
    REQUIRE(booked[0].date() == Date::parse("2026-12-28"));
    REQUIRE(booked[0].postings()[0].amount == Money::parse("342.50"));
    REQUIRE(booked[1].date() == Date::parse("2027-01-28"));
    // the first settlement counts: only the January purchase is due
    REQUIRE(booked[1].postings()[0].amount == Money::parse("100"));
}

TEST_CASE("RunDueCardSettlements: a locked payment day is warned once",
          "[application]") {
    CardTest t;
    t.buy("2026-12-05", "342.50");
    SetLockDate{t.transactions}.execute(t.owner, t.book_id,
                                        Date::parse("2026-12-31"));
    t.clock.set(Date::parse("2026-12-28"));
    const auto result = t.run.execute();
    REQUIRE(result.booked == 0);
    REQUIRE(result.warnings.size() == 1);
    REQUIRE(result.warnings[0].code == "card_settlement_skipped");
    REQUIRE(result.warnings[0].subject_id == t.visa);
    REQUIRE(result.warnings[0].date == Date::parse("2026-12-28"));
    REQUIRE(t.run.execute().warnings.empty());
    REQUIRE(t.read().warnings().list(t.book_id).size() == 1);
}

TEST_CASE("card_settlement_ref: prefix plus Stichtag", "[application]") {
    const auto card =
        smartfi::domain::Uuid::parse("0193b2c4-7e1a-7c3e-9a51-2f6d8e0b4a11");
    REQUIRE(card_settlement_prefix(card) ==
            "card-settlement:0193b2c4-7e1a-7c3e-9a51-2f6d8e0b4a11:");
    REQUIRE(card_settlement_ref(card, Date::parse("2026-12-20")) ==
            card_settlement_prefix(card) + "2026-12-20");
}
