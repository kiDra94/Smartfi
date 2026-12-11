/**
 * @file    posting_policy.hpp
 * @brief   Checks an entry against its accounts and book before booking
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <functional>

#include "domain/identity/book.hpp"
#include "domain/ledger/account.hpp"
#include "domain/ledger/journal_entry.hpp"
#include "domain/shared/domain_error.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

/// A posting names an account that does not exist.
class UnknownAccount : public DomainError {
  public:
    using DomainError::DomainError;
};

/// A posting names an account of another book.
class AccountFromOtherBook : public DomainError {
  public:
    using DomainError::DomainError;
};

/// A posting names an archived account.
class AccountArchived : public DomainError {
  public:
    using DomainError::DomainError;
};

/// The entry date is on or before the book's lock date.
class PeriodLocked : public DomainError {
  public:
    using DomainError::DomainError;
};

/// The rules for an entry that need more than the entry itself. A pure
/// function: the caller passes a lookup for the accounts, so no repository
/// is needed here.
class PostingPolicy {
  public:
    /// Returns the account with this id, or nullptr if there is none.
    using AccountLookup = std::function<const Account*(const Uuid&)>;

    /// Throws UnknownAccount, AccountFromOtherBook or AccountArchived for the
    /// first posting that breaks a rule, then PeriodLocked if the entry date
    /// is on or before the book's lock date.
    static void check(const JournalEntry& entry, const Book& book,
                      const AccountLookup& find_account);
};

}  // namespace smartfi::domain
