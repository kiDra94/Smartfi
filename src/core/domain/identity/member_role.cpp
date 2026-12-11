/**
 * @file    member_role.cpp
 * @brief   What a member may do in a book - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/identity/member_role.hpp"

#include <array>
#include <string>
#include <utility>

namespace smartfi::domain {

namespace {

constexpr std::array<std::pair<MemberRole, std::string_view>, 4> kNames{{
    {MemberRole::Viewer, "viewer"},
    {MemberRole::Editor, "editor"},
    {MemberRole::Accountant, "accountant"},
    {MemberRole::Owner, "owner"},
}};

}  // namespace

bool has_at_least(MemberRole role, MemberRole required) noexcept {
    return static_cast<int>(role) >= static_cast<int>(required);
}

std::string_view to_string(MemberRole role) noexcept {
    for (const auto& [value, name] : kNames) {
        if (value == role) {
            return name;
        }
    }
    return "unknown";
}

MemberRole parse_member_role(std::string_view text) {
    for (const auto& [value, name] : kNames) {
        if (name == text) {
            return value;
        }
    }
    throw UnknownMemberRole{"unknown member role: \"" + std::string{text} +
                            "\""};
}

}  // namespace smartfi::domain
