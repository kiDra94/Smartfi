/**
 * @file    list_devices.cpp
 * @brief   Use case: the devices of the logged-in user - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/identity/list_devices.hpp"

namespace smartfi::application {

std::vector<domain::Device> ListDevices::execute(const UserContext& user) {
    auto uow = transactions_.begin();
    return uow->devices().list_for_user(user.user_id);
}

}  // namespace smartfi::application
