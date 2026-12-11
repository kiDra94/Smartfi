/**
 * @file    in_memory_unit_of_work_test.cpp
 * @brief   Tests for InMemoryUnitOfWork
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/testing/in_memory_unit_of_work.hpp"

#include <catch2/catch_test_macros.hpp>
#include <type_traits>

#include "application/testing/sequential_id_generator.hpp"

using smartfi::application::testing::InMemoryDatabase;
using smartfi::application::testing::InMemoryUnitOfWork;
using smartfi::application::testing::InMemoryUnitOfWorkFactory;
using smartfi::application::testing::SequentialIdGenerator;
using smartfi::domain::Account;
using smartfi::domain::AccountName;
using smartfi::domain::AccountSubtype;
using smartfi::domain::AccountType;
using smartfi::domain::Book;
using smartfi::domain::Budget;
using smartfi::domain::BudgetPeriod;
using smartfi::domain::Date;
using smartfi::domain::Device;
using smartfi::domain::JournalEntry;
using smartfi::domain::MemberRole;
using smartfi::domain::Money;
using smartfi::domain::User;
using smartfi::domain::Uuid;

namespace {

Uuid id(std::uint64_t n) {
    return SequentialIdGenerator::id(n);
}

const Uuid kUser = id(1);
const Uuid kBook = id(10);
const Uuid kOtherBook = id(11);
const Uuid kBank = id(20);
const Uuid kFood = id(21);
const Uuid kOtherBank = id(22);

Account account(Uuid account_id, Uuid book_id, const char* name,
                AccountType type, AccountSubtype subtype) {
    return Account::open(account_id, book_id, AccountName{name}, type, subtype);
}

/// Two books with one account pair each, committed.
InMemoryDatabase two_books() {
    InMemoryDatabase database;
    InMemoryUnitOfWork uow{database};
    uow.books().add(Book::create(kBook, AccountName{"Household"}), kUser);
    uow.books().add(Book::create(kOtherBook, AccountName{"Company"}), kUser);
    uow.accounts().add(account(kBank, kBook, "Bank", AccountType::Asset,
                               AccountSubtype::Bank));
    uow.accounts().add(account(kFood, kBook, "Food", AccountType::Expense,
                               AccountSubtype::General));
    uow.accounts().add(account(kOtherBank, kOtherBook, "Bank",
                               AccountType::Asset, AccountSubtype::Bank));
    uow.commit();
    return database;
}

JournalEntry groceries(Uuid entry_id, const char* amount = "12.50") {
    return JournalEntry::create(entry_id, kBook, Date::parse("2026-12-08"),
                                "Billa",
                                {{1, kFood, Money::parse(amount), ""},
                                 {2, kBank, -Money::parse(amount), ""}});
}

}  // namespace

TEST_CASE("InMemoryUnitOfWork: implements the port", "[application]") {
    STATIC_REQUIRE_FALSE(std::is_abstract_v<InMemoryUnitOfWork>);
    STATIC_REQUIRE_FALSE(std::is_abstract_v<InMemoryUnitOfWorkFactory>);
}

TEST_CASE("InMemoryUnitOfWork: one sync_seq per book and commit",
          "[application]") {
    InMemoryDatabase database = two_books();
    const auto& state = database.state();
    // the first commit wrote to both books: each has its own counter
    REQUIRE(state.books.at(kBook).current_sync_seq == 1);
    REQUIRE(state.books.at(kOtherBook).current_sync_seq == 1);
    REQUIRE(state.books.at(kBook).sync_seq == 1);
    REQUIRE(state.members.at({kBook, kUser}).sync_seq == 1);
    REQUIRE(state.accounts.at(kBank).sync_seq == 1);
    REQUIRE(state.accounts.at(kOtherBank).sync_seq == 1);

    {
        InMemoryUnitOfWork uow{database};
        uow.entries().add(groceries(id(100)));
        uow.entries().add(groceries(id(101)));
        Account bank = *uow.accounts().find(kBook, kBank);
        bank.rename(AccountName{"Giro"});
        REQUIRE(uow.accounts().save(bank, 1));
        uow.commit();
    }
    // all writes of the second commit share sync_seq 2; the other book and
    // the rows that were not written keep theirs
    REQUIRE(state.books.at(kBook).current_sync_seq == 2);
    REQUIRE(state.entries.at(id(100)).sync_seq == 2);
    REQUIRE(state.entries.at(id(101)).sync_seq == 2);
    REQUIRE(state.accounts.at(kBank).sync_seq == 2);
    REQUIRE(state.accounts.at(kFood).sync_seq == 1);
    REQUIRE(state.books.at(kOtherBook).current_sync_seq == 1);
    REQUIRE(state.accounts.at(kOtherBank).sync_seq == 1);
}

TEST_CASE("InMemoryUnitOfWork: a commit without writes uses no sync_seq",
          "[application]") {
    InMemoryDatabase database = two_books();
    InMemoryUnitOfWork uow{database};
    REQUIRE(uow.books().find(kBook));
    uow.commit();
    REQUIRE(database.state().books.at(kBook).current_sync_seq == 1);
}

TEST_CASE("InMemoryUnitOfWork: gapless entry numbers per book",
          "[application]") {
    InMemoryDatabase database = two_books();
    InMemoryUnitOfWork uow{database};
    REQUIRE(uow.entries().add(groceries(id(100))) == 1);
    REQUIRE(uow.entries().add(groceries(id(101))) == 2);
    REQUIRE(uow.entries().add(JournalEntry::create(
                id(102), kOtherBook, Date::parse("2026-12-08"), "Fee",
                {{1, kOtherBank, Money::parse("-1"), ""},
                 {2, kOtherBank, Money::parse("1"), ""}})) == 1);
    REQUIRE(uow.entries().add(groceries(id(103))) == 3);
    REQUIRE(uow.entries().find(kBook, id(101))->number() == 2);
}

TEST_CASE("InMemoryUnitOfWork: without commit nothing is stored",
          "[application]") {
    InMemoryDatabase database = two_books();
    {
        InMemoryUnitOfWork uow{database};
        REQUIRE(uow.entries().add(groceries(id(100))) == 1);
        uow.accounts().add(account(id(23), kBook, "Wallet", AccountType::Asset,
                                   AccountSubtype::Cash));
        uow.books().add(Book::create(id(12), AccountName{"New"}), kUser);
        // inside the transaction the writes are visible
        REQUIRE(uow.entries().find(kBook, id(100)));
    }  // rolled back
    const auto& state = database.state();
    REQUIRE(state.entries.empty());
    REQUIRE_FALSE(state.accounts.contains(id(23)));
    REQUIRE_FALSE(state.books.contains(id(12)));
    REQUIRE(state.books.at(kBook).current_sync_seq == 1);

    // the rolled back entry left no gap in the numbers
    InMemoryUnitOfWork uow{database};
    REQUIRE(uow.entries().add(groceries(id(101))) == 1);
}

TEST_CASE("InMemoryUnitOfWork: a failing use case leaves no change",
          "[application]") {
    InMemoryDatabase database = two_books();
    InMemoryUnitOfWorkFactory factory{database};
    const auto use_case = [&] {
        auto uow = factory.begin();
        uow->entries().add(groceries(id(100)));
        throw std::runtime_error{"invalid second entry"};
    };
    REQUIRE_THROWS(use_case());
    REQUIRE(database.state().entries.empty());
}

TEST_CASE("InMemoryUnitOfWork: commit twice is a programming error",
          "[application]") {
    InMemoryDatabase database = two_books();
    InMemoryUnitOfWork uow{database};
    uow.commit();
    REQUIRE_THROWS_AS(uow.commit(), std::logic_error);
}

TEST_CASE("InMemoryUnitOfWork: save checks the version", "[application]") {
    InMemoryDatabase database = two_books();
    InMemoryUnitOfWork uow{database};
    Account bank = *uow.accounts().find(kBook, kBank);
    bank.rename(AccountName{"Giro"});
    REQUIRE_FALSE(uow.accounts().save(bank, 7));
    REQUIRE(uow.accounts().find(kBook, kBank)->name().value() == "Bank");
    REQUIRE(uow.accounts().save(bank, 1));
    REQUIRE(uow.accounts().find(kBook, kBank)->version() == 2);
    // the same old version a second time loses
    REQUIRE_FALSE(uow.accounts().save(bank, 1));
}

TEST_CASE("InMemoryUnitOfWork: rows of other books are not found",
          "[application]") {
    InMemoryDatabase database = two_books();
    InMemoryUnitOfWork uow{database};
    REQUIRE_FALSE(uow.accounts().find(kOtherBook, kBank));
    REQUIRE(uow.accounts().list(kBook).size() == 2);
    REQUIRE(uow.accounts().list(kOtherBook).size() == 1);
    uow.entries().add(groceries(id(100)));
    REQUIRE_FALSE(uow.entries().find(kOtherBook, id(100)));
}

TEST_CASE("InMemoryUnitOfWork: entries know reversals and external refs",
          "[application]") {
    InMemoryDatabase database = two_books();
    InMemoryUnitOfWork uow{database};
    const JournalEntry original = groceries(id(100));
    uow.entries().add(original);
    REQUIRE_FALSE(uow.entries().is_reversed(kBook, id(100)));
    uow.entries().add(original.make_reversal(id(101), original.date()));
    REQUIRE(uow.entries().is_reversed(kBook, id(100)));

    REQUIRE_FALSE(uow.entries().exists_external_ref(kBook, "card:1"));
    uow.entries().add(groceries(id(102)).with_external_ref("card:1"));
    REQUIRE(uow.entries().exists_external_ref(kBook, "card:1"));
    REQUIRE_FALSE(uow.entries().exists_external_ref(kOtherBook, "card:1"));
}

TEST_CASE("InMemoryUnitOfWork: books, members and roles", "[application]") {
    InMemoryDatabase database = two_books();
    InMemoryUnitOfWork uow{database};
    REQUIRE(uow.books().role_of(kBook, kUser) == MemberRole::Owner);
    REQUIRE_FALSE(uow.books().role_of(kBook, id(2)));
    REQUIRE(uow.books().list_for_user(kUser).size() == 2);
    REQUIRE(uow.books().list_for_user(id(2)).empty());
}

TEST_CASE("InMemoryUnitOfWork: lists hide deleted budgets", "[application]") {
    InMemoryDatabase database = two_books();
    {
        InMemoryUnitOfWork uow{database};
        Budget budget =
            Budget::create(id(30), kBook, kFood, BudgetPeriod::Monthly,
                           Money::parse("300"), Date::parse("2026-01-01"));
        uow.budgets().add(budget);
        const auto version = budget.version();
        budget.remove();
        REQUIRE(uow.budgets().save(budget, version));
        uow.commit();
    }
    InMemoryUnitOfWork uow{database};
    REQUIRE(uow.budgets().list(kBook).empty());
    // the tombstone is still there for sync
    REQUIRE(uow.budgets().find(kBook, id(30))->is_deleted());
    REQUIRE(database.state().budgets.at(id(30)).sync_seq == 2);
}

TEST_CASE("InMemoryUnitOfWork: users and devices", "[application]") {
    InMemoryDatabase database;
    {
        InMemoryUnitOfWork uow{database};
        uow.users().add(
            User::create(kUser, "Anna@Example.com", "Anna", "plain:x"));
        uow.devices().add(Device::create(id(40), kUser, "Phone", "hash:t1"));
        uow.commit();
    }
    InMemoryUnitOfWork uow{database};
    REQUIRE(uow.users().find_by_email("anna@example.com")->id() == kUser);
    REQUIRE(uow.users().find_by_email(" ANNA@example.com ")->id() == kUser);
    REQUIRE_FALSE(uow.users().find_by_email("bob@example.com"));
    REQUIRE(uow.devices().find_by_token_hash("hash:t1")->id() == id(40));
    REQUIRE(uow.devices().list_for_user(kUser).size() == 1);

    Device phone = *uow.devices().find(id(40));
    phone.revoke();
    uow.devices().save(phone);
    REQUIRE(uow.devices().find(id(40))->is_revoked());
}

TEST_CASE("InMemoryUnitOfWork: entries of one account, oldest first",
          "[application]") {
    InMemoryDatabase database = two_books();
    InMemoryUnitOfWork uow{database};
    uow.entries().add(
        JournalEntry::create(id(101), kBook, Date::parse("2026-12-09"), "Later",
                             {{1, kFood, Money::parse("1"), ""},
                              {2, kBank, Money::parse("-1"), ""}}));
    uow.entries().add(groceries(id(100)));
    uow.entries().add(JournalEntry::create(
        id(102), kBook, Date::parse("2026-12-01"), "Only bank",
        {{1, kBank, Money::parse("1"), ""},
         {2, kBank, Money::parse("-1"), ""}}));

    const auto food = uow.entries().list_for_account(kBook, kFood);
    REQUIRE(food.size() == 2);
    REQUIRE(food[0].id() == id(100));
    REQUIRE(food[1].id() == id(101));
    REQUIRE(uow.entries().list_for_account(kBook, kBank).size() == 3);
    REQUIRE(uow.entries().list_for_account(kOtherBook, kFood).empty());
}
