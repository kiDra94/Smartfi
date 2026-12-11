/**
 * @file    account_type_test.cpp
 * @brief   Tests for AccountType
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/ledger/account_type.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <string>

using smartfi::domain::AccountType;
using smartfi::domain::DomainError;
using smartfi::domain::UnknownAccountType;

TEST_CASE("AccountType: display_sign", "[domain]") {
    REQUIRE(display_sign(AccountType::Asset) == 1);
    REQUIRE(display_sign(AccountType::Expense) == 1);
    REQUIRE(display_sign(AccountType::Liability) == -1);
    REQUIRE(display_sign(AccountType::Equity) == -1);
    REQUIRE(display_sign(AccountType::Income) == -1);
}

TEST_CASE("AccountType: to_string uses the database spelling", "[domain]") {
    REQUIRE(to_string(AccountType::Asset) == "asset");
    REQUIRE(to_string(AccountType::Liability) == "liability");
    REQUIRE(to_string(AccountType::Equity) == "equity");
    REQUIRE(to_string(AccountType::Income) == "income");
    REQUIRE(to_string(AccountType::Expense) == "expense");
}

TEST_CASE("AccountType: parse and to_string round trip", "[domain]") {
    const AccountType type = GENERATE(
        AccountType::Asset, AccountType::Liability, AccountType::Equity,
        AccountType::Income, AccountType::Expense);
    REQUIRE(smartfi::domain::parse_account_type(to_string(type)) == type);
}

TEST_CASE("AccountType: parse rejects unknown text", "[domain]") {
    const std::string text =
        GENERATE("", "Asset", "ASSET", " asset", "assets", "credit_card");
    CAPTURE(text);
    REQUIRE_THROWS_AS(smartfi::domain::parse_account_type(text),
                      UnknownAccountType);
    REQUIRE_THROWS_AS(smartfi::domain::parse_account_type(text), DomainError);
}
