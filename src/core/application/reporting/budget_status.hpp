/**
 * @file    budget_status.hpp
 * @brief   Query: how much of each budget is spent in a month
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <vector>

#include "application/authorization.hpp"
#include "application/ports/reporting_queries.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/planning/budget.hpp"

namespace smartfi::application {

struct BudgetLine {
    domain::Budget budget;
    /// The month, or the whole year for a yearly budget.
    domain::DateRange range;
    domain::Money limit;
    /// Postings on the account and all accounts below it, in the range.
    domain::Money spent;
    /// limit - spent; negative when the budget is exceeded.
    domain::Money remaining;
    /// spent * 100 / limit, rounded toward 0, integer math only. Can be
    /// above 100 (exceeded) or below 0 (more refunds than spending).
    std::int64_t percent;
};

/// Integer percentage of part in whole, rounded toward 0 (whole > 0).
std::int64_t percent_of(domain::Money part, domain::Money whole);

/// Needs the role viewer. Every budget that is valid in the month (its
/// validity overlaps the month), sorted by limit, highest first.
class BudgetStatus {
  public:
    BudgetStatus(UnitOfWorkFactory& transactions, ReportingQueries& queries)
        : transactions_{transactions}, queries_{queries} {}

    std::vector<BudgetLine> execute(const UserContext& user,
                                    const domain::Uuid& book_id, int year,
                                    unsigned month);

  private:
    UnitOfWorkFactory& transactions_;
    ReportingQueries& queries_;
};

}  // namespace smartfi::application
