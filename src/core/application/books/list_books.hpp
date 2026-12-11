/**
 * @file    list_books.hpp
 * @brief   Use case: the books the user is a member of
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <vector>

#include "application/authorization.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/identity/book.hpp"

namespace smartfi::application {

class ListBooks {
  public:
    explicit ListBooks(UnitOfWorkFactory& transactions)
        : transactions_{transactions} {}

    std::vector<domain::Book> execute(const UserContext& user);

  private:
    UnitOfWorkFactory& transactions_;
};

}  // namespace smartfi::application
