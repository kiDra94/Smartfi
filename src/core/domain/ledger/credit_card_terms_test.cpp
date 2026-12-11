/**
 * @file    credit_card_terms_test.cpp
 * @brief   Tests for CreditCardTerms
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/ledger/credit_card_terms.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <string>

using smartfi::domain::CreditCardTerms;
using smartfi::domain::Date;
using smartfi::domain::DayOfMonth;
using smartfi::domain::DomainError;
using smartfi::domain::InvalidCreditCardTerms;
using smartfi::domain::Money;
using smartfi::domain::Uuid;

namespace {

const Uuid kBank = Uuid::parse("00000000-0000-7000-8000-000000000001");

CreditCardTerms terms(int statement_day, int payment_day) {
    return CreditCardTerms{DayOfMonth{statement_day}, DayOfMonth{payment_day},
                           kBank, Money::parse("2000")};
}

Date d(const std::string& text) {
    return Date::parse(text);
}

}  // namespace

TEST_CASE("CreditCardTerms: keeps its values", "[domain]") {
    const CreditCardTerms t{DayOfMonth{20}, DayOfMonth{28}, kBank,
                            Money::parse("1500.00")};
    REQUIRE(t.statement_day() == DayOfMonth{20});
    REQUIRE(t.payment_day() == DayOfMonth{28});
    REQUIRE(t.settlement_account() == kBank);
    REQUIRE(t.limit() == Money::parse("1500"));
}

TEST_CASE("CreditCardTerms: a limit of 0 or below throws", "[domain]") {
    const std::string limit = GENERATE("0", "-0.01", "-500");
    CAPTURE(limit);
    REQUIRE_THROWS_AS((CreditCardTerms{DayOfMonth{20}, DayOfMonth{28}, kBank,
                                       Money::parse(limit)}),
                      InvalidCreditCardTerms);
    REQUIRE_THROWS_AS((CreditCardTerms{DayOfMonth{20}, DayOfMonth{28}, kBank,
                                       Money::parse(limit)}),
                      DomainError);
}

TEST_CASE("CreditCardTerms: a limit of 1 cent is fine", "[domain]") {
    REQUIRE(CreditCardTerms{DayOfMonth{1}, DayOfMonth{2}, kBank,
                            Money::from_cents(1)}
                .limit()
                .cents() == 1);
}

TEST_CASE("CreditCardTerms: statement_date_on_or_before", "[domain]") {
    const auto [statement_day, date, expected] =
        GENERATE(table<int, std::string, std::string>({
            {20, "2026-12-25", "2026-12-20"},
            {20, "2026-12-20", "2026-12-20"},  // on the Stichtag itself
            {20, "2026-12-19", "2026-11-20"},
            {20, "2027-01-05", "2026-12-20"},  // across the year end
            {31, "2026-02-28", "2026-02-28"},  // 31st in February
            {31, "2026-03-15", "2026-02-28"},
            {31, "2028-03-01", "2028-02-29"},
            {31, "2026-05-31", "2026-05-31"},
            {30, "2026-03-01", "2026-02-28"},
            {1, "2026-01-01", "2026-01-01"},
            {15, "2026-01-10", "2025-12-15"},
        }));
    CAPTURE(statement_day, date);
    REQUIRE(terms(statement_day, 28).statement_date_on_or_before(d(date)) ==
            d(expected));
}

TEST_CASE("CreditCardTerms: payment_date_for", "[domain]") {
    const auto [statement_day, payment_day, statement, expected] =
        GENERATE(table<int, int, std::string, std::string>({
            {20, 28, "2026-12-20", "2026-12-28"},
            {28, 5, "2026-12-28", "2027-01-05"},   // next month, next year
            {15, 15, "2026-12-15", "2027-01-15"},  // same day: next month
            {15, 15, "2026-01-15", "2026-02-15"},
            {31, 30, "2026-02-28", "2026-03-30"},  // clamped Stichtag
            {31, 31, "2026-01-31", "2026-02-28"},  // clamped Abbuchung
            {25, 31, "2026-02-25", "2026-02-28"},
            {31, 3, "2026-04-30", "2026-05-03"},
        }));
    CAPTURE(statement_day, payment_day, statement);
    REQUIRE(terms(statement_day, payment_day).payment_date_for(d(statement)) ==
            d(expected));
}

TEST_CASE("CreditCardTerms: the payment is always after the statement",
          "[domain]") {
    const int statement_day = GENERATE(1, 5, 15, 28, 29, 30, 31);
    const int payment_day = GENERATE(1, 5, 15, 28, 29, 30, 31);
    const CreditCardTerms t = terms(statement_day, payment_day);
    for (Date date = d("2026-01-01"); date <= d("2028-12-31");
         date = date.add_days(1)) {
        const Date statement = t.statement_date_on_or_before(date);
        const Date payment = t.payment_date_for(statement);
        REQUIRE(statement <= date);
        REQUIRE(payment > statement);
        REQUIRE(statement.days_until(payment) <= 31);
    }
}

TEST_CASE("CreditCardTerms: equality", "[domain]") {
    REQUIRE(terms(20, 28) == terms(20, 28));
    REQUIRE_FALSE(terms(20, 28) == terms(21, 28));
}

TEST_CASE("CreditCardTerms: statement_date_after keeps the day", "[domain]") {
    using smartfi::domain::Date;
    const smartfi::domain::CreditCardTerms terms{
        smartfi::domain::DayOfMonth{31}, smartfi::domain::DayOfMonth{10},
        smartfi::domain::Uuid::parse("00000000-0000-7000-8000-000000000001"),
        smartfi::domain::Money::parse("1000")};
    REQUIRE(terms.statement_date_after(Date::parse("2027-01-31")) ==
            Date::parse("2027-02-28"));
    REQUIRE(terms.statement_date_after(Date::parse("2027-02-28")) ==
            Date::parse("2027-03-31"));
    REQUIRE(terms.statement_date_after(Date::parse("2027-01-31"), -1) ==
            Date::parse("2026-12-31"));
    REQUIRE(terms.statement_date_after(Date::parse("2026-12-31"), 2) ==
            Date::parse("2027-02-28"));
}
