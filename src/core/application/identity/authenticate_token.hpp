/**
 * @file    authenticate_token.hpp
 * @brief   Use case: find the user of a device token
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string_view>

#include "application/authorization.hpp"
#include "application/ports/token_service.hpp"
#include "application/ports/unit_of_work.hpp"

namespace smartfi::application {

struct AuthenticatedDevice {
    UserContext user;
    domain::Uuid device_id;
};

/// Runs before every request. A token of an unknown or revoked device throws
/// InvalidCredentials, so a revoked token stops working at once.
class AuthenticateToken {
  public:
    AuthenticateToken(UnitOfWorkFactory& transactions,
                      const TokenService& tokens)
        : transactions_{transactions}, tokens_{tokens} {}

    AuthenticatedDevice execute(std::string_view token);

  private:
    UnitOfWorkFactory& transactions_;
    const TokenService& tokens_;
};

}  // namespace smartfi::application
