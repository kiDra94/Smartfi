/**
 * @file    recurring_entry_test.cpp
 * @brief   Tests for the RecurringEntry aggregate
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/planning/recurring_entry.hpp"

#include "domain/planning/recurring_entry_repository.hpp"

#include <catch2/catch_test_macros.hpp>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>

using smartfi::domain::Date;
using smartfi::domain::Frequency;
using smartfi::domain::InvalidLineNumber;
using smartfi::domain::Money;
using smartfi::domain::Posting;
using smartfi::domain::RecurrenceSchedule;
using smartfi::domain::RecurringEntry;
using smartfi::domain::RecurringEntryRepository;
using smartfi::domain::TooFewPostings;
using smartfi::domain::UnbalancedEntry;
using smartfi::domain::Uuid;
using smartfi::domain::ZeroPosting;

namespace {

class FakeRecurringEntryRepository : public RecurringEntryRepository {
  public:
    std::optional<RecurringEntry> find(const Uuid&, const Uuid&) override {
        return std::nullopt;
    }
    std::vector<RecurringEntry> list(const Uuid&) override { return {}; }
    void add(const RecurringEntry&) override {}
    bool save(const RecurringEntry&, std::int32_t) override { return true; }
};

const Uuid kEntry = Uuid::parse("00000000-0000-7000-8000-000000000001");
const Uuid kBook = Uuid::parse("00000000-0000-7000-8000-000000000002");
const Uuid kRent = Uuid::parse("00000000-0000-7000-8000-000000000003");
const Uuid kBank = Uuid::parse("00000000-0000-7000-8000-000000000004");

Date d(const std::string& text) {
    return Date::parse(text);
}

std::vector<Posting> rent_lines(const char* amount = "800") {
    return {{1, kRent, Money::parse(amount), ""},
            {2, kBank, -Money::parse(amount), ""}};
}

RecurringEntry rent(const char* start = "2026-01-01") {
    return RecurringEntry::create(
        kEntry, kBook, "Rent", rent_lines(),
        RecurrenceSchedule{Frequency::Monthly, d(start)});
}

std::vector<std::string> dates(const std::vector<Date>& list) {
    std::vector<std::string> result;
    for (const Date& date : list) {
        result.push_back(date.to_string());
    }
    return result;
}

using Strings = std::vector<std::string>;

}  // namespace

TEST_CASE("RecurringEntry: create keeps the values", "[domain]") {
    const RecurringEntry entry = rent();
    REQUIRE(entry.id() == kEntry);
    REQUIRE(entry.book_id() == kBook);
    REQUIRE(entry.description() == "Rent");
    REQUIRE(entry.lines() == rent_lines());
    REQUIRE(entry.schedule().frequency() == Frequency::Monthly);
    REQUIRE(entry.next_due() == d("2026-01-01"));
    REQUIRE(entry.is_active());
    REQUIRE_FALSE(entry.is_deleted());
    REQUIRE(entry.version() == 1);
}

TEST_CASE("RecurringEntry: next_due is the first due date", "[domain]") {
    const RecurringEntry entry = RecurringEntry::create(
        kEntry, kBook, "Rent", rent_lines(),
        RecurrenceSchedule{Frequency::Monthly, d("2026-01-20"), std::nullopt, 1,
                           smartfi::domain::DayOfMonth{15}});
    REQUIRE(entry.next_due() == d("2026-02-15"));
}

TEST_CASE("RecurringEntry: the lines follow the posting rules", "[domain]") {
    const RecurrenceSchedule schedule{Frequency::Monthly, d("2026-01-01")};
    REQUIRE_THROWS_AS(
        RecurringEntry::create(kEntry, kBook, "x",
                               {{1, kRent, Money::parse("800"), ""}}, schedule),
        TooFewPostings);
    REQUIRE_THROWS_AS(
        RecurringEntry::create(kEntry, kBook, "x",
                               {{1, kRent, Money::parse("0"), ""},
                                {2, kBank, Money::parse("0"), ""}},
                               schedule),
        ZeroPosting);
    REQUIRE_THROWS_AS(
        RecurringEntry::create(kEntry, kBook, "x",
                               {{1, kRent, Money::parse("800"), ""},
                                {2, kBank, Money::parse("-799"), ""}},
                               schedule),
        UnbalancedEntry);
    REQUIRE_THROWS_AS(
        RecurringEntry::create(kEntry, kBook, "x",
                               {{1, kRent, Money::parse("800"), ""},
                                {1, kBank, Money::parse("-800"), ""}},
                               schedule),
        InvalidLineNumber);
}

TEST_CASE("RecurringEntry: due_dates_until catches up missed dates",
          "[domain]") {
    const RecurringEntry entry = rent();
    REQUIRE(dates(entry.due_dates_until(d("2026-03-15"))) ==
            Strings{"2026-01-01", "2026-02-01", "2026-03-01"});
    REQUIRE(dates(entry.due_dates_until(d("2026-01-01"))) ==
            Strings{"2026-01-01"});
    REQUIRE(entry.due_dates_until(d("2025-12-31")).empty());
}

TEST_CASE("RecurringEntry: nothing is due when inactive or deleted",
          "[domain]") {
    RecurringEntry inactive = rent();
    inactive.deactivate();
    REQUIRE(inactive.due_dates_until(d("2026-12-31")).empty());

    RecurringEntry deleted = rent();
    deleted.remove();
    REQUIRE(deleted.due_dates_until(d("2026-12-31")).empty());
}

TEST_CASE("RecurringEntry: mark_executed moves next_due", "[domain]") {
    RecurringEntry entry = rent();
    entry.mark_executed(d("2026-01-01"));
    REQUIRE(entry.next_due() == d("2026-02-01"));
    REQUIRE(dates(entry.due_dates_until(d("2026-03-15"))) ==
            Strings{"2026-02-01", "2026-03-01"});
    REQUIRE(entry.version() == 2);

    entry.mark_executed(d("2026-02-01"));
    entry.mark_executed(d("2026-03-01"));
    REQUIRE(entry.next_due() == d("2026-04-01"));
    REQUIRE(entry.due_dates_until(d("2026-03-15")).empty());
    REQUIRE(entry.is_active());
}

TEST_CASE("RecurringEntry: a one-time entry becomes inactive", "[domain]") {
    RecurringEntry repair = RecurringEntry::create(
        kEntry, kBook, "Car repair", rent_lines("450"),
        RecurrenceSchedule{Frequency::Once, d("2026-12-15")});
    REQUIRE(dates(repair.due_dates_until(d("2026-12-31"))) ==
            Strings{"2026-12-15"});

    repair.mark_executed(d("2026-12-15"));
    REQUIRE_FALSE(repair.is_active());
    REQUIRE_FALSE(repair.next_due());
    REQUIRE(repair.due_dates_until(d("2027-12-31")).empty());
}

TEST_CASE("RecurringEntry: after the end date nothing is due", "[domain]") {
    RecurringEntry entry = RecurringEntry::create(
        kEntry, kBook, "Rent", rent_lines(),
        RecurrenceSchedule{Frequency::Monthly, d("2026-01-01"),
                           d("2026-02-28")});
    entry.mark_executed(d("2026-01-01"));
    entry.mark_executed(d("2026-02-01"));
    REQUIRE_FALSE(entry.next_due());
    REQUIRE(entry.due_dates_until(d("2026-12-31")).empty());
}

TEST_CASE("RecurringEntry: change_terms replaces all lines", "[domain]") {
    RecurringEntry entry = rent();
    entry.mark_executed(d("2026-01-01"));
    const std::vector<Posting> new_lines{
        {1, kRent, Money::parse("820"), "rent"},
        {2, kRent, Money::parse("30"), "operating costs"},
        {3, kBank, Money::parse("-850"), ""}};
    entry.change_terms("Rent 2026", new_lines,
                       RecurrenceSchedule{Frequency::Monthly, d("2026-01-01")});

    REQUIRE(entry.description() == "Rent 2026");
    REQUIRE(entry.lines() == new_lines);
    REQUIRE(entry.next_due() == d("2026-02-01"));  // no date is booked twice
    REQUIRE(entry.version() == 3);
}

TEST_CASE("RecurringEntry: change_terms with a later start", "[domain]") {
    RecurringEntry entry = rent();
    entry.change_terms("Rent", rent_lines("900"),
                       RecurrenceSchedule{Frequency::Monthly, d("2026-06-01")});
    REQUIRE(entry.next_due() == d("2026-06-01"));
    REQUIRE(entry.due_dates_until(d("2026-05-31")).empty());
}

TEST_CASE("RecurringEntry: change_terms with invalid lines changes nothing",
          "[domain]") {
    RecurringEntry entry = rent();
    REQUIRE_THROWS_AS(entry.change_terms("Rent",
                                         {{1, kRent, Money::parse("900"), ""},
                                          {2, kBank, Money::parse("-800"), ""}},
                                         RecurrenceSchedule{Frequency::Monthly,
                                                            d("2026-01-01")}),
                      UnbalancedEntry);
    REQUIRE(entry.lines() == rent_lines());
    REQUIRE(entry.version() == 1);
}

TEST_CASE("RecurringEntry: activate and deactivate", "[domain]") {
    RecurringEntry entry = rent();
    entry.activate();  // already active: no change
    REQUIRE(entry.version() == 1);
    entry.deactivate();
    REQUIRE_FALSE(entry.is_active());
    REQUIRE(entry.version() == 2);
    entry.deactivate();
    REQUIRE(entry.version() == 2);
    entry.activate();
    REQUIRE(entry.is_active());
    REQUIRE(entry.version() == 3);
}

TEST_CASE("RecurringEntry: remove sets the deleted flag once", "[domain]") {
    RecurringEntry entry = rent();
    entry.remove();
    REQUIRE(entry.is_deleted());
    REQUIRE(entry.version() == 2);
    entry.remove();
    REQUIRE(entry.is_deleted());
    REQUIRE(entry.version() == 2);
}

TEST_CASE("RecurringEntryRepository: is an interface that can be implemented",
          "[domain]") {
    STATIC_REQUIRE(std::is_abstract_v<RecurringEntryRepository>);
    STATIC_REQUIRE_FALSE(std::is_abstract_v<FakeRecurringEntryRepository>);
    FakeRecurringEntryRepository repository;
    REQUIRE(repository.list(kBook).empty());
}
