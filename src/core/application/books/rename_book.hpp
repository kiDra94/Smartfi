/**
 * @file    rename_book.hpp
 * @brief   Use case: rename a book
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string>

#include "application/authorization.hpp"
#include "application/ports/unit_of_work.hpp"

namespace smartfi::application {

/// Only the owner may rename a book.
class RenameBook {
  public:
    explicit RenameBook(UnitOfWorkFactory& transactions)
        : transactions_{transactions} {}

    void execute(const UserContext& user, const domain::Uuid& book_id,
                 const std::string& name);

  private:
    UnitOfWorkFactory& transactions_;
};

}  // namespace smartfi::application
