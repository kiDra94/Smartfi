/**
 * @file    sync_queries.hpp
 * @brief   Everything of a book that changed after a cursor (port)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "application/ports/job_warnings.hpp"
#include "domain/identity/book.hpp"
#include "domain/identity/member_role.hpp"
#include "domain/ledger/account.hpp"
#include "domain/ledger/journal_entry.hpp"
#include "domain/planning/budget.hpp"
#include "domain/planning/recurring_entry.hpp"

namespace smartfi::application {

struct MemberRow {
    domain::Uuid user_id;
    domain::MemberRole role;

    bool operator==(const MemberRow&) const = default;
};

/// The rows of one book with sync_seq > cursor. Removed recurring entries
/// and budgets are included as tombstones (is_deleted()).
struct ChangeSet {
    /// The book itself, if it was renamed or locked.
    std::optional<domain::Book> book;
    std::vector<MemberRow> members;
    std::vector<domain::Account> accounts;
    /// With all their postings.
    std::vector<domain::JournalEntry> entries;
    /// With all their lines.
    std::vector<domain::RecurringEntry> recurring_entries;
    std::vector<domain::Budget> budgets;
    std::vector<JobWarning> warnings;
    /// The highest sync_seq of the book; the client sends it as the next
    /// cursor.
    std::int64_t cursor = 0;
};

/// Read-only; on the server one SQL query per table with
/// WHERE book_id = ? AND sync_seq > ?.
class SyncQueries {
  public:
    virtual ~SyncQueries() = default;

    virtual ChangeSet changes_since(const domain::Uuid& book_id,
                                    std::int64_t cursor) = 0;
};

}  // namespace smartfi::application
