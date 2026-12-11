/**
 * @file    set_lock_date_test.cpp
 * @brief   Tests for SetLockDate
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/books/set_lock_date.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <optional>

#include "application/books/create_book.hpp"
#include "application/errors.hpp"
#include "application/testing/test_context.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestContext;
using smartfi::domain::Date;
using smartfi::domain::MemberRole;

namespace {

struct LockTest {
    TestContext app;
    UserContext owner{app.ids.next()};
    smartfi::domain::Uuid book_id =
        CreateBook{app.transactions, app.ids}.execute(owner, {"Home"});
    SetLockDate lock{app.transactions};

    UserContext member(MemberRole role) {
        const UserContext user{app.ids.next()};
        app.database.state().members[{book_id, user.user_id}] = {role};
        return user;
    }

    std::optional<Date> locked_until() {
        return app.read().books().find(book_id)->locked_until();
    }
};

}  // namespace

TEST_CASE("SetLockDate: owner and accountant may lock", "[application]") {
    LockTest t;
    t.lock.execute(t.owner, t.book_id, Date::parse("2026-10-31"));
    REQUIRE(t.locked_until() == Date::parse("2026-10-31"));
    t.lock.execute(t.member(MemberRole::Accountant), t.book_id,
                   Date::parse("2026-11-30"));
    REQUIRE(t.locked_until() == Date::parse("2026-11-30"));
}

TEST_CASE("SetLockDate: editor and viewer are Forbidden", "[application]") {
    LockTest t;
    const MemberRole role = GENERATE(MemberRole::Editor, MemberRole::Viewer);
    REQUIRE_THROWS_AS(
        t.lock.execute(t.member(role), t.book_id, Date::parse("2026-11-30")),
        Forbidden);
    REQUIRE_FALSE(t.locked_until());
}

TEST_CASE("SetLockDate: the lock date only moves forward", "[application]") {
    LockTest t;
    t.lock.execute(t.owner, t.book_id, Date::parse("2026-11-30"));
    REQUIRE_THROWS_AS(
        t.lock.execute(t.owner, t.book_id, Date::parse("2026-10-31")),
        smartfi::domain::LockDateMovesBackward);
    REQUIRE(t.locked_until() == Date::parse("2026-11-30"));
}
