/**
 * @file    error_codes.hpp
 * @brief   Stable codes for the errors, for sync results and HTTP answers
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <exception>
#include <string>

namespace smartfi::application {

/// The snake_case name of a domain or application error, e.g. PeriodLocked
/// -> "period_locked", Conflict -> "conflict". Other exceptions give
/// "internal_error". Clients may rely on these codes; they never change.
std::string error_code(const std::exception& error);

}  // namespace smartfi::application
