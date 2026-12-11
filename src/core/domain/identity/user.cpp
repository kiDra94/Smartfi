/**
 * @file    user.cpp
 * @brief   A person who can log in - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/identity/user.hpp"

#include <utility>

namespace smartfi::domain {

namespace {

constexpr std::string_view kWhitespace = " \t\r\n\v\f";

std::string_view trim(std::string_view text) noexcept {
    const auto first = text.find_first_not_of(kWhitespace);
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(kWhitespace);
    return text.substr(first, last - first + 1);
}

}  // namespace

std::string User::normalize_email(std::string_view email) {
    std::string result{trim(email)};
    for (char& c : result) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return result;
}

User User::create(Uuid id, std::string_view email,
                  std::string_view display_name, std::string password_hash) {
    std::string normalized = normalize_email(email);
    const auto at = normalized.find('@');
    if (at == std::string::npos || at == 0 || at + 1 == normalized.size() ||
        normalized.find_first_of(kWhitespace) != std::string::npos) {
        throw InvalidEmail{"not an email address: \"" + normalized + "\""};
    }
    const std::string_view name = trim(display_name);
    if (name.empty()) {
        throw InvalidDisplayName{"the display name must not be empty"};
    }
    return User{id, std::move(normalized), std::string{name},
                std::move(password_hash)};
}

User::User(Uuid id, std::string email, std::string display_name,
           std::string password_hash)
    : id_{id},
      email_{std::move(email)},
      display_name_{std::move(display_name)},
      password_hash_{std::move(password_hash)} {}

Uuid User::id() const noexcept {
    return id_;
}

const std::string& User::email() const noexcept {
    return email_;
}

const std::string& User::display_name() const noexcept {
    return display_name_;
}

const std::string& User::password_hash() const noexcept {
    return password_hash_;
}

}  // namespace smartfi::domain
