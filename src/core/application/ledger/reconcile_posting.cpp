/**
 * @file    reconcile_posting.cpp
 * @brief   Use case: reconcile a posting - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/reconcile_posting.hpp"

#include "application/ledger/entry_lookup.hpp"

namespace smartfi::application {

void ReconcilePosting::execute(const UserContext& user,
                               const ReconcilePostingCommand& command) {
    auto uow = transactions_.begin();
    require_role(*uow, user, command.book_id, domain::MemberRole::Editor);
    const domain::JournalEntry entry =
        get_entry(*uow, command.book_id, command.entry_id);
    const domain::JournalEntry changed =
        entry.reconciled(command.line_no, command.reconciled_on);
    if (changed.postings() == entry.postings()) {
        return;
    }
    uow->entries().save_reconciliation(changed);
    uow->commit();
}

}  // namespace smartfi::application
