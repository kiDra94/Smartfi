/**
 * @file    predictable_token_service.hpp
 * @brief   Tokens for tests: "token-1", "token-2", ...
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string>

#include "application/ports/token_service.hpp"

namespace smartfi::application::testing {

/// new_token() = "token-1", "token-2", ...; hash(t) = "hash:" + t.
class PredictableTokenService : public TokenService {
  public:
    std::string new_token() override {
        return "token-" + std::to_string(++count_);
    }

    std::string hash(std::string_view token) const override {
        return "hash:" + std::string{token};
    }

  private:
    int count_ = 0;
};

}  // namespace smartfi::application::testing
