/**
 * @file    device_repository.hpp
 * @brief   Storage of logged-in devices (interface)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <optional>
#include <string_view>
#include <vector>

#include "domain/identity/device.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

class DeviceRepository {
  public:
    virtual ~DeviceRepository() = default;

    virtual std::optional<Device> find(const Uuid& id) = 0;

    /// The device that sent a token, found by the SHA-256 hash of the token.
    virtual std::optional<Device> find_by_token_hash(
        std::string_view token_hash) = 0;

    virtual std::vector<Device> list_for_user(const Uuid& user_id) = 0;

    virtual void add(const Device& device) = 0;

    /// Stores a change such as revoke().
    virtual void save(const Device& device) = 0;
};

}  // namespace smartfi::domain
