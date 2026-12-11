/**
 * @file    account_test.cpp
 * @brief   Tests for the Account aggregate
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/ledger/account.hpp"
#include "domain/ledger/account_repository.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <optional>
#include <string>
#include <type_traits>

using smartfi::domain::Account;
using smartfi::domain::AccountCannotBeItsOwnParent;
using smartfi::domain::AccountName;
using smartfi::domain::AccountRepository;
using smartfi::domain::AccountSubtype;
using smartfi::domain::AccountType;
using smartfi::domain::CreditCardTerms;
using smartfi::domain::DayOfMonth;
using smartfi::domain::InvalidAccountName;
using smartfi::domain::InvalidCreditCardTerms;
using smartfi::domain::Money;
using smartfi::domain::SubtypeNotAllowedForType;
using smartfi::domain::Uuid;

namespace {

class FakeAccountRepository : public AccountRepository {
  public:
    std::optional<Account> find(const Uuid&, const Uuid&) override {
        return std::nullopt;
    }
    std::vector<Account> list(const Uuid&) override { return {}; }
    void add(const Account&) override {}
    bool save(const Account&, std::int32_t) override { return true; }
};

Uuid id(int n) {
    std::string text = "00000000-0000-7000-8000-000000000000";
    const std::string digits = std::to_string(n);
    text.replace(text.size() - digits.size(), digits.size(), digits);
    return Uuid::parse(text);
}

const Uuid kAccount = id(1);
const Uuid kBook = id(2);
const Uuid kBank = id(3);

CreditCardTerms card_terms(int statement_day = 20) {
    return CreditCardTerms{DayOfMonth{statement_day}, DayOfMonth{28}, kBank,
                           Money::parse("2000")};
}

Account bank_account() {
    return Account::open(kAccount, kBook, AccountName{"Bank"},
                         AccountType::Asset, AccountSubtype::Bank);
}

Account credit_card() {
    return Account::open(kAccount, kBook, AccountName{"Visa"},
                         AccountType::Liability, AccountSubtype::CreditCard,
                         card_terms());
}

}  // namespace

TEST_CASE("Account: open keeps the values", "[domain]") {
    const Account account = Account::open(
        kAccount, kBook, AccountName{"  Groceries "}, AccountType::Expense,
        AccountSubtype::General, std::nullopt, id(9), std::string{"7300"});
    REQUIRE(account.id() == kAccount);
    REQUIRE(account.book_id() == kBook);
    REQUIRE(account.name().value() == "Groceries");
    REQUIRE(account.type() == AccountType::Expense);
    REQUIRE(account.subtype() == AccountSubtype::General);
    REQUIRE(account.parent_id() == id(9));
    REQUIRE(account.number() == "7300");
    REQUIRE_FALSE(account.credit_card_terms());
    REQUIRE_FALSE(account.is_favorite());
    REQUIRE_FALSE(account.is_archived());
    REQUIRE(account.version() == 1);
}

TEST_CASE("Account: open a credit card with terms", "[domain]") {
    const Account card = credit_card();
    REQUIRE(card.credit_card_terms() == card_terms());
    REQUIRE_FALSE(card.parent_id());
    REQUIRE_FALSE(card.number());
}

TEST_CASE("Account: a subtype that does not fit the type throws", "[domain]") {
    REQUIRE_THROWS_AS(Account::open(kAccount, kBook, AccountName{"Visa"},
                                    AccountType::Expense,
                                    AccountSubtype::CreditCard, card_terms()),
                      SubtypeNotAllowedForType);
    REQUIRE_THROWS_AS(
        Account::open(kAccount, kBook, AccountName{"Bank"},
                      AccountType::Liability, AccountSubtype::Bank),
        SubtypeNotAllowedForType);
}

TEST_CASE("Account: a credit card without terms throws", "[domain]") {
    REQUIRE_THROWS_AS(
        Account::open(kAccount, kBook, AccountName{"Visa"},
                      AccountType::Liability, AccountSubtype::CreditCard),
        InvalidCreditCardTerms);
}

TEST_CASE("Account: terms on another subtype throw", "[domain]") {
    const auto [type, subtype] = GENERATE(table<AccountType, AccountSubtype>({
        {AccountType::Asset, AccountSubtype::Bank},
        {AccountType::Asset, AccountSubtype::Cash},
        {AccountType::Liability, AccountSubtype::Payable},
        {AccountType::Liability, AccountSubtype::General},
        {AccountType::Expense, AccountSubtype::General},
    }));
    CAPTURE(to_string(type), to_string(subtype));
    REQUIRE_THROWS_AS(Account::open(kAccount, kBook, AccountName{"x"}, type,
                                    subtype, card_terms()),
                      InvalidCreditCardTerms);
}

TEST_CASE("Account: names are checked by AccountName", "[domain]") {
    REQUIRE_THROWS_AS(AccountName{""}, InvalidAccountName);
    REQUIRE_THROWS_AS(AccountName{"   "}, InvalidAccountName);
    REQUIRE_THROWS_AS(AccountName{std::string(81, 'x')}, InvalidAccountName);
    REQUIRE(bank_account().name().value() == "Bank");
}

TEST_CASE("Account: open as its own parent throws", "[domain]") {
    REQUIRE_THROWS_AS(
        Account::open(kAccount, kBook, AccountName{"Bank"}, AccountType::Asset,
                      AccountSubtype::Bank, std::nullopt, kAccount),
        AccountCannotBeItsOwnParent);
}

TEST_CASE("Account: rename", "[domain]") {
    Account account = bank_account();
    account.rename(AccountName{" Girokonto "});
    REQUIRE(account.name().value() == "Girokonto");
    REQUIRE(account.version() == 2);

    account.rename(AccountName{"Girokonto"});  // same name: no change
    REQUIRE(account.version() == 2);
}

TEST_CASE("Account: move_under", "[domain]") {
    Account account = bank_account();
    account.move_under(id(9));
    REQUIRE(account.parent_id() == id(9));
    REQUIRE(account.version() == 2);

    account.move_under(id(9));  // same parent: no change
    REQUIRE(account.version() == 2);

    account.move_under(std::nullopt);  // back to the top
    REQUIRE_FALSE(account.parent_id());
    REQUIRE(account.version() == 3);
}

TEST_CASE("Account: move_under itself throws and changes nothing", "[domain]") {
    Account account = bank_account();
    REQUIRE_THROWS_AS(account.move_under(kAccount),
                      AccountCannotBeItsOwnParent);
    REQUIRE_FALSE(account.parent_id());
    REQUIRE(account.version() == 1);
}

TEST_CASE("Account: change_card_terms", "[domain]") {
    Account card = credit_card();
    card.change_card_terms(card_terms(15));
    REQUIRE(card.credit_card_terms()->statement_day() == DayOfMonth{15});
    REQUIRE(card.version() == 2);

    card.change_card_terms(card_terms(15));  // same terms: no change
    REQUIRE(card.version() == 2);
}

TEST_CASE("Account: change_card_terms on another subtype throws", "[domain]") {
    Account account = bank_account();
    REQUIRE_THROWS_AS(account.change_card_terms(card_terms()),
                      InvalidCreditCardTerms);
    REQUIRE_FALSE(account.credit_card_terms());
    REQUIRE(account.version() == 1);
}

TEST_CASE("Account: set_favorite", "[domain]") {
    Account account = bank_account();
    account.set_favorite(true);
    REQUIRE(account.is_favorite());
    REQUIRE(account.version() == 2);

    account.set_favorite(true);  // already a favourite: no change
    REQUIRE(account.version() == 2);

    account.set_favorite(false);
    REQUIRE_FALSE(account.is_favorite());
    REQUIRE(account.version() == 3);
}

TEST_CASE("Account: archive, twice changes nothing", "[domain]") {
    Account account = bank_account();
    account.archive();
    REQUIRE(account.is_archived());
    REQUIRE(account.version() == 2);

    account.archive();
    REQUIRE(account.is_archived());
    REQUIRE(account.version() == 2);
}

TEST_CASE("Account: every change increases the version by 1", "[domain]") {
    Account card = credit_card();
    card.rename(AccountName{"Mastercard"});
    card.move_under(id(9));
    card.change_card_terms(card_terms(5));
    card.set_favorite(true);
    card.archive();
    REQUIRE(card.version() == 6);
    REQUIRE(card.type() == AccountType::Liability);  // never changes
}

TEST_CASE("AccountRepository: is an interface that can be implemented",
          "[domain]") {
    STATIC_REQUIRE(std::is_abstract_v<AccountRepository>);
    STATIC_REQUIRE_FALSE(std::is_abstract_v<FakeAccountRepository>);
    FakeAccountRepository repository;
    REQUIRE(repository.list(kBook).empty());
}
