/**
 * @file    revoke_device.cpp
 * @brief   Use case: revoke a device - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/identity/revoke_device.hpp"

#include "application/errors.hpp"

namespace smartfi::application {

void RevokeDevice::execute(const UserContext& user,
                           const domain::Uuid& device_id) {
    auto uow = transactions_.begin();
    auto device = uow->devices().find(device_id);
    if (!device) {
        throw NotFound{"no device " + device_id.to_string()};
    }
    if (device->user_id() != user.user_id) {
        throw Forbidden{"the device belongs to another user"};
    }
    if (device->is_revoked()) {
        return;
    }
    device->revoke();
    uow->devices().save(*device);
    uow->commit();
}

}  // namespace smartfi::application
