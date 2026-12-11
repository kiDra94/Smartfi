/**
 * @file    errors.hpp
 * @brief   Errors of the application layer
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <stdexcept>

namespace smartfi::application {

/// Base class of the errors the use cases throw themselves (rule violations
/// inside the domain are smartfi::domain::DomainError instead).
class ApplicationError : public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;
};

/// Something with this id does not exist (HTTP 404).
class NotFound : public ApplicationError {
  public:
    using ApplicationError::ApplicationError;
};

/// Somebody changed it first, or the id / name is already taken (HTTP 409).
class Conflict : public ApplicationError {
  public:
    using ApplicationError::ApplicationError;
};

/// Not a member of the book, or the role is too low (HTTP 403).
class Forbidden : public ApplicationError {
  public:
    using ApplicationError::ApplicationError;
};

/// Wrong email, password or token. The same error for all of them, so
/// nobody can find out which emails exist (HTTP 401).
class InvalidCredentials : public ApplicationError {
  public:
    using ApplicationError::ApplicationError;
};

}  // namespace smartfi::application
