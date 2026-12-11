/**
 * @file    test_recurring_entries.hpp
 * @brief   A book with a monthly rent order, for the planning use case tests
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <vector>

#include "application/planning/create_recurring_entry.hpp"
#include "application/testing/test_book.hpp"
#include "domain/planning/recurring_entry.hpp"

namespace smartfi::application::testing {

/// TestBook with "Rent": Rent +800 / Bank -800 on the 1st of every month
/// from 01.01.2027.
struct TestRecurringEntries : TestBook {
    domain::Uuid rent = CreateRecurringEntry{transactions, ids}.execute(
        owner, {book_id, "Rent", lines("800"), monthly("2027-01-01")});

    std::vector<domain::Posting> lines(const char* amount,
                                       const char* expense = "Rent") {
        return {{1, account_id(expense), domain::Money::parse(amount), ""},
                {2, account_id("Bank"), -domain::Money::parse(amount), ""}};
    }

    static domain::RecurrenceSchedule monthly(const char* start) {
        return {domain::Frequency::Monthly, domain::Date::parse(start),
                std::nullopt, 1, domain::DayOfMonth{1}};
    }

    const domain::RecurringEntry& stored(const domain::Uuid& id) {
        return database.state().recurring_entries.at(id).value;
    }
};

}  // namespace smartfi::application::testing
