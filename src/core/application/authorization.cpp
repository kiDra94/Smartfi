/**
 * @file    authorization.cpp
 * @brief   The role check for books - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/authorization.hpp"

#include <string>

#include "application/errors.hpp"

namespace smartfi::application {

void require_role(UnitOfWork& uow, const UserContext& user,
                  const domain::Uuid& book_id, domain::MemberRole required) {
    const auto role = uow.books().role_of(book_id, user.user_id);
    if (!role || !domain::has_at_least(*role, required)) {
        throw Forbidden{"the book needs the role " +
                        std::string{domain::to_string(required)}};
    }
}

}  // namespace smartfi::application
