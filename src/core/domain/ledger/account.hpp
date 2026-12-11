/**
 * @file    account.hpp
 * @brief   An account that entries are booked to (aggregate root)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "domain/ledger/account_subtype.hpp"
#include "domain/ledger/account_type.hpp"
#include "domain/ledger/credit_card_terms.hpp"
#include "domain/shared/account_name.hpp"
#include "domain/shared/domain_error.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

/// The subtype does not fit the type, e.g. a credit card as an expense.
class SubtypeNotAllowedForType : public DomainError {
  public:
    using DomainError::DomainError;
};

/// An account cannot be its own parent.
class AccountCannotBeItsOwnParent : public DomainError {
  public:
    using DomainError::DomainError;
};

/// The parent account is unknown, in another book, of another type,
/// archived, or below the account itself. Checked by the application layer.
class InvalidParentAccount : public DomainError {
  public:
    using DomainError::DomainError;
};

/// Konto. Something entries are booked to: Bank, Wallet, Credit Card,
/// Groceries, Salary, ...
///
/// - The type never changes; there is no way to set it after open().
/// - The subtype must fit the type.
/// - Credit card terms exist only for the subtype CreditCard.
/// - Accounts are never deleted, only archived.
/// - Every change increases the version by 1 (optimistic locking).
///
/// Rules that need other accounts (the parent has the same type and book,
/// the settlement account is an Asset) are checked by the application layer.
class Account {
  public:
    /// Throws SubtypeNotAllowedForType, or InvalidCreditCardTerms if a credit
    /// card has no terms or another subtype has terms.
    static Account open(Uuid id, Uuid book_id, AccountName name,
                        AccountType type, AccountSubtype subtype,
                        std::optional<CreditCardTerms> terms = std::nullopt,
                        std::optional<Uuid> parent_id = std::nullopt,
                        std::optional<std::string> number = std::nullopt);

    Uuid id() const noexcept;
    Uuid book_id() const noexcept;
    const std::optional<Uuid>& parent_id() const noexcept;
    const std::optional<std::string>& number() const noexcept;
    const AccountName& name() const noexcept;
    AccountType type() const noexcept;
    AccountSubtype subtype() const noexcept;
    const std::optional<CreditCardTerms>& credit_card_terms() const noexcept;
    bool is_favorite() const noexcept;
    bool is_archived() const noexcept;
    std::int32_t version() const noexcept;

    void rename(AccountName name);

    /// Moves the account under another one, or to the top with nullopt.
    /// Throws AccountCannotBeItsOwnParent for its own id.
    void move_under(std::optional<Uuid> parent_id);

    /// Throws InvalidCreditCardTerms unless the account is a credit card.
    void change_card_terms(CreditCardTerms terms);

    void set_favorite(bool favorite);

    /// Archived accounts get no new postings. Archiving twice changes
    /// nothing.
    void archive();

  private:
    Account(Uuid id, Uuid book_id, AccountName name, AccountType type,
            AccountSubtype subtype, std::optional<CreditCardTerms> terms,
            std::optional<Uuid> parent_id, std::optional<std::string> number);

    void changed() noexcept;

    Uuid id_;
    Uuid book_id_;
    std::optional<Uuid> parent_id_;
    std::optional<std::string> number_;
    AccountName name_;
    AccountType type_;
    AccountSubtype subtype_;
    std::optional<CreditCardTerms> terms_;
    bool favorite_ = false;
    bool archived_ = false;
    std::int32_t version_ = 1;
};

}  // namespace smartfi::domain
