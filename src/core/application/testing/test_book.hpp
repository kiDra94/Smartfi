/**
 * @file    test_book.hpp
 * @brief   A personal book with an owner, for the use case tests
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <stdexcept>
#include <string>
#include <string_view>

#include "application/authorization.hpp"
#include "application/books/create_book.hpp"
#include "application/testing/test_context.hpp"
#include "domain/ledger/account.hpp"

namespace smartfi::application::testing {

/// TestContext plus a personal book "Home" owned by `owner`.
struct TestBook : TestContext {
    UserContext owner{ids.next()};
    domain::Uuid book_id =
        CreateBook{transactions, ids}.execute(owner, {"Home"});

    /// A new user with the role in the book.
    UserContext member(domain::MemberRole role) {
        const UserContext user{ids.next()};
        database.state().members[{book_id, user.user_id}] = {role};
        return user;
    }

    /// The account of the book with this name.
    domain::Account account(std::string_view name) {
        for (const auto& [id, row] : database.state().accounts) {
            if (row.value.book_id() == book_id &&
                row.value.name().value() == name) {
                return row.value;
            }
        }
        throw std::logic_error{"no account " + std::string{name}};
    }

    domain::Uuid account_id(std::string_view name) {
        return account(name).id();
    }
};

}  // namespace smartfi::application::testing
