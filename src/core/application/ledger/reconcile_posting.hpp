/**
 * @file    reconcile_posting.hpp
 * @brief   Use case: mark a posting as checked against the bank statement
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <optional>

#include "application/authorization.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/shared/date.hpp"

namespace smartfi::application {

struct ReconcilePostingCommand {
    domain::Uuid book_id;
    domain::Uuid entry_id;
    int line_no;
    /// Empty clears the mark.
    std::optional<domain::Date> reconciled_on;
};

/// Needs the role editor. Sets reconciled_on of one line, the only change a
/// stored entry allows; also in a locked period, because amounts do not
/// change. Bumps the entry's sync_seq, unless the date is the same already.
class ReconcilePosting {
  public:
    explicit ReconcilePosting(UnitOfWorkFactory& transactions)
        : transactions_{transactions} {}

    void execute(const UserContext& user,
                 const ReconcilePostingCommand& command);

  private:
    UnitOfWorkFactory& transactions_;
};

}  // namespace smartfi::application
