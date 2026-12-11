/**
 * @file    pull_changes.hpp
 * @brief   Use case: everything of a book that changed since the client's
 *          cursor
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>

#include "application/authorization.hpp"
#include "application/ports/sync_queries.hpp"
#include "application/ports/unit_of_work.hpp"

namespace smartfi::application {

/// Needs the role viewer. Returns the rows of the book with sync_seq > cursor
/// (accounts, entries with postings, recurring entries with lines, budgets,
/// members, tombstones), the warnings of the server jobs, and the new cursor.
/// Cursor 0 (or below) returns everything.
class PullChanges {
  public:
    PullChanges(UnitOfWorkFactory& transactions, SyncQueries& queries)
        : transactions_{transactions}, queries_{queries} {}

    ChangeSet execute(const UserContext& user, const domain::Uuid& book_id,
                      std::int64_t cursor);

  private:
    UnitOfWorkFactory& transactions_;
    SyncQueries& queries_;
};

}  // namespace smartfi::application
