/**
 * @file    in_memory_reporting_queries_test.cpp
 * @brief   Tests for InMemoryReportingQueries
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/testing/in_memory_reporting_queries.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/testing/test_entries.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestEntries;
using smartfi::domain::Date;
using smartfi::domain::Money;

TEST_CASE("InMemoryReportingQueries: sums per account in a range",
          "[application]") {
    TestEntries t;  // Billa 12.50 on 05.12.2026
    const auto groceries = t.account_id("Groceries");
    const auto all =
        t.queries.sums(t.book_id, std::nullopt, Date::parse("2026-12-31"));
    REQUIRE(all.size() == 2);
    for (const auto& sum : all) {
        REQUIRE(sum.sum == (sum.account_id == groceries
                                ? Money::parse("12.50")
                                : Money::parse("-12.50")));
    }
    REQUIRE(t.queries.sums(t.book_id, std::nullopt, Date::parse("2026-12-04"))
                .empty());
    REQUIRE(t.queries
                .sums(t.book_id, Date::parse("2026-12-06"),
                      Date::parse("2026-12-31"))
                .empty());
    REQUIRE(
        t.queries.sums(t.ids.next(), std::nullopt, Date::parse("2027-01-01"))
            .empty());
}

TEST_CASE("InMemoryReportingQueries: list_entries filters and pages",
          "[application]") {
    TestEntries t;
    EntryFilter filter;
    filter.text = "BIL";
    REQUIRE(t.queries.list_entries(t.book_id, filter).total == 1);
    filter.text = "spar";
    REQUIRE(t.queries.list_entries(t.book_id, filter).total == 0);
    filter = {};
    filter.offset = 1;
    const auto page = t.queries.list_entries(t.book_id, filter);
    REQUIRE(page.total == 1);
    REQUIRE(page.entries.empty());
}

TEST_CASE("InMemoryReportingQueries: postings of some accounts",
          "[application]") {
    TestEntries t;
    const auto wallet = t.account_id("Wallet");
    const auto rows = t.queries.postings_of(t.book_id, {wallet});
    REQUIRE(rows.size() == 1);
    REQUIRE(rows[0].entry_id == t.billa);
    REQUIRE(rows[0].account_id == wallet);
    REQUIRE(rows[0].amount == Money::parse("-12.50"));
    REQUIRE(rows[0].description == "Billa");
    REQUIRE_FALSE(rows[0].external_ref);
    REQUIRE(t.queries.postings_of(t.book_id, {t.account_id("Bank")}).empty());
    REQUIRE(
        t.queries.postings_of(t.book_id, {wallet, t.account_id("Groceries")})
            .size() == 2);
}
