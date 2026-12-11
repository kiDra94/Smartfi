/**
 * @file    account_subtype_test.cpp
 * @brief   Tests for AccountSubtype
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/ledger/account_subtype.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <string>

using smartfi::domain::AccountSubtype;
using smartfi::domain::AccountType;
using smartfi::domain::DomainError;
using smartfi::domain::UnknownAccountSubtype;

namespace {

using S = AccountSubtype;
using T = AccountType;

}  // namespace

TEST_CASE("AccountSubtype: allowed pairs", "[domain]") {
    const auto [subtype, type] = GENERATE(table<S, T>({
        {S::Cash, T::Asset},
        {S::Bank, T::Asset},
        {S::Savings, T::Asset},
        {S::Receivable, T::Asset},
        {S::CreditCard, T::Liability},
        {S::Payable, T::Liability},
        {S::Tax, T::Asset},
        {S::Tax, T::Liability},
        {S::General, T::Asset},
        {S::General, T::Liability},
        {S::General, T::Equity},
        {S::General, T::Income},
        {S::General, T::Expense},
    }));
    CAPTURE(to_string(subtype), to_string(type));
    REQUIRE(is_allowed_for(subtype, type));
}

TEST_CASE("AccountSubtype: forbidden pairs", "[domain]") {
    const auto [subtype, type] = GENERATE(table<S, T>({
        {S::Cash, T::Liability},
        {S::Cash, T::Expense},
        {S::Bank, T::Liability},
        {S::Bank, T::Income},
        {S::Savings, T::Equity},
        {S::Savings, T::Liability},
        {S::Receivable, T::Liability},
        {S::Receivable, T::Income},
        {S::CreditCard, T::Asset},
        {S::CreditCard, T::Expense},
        {S::Payable, T::Asset},
        {S::Payable, T::Expense},
        {S::Tax, T::Equity},
        {S::Tax, T::Income},
        {S::Tax, T::Expense},
    }));
    CAPTURE(to_string(subtype), to_string(type));
    REQUIRE_FALSE(is_allowed_for(subtype, type));
}

TEST_CASE("AccountSubtype: only Cash and Bank are payment accounts",
          "[domain]") {
    REQUIRE(is_payment_account(S::Cash));
    REQUIRE(is_payment_account(S::Bank));
    const S other = GENERATE(S::Savings, S::CreditCard, S::Receivable,
                             S::Payable, S::Tax, S::General);
    CAPTURE(to_string(other));
    REQUIRE_FALSE(is_payment_account(other));
}

TEST_CASE("AccountSubtype: to_string uses the database spelling", "[domain]") {
    REQUIRE(to_string(S::Cash) == "cash");
    REQUIRE(to_string(S::Bank) == "bank");
    REQUIRE(to_string(S::Savings) == "savings");
    REQUIRE(to_string(S::CreditCard) == "credit_card");
    REQUIRE(to_string(S::Receivable) == "receivable");
    REQUIRE(to_string(S::Payable) == "payable");
    REQUIRE(to_string(S::Tax) == "tax");
    REQUIRE(to_string(S::General) == "general");
}

TEST_CASE("AccountSubtype: parse and to_string round trip", "[domain]") {
    const S subtype = GENERATE(S::Cash, S::Bank, S::Savings, S::CreditCard,
                               S::Receivable, S::Payable, S::Tax, S::General);
    REQUIRE(smartfi::domain::parse_account_subtype(to_string(subtype)) ==
            subtype);
}

TEST_CASE("AccountSubtype: parse rejects unknown text", "[domain]") {
    const std::string text = GENERATE("", "creditcard", "credit-card",
                                      "Credit_Card", "asset", "bank ", "Cash");
    CAPTURE(text);
    REQUIRE_THROWS_AS(smartfi::domain::parse_account_subtype(text),
                      UnknownAccountSubtype);
    REQUIRE_THROWS_AS(smartfi::domain::parse_account_subtype(text),
                      DomainError);
}
