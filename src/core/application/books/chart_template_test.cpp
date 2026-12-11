/**
 * @file    chart_template_test.cpp
 * @brief   Tests for the default chart of accounts
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/books/chart_template.hpp"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <set>
#include <string_view>

#include "domain/shared/account_name.hpp"

using smartfi::application::chart_template;
using smartfi::application::kOpeningBalancesName;
using smartfi::application::TemplateAccount;
using smartfi::domain::AccountSubtype;
using smartfi::domain::AccountType;
using smartfi::domain::BookKind;

TEST_CASE("chart_template: personal has the accounts from the docs",
          "[application]") {
    const auto accounts = chart_template(BookKind::Personal);
    const auto has = [&](std::string_view name, AccountType type,
                         AccountSubtype subtype) {
        return std::any_of(
            accounts.begin(), accounts.end(), [&](const TemplateAccount& a) {
                return a.name == name && a.type == type && a.subtype == subtype;
            });
    };
    REQUIRE(has("Bank", AccountType::Asset, AccountSubtype::Bank));
    REQUIRE(has("Wallet", AccountType::Asset, AccountSubtype::Cash));
    REQUIRE(has(kOpeningBalancesName, AccountType::Equity,
                AccountSubtype::General));
    REQUIRE(has("Salary", AccountType::Income, AccountSubtype::General));
    REQUIRE(has("Groceries", AccountType::Expense, AccountSubtype::General));
}

TEST_CASE("chart_template: valid, unique names and allowed subtypes",
          "[application]") {
    const BookKind kind = GENERATE(BookKind::Personal, BookKind::Business);
    std::set<std::string_view> names;
    for (const TemplateAccount& account : chart_template(kind)) {
        REQUIRE_NOTHROW(smartfi::domain::AccountName{account.name});
        REQUIRE(is_allowed_for(account.subtype, account.type));
        REQUIRE(names.insert(account.name).second);
    }
    REQUIRE(names.contains(kOpeningBalancesName));
}
