/**
 * @file    account_subtype.hpp
 * @brief   What an account is used for: cash, bank, credit card, ...
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string_view>

#include "domain/ledger/account_type.hpp"
#include "domain/shared/domain_error.hpp"

namespace smartfi::domain {

/// The text is not one of the subtypes in the database spelling.
class UnknownAccountSubtype : public DomainError {
  public:
    using DomainError::DomainError;
};

/// Kontounterart. Controls the UI and the cash forecast.
enum class AccountSubtype {
    Cash,
    Bank,
    Savings,
    CreditCard,
    Receivable,
    Payable,
    Tax,
    General,
};

/// Whether the subtype fits the type (database-schema.md):
/// Cash, Bank, Savings, Receivable -> Asset; CreditCard, Payable ->
/// Liability; Tax -> Asset or Liability; General -> every type.
bool is_allowed_for(AccountSubtype subtype, AccountType type) noexcept;

/// Cash and Bank: the money you can pay with, counted in "Verfügbar".
bool is_payment_account(AccountSubtype subtype) noexcept;

/// The spelling used in the database and the API, e.g. "credit_card".
std::string_view to_string(AccountSubtype subtype) noexcept;

/// Reads the database spelling. Unknown text throws UnknownAccountSubtype.
AccountSubtype parse_account_subtype(std::string_view text);

}  // namespace smartfi::domain
