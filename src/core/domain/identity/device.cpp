/**
 * @file    device.cpp
 * @brief   A logged-in client (laptop, phone) with its own token -
 *          Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/identity/device.hpp"

#include <utility>

namespace smartfi::domain {

Device Device::create(Uuid id, Uuid user_id, std::string_view name,
                      std::string token_hash) {
    constexpr std::string_view whitespace = " \t\r\n\v\f";
    const auto first = name.find_first_not_of(whitespace);
    if (first == std::string_view::npos) {
        throw InvalidDeviceName{"the device name must not be empty"};
    }
    const auto last = name.find_last_not_of(whitespace);
    return Device{id, user_id,
                  std::string{name.substr(first, last - first + 1)},
                  std::move(token_hash)};
}

Device::Device(Uuid id, Uuid user_id, std::string name, std::string token_hash)
    : id_{id},
      user_id_{user_id},
      name_{std::move(name)},
      token_hash_{std::move(token_hash)} {}

Uuid Device::id() const noexcept {
    return id_;
}

Uuid Device::user_id() const noexcept {
    return user_id_;
}

const std::string& Device::name() const noexcept {
    return name_;
}

const std::string& Device::token_hash() const noexcept {
    return token_hash_;
}

void Device::revoke() noexcept {
    revoked_ = true;
}

bool Device::is_revoked() const noexcept {
    return revoked_;
}

}  // namespace smartfi::domain
