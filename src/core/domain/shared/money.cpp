/**
 * @file    money.cpp
 * @brief   An amount of money in integer cents - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/shared/money.hpp"

#include <limits>

namespace smartfi::domain {

namespace {

constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();
constexpr std::int64_t kMin = std::numeric_limits<std::int64_t>::min();

bool is_digit(char c) noexcept {
    return c >= '0' && c <= '9';
}

[[noreturn]] void invalid(std::string_view text) {
    throw InvalidMoney{"not an amount: \"" + std::string{text} + "\""};
}

/// Appends one digit to a value that is kept negative, so INT64_MIN fits too.
std::int64_t push_digit(std::int64_t negative, int digit,
                        std::string_view text) {
    if (negative < (kMin + digit) / 10) {
        invalid(text);
    }
    return negative * 10 - digit;
}

}  // namespace

Money::Money(std::int64_t cents) noexcept : cents_{cents} {}

Money Money::from_cents(std::int64_t cents) noexcept {
    return Money{cents};
}

Money Money::parse(std::string_view text) {
    std::size_t pos = 0;
    const bool negative = !text.empty() && text[0] == '-';
    if (negative) {
        ++pos;
    }

    // whole part: at least one digit
    const std::size_t whole_start = pos;
    std::int64_t value = 0;  // kept negative while parsing
    while (pos < text.size() && is_digit(text[pos])) {
        value = push_digit(value, text[pos] - '0', text);
        ++pos;
    }
    if (pos == whole_start) {
        invalid(text);
    }

    // decimals: "." and one or two digits
    int decimals = 0;
    if (pos < text.size() && text[pos] == '.') {
        ++pos;
        while (pos < text.size() && is_digit(text[pos]) && decimals < 2) {
            value = push_digit(value, text[pos] - '0', text);
            ++pos;
            ++decimals;
        }
        if (decimals == 0) {
            invalid(text);
        }
    }
    if (pos != text.size()) {
        invalid(text);
    }
    for (; decimals < 2; ++decimals) {
        value = push_digit(value, 0, text);
    }

    if (negative) {
        return Money{value};
    }
    if (value == kMin) {
        invalid(text);
    }
    return Money{-value};
}

std::int64_t Money::cents() const noexcept {
    return cents_;
}

std::string Money::format() const {
    // the magnitude as unsigned, so INT64_MIN can be negated
    const std::uint64_t magnitude = cents_ < 0
                                        ? 0 - static_cast<std::uint64_t>(cents_)
                                        : static_cast<std::uint64_t>(cents_);
    const std::uint64_t rest = magnitude % 100;

    std::string text = cents_ < 0 ? "-" : "";
    text += std::to_string(magnitude / 100);
    text += '.';
    text += static_cast<char>('0' + rest / 10);
    text += static_cast<char>('0' + rest % 10);
    return text;
}

Money Money::operator+(Money other) const {
    if ((other.cents_ > 0 && cents_ > kMax - other.cents_) ||
        (other.cents_ < 0 && cents_ < kMin - other.cents_)) {
        throw MoneyOverflow{"amount too large: " + format() + " + " +
                            other.format()};
    }
    return Money{cents_ + other.cents_};
}

Money Money::operator-(Money other) const {
    if ((other.cents_ < 0 && cents_ > kMax + other.cents_) ||
        (other.cents_ > 0 && cents_ < kMin + other.cents_)) {
        throw MoneyOverflow{"amount too large: " + format() + " - " +
                            other.format()};
    }
    return Money{cents_ - other.cents_};
}

Money Money::operator-() const {
    if (cents_ == kMin) {
        throw MoneyOverflow{"amount too large: -(" + format() + ")"};
    }
    return Money{-cents_};
}

bool Money::is_zero() const noexcept {
    return cents_ == 0;
}

}  // namespace smartfi::domain
