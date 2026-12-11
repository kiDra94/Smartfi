/**
 * @file    account_type.hpp
 * @brief   The five kinds of accounts in double-entry bookkeeping
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string_view>

#include "domain/shared/domain_error.hpp"

namespace smartfi::domain {

/// The text is not one of "asset", "liability", "equity", "income",
/// "expense".
class UnknownAccountType : public DomainError {
  public:
    using DomainError::DomainError;
};

/// Kontenart. It never changes after an account is opened.
enum class AccountType { Asset, Liability, Equity, Income, Expense };

/// +1 for Asset and Expense, -1 for Liability, Equity and Income. The raw
/// balance (debit positive) is multiplied with it for display, so a salary
/// shows as +2500 and an open credit card bill as 342.50 owed.
int display_sign(AccountType type) noexcept;

/// The spelling used in the database and the API, e.g. "asset".
std::string_view to_string(AccountType type) noexcept;

/// Reads the database spelling. Unknown text throws UnknownAccountType.
AccountType parse_account_type(std::string_view text);

}  // namespace smartfi::domain
