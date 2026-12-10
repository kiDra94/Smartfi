/**
 * @file    money.hpp
 * @brief   An amount of money in integer cents
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <compare>
#include <cstdint>
#include <string>
#include <string_view>

#include "domain/shared/domain_error.hpp"

namespace smartfi::domain {

/// The text is not an amount in the form "12.34", "-5" or "0.5".
class InvalidMoney : public DomainError {
  public:
    using DomainError::DomainError;
};

/// A calculation left the range of int64 cents.
class MoneyOverflow : public DomainError {
  public:
    using DomainError::DomainError;
};

/// An amount in cents. Never a floating point number: every calculation is
/// exact, and leaving the int64 range throws MoneyOverflow.
class Money {
  public:
    static Money from_cents(std::int64_t cents) noexcept;

    /// Accepts an optional "-", one or more digits and optionally "." with one
    /// or two digits: "12.34", "-5", "0.5". Anything else throws InvalidMoney.
    static Money parse(std::string_view text);

    std::int64_t cents() const noexcept;

    /// Always two decimals and "." as separator: "12.34", "-0.50", "0.00".
    std::string format() const;

    Money operator+(Money other) const;
    Money operator-(Money other) const;
    Money operator-() const;

    bool is_zero() const noexcept;

    auto operator<=>(const Money&) const = default;

  private:
    explicit Money(std::int64_t cents) noexcept;

    std::int64_t cents_;
};

}  // namespace smartfi::domain
