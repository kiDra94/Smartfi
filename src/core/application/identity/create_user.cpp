/**
 * @file    create_user.cpp
 * @brief   Use case: create a user - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/identity/create_user.hpp"

#include "application/errors.hpp"
#include "domain/identity/user.hpp"

namespace smartfi::application {

domain::Uuid CreateUser::execute(const CreateUserCommand& command) {
    auto uow = transactions_.begin();
    const domain::User user =
        domain::User::create(ids_.next(), command.email, command.display_name,
                             hasher_.hash(command.password));
    if (uow->users().find_by_email(user.email())) {
        throw Conflict{"the email " + user.email() + " is already used"};
    }
    uow->users().add(user);
    uow->commit();
    return user.id();
}

}  // namespace smartfi::application
