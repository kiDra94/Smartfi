/**
 * @file    open_account.hpp
 * @brief   Use case: open an account, with an optional opening balance
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "application/authorization.hpp"
#include "application/ports/clock.hpp"
#include "application/ports/id_generator.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/ledger/account_subtype.hpp"
#include "domain/ledger/account_type.hpp"
#include "domain/ledger/credit_card_terms.hpp"
#include "domain/shared/date.hpp"
#include "domain/shared/money.hpp"

namespace smartfi::application {

struct OpenAccountCommand {
    domain::Uuid book_id;
    std::string name;
    domain::AccountType type;
    domain::AccountSubtype subtype;
    std::optional<domain::CreditCardTerms> card_terms = std::nullopt;
    std::optional<domain::Uuid> parent_id = std::nullopt;
    std::optional<std::string> number = std::nullopt;
    /// The starting balance as the user sees it: a bank with 1,000 € is
    /// +1000, a credit card that owes 200 € is +200.
    std::optional<domain::Money> opening_balance = std::nullopt;
    /// Date of the opening balance; today if empty.
    std::optional<domain::Date> opening_date = std::nullopt;
    /// The id from the client; a new one if empty.
    std::optional<domain::Uuid> id = std::nullopt;
};

struct OpenAccountResult {
    domain::Uuid account_id;
    /// Belegnummer of the opening balance entry, if one was booked.
    std::optional<std::int64_t> opening_entry_number;
};

/// Needs the role editor. Opens the account and, for an opening balance other
/// than 0, books it against Equity:Opening Balances (source OpeningBalance),
/// all in one commit.
///
/// Errors: Conflict (id or name taken), InvalidParentAccount,
/// InvalidCreditCardTerms (also for a settlement account that is no active
/// Asset of the book), the errors of Account::open and PostingPolicy (e.g.
/// PeriodLocked for an opening date in a locked period).
class OpenAccount {
  public:
    OpenAccount(UnitOfWorkFactory& transactions, IdGenerator& ids,
                const Clock& clock)
        : transactions_{transactions}, ids_{ids}, clock_{clock} {}

    OpenAccountResult execute(const UserContext& user,
                              const OpenAccountCommand& command);

  private:
    UnitOfWorkFactory& transactions_;
    IdGenerator& ids_;
    const Clock& clock_;
};

}  // namespace smartfi::application
