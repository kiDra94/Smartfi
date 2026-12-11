/**
 * @file    password_hasher.hpp
 * @brief   Hashing and checking passwords (port)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string>
#include <string_view>

namespace smartfi::application {

class PasswordHasher {
  public:
    virtual ~PasswordHasher() = default;

    /// On the server an Argon2id hash with its parameters and salt.
    virtual std::string hash(std::string_view password) const = 0;

    virtual bool verify(std::string_view password,
                        std::string_view hash) const = 0;
};

}  // namespace smartfi::application
