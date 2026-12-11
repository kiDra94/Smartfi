/**
 * @file    list_books.cpp
 * @brief   Use case: the books the user is a member of - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/books/list_books.hpp"

namespace smartfi::application {

std::vector<domain::Book> ListBooks::execute(const UserContext& user) {
    auto uow = transactions_.begin();
    return uow->books().list_for_user(user.user_id);
}

}  // namespace smartfi::application
