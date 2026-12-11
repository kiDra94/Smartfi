/**
 * @file    authorization_test.cpp
 * @brief   Tests for require_role
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/authorization.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/testing/in_memory_unit_of_work.hpp"
#include "application/testing/sequential_id_generator.hpp"
#include "domain/identity/book.hpp"
#include "domain/shared/account_name.hpp"

using smartfi::application::Forbidden;
using smartfi::application::UserContext;
using smartfi::application::testing::InMemoryDatabase;
using smartfi::application::testing::InMemoryUnitOfWork;
using smartfi::application::testing::Row;
using smartfi::application::testing::SequentialIdGenerator;
using smartfi::domain::AccountName;
using smartfi::domain::Book;
using smartfi::domain::MemberRole;

namespace {

const auto kOwner = SequentialIdGenerator::id(1);
const auto kEditor = SequentialIdGenerator::id(2);
const auto kViewer = SequentialIdGenerator::id(3);
const auto kStranger = SequentialIdGenerator::id(4);
const auto kBook = SequentialIdGenerator::id(10);

/// A book with an owner, an editor and a viewer.
InMemoryDatabase book_with_members() {
    InMemoryDatabase database;
    InMemoryUnitOfWork uow{database};
    uow.books().add(Book::create(kBook, AccountName{"Household"}), kOwner);
    uow.commit();
    auto& members = database.state().members;
    members[{kBook, kEditor}] = Row<MemberRole>{MemberRole::Editor};
    members[{kBook, kViewer}] = Row<MemberRole>{MemberRole::Viewer};
    return database;
}

void require(InMemoryDatabase& database, const smartfi::domain::Uuid& user,
             MemberRole role) {
    InMemoryUnitOfWork uow{database};
    smartfi::application::require_role(uow, UserContext{user}, kBook, role);
}

}  // namespace

TEST_CASE("require_role: an owner may do everything", "[application]") {
    InMemoryDatabase database = book_with_members();
    REQUIRE_NOTHROW(require(database, kOwner, MemberRole::Owner));
    REQUIRE_NOTHROW(require(database, kOwner, MemberRole::Accountant));
    REQUIRE_NOTHROW(require(database, kOwner, MemberRole::Viewer));
}

TEST_CASE("require_role: an editor may book but not lock", "[application]") {
    InMemoryDatabase database = book_with_members();
    REQUIRE_NOTHROW(require(database, kEditor, MemberRole::Editor));
    REQUIRE_NOTHROW(require(database, kEditor, MemberRole::Viewer));
    REQUIRE_THROWS_AS(require(database, kEditor, MemberRole::Accountant),
                      Forbidden);
    REQUIRE_THROWS_AS(require(database, kEditor, MemberRole::Owner), Forbidden);
}

TEST_CASE("require_role: a viewer may only read", "[application]") {
    InMemoryDatabase database = book_with_members();
    REQUIRE_NOTHROW(require(database, kViewer, MemberRole::Viewer));
    REQUIRE_THROWS_AS(require(database, kViewer, MemberRole::Editor),
                      Forbidden);
}

TEST_CASE("require_role: no member, or no book, is Forbidden",
          "[application]") {
    InMemoryDatabase database = book_with_members();
    REQUIRE_THROWS_AS(require(database, kStranger, MemberRole::Viewer),
                      Forbidden);
    InMemoryUnitOfWork uow{database};
    REQUIRE_THROWS_AS(smartfi::application::require_role(
                          uow, UserContext{kOwner},
                          SequentialIdGenerator::id(99), MemberRole::Viewer),
                      Forbidden);
}
