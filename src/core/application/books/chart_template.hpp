/**
 * @file    chart_template.hpp
 * @brief   The accounts a new book starts with
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string_view>
#include <vector>

#include "domain/identity/book.hpp"
#include "domain/ledger/account_subtype.hpp"
#include "domain/ledger/account_type.hpp"

namespace smartfi::application {

/// The equity account opening balances are booked against
/// ("Equity:Opening Balances").
inline constexpr std::string_view kOpeningBalancesName = "Opening Balances";

struct TemplateAccount {
    std::string_view name;
    domain::AccountType type;
    domain::AccountSubtype subtype;
};

/// The default chart of accounts for a new book. Personal: Bank, Wallet,
/// Opening Balances, common income and expense accounts. Business: only
/// Bank and Opening Balances until the business features come.
std::vector<TemplateAccount> chart_template(domain::BookKind kind);

}  // namespace smartfi::application
