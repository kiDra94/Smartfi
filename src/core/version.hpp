/**
 * @file    version.hpp
 * @brief   Version of the SmartFi core library
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-12-10
 */

#pragma once

#include <string_view>

namespace smartfi {

/// Version of smartfi_core as "major.minor", taken from the CMake project.
std::string_view version() noexcept;

}  // namespace smartfi
