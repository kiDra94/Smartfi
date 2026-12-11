/**
 * @file    budget_test.cpp
 * @brief   Tests for the Budget aggregate
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/planning/budget.hpp"

#include "domain/planning/budget_repository.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <optional>
#include <string>
#include <type_traits>

using smartfi::domain::Budget;
using smartfi::domain::BudgetPeriod;
using smartfi::domain::BudgetRepository;
using smartfi::domain::Date;
using smartfi::domain::DateRange;
using smartfi::domain::DomainError;
using smartfi::domain::InvalidBudget;
using smartfi::domain::Money;
using smartfi::domain::Uuid;

namespace {

class FakeBudgetRepository : public BudgetRepository {
  public:
    std::optional<Budget> find(const Uuid&, const Uuid&) override {
        return std::nullopt;
    }
    std::vector<Budget> list(const Uuid&) override { return {}; }
    void add(const Budget&) override {}
    bool save(const Budget&, std::int32_t) override { return true; }
};

const Uuid kBudget = Uuid::parse("00000000-0000-7000-8000-000000000001");
const Uuid kBook = Uuid::parse("00000000-0000-7000-8000-000000000002");
const Uuid kGroceries = Uuid::parse("00000000-0000-7000-8000-000000000003");

Date d(const std::string& text) {
    return Date::parse(text);
}

Budget budget(BudgetPeriod period = BudgetPeriod::Monthly,
              const char* amount = "400", const char* from = "2026-01-01",
              std::optional<Date> to = std::nullopt) {
    return Budget::create(kBudget, kBook, kGroceries, period,
                          Money::parse(amount), d(from), to);
}

}  // namespace

TEST_CASE("Budget: create keeps the values", "[domain]") {
    const Budget b =
        budget(BudgetPeriod::Yearly, "4800", "2026-01-01", d("2026-12-31"));
    REQUIRE(b.id() == kBudget);
    REQUIRE(b.book_id() == kBook);
    REQUIRE(b.account_id() == kGroceries);
    REQUIRE(b.period() == BudgetPeriod::Yearly);
    REQUIRE(b.amount() == Money::parse("4800"));
    REQUIRE(b.valid_from() == d("2026-01-01"));
    REQUIRE(b.valid_to() == d("2026-12-31"));
    REQUIRE_FALSE(b.is_deleted());
    REQUIRE(b.version() == 1);
}

TEST_CASE("Budget: an amount of 0 or below throws", "[domain]") {
    const std::string amount = GENERATE("0", "-0.01", "-400");
    CAPTURE(amount);
    REQUIRE_THROWS_AS(budget(BudgetPeriod::Monthly, amount.c_str()),
                      InvalidBudget);
    REQUIRE_THROWS_AS(budget(BudgetPeriod::Monthly, amount.c_str()),
                      DomainError);
}

TEST_CASE("Budget: valid_to before valid_from throws", "[domain]") {
    REQUIRE_THROWS_AS(
        budget(BudgetPeriod::Monthly, "400", "2026-02-01", d("2026-01-31")),
        InvalidBudget);
    REQUIRE_NOTHROW(
        budget(BudgetPeriod::Monthly, "400", "2026-02-01", d("2026-02-01")));
}

TEST_CASE("Budget: period_range is the month of the date", "[domain]") {
    const Budget b = budget(BudgetPeriod::Monthly);
    REQUIRE(b.period_range(d("2026-02-14")) ==
            DateRange{d("2026-02-01"), d("2026-02-28")});
    REQUIRE(b.period_range(d("2028-02-01")) ==
            DateRange{d("2028-02-01"), d("2028-02-29")});
    REQUIRE(b.period_range(d("2026-12-31")) ==
            DateRange{d("2026-12-01"), d("2026-12-31")});
}

TEST_CASE("Budget: period_range is the year of the date", "[domain]") {
    const Budget b = budget(BudgetPeriod::Yearly);
    REQUIRE(b.period_range(d("2026-07-15")) ==
            DateRange{d("2026-01-01"), d("2026-12-31")});
    REQUIRE(b.period_range(d("2027-01-01")) ==
            DateRange{d("2027-01-01"), d("2027-12-31")});
}

TEST_CASE("Budget: is_valid_on", "[domain]") {
    const Budget open_end = budget(BudgetPeriod::Monthly, "400", "2026-03-01");
    REQUIRE_FALSE(open_end.is_valid_on(d("2026-02-28")));
    REQUIRE(open_end.is_valid_on(d("2026-03-01")));
    REQUIRE(open_end.is_valid_on(d("2099-12-31")));

    const Budget limited =
        budget(BudgetPeriod::Monthly, "400", "2026-03-01", d("2026-06-30"));
    REQUIRE(limited.is_valid_on(d("2026-06-30")));
    REQUIRE_FALSE(limited.is_valid_on(d("2026-07-01")));
}

TEST_CASE("Budget: change follows the rules of create", "[domain]") {
    Budget b = budget();
    b.change(Money::parse("450"), d("2026-02-01"), d("2026-12-31"));
    REQUIRE(b.amount() == Money::parse("450"));
    REQUIRE(b.valid_from() == d("2026-02-01"));
    REQUIRE(b.valid_to() == d("2026-12-31"));
    REQUIRE(b.version() == 2);

    REQUIRE_THROWS_AS(
        b.change(Money::parse("0"), d("2026-02-01"), std::nullopt),
        InvalidBudget);
    REQUIRE_THROWS_AS(
        b.change(Money::parse("10"), d("2026-02-01"), d("2026-01-01")),
        InvalidBudget);
    REQUIRE(b.amount() == Money::parse("450"));
    REQUIRE(b.version() == 2);
}

TEST_CASE("Budget: remove once", "[domain]") {
    Budget b = budget();
    b.remove();
    REQUIRE(b.is_deleted());
    REQUIRE(b.version() == 2);
    b.remove();
    REQUIRE(b.version() == 2);
}

TEST_CASE("BudgetRepository: is an interface that can be implemented",
          "[domain]") {
    STATIC_REQUIRE(std::is_abstract_v<BudgetRepository>);
    STATIC_REQUIRE_FALSE(std::is_abstract_v<FakeBudgetRepository>);
    FakeBudgetRepository repository;
    REQUIRE(repository.list(kBook).empty());
}
