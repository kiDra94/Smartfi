/**
 * @file    book_lookup.cpp
 * @brief   Loading a book that must exist - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/books/book_lookup.hpp"

#include "application/errors.hpp"

namespace smartfi::application {

domain::Book get_book(UnitOfWork& uow, const domain::Uuid& book_id) {
    auto book = uow.books().find(book_id);
    if (!book) {
        throw NotFound{"no book " + book_id.to_string()};
    }
    return *book;
}

}  // namespace smartfi::application
