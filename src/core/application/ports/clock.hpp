/**
 * @file    clock.hpp
 * @brief   Today's date (port)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include "domain/shared/date.hpp"

namespace smartfi::application {

class Clock {
  public:
    virtual ~Clock() = default;

    /// Today in the configured time zone (Europe/Vienna).
    virtual domain::Date today() const = 0;
};

}  // namespace smartfi::application
