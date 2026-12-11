/**
 * @file    list_entries_test.cpp
 * @brief   Tests for ListEntries
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/reporting/list_entries.hpp"

#include <catch2/catch_test_macros.hpp>
#include <string>
#include <vector>

#include "application/errors.hpp"
#include "application/ledger/book_entry.hpp"
#include "application/testing/test_book.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestBook;
using smartfi::domain::Date;
using smartfi::domain::MemberRole;
using smartfi::domain::Money;

namespace {

/// Five entries: Billa 01.12., Spar 02.12., Rent 03.12. (bank), Billa 03.12.
/// with memo "milk", Hofer 05.12.
struct ListTest : TestBook {
    ListEntries list{transactions, queries};

    ListTest() {
        add("2026-12-01", "Billa", "Groceries", "Wallet");
        add("2026-12-02", "Spar", "Groceries", "Wallet");
        add("2026-12-03", "Rent December", "Rent", "Bank");
        add("2026-12-03", "Billa", "Groceries", "Wallet", "Milk");
        add("2026-12-05", "Hofer", "Groceries", "Wallet");
    }

    void add(const char* date, const char* text, const char* debit,
             const char* credit, const char* memo = "") {
        BookEntry{transactions}.execute(
            owner, {book_id,
                    ids.next(),
                    Date::parse(date),
                    text,
                    {{1, account_id(debit), Money::parse("10"), memo},
                     {2, account_id(credit), Money::parse("-10"), ""}}});
    }

    std::vector<std::int64_t> numbers(const EntryPage& page) {
        std::vector<std::int64_t> result;
        for (const auto& entry : page.entries) {
            result.push_back(*entry.number());
        }
        return result;
    }
};

}  // namespace

TEST_CASE("ListEntries: newest first", "[application]") {
    ListTest t;
    const auto page = t.list.execute(t.owner, t.book_id);
    REQUIRE(page.total == 5);
    // same date: the higher Belegnummer first
    REQUIRE(t.numbers(page) == std::vector<std::int64_t>{5, 4, 3, 2, 1});
}

TEST_CASE("ListEntries: filters by date, account and text", "[application]") {
    ListTest t;
    EntryFilter filter;
    filter.from = Date::parse("2026-12-02");
    filter.to = Date::parse("2026-12-03");
    REQUIRE(t.numbers(t.list.execute(t.owner, t.book_id, filter)) ==
            std::vector<std::int64_t>{4, 3, 2});

    filter = {};
    filter.account_id = t.account_id("Bank");
    REQUIRE(t.numbers(t.list.execute(t.owner, t.book_id, filter)) ==
            std::vector<std::int64_t>{3});

    filter = {};
    filter.text = "billa";
    REQUIRE(t.numbers(t.list.execute(t.owner, t.book_id, filter)) ==
            std::vector<std::int64_t>{4, 1});
    filter.text = "MILK";  // in a memo
    REQUIRE(t.numbers(t.list.execute(t.owner, t.book_id, filter)) ==
            std::vector<std::int64_t>{4});
}

TEST_CASE("ListEntries: pages with limit and offset", "[application]") {
    ListTest t;
    EntryFilter filter;
    filter.limit = 2;
    REQUIRE(t.numbers(t.list.execute(t.owner, t.book_id, filter)) ==
            std::vector<std::int64_t>{5, 4});
    filter.offset = 2;
    REQUIRE(t.numbers(t.list.execute(t.owner, t.book_id, filter)) ==
            std::vector<std::int64_t>{3, 2});
    filter.offset = 4;
    const auto last = t.list.execute(t.owner, t.book_id, filter);
    REQUIRE(t.numbers(last) == std::vector<std::int64_t>{1});
    REQUIRE(last.total == 5);

    filter.limit = 0;    // clamped to 1
    filter.offset = -3;  // clamped to 0
    REQUIRE(t.numbers(t.list.execute(t.owner, t.book_id, filter)) ==
            std::vector<std::int64_t>{5});
    filter.limit = 10000;  // clamped to 200
    REQUIRE(t.list.execute(t.owner, t.book_id, filter).entries.size() == 5);
}

TEST_CASE("ListEntries: strangers are Forbidden", "[application]") {
    ListTest t;
    REQUIRE(t.list.execute(t.member(MemberRole::Viewer), t.book_id).total == 5);
    REQUIRE_THROWS_AS(t.list.execute(UserContext{t.ids.next()}, t.book_id),
                      Forbidden);
}
