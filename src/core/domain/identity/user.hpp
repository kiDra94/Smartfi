/**
 * @file    user.hpp
 * @brief   A person who can log in
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string>
#include <string_view>

#include "domain/shared/domain_error.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

/// The email is empty or has no "@" with text on both sides.
class InvalidEmail : public DomainError {
  public:
    using DomainError::DomainError;
};

/// The display name is empty after trimming.
class InvalidDisplayName : public DomainError {
  public:
    using DomainError::DomainError;
};

/// A person who logs in with email and password. In v1 users are created
/// with the server CLI. The password is only stored as an Argon2id hash,
/// which the infrastructure creates.
class User {
  public:
    /// The email is trimmed and lower-cased, the display name trimmed.
    /// Throws InvalidEmail or InvalidDisplayName.
    static User create(Uuid id, std::string_view email,
                       std::string_view display_name,
                       std::string password_hash);

    Uuid id() const noexcept;
    const std::string& email() const noexcept;
    const std::string& display_name() const noexcept;
    const std::string& password_hash() const noexcept;

    /// The same normalisation as create(), for looking a user up by email.
    static std::string normalize_email(std::string_view email);

  private:
    User(Uuid id, std::string email, std::string display_name,
         std::string password_hash);

    Uuid id_;
    std::string email_;
    std::string display_name_;
    std::string password_hash_;
};

}  // namespace smartfi::domain
