/**
 * @file    member_role.hpp
 * @brief   What a member may do in a book
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string_view>

#include "domain/shared/domain_error.hpp"

namespace smartfi::domain {

/// The text is not one of "owner", "editor", "accountant", "viewer".
class UnknownMemberRole : public DomainError {
  public:
    using DomainError::DomainError;
};

/// Spelled like the database enum member_role. Each role may do everything
/// the roles before it may do: viewer (read only) < editor (book entries) <
/// accountant (also close periods) < owner.
enum class MemberRole { Viewer, Editor, Accountant, Owner };

/// Whether the role allows what the required role allows.
bool has_at_least(MemberRole role, MemberRole required) noexcept;

std::string_view to_string(MemberRole role) noexcept;

/// Unknown text throws UnknownMemberRole.
MemberRole parse_member_role(std::string_view text);

}  // namespace smartfi::domain
