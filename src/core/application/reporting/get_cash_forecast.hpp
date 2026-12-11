/**
 * @file    get_cash_forecast.hpp
 * @brief   Query: the "Verfügbar" forecast of a book
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <optional>

#include "application/authorization.hpp"
#include "application/ports/clock.hpp"
#include "application/ports/reporting_queries.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/planning/cash_forecast.hpp"

namespace smartfi::application {

/// Needs the role viewer. Collects the input for CashForecast::calculate:
/// the cash, bank and savings accounts, their postings and those of the
/// credit cards, the active recurring entries and the settled statements.
///
/// until defaults to today + 30 days. It must be after today and at most 366
/// days ahead (InvalidForecastRange).
class GetCashForecast {
  public:
    static constexpr int kDefaultDays = 30;

    GetCashForecast(UnitOfWorkFactory& transactions, ReportingQueries& queries,
                    const Clock& clock)
        : transactions_{transactions}, queries_{queries}, clock_{clock} {}

    domain::ForecastResult execute(
        const UserContext& user, const domain::Uuid& book_id,
        std::optional<domain::Date> until = std::nullopt);

  private:
    UnitOfWorkFactory& transactions_;
    ReportingQueries& queries_;
    const Clock& clock_;
};

}  // namespace smartfi::application
