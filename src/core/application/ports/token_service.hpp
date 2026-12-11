/**
 * @file    token_service.hpp
 * @brief   Device tokens and their hashes (port)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string>
#include <string_view>

namespace smartfi::application {

class TokenService {
  public:
    virtual ~TokenService() = default;

    /// A new random token (on the server 32 bytes, base64url).
    virtual std::string new_token() = 0;

    /// The hash that is stored instead of the token (SHA-256 on the server).
    virtual std::string hash(std::string_view token) const = 0;
};

}  // namespace smartfi::application
