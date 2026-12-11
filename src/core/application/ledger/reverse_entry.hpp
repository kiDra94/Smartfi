/**
 * @file    reverse_entry.hpp
 * @brief   Use case: reverse an entry (Storno)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include "application/authorization.hpp"
#include "application/ledger/book_entry.hpp"
#include "application/ports/unit_of_work.hpp"

namespace smartfi::application {

struct ReverseEntryCommand {
    domain::Uuid book_id;
    domain::Uuid entry_id;
    /// The id of the reversal, created by the client.
    domain::Uuid reversal_id;
    domain::Date date;
};

/// Needs the role editor. Books the Storno of an entry. A second reversal of
/// the same entry throws AlreadyReversed, a reversal of a reversal
/// CannotReverseReversal. Sending the same reversal again returns it with
/// created = false.
class ReverseEntry {
  public:
    explicit ReverseEntry(UnitOfWorkFactory& transactions)
        : transactions_{transactions} {}

    BookEntryResult execute(const UserContext& user,
                            const ReverseEntryCommand& command);

  private:
    UnitOfWorkFactory& transactions_;
};

}  // namespace smartfi::application
