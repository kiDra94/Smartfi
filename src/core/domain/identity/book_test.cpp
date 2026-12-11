/**
 * @file    book_test.cpp
 * @brief   Tests for the Book aggregate
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/identity/book.hpp"
#include "domain/identity/book_repository.hpp"

#include <catch2/catch_test_macros.hpp>
#include <string>
#include <type_traits>

using smartfi::domain::AccountName;
using smartfi::domain::Book;
using smartfi::domain::BookKind;
using smartfi::domain::BookRepository;
using smartfi::domain::Date;
using smartfi::domain::DomainError;
using smartfi::domain::InvalidAccountName;
using smartfi::domain::LockDateMovesBackward;
using smartfi::domain::Uuid;

namespace {

class FakeBookRepository : public BookRepository {
  public:
    std::optional<Book> find(const Uuid&) override { return std::nullopt; }
    std::vector<Book> list_for_user(const Uuid&) override { return {}; }
    void add(const Book&, const Uuid&) override {}
    void save(const Book&) override {}
    std::vector<Book> list_all() override { return {}; }
    std::optional<smartfi::domain::MemberRole> role_of(const Uuid&,
                                                       const Uuid&) override {
        return std::nullopt;
    }
};

const Uuid kBook = Uuid::parse("00000000-0000-7000-8000-000000000001");

Book private_book() {
    return Book::create(kBook, AccountName{"Private"});
}

Date d(const char* text) {
    return Date::parse(text);
}

}  // namespace

TEST_CASE("Book: create keeps the values", "[domain]") {
    const Book book =
        Book::create(kBook, AccountName{" Photography "}, BookKind::Business);
    REQUIRE(book.id() == kBook);
    REQUIRE(book.name().value() == "Photography");
    REQUIRE(book.kind() == BookKind::Business);
    REQUIRE(book.base_currency() == "EUR");
    REQUIRE_FALSE(book.locked_until());
}

TEST_CASE("Book: personal is the default kind", "[domain]") {
    REQUIRE(private_book().kind() == BookKind::Personal);
}

TEST_CASE("Book: rename uses the AccountName rules", "[domain]") {
    Book book = private_book();
    book.rename(AccountName{"  Household  "});
    REQUIRE(book.name().value() == "Household");
    REQUIRE_THROWS_AS(book.rename(AccountName{"   "}), InvalidAccountName);
    REQUIRE_THROWS_AS(book.rename(AccountName{std::string(81, 'x')}),
                      InvalidAccountName);
    REQUIRE(book.name().value() == "Household");
}

TEST_CASE("Book: lock_until sets the lock date", "[domain]") {
    Book book = private_book();
    book.lock_until(d("2026-06-30"));
    REQUIRE(book.locked_until() == d("2026-06-30"));
    book.lock_until(d("2026-12-31"));
    REQUIRE(book.locked_until() == d("2026-12-31"));
    book.lock_until(d("2026-12-31"));  // the same date is fine
    REQUIRE(book.locked_until() == d("2026-12-31"));
}

TEST_CASE("Book: the lock date cannot move backward", "[domain]") {
    Book book = private_book();
    book.lock_until(d("2026-06-30"));
    REQUIRE_THROWS_AS(book.lock_until(d("2026-06-29")), LockDateMovesBackward);
    REQUIRE_THROWS_AS(book.lock_until(d("2025-12-31")), DomainError);
    REQUIRE(book.locked_until() == d("2026-06-30"));
}

TEST_CASE("Book: is_locked", "[domain]") {
    Book book = private_book();
    REQUIRE_FALSE(book.is_locked(d("2000-01-01")));  // no lock date yet

    book.lock_until(d("2026-06-30"));
    REQUIRE(book.is_locked(d("2026-06-30")));
    REQUIRE(book.is_locked(d("2026-06-29")));
    REQUIRE(book.is_locked(d("2020-01-01")));
    REQUIRE_FALSE(book.is_locked(d("2026-07-01")));
    REQUIRE_FALSE(book.is_locked(d("2026-12-31")));
}

TEST_CASE("BookRepository: is an interface that can be implemented",
          "[domain]") {
    STATIC_REQUIRE(std::is_abstract_v<BookRepository>);
    STATIC_REQUIRE_FALSE(std::is_abstract_v<FakeBookRepository>);
    FakeBookRepository repository;
    REQUIRE_FALSE(repository.find(kBook));
}
