/**
 * @file    journal_entry_test.cpp
 * @brief   Tests for the JournalEntry aggregate
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/ledger/journal_entry.hpp"

#include <catch2/catch_test_macros.hpp>
#include <limits>
#include <string>
#include <vector>

using smartfi::domain::Date;
using smartfi::domain::DomainError;
using smartfi::domain::EntrySource;
using smartfi::domain::InvalidLineNumber;
using smartfi::domain::JournalEntry;
using smartfi::domain::Money;
using smartfi::domain::Posting;
using smartfi::domain::TooFewPostings;
using smartfi::domain::UnbalancedEntry;
using smartfi::domain::Uuid;
using smartfi::domain::ZeroPosting;

namespace {

Uuid test_uuid(int n) {
    std::string text = "00000000-0000-7000-8000-000000000000";
    const std::string digits = std::to_string(n);
    text.replace(text.size() - digits.size(), digits.size(), digits);
    return Uuid::parse(text);
}

const Uuid kBook = test_uuid(0);
const Uuid kGroceries = test_uuid(1);
const Uuid kWallet = test_uuid(2);
const Uuid kBank = test_uuid(3);

Money m(const char* text) {
    return Money::parse(text);
}

JournalEntry entry(std::vector<Posting> postings) {
    return JournalEntry::create(test_uuid(10), kBook, Date::parse("2026-12-08"),
                                "Billa", std::move(postings));
}

}  // namespace

TEST_CASE("JournalEntry: create keeps the values", "[domain]") {
    const JournalEntry e = JournalEntry::create(
        test_uuid(10), kBook, Date::parse("2026-12-08"), "Billa",
        {{1, kGroceries, m("23.40"), "food"}, {2, kWallet, m("-23.40"), ""}});
    REQUIRE(e.id() == test_uuid(10));
    REQUIRE(e.book_id() == kBook);
    REQUIRE(e.date() == Date::parse("2026-12-08"));
    REQUIRE(e.description() == "Billa");
    REQUIRE(e.postings().size() == 2);
    REQUIRE(e.postings()[0] ==
            Posting{1, kGroceries, m("23.40"), std::string{"food"}});
    REQUIRE(e.postings()[1].amount == m("-23.40"));
}

TEST_CASE("JournalEntry: number is empty and source is Manual", "[domain]") {
    const JournalEntry e =
        entry({{1, kGroceries, m("5"), ""}, {2, kWallet, m("-5"), ""}});
    REQUIRE_FALSE(e.number().has_value());
    REQUIRE(e.source() == EntrySource::Manual);
}

TEST_CASE("JournalEntry: the source can be given", "[domain]") {
    const JournalEntry e = JournalEntry::create(
        test_uuid(10), kBook, Date::parse("2026-12-28"), "Visa December",
        {{1, kWallet, m("111.99"), ""}, {2, kBank, m("-111.99"), ""}},
        EntrySource::CardSettlement);
    REQUIRE(e.source() == EntrySource::CardSettlement);
}

TEST_CASE("JournalEntry: fewer than 2 postings throws TooFewPostings",
          "[domain]") {
    REQUIRE_THROWS_AS(entry({}), TooFewPostings);
    REQUIRE_THROWS_AS(entry({{1, kGroceries, m("5"), ""}}), TooFewPostings);
}

TEST_CASE("JournalEntry: an amount of 0 throws ZeroPosting", "[domain]") {
    REQUIRE_THROWS_AS(entry({{1, kGroceries, m("5"), ""},
                             {2, kWallet, m("-5"), ""},
                             {3, kBank, m("0"), ""}}),
                      ZeroPosting);
    REQUIRE_THROWS_AS(
        entry({{1, kGroceries, m("0"), ""}, {2, kWallet, m("0"), ""}}),
        ZeroPosting);
}

TEST_CASE("JournalEntry: rejects entries that do not balance", "[domain]") {
    REQUIRE_THROWS_AS(
        entry({{1, kGroceries, m("23.40"), ""}, {2, kWallet, m("-23.00"), ""}}),
        UnbalancedEntry);
    REQUIRE_THROWS_AS(
        entry({{1, kGroceries, m("10"), ""}, {2, kWallet, m("10"), ""}}),
        UnbalancedEntry);
}

TEST_CASE("JournalEntry: the same account may appear twice", "[domain]") {
    // the example from backend-architecture.md 10.2: 10 % and 20 % VAT items
    const JournalEntry e = entry({{1, kGroceries, m("10.00"), "10 % VAT items"},
                                  {2, kGroceries, m("5.00"), "20 % VAT items"},
                                  {3, kBank, m("-15.00"), ""}});
    REQUIRE(e.postings().size() == 3);
}

TEST_CASE("JournalEntry: more than two postings that balance", "[domain]") {
    REQUIRE_NOTHROW(entry({{1, kGroceries, m("30"), ""},
                           {2, kWallet, m("-10"), ""},
                           {3, kBank, m("-20"), ""}}));
}

TEST_CASE("JournalEntry: a line number below 1 throws InvalidLineNumber",
          "[domain]") {
    REQUIRE_THROWS_AS(
        entry({{0, kGroceries, m("5"), ""}, {1, kWallet, m("-5"), ""}}),
        InvalidLineNumber);
    REQUIRE_THROWS_AS(
        entry({{-1, kGroceries, m("5"), ""}, {1, kWallet, m("-5"), ""}}),
        InvalidLineNumber);
}

TEST_CASE("JournalEntry: a duplicate line number throws InvalidLineNumber",
          "[domain]") {
    REQUIRE_THROWS_AS(
        entry({{1, kGroceries, m("5"), ""}, {1, kWallet, m("-5"), ""}}),
        InvalidLineNumber);
}

TEST_CASE("JournalEntry: line numbers need not start at 1 or be in order",
          "[domain]") {
    REQUIRE_NOTHROW(
        entry({{5, kGroceries, m("5"), ""}, {2, kWallet, m("-5"), ""}}));
}

TEST_CASE("JournalEntry: a sum outside the int64 range is an error",
          "[domain]") {
    const Money max =
        Money::from_cents(std::numeric_limits<std::int64_t>::max());
    REQUIRE_THROWS_AS(entry({{1, kGroceries, max, ""},
                             {2, kBank, max, ""},
                             {3, kWallet, -max, ""}}),
                      DomainError);
}

TEST_CASE("JournalEntry: all errors are domain errors", "[domain]") {
    REQUIRE_THROWS_AS(entry({}), DomainError);
    REQUIRE_THROWS_AS(
        entry({{1, kGroceries, m("1"), ""}, {2, kWallet, m("1"), ""}}),
        DomainError);
}
