/**
 * @file    create_book.cpp
 * @brief   Use case: create a book with its default accounts - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/books/create_book.hpp"

#include "application/books/chart_template.hpp"
#include "domain/ledger/account.hpp"

namespace smartfi::application {

domain::Uuid CreateBook::execute(const UserContext& user,
                                 const CreateBookCommand& command) {
    auto uow = transactions_.begin();
    const domain::Book book = domain::Book::create(
        ids_.next(), domain::AccountName{command.name}, command.kind);
    uow->books().add(book, user.user_id);
    for (const TemplateAccount& account : chart_template(command.kind)) {
        uow->accounts().add(domain::Account::open(
            ids_.next(), book.id(), domain::AccountName{account.name},
            account.type, account.subtype));
    }
    uow->commit();
    return book.id();
}

}  // namespace smartfi::application
