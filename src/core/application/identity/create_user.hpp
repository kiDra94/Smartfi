/**
 * @file    create_user.hpp
 * @brief   Use case: create a user (server CLI only)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string>

#include "application/ports/id_generator.hpp"
#include "application/ports/password_hasher.hpp"
#include "application/ports/unit_of_work.hpp"

namespace smartfi::application {

struct CreateUserCommand {
    std::string email;
    std::string display_name;
    std::string password;
};

/// Creates a user and stores only the hash of the password. An email that is
/// already used (also with other upper / lower case) throws Conflict;
/// invalid input throws the domain errors of User::create.
class CreateUser {
  public:
    CreateUser(UnitOfWorkFactory& transactions, IdGenerator& ids,
               const PasswordHasher& hasher)
        : transactions_{transactions}, ids_{ids}, hasher_{hasher} {}

    domain::Uuid execute(const CreateUserCommand& command);

  private:
    UnitOfWorkFactory& transactions_;
    IdGenerator& ids_;
    const PasswordHasher& hasher_;
};

}  // namespace smartfi::application
