/**
 * @file    archive_account.hpp
 * @brief   Use case: archive an account
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include "application/authorization.hpp"
#include "application/ports/unit_of_work.hpp"

namespace smartfi::application {

/// Needs the role editor. Archived accounts get no new postings; archiving
/// twice changes nothing.
class ArchiveAccount {
  public:
    explicit ArchiveAccount(UnitOfWorkFactory& transactions)
        : transactions_{transactions} {}

    void execute(const UserContext& user, const domain::Uuid& book_id,
                 const domain::Uuid& account_id);

  private:
    UnitOfWorkFactory& transactions_;
};

}  // namespace smartfi::application
