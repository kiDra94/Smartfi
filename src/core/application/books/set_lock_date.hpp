/**
 * @file    set_lock_date.hpp
 * @brief   Use case: lock the book up to a date (Periodensperre)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include "application/authorization.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/shared/date.hpp"

namespace smartfi::application {

/// Needs the role accountant or owner. The lock date only moves forward
/// (LockDateMovesBackward otherwise).
class SetLockDate {
  public:
    explicit SetLockDate(UnitOfWorkFactory& transactions)
        : transactions_{transactions} {}

    void execute(const UserContext& user, const domain::Uuid& book_id,
                 domain::Date locked_until);

  private:
    UnitOfWorkFactory& transactions_;
};

}  // namespace smartfi::application
