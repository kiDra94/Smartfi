/**
 * @file    get_account_balances.hpp
 * @brief   Query: every account of a book with its balance
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <optional>
#include <vector>

#include "application/authorization.hpp"
#include "application/ports/clock.hpp"
#include "application/ports/reporting_queries.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/ledger/account.hpp"

namespace smartfi::application {

struct AccountBalance {
    domain::Account account;
    /// With the display sign: a bank with money, a salary and a card debt
    /// ("owed") are all positive.
    domain::Money balance;
};

/// Needs the role viewer. All accounts of the book, archived ones included,
/// with the balance of the postings up to and including as_of (default
/// today); later postings are ignored.
class GetAccountBalances {
  public:
    GetAccountBalances(UnitOfWorkFactory& transactions,
                       ReportingQueries& queries, const Clock& clock)
        : transactions_{transactions}, queries_{queries}, clock_{clock} {}

    std::vector<AccountBalance> execute(
        const UserContext& user, const domain::Uuid& book_id,
        std::optional<domain::Date> as_of = std::nullopt);

  private:
    UnitOfWorkFactory& transactions_;
    ReportingQueries& queries_;
    const Clock& clock_;
};

}  // namespace smartfi::application
