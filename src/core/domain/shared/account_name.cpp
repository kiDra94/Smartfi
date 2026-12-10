/**
 * @file    account_name.cpp
 * @brief   The name of an account or a book - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/shared/account_name.hpp"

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

/// Counts UTF-8 code points: every byte that is not a continuation byte.
std::size_t length(std::string_view text) noexcept {
    std::size_t count = 0;
    for (const char c : text) {
        if ((static_cast<unsigned char>(c) & 0xC0) != 0x80) {
            ++count;
        }
    }
    return count;
}

std::string checked(std::string_view text) {
    const std::string_view trimmed = trim(text);
    if (trimmed.empty()) {
        throw InvalidAccountName{"the name must not be empty"};
    }
    if (length(trimmed) > AccountName::kMaxLength) {
        throw InvalidAccountName{"the name is longer than 80 characters"};
    }
    return std::string{trimmed};
}

}  // namespace

AccountName::AccountName(std::string_view text) : value_{checked(text)} {}

const std::string& AccountName::value() const noexcept {
    return value_;
}

}  // namespace smartfi::domain
