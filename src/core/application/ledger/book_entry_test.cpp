/**
 * @file    book_entry_test.cpp
 * @brief   Tests for BookEntry
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/book_entry.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "application/books/set_lock_date.hpp"
#include "application/errors.hpp"
#include "application/ledger/archive_account.hpp"
#include "application/testing/test_book.hpp"
#include "domain/ledger/posting_policy.hpp"

using namespace smartfi::application;
using smartfi::application::testing::TestBook;
using smartfi::domain::Date;
using smartfi::domain::JournalEntry;
using smartfi::domain::MemberRole;
using smartfi::domain::Money;

namespace {

struct BookEntryTest : TestBook {
    BookEntry book_entry{transactions};

    BookEntryCommand groceries(const char* amount = "12.50",
                               const char* date = "2026-12-08") {
        return {book_id,
                ids.next(),
                Date::parse(date),
                "Billa",
                {{1, account_id("Groceries"), Money::parse(amount), ""},
                 {2, account_id("Wallet"), -Money::parse(amount), ""}}};
    }

    std::size_t stored() { return database.state().entries.size(); }
};

}  // namespace

TEST_CASE("BookEntry: stores the entry with the next Belegnummer",
          "[application]") {
    BookEntryTest t;
    const auto first = t.groceries();
    const auto result = t.book_entry.execute(t.owner, first);
    REQUIRE(result.id == first.id);
    REQUIRE(result.number == 1);
    REQUIRE(result.created);
    REQUIRE(t.book_entry.execute(t.owner, t.groceries()).number == 2);
    REQUIRE(t.book_entry.execute(t.owner, t.groceries()).number == 3);

    const JournalEntry stored = t.database.state().entries.at(first.id).value;
    REQUIRE(stored.number() == 1);
    REQUIRE(stored.description() == "Billa");
    REQUIRE(stored.postings() == first.postings);
}

TEST_CASE("BookEntry: the same id and content again is no new entry",
          "[application]") {
    BookEntryTest t;
    const auto command = t.groceries();
    t.book_entry.execute(t.owner, command);
    t.book_entry.execute(t.owner, t.groceries());

    const auto again = t.book_entry.execute(t.owner, command);
    REQUIRE_FALSE(again.created);
    REQUIRE(again.number == 1);
    REQUIRE(t.stored() == 2);
    REQUIRE(t.database.state().books.at(t.book_id).next_entry_number == 3);
}

TEST_CASE("BookEntry: the same id with other content is a Conflict",
          "[application]") {
    BookEntryTest t;
    auto command = t.groceries();
    t.book_entry.execute(t.owner, command);
    SECTION("other amount") {
        command.postings[0].amount = Money::parse("13");
        command.postings[1].amount = Money::parse("-13");
    }
    SECTION("other description") {
        command.description = "Spar";
    }
    SECTION("other date") {
        command.date = Date::parse("2026-12-07");
    }
    SECTION("other memo") {
        command.postings[0].memo = "milk";
    }
    REQUIRE_THROWS_AS(t.book_entry.execute(t.owner, command), Conflict);
    REQUIRE(t.stored() == 1);
}

TEST_CASE("BookEntry: domain errors are passed through", "[application]") {
    BookEntryTest t;
    auto command = t.groceries();
    SECTION("unbalanced") {
        command.postings[1].amount = Money::parse("-12");
        REQUIRE_THROWS_AS(t.book_entry.execute(t.owner, command),
                          smartfi::domain::UnbalancedEntry);
    }
    SECTION("unknown account") {
        command.postings[1].account_id = t.ids.next();
        REQUIRE_THROWS_AS(t.book_entry.execute(t.owner, command),
                          smartfi::domain::UnknownAccount);
    }
    SECTION("archived account") {
        ArchiveAccount{t.transactions}.execute(t.owner, t.book_id,
                                               t.account_id("Wallet"));
        REQUIRE_THROWS_AS(t.book_entry.execute(t.owner, command),
                          smartfi::domain::AccountArchived);
    }
    SECTION("locked period") {
        SetLockDate{t.transactions}.execute(t.owner, t.book_id,
                                            Date::parse("2026-12-08"));
        REQUIRE_THROWS_AS(t.book_entry.execute(t.owner, command),
                          smartfi::domain::PeriodLocked);
    }
    REQUIRE(t.stored() == 0);
    // a failed entry uses no Belegnummer
    auto next = t.groceries("1", "2026-12-09");
    next.postings[1].account_id = t.account_id("Bank");
    REQUIRE(t.book_entry.execute(t.owner, next).number == 1);
}

TEST_CASE("BookEntry: viewer is Forbidden, editor may book", "[application]") {
    BookEntryTest t;
    REQUIRE_THROWS_AS(
        t.book_entry.execute(t.member(MemberRole::Viewer), t.groceries()),
        Forbidden);
    REQUIRE(t.stored() == 0);
    REQUIRE(t.book_entry.execute(t.member(MemberRole::Editor), t.groceries())
                .created);
}

TEST_CASE("same_content: ignores only the Belegnummer", "[application]") {
    BookEntryTest t;
    const auto command = t.groceries();
    const JournalEntry entry =
        JournalEntry::create(command.id, command.book_id, command.date,
                             command.description, command.postings);
    REQUIRE(same_content(entry, entry.numbered(5)));
    REQUIRE(same_content(entry, entry.reconciled(1, command.date)));
    REQUIRE_FALSE(same_content(entry, entry.with_external_ref("x")));
    REQUIRE_FALSE(
        same_content(entry, entry.make_reversal(command.id, command.date)));
}
