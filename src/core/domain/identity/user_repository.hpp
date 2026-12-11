/**
 * @file    user_repository.hpp
 * @brief   Storage of users (interface)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <optional>
#include <string_view>

#include "domain/identity/user.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

class UserRepository {
  public:
    virtual ~UserRepository() = default;

    virtual std::optional<User> find(const Uuid& id) = 0;

    /// The email is compared after User::normalize_email.
    virtual std::optional<User> find_by_email(std::string_view email) = 0;

    virtual void add(const User& user) = 0;
};

}  // namespace smartfi::domain
