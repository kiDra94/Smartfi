/**
 * @file    account_name.hpp
 * @brief   The name of an account or a book: trimmed, 1 to 80 characters
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string>
#include <string_view>

#include "domain/shared/domain_error.hpp"

namespace smartfi::domain {

/// The name is empty after trimming, or longer than 80 characters.
class InvalidAccountName : public DomainError {
  public:
    using DomainError::DomainError;
};

/// A name without spaces at the start or the end, 1 to 80 characters.
/// Characters are counted as UTF-8 code points, so "Österreich" has 10.
class AccountName {
  public:
    static constexpr std::size_t kMaxLength = 80;

    /// Trims spaces, tabs and line breaks. Throws InvalidAccountName if the
    /// rest is empty or too long.
    explicit AccountName(std::string_view text);

    const std::string& value() const noexcept;

    bool operator==(const AccountName&) const = default;

  private:
    std::string value_;
};

}  // namespace smartfi::domain
