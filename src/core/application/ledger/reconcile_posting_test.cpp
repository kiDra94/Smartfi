/**
 * @file    reconcile_posting_test.cpp
 * @brief   Tests for ReconcilePosting
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/reconcile_posting.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/books/set_lock_date.hpp"
#include "application/errors.hpp"
#include "application/ledger/book_entry.hpp"
#include "application/testing/test_entries.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestEntries;
using smartfi::domain::Date;
using smartfi::domain::MemberRole;

namespace {

struct ReconcileTest : TestEntries {
    ReconcilePosting reconcile{transactions};
    Date day = Date::parse("2026-12-07");

    std::int64_t sync_seq() {
        return database.state().entries.at(billa).sync_seq;
    }
};

}  // namespace

TEST_CASE("ReconcilePosting: sets only reconciled_on and bumps sync_seq",
          "[application]") {
    ReconcileTest t;
    const auto before = t.entry(t.billa);
    const auto seq = t.sync_seq();
    t.reconcile.execute(t.owner, {t.book_id, t.billa, 2, t.day});

    const auto& after = t.entry(t.billa);
    REQUIRE(after.postings()[1].reconciled_on == t.day);
    REQUIRE_FALSE(after.postings()[0].reconciled_on);
    REQUIRE(same_content(after, before));
    REQUIRE(after.number() == before.number());
    REQUIRE(t.sync_seq() > seq);

    t.reconcile.execute(t.owner, {t.book_id, t.billa, 2, std::nullopt});
    REQUIRE_FALSE(t.entry(t.billa).postings()[1].reconciled_on);
}

TEST_CASE("ReconcilePosting: the same date again changes nothing",
          "[application]") {
    ReconcileTest t;
    t.reconcile.execute(t.owner, {t.book_id, t.billa, 2, t.day});
    const auto seq = t.sync_seq();
    t.reconcile.execute(t.owner, {t.book_id, t.billa, 2, t.day});
    REQUIRE(t.sync_seq() == seq);
}

TEST_CASE("ReconcilePosting: allowed in a locked period", "[application]") {
    ReconcileTest t;
    SetLockDate{t.transactions}.execute(t.owner, t.book_id,
                                        Date::parse("2026-12-31"));
    t.reconcile.execute(t.owner, {t.book_id, t.billa, 1, t.day});
    REQUIRE(t.entry(t.billa).postings()[0].reconciled_on == t.day);
}

TEST_CASE("ReconcilePosting: unknown line or entry, viewer", "[application]") {
    ReconcileTest t;
    REQUIRE_THROWS_AS(
        t.reconcile.execute(t.owner, {t.book_id, t.billa, 3, t.day}),
        smartfi::domain::InvalidLineNumber);
    REQUIRE_THROWS_AS(
        t.reconcile.execute(t.owner, {t.book_id, t.ids.next(), 1, t.day}),
        NotFound);
    REQUIRE_THROWS_AS(t.reconcile.execute(t.member(MemberRole::Viewer),
                                          {t.book_id, t.billa, 1, t.day}),
                      Forbidden);
    REQUIRE_FALSE(t.entry(t.billa).postings()[0].reconciled_on);
}
