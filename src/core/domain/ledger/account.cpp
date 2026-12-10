/**
 * @file    account.cpp
 * @brief   An account that entries are booked to (aggregate root) -
 *          Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/ledger/account.hpp"

#include <utility>

namespace smartfi::domain {

Account Account::open(Uuid id, Uuid book_id, AccountName name, AccountType type,
                      AccountSubtype subtype,
                      std::optional<CreditCardTerms> terms,
                      std::optional<Uuid> parent_id,
                      std::optional<std::string> number) {
    if (!is_allowed_for(subtype, type)) {
        throw SubtypeNotAllowedForType{
            "the subtype " + std::string{to_string(subtype)} +
            " is not allowed for the type " + std::string{to_string(type)}};
    }
    const bool is_card = subtype == AccountSubtype::CreditCard;
    if (is_card && !terms) {
        throw InvalidCreditCardTerms{"a credit card needs its terms"};
    }
    if (!is_card && terms) {
        throw InvalidCreditCardTerms{"only a credit card has card terms"};
    }
    if (parent_id == id) {
        throw AccountCannotBeItsOwnParent{
            "an account cannot be its own parent"};
    }
    return Account{id,        book_id,          std::move(name),
                   type,      subtype,          std::move(terms),
                   parent_id, std::move(number)};
}

Account::Account(Uuid id, Uuid book_id, AccountName name, AccountType type,
                 AccountSubtype subtype, std::optional<CreditCardTerms> terms,
                 std::optional<Uuid> parent_id,
                 std::optional<std::string> number)
    : id_{id},
      book_id_{book_id},
      parent_id_{parent_id},
      number_{std::move(number)},
      name_{std::move(name)},
      type_{type},
      subtype_{subtype},
      terms_{std::move(terms)} {}

Uuid Account::id() const noexcept {
    return id_;
}
Uuid Account::book_id() const noexcept {
    return book_id_;
}
const std::optional<Uuid>& Account::parent_id() const noexcept {
    return parent_id_;
}
const std::optional<std::string>& Account::number() const noexcept {
    return number_;
}
const AccountName& Account::name() const noexcept {
    return name_;
}
AccountType Account::type() const noexcept {
    return type_;
}
AccountSubtype Account::subtype() const noexcept {
    return subtype_;
}
const std::optional<CreditCardTerms>& Account::credit_card_terms()
    const noexcept {
    return terms_;
}
bool Account::is_favorite() const noexcept {
    return favorite_;
}
bool Account::is_archived() const noexcept {
    return archived_;
}
std::int32_t Account::version() const noexcept {
    return version_;
}

void Account::changed() noexcept {
    ++version_;
}

void Account::rename(AccountName name) {
    if (name == name_) {
        return;
    }
    name_ = std::move(name);
    changed();
}

void Account::move_under(std::optional<Uuid> parent_id) {
    if (parent_id == id_) {
        throw AccountCannotBeItsOwnParent{
            "an account cannot be its own parent"};
    }
    if (parent_id == parent_id_) {
        return;
    }
    parent_id_ = parent_id;
    changed();
}

void Account::change_card_terms(CreditCardTerms terms) {
    if (subtype_ != AccountSubtype::CreditCard) {
        throw InvalidCreditCardTerms{"only a credit card has card terms"};
    }
    if (terms_ == terms) {
        return;
    }
    terms_ = std::move(terms);
    changed();
}

void Account::set_favorite(bool favorite) {
    if (favorite_ == favorite) {
        return;
    }
    favorite_ = favorite;
    changed();
}

void Account::archive() {
    if (archived_) {
        return;
    }
    archived_ = true;
    changed();
}

}  // namespace smartfi::domain
