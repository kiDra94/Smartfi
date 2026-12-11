/**
 * @file    book.hpp
 * @brief   A separate set of books, e.g. "Private" (aggregate root)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <optional>
#include <string>

#include "domain/shared/account_name.hpp"
#include "domain/shared/date.hpp"
#include "domain/shared/domain_error.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

/// The lock date can only move forward.
class LockDateMovesBackward : public DomainError {
  public:
    using DomainError::DomainError;
};

/// Spelled like the database enum book_kind.
enum class BookKind { Personal, Business };

/// Buch / Mandant. Everything else (accounts, entries, ...) belongs to one
/// book. The counters current_sync_seq and next_entry_number belong to the
/// infrastructure and are not part of this class.
class Book {
  public:
    static Book create(Uuid id, AccountName name,
                       BookKind kind = BookKind::Personal);

    Uuid id() const noexcept;
    const AccountName& name() const noexcept;
    BookKind kind() const noexcept;

    /// Always "EUR" in v1.
    const std::string& base_currency() const noexcept;

    /// Sperrdatum: no entries on or before this date.
    const std::optional<Date>& locked_until() const noexcept;

    /// The name follows the AccountName rules: trimmed, 1 to 80 characters.
    void rename(AccountName name);

    /// Sets the lock date. Throws LockDateMovesBackward for a date before the
    /// current lock date; the same date changes nothing.
    void lock_until(Date date);

    /// True for dates on or before the lock date.
    bool is_locked(Date date) const noexcept;

  private:
    Book(Uuid id, AccountName name, BookKind kind);

    Uuid id_;
    AccountName name_;
    BookKind kind_;
    std::string base_currency_ = "EUR";
    std::optional<Date> locked_until_;
};

}  // namespace smartfi::domain
