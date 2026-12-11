/**
 * @file    get_cash_forecast_test.cpp
 * @brief   Tests for GetCashForecast
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/reporting/get_cash_forecast.hpp"

#include <catch2/catch_test_macros.hpp>
#include <optional>
#include <stdexcept>
#include <vector>

#include "application/errors.hpp"
#include "application/ledger/book_entry.hpp"
#include "application/ledger/open_account.hpp"
#include "application/planning/create_recurring_entry.hpp"
#include "application/planning/run_due_card_settlements.hpp"
#include "application/testing/test_book.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestBook;
using smartfi::domain::AccountSubtype;
using smartfi::domain::AccountType;
using smartfi::domain::Date;
using smartfi::domain::DayOfMonth;
using smartfi::domain::ForecastResult;
using smartfi::domain::Frequency;
using smartfi::domain::Money;
using smartfi::domain::UpcomingItem;
using smartfi::domain::UpcomingKind;

namespace {

/// The example from backend-architecture.md 7.4: today 22.12.2026, bank
/// 1,000, electricity 80 and rent 800 on the 26th, Visa (Stichtag 20,
/// Abbuchung 28) with 342.50 from 05.12.
struct ForecastTest : TestBook {
    GetCashForecast forecast{transactions, queries, clock};
    smartfi::domain::Uuid visa =
        OpenAccount{transactions, ids, clock}
            .execute(owner, {book_id, "Visa", AccountType::Liability,
                             AccountSubtype::CreditCard,
                             smartfi::domain::CreditCardTerms{
                                 DayOfMonth{20}, DayOfMonth{28},
                                 account_id("Bank"), Money::parse("3000")}})
            .account_id;

    ForecastTest() {
        clock.set(Date::parse("2026-12-22"));
        book("2026-12-01", "Opening", account_id("Bank"),
             account_id("Opening Balances"), "1000");
        book("2026-12-05", "Shopping", account_id("Leisure"), visa, "342.50");
        order("Electricity", "Utilities", "80");
        order("Rent", "Rent", "800");
    }

    void book(const char* date, const char* text, smartfi::domain::Uuid debit,
              smartfi::domain::Uuid credit, const char* amount) {
        BookEntry{transactions}.execute(
            owner, {book_id,
                    ids.next(),
                    Date::parse(date),
                    text,
                    {{1, debit, Money::parse(amount), ""},
                     {2, credit, -Money::parse(amount), ""}}});
    }

    void order(const char* text, const char* expense, const char* amount) {
        CreateRecurringEntry{transactions, ids}.execute(
            owner, {book_id,
                    text,
                    {{1, account_id(expense), Money::parse(amount), ""},
                     {2, account_id("Bank"), -Money::parse(amount), ""}},
                    {Frequency::Monthly, Date::parse("2026-12-26"),
                     std::nullopt, 1, DayOfMonth{26}}});
    }

    const smartfi::domain::AccountForecast& bank(const ForecastResult& r) {
        for (const auto& account : r.accounts) {
            if (account.account_id == account_id("Bank")) {
                return account;
            }
        }
        throw std::logic_error{"no bank"};
    }
};

}  // namespace

TEST_CASE("GetCashForecast: the example 1,000 euro becomes -222.50",
          "[application]") {
    ForecastTest t;
    const ForecastResult result =
        t.forecast.execute(t.owner, t.book_id, Date::parse("2026-12-28"));
    const auto& bank = t.bank(result);
    REQUIRE(bank.balance == Money::parse("1000"));
    REQUIRE(bank.upcoming ==
            std::vector<UpcomingItem>{
                {Date::parse("2026-12-26"), UpcomingKind::Recurring,
                 "Electricity", Money::parse("-80")},
                {Date::parse("2026-12-26"), UpcomingKind::Recurring, "Rent",
                 Money::parse("-800")},
                {Date::parse("2026-12-28"), UpcomingKind::CardSettlement,
                 "Visa", Money::parse("-342.50"), false}});
    REQUIRE(bank.available == Money::parse("-222.50"));
    REQUIRE(bank.negative);
    REQUIRE(result.total_available == Money::parse("-222.50"));
    REQUIRE(result.total_card_debt == Money::parse("342.50"));
    REQUIRE(result.credit_cards.size() == 1);
    REQUIRE(result.credit_cards[0].remaining_limit == Money::parse("2657.50"));
}

TEST_CASE("GetCashForecast: a booked settlement is not subtracted again",
          "[application]") {
    ForecastTest t;
    t.clock.set(Date::parse("2026-12-28"));
    RunDueCardSettlements{t.transactions, t.ids, t.clock}.execute();
    const ForecastResult result =
        t.forecast.execute(t.owner, t.book_id, Date::parse("2027-01-05"));
    for (const auto& item : t.bank(result).upcoming) {
        REQUIRE(item.kind != UpcomingKind::CardSettlement);
    }
    REQUIRE(t.bank(result).balance == Money::parse("657.50"));
    REQUIRE(result.total_card_debt == Money::parse("0"));
}

TEST_CASE("GetCashForecast: until defaults to 30 days and is checked",
          "[application]") {
    ForecastTest t;
    REQUIRE(t.forecast.execute(t.owner, t.book_id).until ==
            Date::parse("2027-01-21"));
    REQUIRE_THROWS_AS(
        t.forecast.execute(t.owner, t.book_id, Date::parse("2026-12-22")),
        smartfi::domain::InvalidForecastRange);
    REQUIRE_THROWS_AS(
        t.forecast.execute(t.owner, t.book_id, Date::parse("2026-12-01")),
        smartfi::domain::InvalidForecastRange);
    REQUIRE_NOTHROW(
        t.forecast.execute(t.owner, t.book_id, Date::parse("2027-12-23")));
    REQUIRE_THROWS_AS(
        t.forecast.execute(t.owner, t.book_id, Date::parse("2027-12-24")),
        smartfi::domain::InvalidForecastRange);
}

TEST_CASE("GetCashForecast: strangers are Forbidden", "[application]") {
    ForecastTest t;
    REQUIRE_THROWS_AS(t.forecast.execute(UserContext{t.ids.next()}, t.book_id),
                      Forbidden);
}
