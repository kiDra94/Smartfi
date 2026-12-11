/**
 * @file    rename_book.cpp
 * @brief   Use case: rename a book - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/books/rename_book.hpp"

#include "application/books/book_lookup.hpp"

namespace smartfi::application {

void RenameBook::execute(const UserContext& user, const domain::Uuid& book_id,
                         const std::string& name) {
    auto uow = transactions_.begin();
    require_role(*uow, user, book_id, domain::MemberRole::Owner);
    domain::Book book = get_book(*uow, book_id);
    book.rename(domain::AccountName{name});
    uow->books().save(book);
    uow->commit();
}

}  // namespace smartfi::application
