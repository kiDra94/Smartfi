/**
 * @file    in_memory_reporting_queries.hpp
 * @brief   ReportingQueries for tests, on the in-memory database
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include "application/ports/reporting_queries.hpp"
#include "application/testing/in_memory_unit_of_work.hpp"

namespace smartfi::application::testing {

/// Reads the committed state of the database, like the SQL queries on the
/// server.
class InMemoryReportingQueries : public ReportingQueries {
  public:
    explicit InMemoryReportingQueries(const InMemoryDatabase& database)
        : database_{database} {}

    std::vector<AccountSum> sums(const domain::Uuid& book_id,
                                 std::optional<domain::Date> from,
                                 domain::Date to) override;

    EntryPage list_entries(const domain::Uuid& book_id,
                           const EntryFilter& filter) override;

    std::vector<PostingRow> postings_of(
        const domain::Uuid& book_id,
        const std::vector<domain::Uuid>& account_ids) override;

  private:
    const InMemoryDatabase& database_;
};

}  // namespace smartfi::application::testing
