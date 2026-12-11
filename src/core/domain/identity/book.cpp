/**
 * @file    book.cpp
 * @brief   A separate set of books (aggregate root) - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/identity/book.hpp"

#include <utility>

namespace smartfi::domain {

Book Book::create(Uuid id, AccountName name, BookKind kind) {
    return Book{id, std::move(name), kind};
}

Book::Book(Uuid id, AccountName name, BookKind kind)
    : id_{id}, name_{std::move(name)}, kind_{kind} {}

Uuid Book::id() const noexcept {
    return id_;
}

const AccountName& Book::name() const noexcept {
    return name_;
}

BookKind Book::kind() const noexcept {
    return kind_;
}

const std::string& Book::base_currency() const noexcept {
    return base_currency_;
}

const std::optional<Date>& Book::locked_until() const noexcept {
    return locked_until_;
}

void Book::rename(AccountName name) {
    name_ = std::move(name);
}

void Book::lock_until(Date date) {
    if (locked_until_ && date < *locked_until_) {
        throw LockDateMovesBackward{"the lock date " +
                                    locked_until_->to_string() +
                                    " cannot move back to " + date.to_string()};
    }
    locked_until_ = date;
}

bool Book::is_locked(Date date) const noexcept {
    return locked_until_ && date <= *locked_until_;
}

}  // namespace smartfi::domain
