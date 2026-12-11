/**
 * @file    set_lock_date.cpp
 * @brief   Use case: lock the book up to a date - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/books/set_lock_date.hpp"

#include "application/books/book_lookup.hpp"

namespace smartfi::application {

void SetLockDate::execute(const UserContext& user, const domain::Uuid& book_id,
                          domain::Date locked_until) {
    auto uow = transactions_.begin();
    require_role(*uow, user, book_id, domain::MemberRole::Accountant);
    domain::Book book = get_book(*uow, book_id);
    book.lock_until(locked_until);
    uow->books().save(book);
    uow->commit();
}

}  // namespace smartfi::application
