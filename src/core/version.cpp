/**
 * @file    version.cpp
 * @brief   Version of the SmartFi core library - Implementation
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-12-10
 */

#include "version.hpp"

#ifndef SMARTFI_VERSION
#error "SMARTFI_VERSION must be set by CMake"
#endif

namespace smartfi {

std::string_view version() noexcept {
    return SMARTFI_VERSION;
}

}  // namespace smartfi
