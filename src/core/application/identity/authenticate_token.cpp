/**
 * @file    authenticate_token.cpp
 * @brief   Use case: find the user of a device token - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/identity/authenticate_token.hpp"

#include "application/errors.hpp"

namespace smartfi::application {

AuthenticatedDevice AuthenticateToken::execute(std::string_view token) {
    auto uow = transactions_.begin();
    const auto device = uow->devices().find_by_token_hash(tokens_.hash(token));
    if (!device || device->is_revoked()) {
        throw InvalidCredentials{"invalid or revoked token"};
    }
    return {UserContext{device->user_id()}, device->id()};
}

}  // namespace smartfi::application
