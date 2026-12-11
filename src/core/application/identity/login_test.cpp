/**
 * @file    login_test.cpp
 * @brief   Tests for Login
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/identity/login.hpp"

#include <catch2/catch_test_macros.hpp>
#include <string>

#include "application/errors.hpp"
#include "application/identity/create_user.hpp"
#include "application/testing/test_context.hpp"

using smartfi::application::CreateUser;
using smartfi::application::InvalidCredentials;
using smartfi::application::Login;
using smartfi::application::testing::TestContext;

namespace {

struct LoginTest {
    TestContext app;
    smartfi::domain::Uuid anna =
        CreateUser{app.transactions, app.ids, app.hasher}.execute(
            {"anna@example.com", "Anna", "secret"});
    Login login{app.transactions, app.ids, app.hasher, app.tokens};
};

std::string message_of(Login& login,
                       const smartfi::application::LoginCommand& command) {
    try {
        login.execute(command);
    } catch (const InvalidCredentials& e) {
        return e.what();
    }
    return "no error";
}

}  // namespace

TEST_CASE("Login: the right password creates a device with a token",
          "[application]") {
    LoginTest t;
    const auto result =
        t.login.execute({"Anna@Example.com", "secret", "Pixel 8"});
    REQUIRE(result.user_id == t.anna);
    REQUIRE(result.token == "token-1");

    auto uow = t.app.read();
    const auto device = uow.devices().find(result.device_id);
    REQUIRE(device);
    REQUIRE(device->user_id() == t.anna);
    REQUIRE(device->name() == "Pixel 8");
    // only the hash is stored, the token itself nowhere
    REQUIRE(device->token_hash() == "hash:token-1");
    REQUIRE(uow.devices().find_by_token_hash(result.token) == std::nullopt);
}

TEST_CASE("Login: every login is a new device with a new token",
          "[application]") {
    LoginTest t;
    const auto phone = t.login.execute({"anna@example.com", "secret", "Phone"});
    const auto laptop =
        t.login.execute({"anna@example.com", "secret", "Laptop"});
    REQUIRE(phone.device_id != laptop.device_id);
    REQUIRE(phone.token != laptop.token);
    REQUIRE(t.app.read().devices().list_for_user(t.anna).size() == 2);
}

TEST_CASE("Login: wrong password and unknown email are the same error",
          "[application]") {
    LoginTest t;
    const std::string wrong_password =
        message_of(t.login, {"anna@example.com", "Secret", "Phone"});
    const std::string unknown_email =
        message_of(t.login, {"bob@example.com", "secret", "Phone"});
    REQUIRE(wrong_password != "no error");
    REQUIRE(wrong_password == unknown_email);
    REQUIRE(message_of(t.login, {"", "", "Phone"}) == wrong_password);
    REQUIRE(t.app.database.state().devices.empty());
}

TEST_CASE("Login: an empty device name stores nothing", "[application]") {
    LoginTest t;
    REQUIRE_THROWS_AS(t.login.execute({"anna@example.com", "secret", " "}),
                      smartfi::domain::InvalidDeviceName);
    REQUIRE(t.app.database.state().devices.empty());
}
