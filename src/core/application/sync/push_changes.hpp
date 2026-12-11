/**
 * @file    push_changes.hpp
 * @brief   Use case: apply a batch of offline changes from a client
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "application/authorization.hpp"
#include "application/ledger/book_entry.hpp"
#include "application/ledger/correct_entry.hpp"
#include "application/ledger/open_account.hpp"
#include "application/ledger/reconcile_posting.hpp"
#include "application/ledger/reverse_entry.hpp"
#include "application/ledger/update_account.hpp"
#include "application/planning/change_recurring_entry.hpp"
#include "application/planning/create_recurring_entry.hpp"
#include "application/planning/set_budget.hpp"
#include "application/ports/clock.hpp"
#include "application/ports/id_generator.hpp"
#include "application/ports/unit_of_work.hpp"

namespace smartfi::application {

struct ArchiveAccountItem {
    domain::Uuid account_id;
};

struct RecurringEntryStateItem {
    enum class Action { Activate, Deactivate, Remove };
    domain::Uuid id;
    std::int32_t version;
    Action action;
};

struct RemoveBudgetItem {
    domain::Uuid id;
    std::int32_t version;
};

/// One change of a batch. The book_id inside a command is ignored; every
/// item belongs to the book of the batch.
using PushItem =
    std::variant<BookEntryCommand, ReverseEntryCommand, CorrectEntryCommand,
                 ReconcilePostingCommand, OpenAccountCommand,
                 UpdateAccountCommand, ArchiveAccountItem,
                 CreateRecurringEntryCommand, ChangeRecurringEntryCommand,
                 RecurringEntryStateItem, SetBudgetCommand, RemoveBudgetItem>;

enum class PushStatus {
    /// Applied now (a new row or a change).
    Created,
    /// Applied before: nothing changed.
    Duplicate,
    /// Not applied; see error_code.
    Rejected,
};

struct PushResult {
    /// "entry", "reversal", "correction", "reconciliation", "account",
    /// "recurring_entry" or "budget".
    std::string kind;
    /// The id of the row the item is about.
    domain::Uuid id;
    PushStatus status;
    /// The Belegnummer for entries.
    std::optional<std::int64_t> number = std::nullopt;
    /// The new version for versioned rows.
    std::optional<std::int32_t> version = std::nullopt;
    /// For rejected items: error_code() of the error, e.g. "period_locked".
    std::string error_code = {};
    std::string message = {};
};

/// Needs the role editor for the whole batch. Applies the items in order,
/// each in its own transaction (the "savepoint per item"): a rejected item
/// does not stop the others. Sending the same batch again gives Duplicate
/// for every entry and changes nothing.
class PushChanges {
  public:
    PushChanges(UnitOfWorkFactory& transactions, IdGenerator& ids,
                const Clock& clock)
        : transactions_{transactions}, ids_{ids}, clock_{clock} {}

    std::vector<PushResult> execute(const UserContext& user,
                                    const domain::Uuid& book_id,
                                    const std::vector<PushItem>& items);

  private:
    PushResult apply(const UserContext& user, const domain::Uuid& book_id,
                     PushItem item);

    UnitOfWorkFactory& transactions_;
    IdGenerator& ids_;
    const Clock& clock_;
};

}  // namespace smartfi::application
