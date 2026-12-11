/**
 * @file    correct_entry.hpp
 * @brief   Use case: correct an entry (Storno + replacement)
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

struct CorrectEntryCommand {
    domain::Uuid book_id;
    domain::Uuid entry_id;
    /// Ids of the reversal and of the replacement, created by the client.
    domain::Uuid reversal_id;
    domain::Uuid correction_id;
    /// The date of both new entries.
    domain::Date date;
    std::string description;
    std::vector<domain::Posting> postings;
};

struct CorrectEntryResult {
    std::int64_t reversal_number;
    std::int64_t correction_number;
    /// false if the same correction was stored before.
    bool created;
};

/// Needs the role editor. Books the reversal of the entry and the
/// replacement (corrects = entry) in one commit: if one of them is invalid,
/// neither is stored. Sending the same correction again returns it with
/// created = false.
class CorrectEntry {
  public:
    explicit CorrectEntry(UnitOfWorkFactory& transactions)
        : transactions_{transactions} {}

    CorrectEntryResult execute(const UserContext& user,
                               const CorrectEntryCommand& command);

  private:
    UnitOfWorkFactory& transactions_;
};

}  // namespace smartfi::application
