/**
 * @file    authenticate_token_test.cpp
 * @brief   Tests for AuthenticateToken
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/identity/authenticate_token.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/identity/create_user.hpp"
#include "application/identity/login.hpp"
#include "application/identity/revoke_device.hpp"
#include "application/testing/test_context.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestContext;

TEST_CASE("AuthenticateToken: a valid token gives user and device",
          "[application]") {
    TestContext app;
    const auto anna = CreateUser{app.transactions, app.ids, app.hasher}.execute(
        {"anna@example.com", "Anna", "secret"});
    const auto login =
        Login{app.transactions, app.ids, app.hasher, app.tokens}.execute(
            {"anna@example.com", "secret", "Phone"});

    AuthenticateToken authenticate{app.transactions, app.tokens};
    const AuthenticatedDevice result = authenticate.execute(login.token);
    REQUIRE(result.user.user_id == anna);
    REQUIRE(result.device_id == login.device_id);
}

TEST_CASE("AuthenticateToken: unknown and revoked tokens are rejected",
          "[application]") {
    TestContext app;
    CreateUser{app.transactions, app.ids, app.hasher}.execute(
        {"anna@example.com", "Anna", "secret"});
    Login login{app.transactions, app.ids, app.hasher, app.tokens};
    const auto phone = login.execute({"anna@example.com", "secret", "Phone"});
    const auto laptop = login.execute({"anna@example.com", "secret", "Laptop"});

    AuthenticateToken authenticate{app.transactions, app.tokens};
    REQUIRE_THROWS_AS(authenticate.execute("token-99"), InvalidCredentials);
    REQUIRE_THROWS_AS(authenticate.execute(""), InvalidCredentials);
    // the hash itself is no token
    REQUIRE_THROWS_AS(authenticate.execute("hash:" + phone.token),
                      InvalidCredentials);

    const auto anna = authenticate.execute(phone.token).user;
    RevokeDevice{app.transactions}.execute(anna, phone.device_id);
    REQUIRE_THROWS_AS(authenticate.execute(phone.token), InvalidCredentials);
    // the other device still works
    REQUIRE(authenticate.execute(laptop.token).device_id == laptop.device_id);
}
