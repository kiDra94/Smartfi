/**
 * @file    monthly_report_test.cpp
 * @brief   Tests for MonthlyReport
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/reporting/monthly_report.hpp"

#include <catch2/catch_test_macros.hpp>

#include "application/errors.hpp"
#include "application/ledger/book_entry.hpp"
#include "application/testing/test_book.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestBook;
using smartfi::domain::Date;
using smartfi::domain::MemberRole;
using smartfi::domain::Money;

namespace {

struct ReportTest : TestBook {
    MonthlyReport report{transactions, queries};

    void book(const char* date, const char* debit, const char* credit,
              const char* amount) {
        BookEntry{transactions}.execute(
            owner, {book_id,
                    ids.next(),
                    Date::parse(date),
                    "x",
                    {{1, account_id(debit), Money::parse(amount), ""},
                     {2, account_id(credit), -Money::parse(amount), ""}}});
    }
};

}  // namespace

TEST_CASE("MonthlyReport: income and expense per account, net result",
          "[application]") {
    ReportTest t;
    t.book("2026-11-30", "Groceries", "Wallet", "99");  // other month
    t.book("2026-12-01", "Bank", "Salary", "2000");
    t.book("2026-12-02", "Bank", "Other Income", "150");
    t.book("2026-12-03", "Rent", "Bank", "800");
    t.book("2026-12-10", "Groceries", "Wallet", "40");
    t.book("2026-12-24", "Groceries", "Bank", "60.50");
    t.book("2027-01-01", "Rent", "Bank", "800");  // other month

    const auto result = t.report.execute(t.owner, t.book_id, 2026, 12);
    REQUIRE(
        result.income ==
        std::vector<ReportLine>{
            {t.account_id("Other Income"), "Other Income", Money::parse("150")},
            {t.account_id("Salary"), "Salary", Money::parse("2000")}});
    REQUIRE(
        result.expense ==
        std::vector<ReportLine>{
            {t.account_id("Groceries"), "Groceries", Money::parse("100.50")},
            {t.account_id("Rent"), "Rent", Money::parse("800")}});
    REQUIRE(result.total_income == Money::parse("2150"));
    REQUIRE(result.total_expense == Money::parse("900.50"));
    REQUIRE(result.net == Money::parse("1249.50"));
    REQUIRE(result.net == result.total_income - result.total_expense);
    REQUIRE(result.asset_changes ==
            std::vector<ReportLine>{
                {t.account_id("Bank"), "Bank", Money::parse("1289.50")},
                {t.account_id("Wallet"), "Wallet", Money::parse("-40")}});
}

TEST_CASE("MonthlyReport: an empty month", "[application]") {
    ReportTest t;
    const auto result = t.report.execute(t.owner, t.book_id, 2026, 2);
    REQUIRE(result.income.empty());
    REQUIRE(result.expense.empty());
    REQUIRE(result.net == Money::parse("0"));
}

TEST_CASE("MonthlyReport: invalid month, strangers", "[application]") {
    ReportTest t;
    REQUIRE_THROWS_AS(t.report.execute(t.owner, t.book_id, 2026, 13),
                      smartfi::domain::InvalidDate);
    REQUIRE_THROWS_AS(
        t.report.execute(UserContext{t.ids.next()}, t.book_id, 2026, 12),
        Forbidden);
    REQUIRE_NOTHROW(
        t.report.execute(t.member(MemberRole::Viewer), t.book_id, 2026, 12));
}
