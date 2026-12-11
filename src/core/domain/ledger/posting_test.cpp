/**
 * @file    posting_test.cpp
 * @brief   Tests for Posting and check_postings
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/ledger/posting.hpp"

#include <catch2/catch_test_macros.hpp>
#include <vector>

using smartfi::domain::check_postings;
using smartfi::domain::InvalidLineNumber;
using smartfi::domain::Money;
using smartfi::domain::Posting;
using smartfi::domain::TooFewPostings;
using smartfi::domain::UnbalancedEntry;
using smartfi::domain::Uuid;
using smartfi::domain::ZeroPosting;

namespace {

const Uuid kA = Uuid::parse("00000000-0000-7000-8000-000000000001");
const Uuid kB = Uuid::parse("00000000-0000-7000-8000-000000000002");

Money m(const char* text) {
    return Money::parse(text);
}

}  // namespace

TEST_CASE("check_postings: balanced lines pass", "[domain]") {
    REQUIRE_NOTHROW(
        check_postings({{1, kA, m("5"), ""}, {2, kB, m("-5"), ""}}));
    REQUIRE_NOTHROW(check_postings({{1, kA, m("10"), "10 %"},
                                    {2, kA, m("5"), "20 %"},
                                    {3, kB, m("-15"), ""}}));
}

TEST_CASE("check_postings: each rule has its error", "[domain]") {
    REQUIRE_THROWS_AS(check_postings({}), TooFewPostings);
    REQUIRE_THROWS_AS(check_postings({{1, kA, m("5"), ""}}), TooFewPostings);
    REQUIRE_THROWS_AS(
        check_postings({{1, kA, m("0"), ""}, {2, kB, m("0"), ""}}),
        ZeroPosting);
    REQUIRE_THROWS_AS(
        check_postings({{0, kA, m("5"), ""}, {1, kB, m("-5"), ""}}),
        InvalidLineNumber);
    REQUIRE_THROWS_AS(
        check_postings({{2, kA, m("5"), ""}, {2, kB, m("-5"), ""}}),
        InvalidLineNumber);
    REQUIRE_THROWS_AS(
        check_postings({{1, kA, m("5"), ""}, {2, kB, m("-4.99"), ""}}),
        UnbalancedEntry);
}

TEST_CASE("check_postings: the order of the checks", "[domain]") {
    // a 0 amount is reported before an unbalanced sum
    REQUIRE_THROWS_AS(
        check_postings({{1, kA, m("5"), ""}, {2, kB, m("0"), ""}}),
        ZeroPosting);
    // a duplicate line number is reported before an unbalanced sum
    REQUIRE_THROWS_AS(
        check_postings({{1, kA, m("5"), ""}, {1, kB, m("-4"), ""}}),
        InvalidLineNumber);
}

TEST_CASE("Posting: equality", "[domain]") {
    REQUIRE(Posting{1, kA, m("5"), "x"} == Posting{1, kA, m("5"), "x"});
    REQUIRE_FALSE(Posting{1, kA, m("5"), "x"} == Posting{1, kA, m("5"), "y"});
}
