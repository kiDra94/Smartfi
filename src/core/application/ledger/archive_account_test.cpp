/**
 * @file    archive_account_test.cpp
 * @brief   Tests for ArchiveAccount
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/archive_account.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/testing/test_book.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestBook;
using smartfi::domain::MemberRole;

TEST_CASE("ArchiveAccount: archives once", "[application]") {
    TestBook t;
    ArchiveAccount archive{t.transactions};
    const auto wallet = t.account_id("Wallet");
    archive.execute(t.owner, t.book_id, wallet);
    REQUIRE(t.account("Wallet").is_archived());
    REQUIRE(t.account("Wallet").version() == 2);
    archive.execute(t.owner, t.book_id, wallet);
    REQUIRE(t.account("Wallet").version() == 2);
}

TEST_CASE("ArchiveAccount: viewer and unknown account", "[application]") {
    TestBook t;
    ArchiveAccount archive{t.transactions};
    REQUIRE_THROWS_AS(archive.execute(t.member(MemberRole::Viewer), t.book_id,
                                      t.account_id("Wallet")),
                      Forbidden);
    REQUIRE_THROWS_AS(archive.execute(t.owner, t.book_id, t.ids.next()),
                      NotFound);
    REQUIRE_FALSE(t.account("Wallet").is_archived());
}
