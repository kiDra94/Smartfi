/**
 * @file    error_codes_test.cpp
 * @brief   Tests for error_code
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/error_codes.hpp"

#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

#include "application/errors.hpp"
#include "domain/ledger/journal_entry.hpp"
#include "domain/ledger/posting.hpp"
#include "domain/ledger/posting_policy.hpp"
#include "domain/planning/budget.hpp"

using smartfi::application::error_code;

TEST_CASE("error_code: snake_case names of the errors", "[application]") {
    using namespace smartfi::domain;
    using namespace smartfi::application;
    REQUIRE(error_code(PeriodLocked{"x"}) == "period_locked");
    REQUIRE(error_code(UnbalancedEntry{"x"}) == "unbalanced_entry");
    REQUIRE(error_code(AlreadyReversed{"x"}) == "already_reversed");
    REQUIRE(error_code(BudgetRequiresExpenseAccount{"x"}) ==
            "budget_requires_expense_account");
    REQUIRE(error_code(Conflict{"x"}) == "conflict");
    REQUIRE(error_code(NotFound{"x"}) == "not_found");
    REQUIRE(error_code(Forbidden{"x"}) == "forbidden");
    REQUIRE(error_code(InvalidCredentials{"x"}) == "invalid_credentials");
}

TEST_CASE("error_code: unknown errors", "[application]") {
    REQUIRE(error_code(smartfi::domain::DomainError{"x"}) == "invalid");
    REQUIRE(error_code(std::runtime_error{"x"}) == "internal_error");
}
