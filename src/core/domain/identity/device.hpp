/**
 * @file    device.hpp
 * @brief   A logged-in client (laptop, phone) with its own token
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string>
#include <string_view>

#include "domain/shared/domain_error.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

/// The device name is empty after trimming.
class InvalidDeviceName : public DomainError {
  public:
    using DomainError::DomainError;
};

/// Gerät. Created when a user logs in on a laptop or phone. The device sends
/// its random token with every request; only the SHA-256 hash of the token
/// is stored. A revoked device cannot be used any more.
class Device {
  public:
    /// The name is trimmed. Throws InvalidDeviceName if it is empty.
    static Device create(Uuid id, Uuid user_id, std::string_view name,
                         std::string token_hash);

    Uuid id() const noexcept;
    Uuid user_id() const noexcept;
    const std::string& name() const noexcept;
    const std::string& token_hash() const noexcept;

    /// Revoking twice changes nothing.
    void revoke() noexcept;
    bool is_revoked() const noexcept;

  private:
    Device(Uuid id, Uuid user_id, std::string name, std::string token_hash);

    Uuid id_;
    Uuid user_id_;
    std::string name_;
    std::string token_hash_;
    bool revoked_ = false;
};

}  // namespace smartfi::domain
