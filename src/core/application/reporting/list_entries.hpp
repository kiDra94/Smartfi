/**
 * @file    list_entries.hpp
 * @brief   Query: the entries of a book, filtered and paged
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include "application/authorization.hpp"
#include "application/ports/reporting_queries.hpp"
#include "application/ports/unit_of_work.hpp"

namespace smartfi::application {

/// Needs the role viewer. Filters by date range, account and text, newest
/// first. limit is clamped to 1..200 (default 50), a negative offset to 0.
class ListEntries {
  public:
    static constexpr int kMaxLimit = 200;

    ListEntries(UnitOfWorkFactory& transactions, ReportingQueries& queries)
        : transactions_{transactions}, queries_{queries} {}

    EntryPage execute(const UserContext& user, const domain::Uuid& book_id,
                      EntryFilter filter = {});

  private:
    UnitOfWorkFactory& transactions_;
    ReportingQueries& queries_;
};

}  // namespace smartfi::application
