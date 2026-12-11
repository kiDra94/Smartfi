/**
 * @file    book_repository.hpp
 * @brief   Storage of books (interface)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <optional>
#include <vector>

#include "domain/identity/book.hpp"
#include "domain/identity/member_role.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

class BookRepository {
  public:
    virtual ~BookRepository() = default;

    virtual std::optional<Book> find(const Uuid& id) = 0;

    /// The books the user is a member of.
    virtual std::vector<Book> list_for_user(const Uuid& user_id) = 0;

    /// Stores a new book with the user as its owner.
    virtual void add(const Book& book, const Uuid& owner_id) = 0;

    /// Stores a change such as rename() or lock_until().
    virtual void save(const Book& book) = 0;

    /// Every book; for the server jobs that run for all books.
    virtual std::vector<Book> list_all() = 0;

    /// The role of the user in the book, or empty if they are no member.
    virtual std::optional<MemberRole> role_of(const Uuid& book_id,
                                              const Uuid& user_id) = 0;
};

}  // namespace smartfi::domain
