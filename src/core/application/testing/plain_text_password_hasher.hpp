/**
 * @file    plain_text_password_hasher.hpp
 * @brief   A password "hasher" for tests that is easy to read
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string>

#include "application/ports/password_hasher.hpp"

namespace smartfi::application::testing {

/// hash("secret") = "plain:secret". Only for tests.
class PlainTextPasswordHasher : public PasswordHasher {
  public:
    std::string hash(std::string_view password) const override {
        return "plain:" + std::string{password};
    }

    bool verify(std::string_view password,
                std::string_view hash) const override {
        return this->hash(password) == hash;
    }
};

}  // namespace smartfi::application::testing
