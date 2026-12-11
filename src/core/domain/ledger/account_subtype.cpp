/**
 * @file    account_subtype.cpp
 * @brief   What an account is used for: cash, bank, credit card, ... -
 *          Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/ledger/account_subtype.hpp"

#include <array>
#include <string>
#include <utility>

namespace smartfi::domain {

namespace {

constexpr std::array<std::pair<AccountSubtype, std::string_view>, 8> kNames{{
    {AccountSubtype::Cash, "cash"},
    {AccountSubtype::Bank, "bank"},
    {AccountSubtype::Savings, "savings"},
    {AccountSubtype::CreditCard, "credit_card"},
    {AccountSubtype::Receivable, "receivable"},
    {AccountSubtype::Payable, "payable"},
    {AccountSubtype::Tax, "tax"},
    {AccountSubtype::General, "general"},
}};

}  // namespace

bool is_allowed_for(AccountSubtype subtype, AccountType type) noexcept {
    switch (subtype) {
        case AccountSubtype::Cash:
        case AccountSubtype::Bank:
        case AccountSubtype::Savings:
        case AccountSubtype::Receivable:
            return type == AccountType::Asset;
        case AccountSubtype::CreditCard:
        case AccountSubtype::Payable:
            return type == AccountType::Liability;
        case AccountSubtype::Tax:
            return type == AccountType::Asset || type == AccountType::Liability;
        case AccountSubtype::General:
            return true;
    }
    return false;
}

bool is_payment_account(AccountSubtype subtype) noexcept {
    return subtype == AccountSubtype::Cash || subtype == AccountSubtype::Bank;
}

std::string_view to_string(AccountSubtype subtype) noexcept {
    for (const auto& [value, name] : kNames) {
        if (value == subtype) {
            return name;
        }
    }
    return "unknown";
}

AccountSubtype parse_account_subtype(std::string_view text) {
    for (const auto& [value, name] : kNames) {
        if (name == text) {
            return value;
        }
    }
    throw UnknownAccountSubtype{"unknown account subtype: \"" +
                                std::string{text} + "\""};
}

}  // namespace smartfi::domain
