/**
 * @file    create_book.hpp
 * @brief   Use case: create a book with its default accounts
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string>

#include "application/authorization.hpp"
#include "application/ports/id_generator.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/identity/book.hpp"

namespace smartfi::application {

struct CreateBookCommand {
    std::string name;
    domain::BookKind kind = domain::BookKind::Personal;
};

/// Creates the book, makes the caller its owner and opens the accounts of
/// chart_template(kind), all in one commit.
class CreateBook {
  public:
    CreateBook(UnitOfWorkFactory& transactions, IdGenerator& ids)
        : transactions_{transactions}, ids_{ids} {}

    domain::Uuid execute(const UserContext& user,
                         const CreateBookCommand& command);

  private:
    UnitOfWorkFactory& transactions_;
    IdGenerator& ids_;
};

}  // namespace smartfi::application
