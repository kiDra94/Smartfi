/**
 * @file    list_devices_test.cpp
 * @brief   Tests for ListDevices
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/identity/list_devices.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/identity/create_user.hpp"
#include "application/identity/login.hpp"
#include "application/testing/test_context.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestContext;

TEST_CASE("ListDevices: only the user's own devices", "[application]") {
    TestContext app;
    CreateUser create_user{app.transactions, app.ids, app.hasher};
    const auto anna = create_user.execute({"anna@example.com", "Anna", "a"});
    const auto bob = create_user.execute({"bob@example.com", "Bob", "b"});
    Login login{app.transactions, app.ids, app.hasher, app.tokens};
    login.execute({"anna@example.com", "a", "Phone"});
    login.execute({"anna@example.com", "a", "Laptop"});
    login.execute({"bob@example.com", "b", "Tablet"});

    ListDevices list{app.transactions};
    const auto annas = list.execute(UserContext{anna});
    REQUIRE(annas.size() == 2);
    for (const auto& device : annas) {
        REQUIRE(device.user_id() == anna);
    }
    const auto bobs = list.execute(UserContext{bob});
    REQUIRE(bobs.size() == 1);
    REQUIRE(bobs[0].name() == "Tablet");
    REQUIRE(list.execute(UserContext{app.ids.next()}).empty());
}
