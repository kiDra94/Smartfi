/**
 * @file    journal_entry_test.cpp
 * @brief   Tests for the JournalEntry aggregate
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/ledger/journal_entry.hpp"
#include "domain/ledger/journal_entry_repository.hpp"

#include <catch2/catch_test_macros.hpp>
#include <limits>
#include <string>
#include <type_traits>
#include <vector>

using smartfi::domain::CannotReverseReversal;
using smartfi::domain::Date;
using smartfi::domain::DomainError;
using smartfi::domain::EntrySource;
using smartfi::domain::InvalidLineNumber;
using smartfi::domain::JournalEntry;
using smartfi::domain::JournalEntryRepository;
using smartfi::domain::Money;
using smartfi::domain::Posting;
using smartfi::domain::TooFewPostings;
using smartfi::domain::UnbalancedEntry;
using smartfi::domain::Uuid;
using smartfi::domain::ZeroPosting;

namespace {

class FakeJournalEntryRepository : public JournalEntryRepository {
  public:
    std::optional<JournalEntry> find(const Uuid&, const Uuid&) override {
        return std::nullopt;
    }
    bool is_reversed(const Uuid&, const Uuid&) override { return false; }
    bool exists_external_ref(const Uuid&, std::string_view) override {
        return false;
    }
    std::int64_t add(const JournalEntry&) override { return 1; }
    void save_reconciliation(const JournalEntry&) override {}
    std::vector<JournalEntry> list_for_account(const Uuid&,
                                               const Uuid&) override {
        return {};
    }
};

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

TEST_CASE("JournalEntry: a new entry reverses and corrects nothing",
          "[domain]") {
    const JournalEntry e =
        entry({{1, kGroceries, m("5"), ""}, {2, kWallet, m("-5"), ""}});
    REQUIRE_FALSE(e.reverses());
    REQUIRE_FALSE(e.corrects());
}

TEST_CASE("JournalEntry: make_reversal negates every amount", "[domain]") {
    const JournalEntry original =
        entry({{1, kGroceries, m("10.00"), "10 % VAT items"},
               {2, kGroceries, m("5.00"), "20 % VAT items"},
               {3, kBank, m("-15.00"), ""}});
    const JournalEntry reversal =
        original.make_reversal(test_uuid(11), Date::parse("2026-12-09"));

    REQUIRE(reversal.id() == test_uuid(11));
    REQUIRE(reversal.book_id() == kBook);
    REQUIRE(reversal.date() == Date::parse("2026-12-09"));
    REQUIRE(reversal.description() == "Storno: Billa");
    REQUIRE(reversal.reverses() == original.id());
    REQUIRE_FALSE(reversal.corrects());
    REQUIRE_FALSE(reversal.number());
    REQUIRE(reversal.postings() ==
            std::vector<Posting>{{1, kGroceries, m("-10.00"), "10 % VAT items"},
                                 {2, kGroceries, m("-5.00"), "20 % VAT items"},
                                 {3, kBank, m("15.00"), ""}});
}

TEST_CASE("JournalEntry: original and reversal add up to 0 per account",
          "[domain]") {
    const JournalEntry original = entry({{1, kGroceries, m("30"), ""},
                                         {2, kWallet, m("-10"), ""},
                                         {3, kBank, m("-20"), ""}});
    const JournalEntry reversal =
        original.make_reversal(test_uuid(11), Date::parse("2026-12-09"));
    for (std::size_t i = 0; i < original.postings().size(); ++i) {
        REQUIRE(original.postings()[i].line_no ==
                reversal.postings()[i].line_no);
        REQUIRE((original.postings()[i].amount + reversal.postings()[i].amount)
                    .is_zero());
    }
}

TEST_CASE("JournalEntry: reversing a reversal throws CannotReverseReversal",
          "[domain]") {
    const JournalEntry reversal =
        entry({{1, kGroceries, m("5"), ""}, {2, kWallet, m("-5"), ""}})
            .make_reversal(test_uuid(11), Date::parse("2026-12-09"));
    REQUIRE_THROWS_AS(
        reversal.make_reversal(test_uuid(12), Date::parse("2026-12-10")),
        CannotReverseReversal);
    REQUIRE_THROWS_AS(
        reversal.make_reversal(test_uuid(12), Date::parse("2026-12-10")),
        DomainError);
}

TEST_CASE("JournalEntry: a correction can be reversed", "[domain]") {
    const JournalEntry correction =
        entry({{1, kGroceries, m("5"), ""}, {2, kWallet, m("-5"), ""}})
            .make_correction(
                test_uuid(12), Date::parse("2026-12-08"), "Billa",
                {{1, kGroceries, m("6"), ""}, {2, kWallet, m("-6"), ""}});
    REQUIRE_NOTHROW(
        correction.make_reversal(test_uuid(13), Date::parse("2026-12-10")));
}

TEST_CASE("JournalEntry: make_correction sets corrects", "[domain]") {
    const JournalEntry original =
        entry({{1, kGroceries, m("23.40"), ""}, {2, kWallet, m("-23.40"), ""}});
    const JournalEntry correction = original.make_correction(
        test_uuid(12), Date::parse("2026-12-08"), "Billa (corrected)",
        {{1, kGroceries, m("32.40"), ""}, {2, kWallet, m("-32.40"), ""}});

    REQUIRE(correction.id() == test_uuid(12));
    REQUIRE(correction.book_id() == kBook);
    REQUIRE(correction.description() == "Billa (corrected)");
    REQUIRE(correction.corrects() == original.id());
    REQUIRE_FALSE(correction.reverses());
    REQUIRE(correction.postings()[0].amount == m("32.40"));
    REQUIRE(correction.source() == EntrySource::Manual);
}

TEST_CASE("JournalEntry: make_correction follows the rules of create",
          "[domain]") {
    const JournalEntry original =
        entry({{1, kGroceries, m("5"), ""}, {2, kWallet, m("-5"), ""}});
    const Date date = Date::parse("2026-12-08");
    REQUIRE_THROWS_AS(original.make_correction(test_uuid(12), date, "Billa",
                                               {{1, kGroceries, m("6"), ""},
                                                {2, kWallet, m("-5"), ""}}),
                      UnbalancedEntry);
    REQUIRE_THROWS_AS(original.make_correction(test_uuid(12), date, "Billa",
                                               {{1, kGroceries, m("6"), ""}}),
                      TooFewPostings);
    REQUIRE_THROWS_AS(original.make_correction(test_uuid(12), date, "Billa",
                                               {{1, kGroceries, m("6"), ""},
                                                {2, kWallet, m("-6"), ""},
                                                {3, kBank, m("0"), ""}}),
                      ZeroPosting);
}

TEST_CASE("JournalEntryRepository: is an interface that can be implemented",
          "[domain]") {
    STATIC_REQUIRE(std::is_abstract_v<JournalEntryRepository>);
    STATIC_REQUIRE_FALSE(std::is_abstract_v<FakeJournalEntryRepository>);
    FakeJournalEntryRepository repository;
    REQUIRE_FALSE(repository.is_reversed(test_uuid(0), test_uuid(1)));
}

TEST_CASE("JournalEntry: numbered returns a copy with the Belegnummer",
          "[domain]") {
    const JournalEntry e =
        entry({{1, kGroceries, m("5"), ""}, {2, kWallet, m("-5"), ""}});
    const JournalEntry stored = e.numbered(812);
    REQUIRE(stored.number() == 812);
    REQUIRE_FALSE(e.number());
    REQUIRE(stored.id() == e.id());
    REQUIRE(stored.postings() == e.postings());
}

TEST_CASE("JournalEntry: references for automatic bookings", "[domain]") {
    const JournalEntry e =
        entry({{1, kGroceries, m("5"), ""}, {2, kWallet, m("-5"), ""}});
    REQUIRE_FALSE(e.recurring_ref());
    REQUIRE_FALSE(e.external_ref());

    const smartfi::domain::RecurringRef ref{kGroceries, e.date()};
    const JournalEntry recurring = e.with_recurring_ref(ref);
    REQUIRE(recurring.recurring_ref() == ref);
    REQUIRE_FALSE(e.recurring_ref());

    const JournalEntry settled = e.with_external_ref("card-settlement:x:y");
    REQUIRE(settled.external_ref() == "card-settlement:x:y");
    REQUIRE(settled.postings() == e.postings());
}

TEST_CASE("JournalEntry: reconciled sets the date of one line", "[domain]") {
    const JournalEntry e =
        entry({{1, kGroceries, m("5"), ""}, {2, kWallet, m("-5"), ""}});
    const auto day = smartfi::domain::Date::parse("2026-12-10");
    const JournalEntry checked = e.reconciled(2, day);
    REQUIRE(checked.postings()[1].reconciled_on == day);
    REQUIRE_FALSE(checked.postings()[0].reconciled_on);
    REQUIRE_FALSE(e.postings()[1].reconciled_on);
    REQUIRE_FALSE(
        checked.reconciled(2, std::nullopt).postings()[1].reconciled_on);
    REQUIRE_THROWS_AS(e.reconciled(3, day), smartfi::domain::InvalidLineNumber);
}
