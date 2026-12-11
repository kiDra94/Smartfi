/**
 * @file    posting.hpp
 * @brief   One line of an entry and the rules every set of lines follows
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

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

/// Buchungszeile: one line of an entry. Debit is positive, credit negative.
struct Posting {
    int line_no;
    Uuid account_id;
    Money amount;
    std::string memo;
    /// Abstimmung: the day the line was checked against the bank statement.
    /// The only thing that can change after the entry is stored.
    std::optional<Date> reconciled_on = std::nullopt;

    bool operator==(const Posting&) const = default;
};

/// The rules for the lines of a journal entry and of a recurring entry, in
/// this order: at least 2 lines (TooFewPostings), no amount of 0
/// (ZeroPosting), line numbers 1 or above and unique (InvalidLineNumber), and
/// a sum of 0 (UnbalancedEntry).
void check_postings(const std::vector<Posting>& postings);

}  // namespace smartfi::domain
