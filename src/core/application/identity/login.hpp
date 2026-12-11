/**
 * @file    login.hpp
 * @brief   Use case: log in and register the device
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string>

#include "application/ports/id_generator.hpp"
#include "application/ports/password_hasher.hpp"
#include "application/ports/token_service.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::application {

struct LoginCommand {
    std::string email;
    std::string password;
    std::string device_name;
};

struct LoginResult {
    domain::Uuid user_id;
    domain::Uuid device_id;
    /// The only time the token leaves the server; only its hash is stored.
    std::string token;
};

/// Checks email and password and creates a device with a new token. A wrong
/// password and an unknown email both throw InvalidCredentials with the same
/// message.
class Login {
  public:
    Login(UnitOfWorkFactory& transactions, IdGenerator& ids,
          const PasswordHasher& hasher, TokenService& tokens)
        : transactions_{transactions},
          ids_{ids},
          hasher_{hasher},
          tokens_{tokens} {}

    LoginResult execute(const LoginCommand& command);

  private:
    UnitOfWorkFactory& transactions_;
    IdGenerator& ids_;
    const PasswordHasher& hasher_;
    TokenService& tokens_;
};

}  // namespace smartfi::application
