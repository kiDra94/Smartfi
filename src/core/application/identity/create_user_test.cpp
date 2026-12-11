/**
 * @file    create_user_test.cpp
 * @brief   Tests for CreateUser
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/identity/create_user.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/testing/test_context.hpp"
#include "domain/identity/user.hpp"

using smartfi::application::Conflict;
using smartfi::application::CreateUser;
using smartfi::application::CreateUserCommand;
using smartfi::application::testing::TestContext;

TEST_CASE("CreateUser: stores the user with the hash only", "[application]") {
    TestContext app;
    CreateUser create_user{app.transactions, app.ids, app.hasher};
    const auto id =
        create_user.execute({" Anna@Example.com", "Anna", "correct horse"});

    auto uow = app.read();
    const auto user = uow.users().find(id);
    REQUIRE(user);
    REQUIRE(user->email() == "anna@example.com");
    REQUIRE(user->display_name() == "Anna");
    REQUIRE(user->password_hash() == "plain:correct horse");
    REQUIRE(user->password_hash() != "correct horse");
}

TEST_CASE("CreateUser: a used email is a Conflict", "[application]") {
    TestContext app;
    CreateUser create_user{app.transactions, app.ids, app.hasher};
    create_user.execute({"anna@example.com", "Anna", "one"});
    REQUIRE_THROWS_AS(
        create_user.execute({"ANNA@example.com", "Anna 2", "two"}), Conflict);
    REQUIRE(app.database.state().users.size() == 1);
}

TEST_CASE("CreateUser: invalid input stores nothing", "[application]") {
    TestContext app;
    CreateUser create_user{app.transactions, app.ids, app.hasher};
    REQUIRE_THROWS_AS(create_user.execute({"no-at-sign", "Anna", "x"}),
                      smartfi::domain::InvalidEmail);
    REQUIRE_THROWS_AS(create_user.execute({"a@b.at", "  ", "x"}),
                      smartfi::domain::InvalidDisplayName);
    REQUIRE(app.database.state().users.empty());
}
