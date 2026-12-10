/**
 * @file    domain_error.hpp
 * @brief   Base class of every error the domain throws
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <stdexcept>

namespace smartfi::domain {

/// Every rule the domain enforces throws a subclass of DomainError, so the
/// application and HTTP layers can tell rule violations from other errors.
class DomainError : public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;
};

}  // namespace smartfi::domain
