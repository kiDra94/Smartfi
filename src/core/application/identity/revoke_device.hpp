/**
 * @file    revoke_device.hpp
 * @brief   Use case: revoke a device, e.g. a lost phone
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include "application/authorization.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::application {

/// Revokes one of the user's own devices; its token stops working at once.
/// An unknown device throws NotFound, a device of another user Forbidden.
/// Revoking a revoked device again changes nothing.
class RevokeDevice {
  public:
    explicit RevokeDevice(UnitOfWorkFactory& transactions)
        : transactions_{transactions} {}

    void execute(const UserContext& user, const domain::Uuid& device_id);

  private:
    UnitOfWorkFactory& transactions_;
};

}  // namespace smartfi::application
