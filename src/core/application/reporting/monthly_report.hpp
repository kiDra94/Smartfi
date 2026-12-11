/**
 * @file    monthly_report.hpp
 * @brief   Query: income, expense and asset changes of one month
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string>
#include <vector>

#include "application/authorization.hpp"
#include "application/ports/reporting_queries.hpp"
#include "application/ports/unit_of_work.hpp"

namespace smartfi::application {

struct ReportLine {
    domain::Uuid account_id;
    std::string name;
    /// With the display sign: income, expense and a growing asset are
    /// positive.
    domain::Money amount;

    bool operator==(const ReportLine&) const = default;
};

struct MonthlyReportResult {
    int year;
    unsigned month;
    /// One line per account with postings in the month, sorted by name.
    std::vector<ReportLine> income;
    std::vector<ReportLine> expense;
    std::vector<ReportLine> asset_changes;
    domain::Money total_income;
    domain::Money total_expense;
    /// total_income - total_expense.
    domain::Money net;
};

/// Needs the role viewer. A month that does not exist throws InvalidDate.
class MonthlyReport {
  public:
    MonthlyReport(UnitOfWorkFactory& transactions, ReportingQueries& queries)
        : transactions_{transactions}, queries_{queries} {}

    MonthlyReportResult execute(const UserContext& user,
                                const domain::Uuid& book_id, int year,
                                unsigned month);

  private:
    UnitOfWorkFactory& transactions_;
    ReportingQueries& queries_;
};

}  // namespace smartfi::application
