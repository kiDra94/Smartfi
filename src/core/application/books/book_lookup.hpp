/**
 * @file    book_lookup.hpp
 * @brief   Loading a book that must exist
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include "application/ports/unit_of_work.hpp"
#include "domain/identity/book.hpp"

namespace smartfi::application {

/// The book, or NotFound.
domain::Book get_book(UnitOfWork& uow, const domain::Uuid& book_id);

}  // namespace smartfi::application
