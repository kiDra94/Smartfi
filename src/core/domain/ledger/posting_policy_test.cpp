/**
 * @file    posting_policy_test.cpp
 * @brief   Tests for PostingPolicy
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/ledger/posting_policy.hpp"

#include <catch2/catch_test_macros.hpp>
#include <map>
#include <string>
#include <utility>

using namespace smartfi::domain;

namespace {

Uuid test_uuid(int n) {
    std::string text = "00000000-0000-7000-8000-000000000000";
    const std::string digits = std::to_string(n);
    text.replace(text.size() - digits.size(), digits.size(), digits);
    return Uuid::parse(text);
}

const Uuid kBook = test_uuid(1);
const Uuid kOtherBook = test_uuid(2);
const Uuid kGroceries = test_uuid(10);
const Uuid kWallet = test_uuid(11);
const Uuid kForeign = test_uuid(12);
const Uuid kOld = test_uuid(13);
const Uuid kMissing = test_uuid(14);

/// A small account lookup for the tests, instead of a repository.
class Accounts {
  public:
    Accounts() {
        add(Account::open(kGroceries, kBook, AccountName{"Groceries"},
                          AccountType::Expense, AccountSubtype::General));
        add(Account::open(kWallet, kBook, AccountName{"Wallet"},
                          AccountType::Asset, AccountSubtype::Cash));
        add(Account::open(kForeign, kOtherBook, AccountName{"Foreign Bank"},
                          AccountType::Asset, AccountSubtype::Bank));
        Account old = Account::open(kOld, kBook, AccountName{"Old Bank"},
                                    AccountType::Asset, AccountSubtype::Bank);
        old.archive();
        add(std::move(old));
    }

    PostingPolicy::AccountLookup lookup() const {
        return [this](const Uuid& id) -> const Account* {
            const auto it = accounts_.find(id);
            return it == accounts_.end() ? nullptr : &it->second;
        };
    }

  private:
    void add(Account account) {
        const Uuid id = account.id();
        accounts_.emplace(id, std::move(account));
    }

    std::map<Uuid, Account> accounts_;
};

JournalEntry billa(Uuid from, const char* date = "2026-12-08") {
    return JournalEntry::create(test_uuid(100), kBook, Date::parse(date),
                                "Billa",
                                {{1, kGroceries, Money::parse("23.40"), ""},
                                 {2, from, Money::parse("-23.40"), ""}});
}

Book book(const char* locked_until = nullptr) {
    Book b = Book::create(kBook, AccountName{"Private"});
    if (locked_until != nullptr) {
        b.lock_until(Date::parse(locked_until));
    }
    return b;
}

}  // namespace

TEST_CASE("PostingPolicy: a valid entry passes", "[domain]") {
    const Accounts accounts;
    REQUIRE_NOTHROW(
        PostingPolicy::check(billa(kWallet), book(), accounts.lookup()));
    REQUIRE_NOTHROW(PostingPolicy::check(billa(kWallet), book("2026-12-07"),
                                         accounts.lookup()));
}

TEST_CASE("PostingPolicy: an unknown account throws UnknownAccount",
          "[domain]") {
    const Accounts accounts;
    REQUIRE_THROWS_AS(
        PostingPolicy::check(billa(kMissing), book(), accounts.lookup()),
        UnknownAccount);
}

TEST_CASE("PostingPolicy: an account of another book throws", "[domain]") {
    const Accounts accounts;
    REQUIRE_THROWS_AS(
        PostingPolicy::check(billa(kForeign), book(), accounts.lookup()),
        AccountFromOtherBook);
}

TEST_CASE("PostingPolicy: an archived account throws AccountArchived",
          "[domain]") {
    const Accounts accounts;
    REQUIRE_THROWS_AS(
        PostingPolicy::check(billa(kOld), book(), accounts.lookup()),
        AccountArchived);
}

TEST_CASE("PostingPolicy: an entry on or before the lock date throws",
          "[domain]") {
    const Accounts accounts;
    REQUIRE_THROWS_AS(
        PostingPolicy::check(billa(kWallet, "2026-12-08"), book("2026-12-08"),
                             accounts.lookup()),
        PeriodLocked);
    REQUIRE_THROWS_AS(
        PostingPolicy::check(billa(kWallet, "2026-01-15"), book("2026-12-08"),
                             accounts.lookup()),
        PeriodLocked);
}

TEST_CASE("PostingPolicy: all errors are domain errors", "[domain]") {
    const Accounts accounts;
    REQUIRE_THROWS_AS(
        PostingPolicy::check(billa(kMissing), book(), accounts.lookup()),
        DomainError);
    REQUIRE_THROWS_AS(PostingPolicy::check(billa(kWallet), book("2026-12-31"),
                                           accounts.lookup()),
                      DomainError);
}
