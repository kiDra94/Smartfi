/**
 * @file    test_entries.hpp
 * @brief   A book with one booked entry, for the entry use case tests
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include "application/ledger/book_entry.hpp"
#include "application/testing/test_book.hpp"

namespace smartfi::application::testing {

/// TestBook with "Billa": Groceries +12.50 / Wallet -12.50 on 05.12.2026,
/// Belegnummer 1.
struct TestEntries : TestBook {
    domain::Uuid billa = ids.next();

    TestEntries() {
        BookEntry{transactions}.execute(
            owner,
            {book_id,
             billa,
             domain::Date::from_ymd(2026, 12, 5),
             "Billa",
             {{1, account_id("Groceries"), domain::Money::parse("12.50"), ""},
              {2, account_id("Wallet"), domain::Money::parse("-12.50"), ""}}});
    }

    const domain::JournalEntry& entry(const domain::Uuid& id) {
        return database.state().entries.at(id).value;
    }

    std::size_t stored() { return database.state().entries.size(); }
};

}  // namespace smartfi::application::testing
