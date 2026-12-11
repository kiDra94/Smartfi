/**
 * @file    in_memory_sync_queries_test.cpp
 * @brief   Tests for InMemorySyncQueries
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/testing/in_memory_sync_queries.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/testing/test_entries.hpp"

using smartfi::application::testing::TestEntries;

TEST_CASE("InMemorySyncQueries: an unknown book has no changes",
          "[application]") {
    TestEntries t;
    const auto none = t.sync_queries.changes_since(t.ids.next(), 0);
    REQUIRE(none.cursor == 0);
    REQUIRE_FALSE(none.book);
    REQUIRE(none.entries.empty());
}

TEST_CASE("InMemorySyncQueries: the cursor is the book's sync_seq",
          "[application]") {
    TestEntries t;  // CreateBook (1), Billa (2)
    const auto all = t.sync_queries.changes_since(t.book_id, 0);
    REQUIRE(all.cursor == 2);
    REQUIRE(all.entries.size() == 1);
    REQUIRE(t.sync_queries.changes_since(t.book_id, 1).entries.size() == 1);
    REQUIRE(t.sync_queries.changes_since(t.book_id, 2).entries.empty());
}
