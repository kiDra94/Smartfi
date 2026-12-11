/**
 * @file    cash_forecast_test.cpp
 * @brief   Tests for CashForecast
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/planning/cash_forecast.hpp"

#include <catch2/catch_test_macros.hpp>
#include <string>
#include <utility>
#include <vector>

using namespace smartfi::domain;

namespace {

Uuid test_uuid(int n) {
    std::string text = "00000000-0000-7000-8000-000000000000";
    const std::string digits = std::to_string(n);
    text.replace(text.size() - digits.size(), digits.size(), digits);
    return Uuid::parse(text);
}

const Uuid kBook = test_uuid(1);
const Uuid kBank = test_uuid(10);
const Uuid kWallet = test_uuid(11);
const Uuid kSavings = test_uuid(12);
const Uuid kVisa = test_uuid(13);
const Uuid kRent = test_uuid(20);
const Uuid kPower = test_uuid(21);
const Uuid kSalary = test_uuid(22);

Date d(const std::string& text) {
    return Date::parse(text);
}
Money m(const char* text) {
    return Money::parse(text);
}

RecurringEntry monthly(int id, const char* description, const Uuid& expense,
                       const Uuid& from, const char* amount,
                       const char* start) {
    return RecurringEntry::create(
        test_uuid(id), kBook, description,
        {{1, expense, m(amount), ""}, {2, from, -m(amount), ""}},
        RecurrenceSchedule{Frequency::Monthly, d(start)});
}

ForecastInput bank_example() {
    ForecastInput input{d("2026-12-08"), d("2026-12-20"), {}, {}, {}};
    input.accounts = {{kBank, "Bank", AccountSubtype::Bank}};
    input.postings = {{kBank, d("2026-12-01"), m("1000"), "Opening"}};
    input.recurring_entries = {
        monthly(30, "Electricity", kPower, kBank, "80", "2026-01-12"),
        monthly(31, "Rent", kRent, kBank, "800", "2026-01-12")};
    return input;
}

AccountForecast account(const ForecastResult& result, const Uuid& id) {
    for (const AccountForecast& forecast : result.accounts) {
        if (forecast.account_id == id) {
            return forecast;
        }
    }
    FAIL("account not in the result");
    return result.accounts.front();
}

}  // namespace

TEST_CASE("CashForecast: rent and electricity in 4 days", "[domain]") {
    const ForecastResult result = CashForecast::calculate(bank_example());
    const AccountForecast bank = account(result, kBank);
    REQUIRE(bank.balance == m("1000"));
    REQUIRE(
        bank.upcoming ==
        std::vector<UpcomingItem>{
            {d("2026-12-12"), UpcomingKind::Recurring, "Electricity", m("-80")},
            {d("2026-12-12"), UpcomingKind::Recurring, "Rent", m("-800")}});
    REQUIRE(bank.available == m("120"));
    REQUIRE_FALSE(bank.negative);
    REQUIRE(result.total_available == m("120"));
    REQUIRE(result.until == d("2026-12-20"));
}

TEST_CASE("CashForecast: the balance only counts postings up to today",
          "[domain]") {
    ForecastInput input = bank_example();
    input.recurring_entries.clear();
    input.postings.push_back({kBank, d("2026-12-08"), m("-100"), "today"});
    input.postings.push_back({kBank, d("2026-12-09"), m("50"), "tomorrow"});
    const AccountForecast bank = account(CashForecast::calculate(input), kBank);
    REQUIRE(bank.balance == m("900"));
}

TEST_CASE("CashForecast: only outflows count, income is ignored", "[domain]") {
    ForecastInput input = bank_example();
    input.recurring_entries.push_back(RecurringEntry::create(
        test_uuid(32), kBook, "Salary",
        {{1, kBank, m("2500"), ""}, {2, kSalary, m("-2500"), ""}},
        RecurrenceSchedule{Frequency::Monthly, d("2026-01-15")}));
    input.postings.push_back({kBank, d("2026-12-10"), m("300"), "Refund"});
    const AccountForecast bank = account(CashForecast::calculate(input), kBank);
    REQUIRE(bank.upcoming.size() == 2);
    REQUIRE(bank.available == m("120"));
}

TEST_CASE("CashForecast: future-dated entries with an outflow count",
          "[domain]") {
    ForecastInput input = bank_example();
    input.recurring_entries.clear();
    input.postings.push_back({kBank, d("2026-12-15"), m("-45.50"), "Dentist"});
    input.postings.push_back({kBank, d("2026-12-21"), m("-99"), "After until"});
    const AccountForecast bank = account(CashForecast::calculate(input), kBank);
    REQUIRE(bank.upcoming ==
            std::vector<UpcomingItem>{{d("2026-12-15"), UpcomingKind::Entry,
                                       "Dentist", m("-45.50")}});
    REQUIRE(bank.available == m("954.50"));
}

TEST_CASE("CashForecast: a once entry in the range counts", "[domain]") {
    ForecastInput input = bank_example();
    input.recurring_entries = {RecurringEntry::create(
        test_uuid(33), kBook, "Car repair",
        {{1, kPower, m("450"), ""}, {2, kBank, m("-450"), ""}},
        RecurrenceSchedule{Frequency::Once, d("2026-12-18")})};
    const AccountForecast bank = account(CashForecast::calculate(input), kBank);
    REQUIRE(bank.upcoming.size() == 1);
    REQUIRE(bank.upcoming[0].description == "Car repair");
    REQUIRE(bank.available == m("550"));

    input.recurring_entries = {RecurringEntry::create(
        test_uuid(33), kBook, "Later",
        {{1, kPower, m("450"), ""}, {2, kBank, m("-450"), ""}},
        RecurrenceSchedule{Frequency::Once, d("2026-12-21")})};
    REQUIRE(account(CashForecast::calculate(input), kBank).upcoming.empty());
}

TEST_CASE("CashForecast: today itself is not in the range", "[domain]") {
    ForecastInput input = bank_example();
    input.recurring_entries = {
        monthly(30, "Due today", kPower, kBank, "80", "2026-01-08")};
    // due 08.12. (today: booked by the server already) and 08.01. (after until)
    REQUIRE(account(CashForecast::calculate(input), kBank).upcoming.empty());
}

TEST_CASE("CashForecast: inactive, deleted and executed entries", "[domain]") {
    ForecastInput input = bank_example();
    input.recurring_entries[0].deactivate();
    input.recurring_entries[1].remove();
    REQUIRE(account(CashForecast::calculate(input), kBank).upcoming.empty());

    input = bank_example();
    input.until = d("2027-01-31");
    input.recurring_entries[1].mark_executed(
        d("2026-12-12"));  // already booked
    const AccountForecast bank = account(CashForecast::calculate(input), kBank);
    // electricity 12.12. and 12.01., rent only 12.01.
    REQUIRE(bank.upcoming.size() == 3);
    REQUIRE(bank.available == m("40"));
}

TEST_CASE("CashForecast: upcoming is sorted by date", "[domain]") {
    ForecastInput input = bank_example();
    input.until = d("2027-01-31");
    input.postings.push_back({kBank, d("2026-12-24"), m("-60"), "Gifts"});
    input.postings.push_back({kBank, d("2026-12-10"), m("-5"), "Coffee"});
    const AccountForecast bank = account(CashForecast::calculate(input), kBank);
    REQUIRE(bank.upcoming.size() == 6);
    for (std::size_t i = 0; i + 1 < bank.upcoming.size(); ++i) {
        REQUIRE(bank.upcoming[i].date <= bank.upcoming[i + 1].date);
    }
    REQUIRE(bank.upcoming.front().description == "Coffee");
}

TEST_CASE("CashForecast: negative when available is below 0", "[domain]") {
    ForecastInput input = bank_example();
    input.postings[0].amount = m("500");
    const AccountForecast bank = account(CashForecast::calculate(input), kBank);
    REQUIRE(bank.available == m("-380"));
    REQUIRE(bank.negative);
}

TEST_CASE("CashForecast: the total only has cash and bank accounts",
          "[domain]") {
    ForecastInput input = bank_example();
    input.accounts.push_back({kWallet, "Wallet", AccountSubtype::Cash});
    input.accounts.push_back({kSavings, "Savings", AccountSubtype::Savings});
    input.accounts.push_back({kVisa, "Visa", AccountSubtype::CreditCard});
    input.postings.push_back({kWallet, d("2026-12-05"), m("40"), "ATM"});
    input.postings.push_back({kSavings, d("2026-12-01"), m("5000"), "Savings"});
    const ForecastResult result = CashForecast::calculate(input);

    REQUIRE(result.accounts.size() == 3);  // the card is not a cash account
    REQUIRE(account(result, kWallet).available == m("40"));
    REQUIRE(account(result, kSavings).available == m("5000"));
    REQUIRE(result.total_available == m("160"));  // 120 + 40, no savings
}

TEST_CASE("CashForecast: until must be within 0 to 366 days", "[domain]") {
    ForecastInput input = bank_example();
    input.until = d("2026-12-07");
    REQUIRE_THROWS_AS(CashForecast::calculate(input), InvalidForecastRange);
    input.until = d("2027-12-10");
    REQUIRE_THROWS_AS(CashForecast::calculate(input), InvalidForecastRange);
    input.until = d("2027-12-09");  // 366 days
    REQUIRE_NOTHROW(CashForecast::calculate(input));
    input.until = d("2026-12-08");  // today: nothing upcoming
    REQUIRE(CashForecast::calculate(input).total_available == m("1000"));
}

// ----------------------------------------------------------------- cards

namespace {

const Uuid kNetflix = test_uuid(23);
const Uuid kShopping = test_uuid(24);

ForecastCard visa(std::vector<Date> settled = {}) {
    return {kVisa, "Visa",
            CreditCardTerms{DayOfMonth{20}, DayOfMonth{28}, kBank, m("3000")},
            std::move(settled)};
}

/// today 08.12., until 15.02., card owed 59.99, Netflix 13.99 every 15th on
/// the card (backend-architecture.md 7.4).
ForecastInput netflix_example() {
    ForecastInput input{d("2026-12-08"), d("2027-02-15"), {}, {}, {}};
    input.accounts = {{kBank, "Bank", AccountSubtype::Bank}};
    input.postings = {{kBank, d("2026-12-01"), m("1000"), "Opening"},
                      {kVisa, d("2026-11-25"), m("-59.99"), "Amazon"}};
    input.recurring_entries = {
        monthly(40, "Netflix", kNetflix, kVisa, "13.99", "2026-01-15")};
    input.cards = {visa()};
    return input;
}

CardForecast card(const ForecastResult& result) {
    REQUIRE(result.credit_cards.size() == 1);
    return result.credit_cards.front();
}

}  // namespace

TEST_CASE("CashForecast: the Netflix example has exactly two settlements",
          "[domain]") {
    const ForecastResult result = CashForecast::calculate(netflix_example());
    const AccountForecast bank = account(result, kBank);
    REQUIRE(bank.upcoming == std::vector<UpcomingItem>{
                                 {d("2026-12-28"), UpcomingKind::CardSettlement,
                                  "Visa", m("-73.98"), true},
                                 {d("2027-01-28"), UpcomingKind::CardSettlement,
                                  "Visa", m("-13.99"), true}});
    REQUIRE(bank.available == m("912.03"));
}

TEST_CASE("CashForecast: a passed Stichtag gives the exact amount",
          "[domain]") {
    ForecastInput input = netflix_example();
    input.today = d("2026-12-22");
    input.until = d("2026-12-31");
    input.postings.push_back({kVisa, d("2026-12-15"), m("-13.99"), "Netflix"});
    input.recurring_entries[0].mark_executed(d("2026-12-15"));
    const AccountForecast bank = account(CashForecast::calculate(input), kBank);
    REQUIRE(bank.upcoming == std::vector<UpcomingItem>{
                                 {d("2026-12-28"), UpcomingKind::CardSettlement,
                                  "Visa", m("-73.98"), false}});
}

TEST_CASE("CashForecast: a booked settlement is not subtracted again",
          "[domain]") {
    ForecastInput input = netflix_example();
    input.today = d("2026-12-22");
    input.until = d("2026-12-31");
    input.cards = {visa({d("2026-12-20")})};
    REQUIRE(account(CashForecast::calculate(input), kBank).upcoming.empty());
}

TEST_CASE("CashForecast: a future Stichtag is an estimate", "[domain]") {
    ForecastInput input = netflix_example();
    input.until = d("2026-12-31");
    const AccountForecast bank = account(CashForecast::calculate(input), kBank);
    REQUIRE(bank.upcoming.size() == 1);
    REQUIRE(bank.upcoming[0].estimated);
    REQUIRE(bank.upcoming[0].amount == m("-73.98"));
}

TEST_CASE("CashForecast: purchases after the last Stichtag are only owed",
          "[domain]") {
    ForecastInput input = netflix_example();
    input.until = d("2026-12-31");
    // booked with a future date, after the Stichtag 20.12.
    input.postings.push_back({kVisa, d("2026-12-23"), m("-200"), "Shopping"});
    const ForecastResult result = CashForecast::calculate(input);
    REQUIRE(account(result, kBank).upcoming[0].amount == m("-73.98"));
    REQUIRE(card(result).owed == m("259.99"));
    REQUIRE(result.total_card_debt == m("259.99"));
}

TEST_CASE("CashForecast: owed, remaining limit and next payment", "[domain]") {
    ForecastInput input = netflix_example();
    input.until = d("2026-12-15");  // before the first payment
    const ForecastResult result = CashForecast::calculate(input);
    const CardForecast visa_card = card(result);
    REQUIRE(visa_card.account_id == kVisa);
    REQUIRE(visa_card.name == "Visa");
    REQUIRE(visa_card.owed == m("59.99"));
    REQUIRE(visa_card.remaining_limit == m("2940.01"));
    REQUIRE(visa_card.next_payment ==
            NextPayment{d("2026-12-28"), m("73.98"), true});
    REQUIRE(result.total_card_debt == m("59.99"));
    // the payment is after until, so nothing is subtracted
    REQUIRE(account(result, kBank).upcoming.empty());
}

TEST_CASE("CashForecast: a card with 0 owed creates no item", "[domain]") {
    ForecastInput input = netflix_example();
    input.postings.pop_back();        // no debt
    input.recurring_entries.clear();  // no charges
    const ForecastResult result = CashForecast::calculate(input);
    REQUIRE(account(result, kBank).upcoming.empty());
    REQUIRE(card(result).owed == m("0"));
    REQUIRE_FALSE(card(result).next_payment);
    REQUIRE(result.total_card_debt == m("0"));
}

TEST_CASE("CashForecast: the example 1000 euro becomes -222.50", "[domain]") {
    // today 22.12.: electricity and rent in 4 days, Visa Stichtag 20.12. passed
    ForecastInput input{d("2026-12-22"), d("2026-12-28"), {}, {}, {}};
    input.accounts = {{kBank, "Bank", AccountSubtype::Bank}};
    input.postings = {{kBank, d("2026-12-01"), m("1000"), "Opening"},
                      {kVisa, d("2026-12-05"), m("-342.50"), "Shopping"}};
    input.recurring_entries = {
        monthly(30, "Electricity", kPower, kBank, "80", "2026-01-26"),
        monthly(31, "Rent", kRent, kBank, "800", "2026-01-26")};
    input.cards = {visa()};

    const ForecastResult result = CashForecast::calculate(input);
    const AccountForecast bank = account(result, kBank);
    REQUIRE(
        bank.upcoming ==
        std::vector<UpcomingItem>{
            {d("2026-12-26"), UpcomingKind::Recurring, "Electricity", m("-80")},
            {d("2026-12-26"), UpcomingKind::Recurring, "Rent", m("-800")},
            {d("2026-12-28"), UpcomingKind::CardSettlement, "Visa",
             m("-342.50"), false}});
    REQUIRE(bank.available == m("-222.50"));
    REQUIRE(bank.negative);
    REQUIRE(result.total_available == m("-222.50"));
    REQUIRE(result.total_card_debt == m("342.50"));
    REQUIRE(card(result).remaining_limit == m("2657.50"));
}

TEST_CASE("CashForecast: Stichtag 28 and Abbuchung 5 in the next month",
          "[domain]") {
    ForecastInput input{d("2026-12-30"), d("2027-01-10"), {}, {}, {}};
    input.accounts = {{kBank, "Bank", AccountSubtype::Bank}};
    input.postings = {{kBank, d("2026-12-01"), m("500"), "Opening"},
                      {kVisa, d("2026-12-27"), m("-40"), "Shop"},
                      {kVisa, d("2026-12-29"), m("-5"), "Coffee"}};
    input.cards = {
        {kVisa,
         "Visa",
         CreditCardTerms{DayOfMonth{28}, DayOfMonth{5}, kBank, m("1000")},
         {}}};
    const ForecastResult result = CashForecast::calculate(input);
    REQUIRE(account(result, kBank).upcoming ==
            std::vector<UpcomingItem>{{d("2027-01-05"),
                                       UpcomingKind::CardSettlement, "Visa",
                                       m("-40"), false}});
    REQUIRE(card(result).owed == m("45"));
}

TEST_CASE("CashForecast: a settlement goes to the card's settlement account",
          "[domain]") {
    ForecastInput input = netflix_example();
    input.accounts.push_back({kWallet, "Wallet", AccountSubtype::Cash});
    input.postings.push_back({kWallet, d("2026-12-01"), m("50"), "ATM"});
    const ForecastResult result = CashForecast::calculate(input);
    REQUIRE(account(result, kWallet).upcoming.empty());
    REQUIRE(account(result, kBank).upcoming.size() == 2);
}
