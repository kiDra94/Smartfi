/**
 * @file    card_statement_test.cpp
 * @brief   Tests for CardStatement
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/planning/card_statement.hpp"

#include <catch2/catch_test_macros.hpp>
#include <string>
#include <vector>

using smartfi::domain::CardPosting;
using smartfi::domain::CardStatement;
using smartfi::domain::CreditCardTerms;
using smartfi::domain::Date;
using smartfi::domain::DayOfMonth;
using smartfi::domain::Money;
using smartfi::domain::Statement;
using smartfi::domain::Uuid;

namespace {

Date d(const std::string& text) {
    return Date::parse(text);
}
Money m(const char* text) {
    return Money::parse(text);
}

const CreditCardTerms kVisa{DayOfMonth{20}, DayOfMonth{28},
                            Uuid::parse("00000000-0000-7000-8000-000000000001"),
                            Money::parse("3000")};

/// "Credit card month" from database-schema.md, without the settlement.
const std::vector<CardPosting> kDecember{
    {d("2026-12-05"), m("-49.99")},  // Amazon
    {d("2026-12-18"), m("-62.00")},  // Restaurant
    {d("2026-12-22"), m("-10.99")},  // Spotify, after the Stichtag
};

}  // namespace

TEST_CASE("CardStatement: the credit card month example is 111.99",
          "[domain]") {
    REQUIRE(CardStatement::amount_due(kDecember, d("2026-12-20")) ==
            m("111.99"));
    REQUIRE(CardStatement::latest(kVisa, kDecember, d("2026-12-25")) ==
            Statement{d("2026-12-20"), d("2026-12-28"), m("111.99")});
}

TEST_CASE("CardStatement: postings after the Stichtag are ignored",
          "[domain]") {
    REQUIRE(CardStatement::amount_due(kDecember, d("2026-12-21")) ==
            m("111.99"));
    REQUIRE(CardStatement::amount_due(kDecember, d("2026-12-22")) ==
            m("122.98"));
    REQUIRE(CardStatement::amount_due(kDecember, d("2026-12-04")) == m("0"));
}

TEST_CASE("CardStatement: a posting on the Stichtag counts", "[domain]") {
    const std::vector<CardPosting> postings{{d("2026-12-20"), m("-15.00")}};
    REQUIRE(CardStatement::amount_due(postings, d("2026-12-20")) == m("15"));
}

TEST_CASE("CardStatement: the settlement of the last statement is deducted",
          "[domain]") {
    std::vector<CardPosting> postings = kDecember;
    postings.push_back({d("2026-12-28"), m("111.99")});  // card settlement
    postings.push_back({d("2027-01-15"), m("-13.99")});  // Netflix
    REQUIRE(CardStatement::amount_due(postings, d("2027-01-20")) ==
            m("24.98"));  // Spotify + Netflix
    REQUIRE(CardStatement::owed_at_end_of(postings, d("2026-12-28")) ==
            m("10.99"));
}

TEST_CASE("CardStatement: a card at 0 or overpaid owes nothing", "[domain]") {
    REQUIRE(CardStatement::amount_due({}, d("2026-12-20")) == m("0"));
    const std::vector<CardPosting> at_zero{{d("2026-12-01"), m("-20")},
                                           {d("2026-12-10"), m("20")}};
    REQUIRE(CardStatement::amount_due(at_zero, d("2026-12-20")) == m("0"));
    const std::vector<CardPosting> overpaid{{d("2026-12-01"), m("-20")},
                                            {d("2026-12-10"), m("50")}};
    REQUIRE(CardStatement::amount_due(overpaid, d("2026-12-20")) == m("0"));
    REQUIRE(CardStatement::owed_at_end_of(overpaid, d("2026-12-20")) ==
            m("-30"));
}

TEST_CASE("CardStatement: latest across the month end", "[domain]") {
    const CreditCardTerms terms{
        DayOfMonth{28}, DayOfMonth{5},
        Uuid::parse("00000000-0000-7000-8000-000000000001"),
        Money::parse("3000")};
    const std::vector<CardPosting> postings{{d("2026-12-27"), m("-40")},
                                            {d("2026-12-29"), m("-5")}};
    REQUIRE(CardStatement::latest(terms, postings, d("2027-01-03")) ==
            Statement{d("2026-12-28"), d("2027-01-05"), m("40")});
}
