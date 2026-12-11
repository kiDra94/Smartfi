/**
 * @file    authorization.hpp
 * @brief   Who is calling a use case, and the role check for books
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include "application/ports/unit_of_work.hpp"
#include "domain/identity/member_role.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::application {

/// The logged-in user a use case runs for.
struct UserContext {
    domain::Uuid user_id;
};

/// Throws Forbidden unless the user is a member of the book with at least the
/// required role. A book that does not exist is Forbidden as well, so nobody
/// learns which book ids exist.
void require_role(UnitOfWork& uow, const UserContext& user,
                  const domain::Uuid& book_id, domain::MemberRole required);

}  // namespace smartfi::application
