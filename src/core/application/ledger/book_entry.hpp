/**
 * @file    book_entry.hpp
 * @brief   Use case: book a manual entry (idempotent)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "application/authorization.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/ledger/journal_entry.hpp"

namespace smartfi::application {

struct BookEntryCommand {
    domain::Uuid book_id;
    /// Created by the client, so a retry after a lost answer is harmless.
    domain::Uuid id;
    domain::Date date;
    std::string description;
    std::vector<domain::Posting> postings;
};

struct BookEntryResult {
    domain::Uuid id;
    std::int64_t number;
    /// false if the same entry was stored before.
    bool created;
};

/// Whether two entries have the same date, description, source, references
/// and postings; the Belegnummer and reconciled_on are ignored.
bool same_content(const domain::JournalEntry& a, const domain::JournalEntry& b);

/// Needs the role editor. Checks the entry with PostingPolicy and stores it;
/// the server assigns the Belegnummer. The same id with the same content
/// returns the stored entry (created = false), with different content it
/// throws Conflict. Domain errors are passed through unchanged.
class BookEntry {
  public:
    explicit BookEntry(UnitOfWorkFactory& transactions)
        : transactions_{transactions} {}

    BookEntryResult execute(const UserContext& user,
                            const BookEntryCommand& command);

  private:
    UnitOfWorkFactory& transactions_;
};

}  // namespace smartfi::application
