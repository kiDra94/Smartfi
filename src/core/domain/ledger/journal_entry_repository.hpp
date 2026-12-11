/**
 * @file    journal_entry_repository.hpp
 * @brief   Storage of journal entries, append only (interface)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

#include "domain/ledger/journal_entry.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

/// Entries are only added, never changed or deleted.
class JournalEntryRepository {
  public:
    virtual ~JournalEntryRepository() = default;

    virtual std::optional<JournalEntry> find(const Uuid& book_id,
                                             const Uuid& id) = 0;

    /// Whether a reversal of this entry exists.
    virtual bool is_reversed(const Uuid& book_id, const Uuid& id) = 0;

    /// Whether an entry with this external_ref exists, e.g. a card
    /// settlement "card-settlement:<card>:<statement date>".
    virtual bool exists_external_ref(const Uuid& book_id,
                                     std::string_view external_ref) = 0;

    /// Stores the entry and returns the Belegnummer it got (gapless per book).
    virtual std::int64_t add(const JournalEntry& entry) = 0;

    /// Every entry of the book with at least one posting on the account,
    /// oldest first.
    virtual std::vector<JournalEntry> list_for_account(
        const Uuid& book_id, const Uuid& account_id) = 0;

    /// Stores reconciled_on of all lines of a stored entry; nothing else of
    /// an entry can change. Bumps the entry's sync_seq.
    virtual void save_reconciliation(const JournalEntry& entry) = 0;
};

}  // namespace smartfi::domain
