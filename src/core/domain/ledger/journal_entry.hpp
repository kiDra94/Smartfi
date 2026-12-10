/**
 * @file    journal_entry.hpp
 * @brief   A balanced booking with two or more postings (aggregate root)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "domain/shared/date.hpp"
#include "domain/shared/domain_error.hpp"
#include "domain/shared/money.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

/// An entry has fewer than two postings.
class TooFewPostings : public DomainError {
  public:
    using DomainError::DomainError;
};

/// A posting has the amount 0.
class ZeroPosting : public DomainError {
  public:
    using DomainError::DomainError;
};

/// The postings of an entry do not add up to 0.
class UnbalancedEntry : public DomainError {
  public:
    using DomainError::DomainError;
};

/// A line number is below 1 or appears twice in one entry.
class InvalidLineNumber : public DomainError {
  public:
    using DomainError::DomainError;
};

/// Who created an entry. Spelled like the database enum entry_source.
enum class EntrySource {
    Manual,
    Recurring,
    CardSettlement,
    Import,
    OpeningBalance,
    Closing,
};

/// Buchungszeile: one line of an entry. Debit is positive, credit negative.
struct Posting {
    int line_no;
    Uuid account_id;
    Money amount;
    std::string memo;

    bool operator==(const Posting&) const = default;
};

/// Buchung. One business event such as "Groceries at Billa", with two or more
/// postings that add up to 0. The same account may appear more than once,
/// e.g. for lines with different VAT rates.
///
/// Entries are never changed after they are created: there are no setters.
/// Mistakes are fixed with a reversal and a correction.
class JournalEntry {
  public:
    /// Checks, in this order: at least 2 postings (TooFewPostings), no amount
    /// of 0 (ZeroPosting), line numbers 1 or above and unique
    /// (InvalidLineNumber), and the sum is 0 (UnbalancedEntry).
    static JournalEntry create(Uuid id, Uuid book_id, Date date,
                               std::string description,
                               std::vector<Posting> postings,
                               EntrySource source = EntrySource::Manual);

    Uuid id() const noexcept;
    Uuid book_id() const noexcept;

    /// The Belegnummer. Empty until the server stores the entry.
    const std::optional<std::int64_t>& number() const noexcept;

    Date date() const noexcept;
    const std::string& description() const noexcept;
    const std::vector<Posting>& postings() const noexcept;
    EntrySource source() const noexcept;

  private:
    JournalEntry(Uuid id, Uuid book_id, Date date, std::string description,
                 std::vector<Posting> postings, EntrySource source);

    Uuid id_;
    Uuid book_id_;
    std::optional<std::int64_t> number_;
    Date date_;
    std::string description_;
    std::vector<Posting> postings_;
    EntrySource source_;
};

}  // namespace smartfi::domain
