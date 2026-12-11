/**
 * @file    login.cpp
 * @brief   Use case: log in and register the device - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/identity/login.hpp"

#include "application/errors.hpp"
#include "domain/identity/device.hpp"
#include "domain/identity/user.hpp"

namespace smartfi::application {

LoginResult Login::execute(const LoginCommand& command) {
    auto uow = transactions_.begin();
    const auto user = uow->users().find_by_email(command.email);
    if (!user || !hasher_.verify(command.password, user->password_hash())) {
        throw InvalidCredentials{"wrong email or password"};
    }
    std::string token = tokens_.new_token();
    const domain::Device device = domain::Device::create(
        ids_.next(), user->id(), command.device_name, tokens_.hash(token));
    uow->devices().add(device);
    uow->commit();
    return {user->id(), device.id(), std::move(token)};
}

}  // namespace smartfi::application
