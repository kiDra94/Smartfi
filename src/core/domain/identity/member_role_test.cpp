/**
 * @file    member_role_test.cpp
 * @brief   Tests for MemberRole
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/identity/member_role.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

using smartfi::domain::MemberRole;
using smartfi::domain::UnknownMemberRole;

TEST_CASE(
    "MemberRole: has_at_least follows viewer < editor < accountant < "
    "owner",
    "[domain]") {
    using R = MemberRole;
    REQUIRE(has_at_least(R::Owner, R::Owner));
    REQUIRE(has_at_least(R::Owner, R::Viewer));
    REQUIRE(has_at_least(R::Accountant, R::Editor));
    REQUIRE(has_at_least(R::Editor, R::Editor));
    REQUIRE(has_at_least(R::Viewer, R::Viewer));
    REQUIRE_FALSE(has_at_least(R::Viewer, R::Editor));
    REQUIRE_FALSE(has_at_least(R::Editor, R::Accountant));
    REQUIRE_FALSE(has_at_least(R::Accountant, R::Owner));
}

TEST_CASE("MemberRole: parse and to_string round trip", "[domain]") {
    const MemberRole role = GENERATE(MemberRole::Viewer, MemberRole::Editor,
                                     MemberRole::Accountant, MemberRole::Owner);
    REQUIRE(smartfi::domain::parse_member_role(to_string(role)) == role);
    REQUIRE(to_string(MemberRole::Accountant) == "accountant");
}

TEST_CASE("MemberRole: parse rejects unknown text", "[domain]") {
    REQUIRE_THROWS_AS(smartfi::domain::parse_member_role("admin"),
                      UnknownMemberRole);
    REQUIRE_THROWS_AS(smartfi::domain::parse_member_role("Owner"),
                      UnknownMemberRole);
}
