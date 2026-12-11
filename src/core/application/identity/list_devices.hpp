/**
 * @file    list_devices.hpp
 * @brief   Use case: the devices of the logged-in user
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <vector>

#include "application/authorization.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/identity/device.hpp"

namespace smartfi::application {

/// Only the devices of the calling user, revoked ones included.
class ListDevices {
  public:
    explicit ListDevices(UnitOfWorkFactory& transactions)
        : transactions_{transactions} {}

    std::vector<domain::Device> execute(const UserContext& user);

  private:
    UnitOfWorkFactory& transactions_;
};

}  // namespace smartfi::application
