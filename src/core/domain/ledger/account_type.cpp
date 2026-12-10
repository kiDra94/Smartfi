/**
 * @file    account_type.cpp
 * @brief   The five kinds of accounts in double-entry bookkeeping -
 *          Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/ledger/account_type.hpp"

#include <array>
#include <string>
#include <utility>

namespace smartfi::domain {

namespace {

constexpr std::array<std::pair<AccountType, std::string_view>, 5> kNames{{
    {AccountType::Asset, "asset"},
    {AccountType::Liability, "liability"},
    {AccountType::Equity, "equity"},
    {AccountType::Income, "income"},
    {AccountType::Expense, "expense"},
}};

}  // namespace

int display_sign(AccountType type) noexcept {
    return type == AccountType::Asset || type == AccountType::Expense ? 1 : -1;
}

std::string_view to_string(AccountType type) noexcept {
    for (const auto& [value, name] : kNames) {
        if (value == type) {
            return name;
        }
    }
    return "unknown";
}

AccountType parse_account_type(std::string_view text) {
    for (const auto& [value, name] : kNames) {
        if (name == text) {
            return value;
        }
    }
    throw UnknownAccountType{"unknown account type: \"" + std::string{text} +
                             "\""};
}

}  // namespace smartfi::domain
