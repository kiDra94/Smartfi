/**
 * @file    revoke_device_test.cpp
 * @brief   Tests for RevokeDevice
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/identity/revoke_device.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/identity/create_user.hpp"
#include "application/identity/login.hpp"
#include "application/testing/test_context.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestContext;

namespace {

struct RevokeTest {
    TestContext app;
    CreateUser create_user{app.transactions, app.ids, app.hasher};
    UserContext anna{create_user.execute({"anna@example.com", "Anna", "a"})};
    UserContext bob{create_user.execute({"bob@example.com", "Bob", "b"})};
    Login login{app.transactions, app.ids, app.hasher, app.tokens};
    smartfi::domain::Uuid annas_phone =
        login.execute({"anna@example.com", "a", "Phone"}).device_id;
    RevokeDevice revoke{app.transactions};

    bool revoked() {
        return app.read().devices().find(annas_phone)->is_revoked();
    }
};

}  // namespace

TEST_CASE("RevokeDevice: the owner revokes their device", "[application]") {
    RevokeTest t;
    t.revoke.execute(t.anna, t.annas_phone);
    REQUIRE(t.revoked());
    // a second time changes nothing
    REQUIRE_NOTHROW(t.revoke.execute(t.anna, t.annas_phone));
    REQUIRE(t.revoked());
}

TEST_CASE("RevokeDevice: another user is Forbidden", "[application]") {
    RevokeTest t;
    REQUIRE_THROWS_AS(t.revoke.execute(t.bob, t.annas_phone), Forbidden);
    REQUIRE_FALSE(t.revoked());
}

TEST_CASE("RevokeDevice: an unknown device is NotFound", "[application]") {
    RevokeTest t;
    REQUIRE_THROWS_AS(t.revoke.execute(t.anna, t.app.ids.next()), NotFound);
}
