/**
 * @file    fixed_clock.hpp
 * @brief   A clock for tests that always says the same day
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include "application/ports/clock.hpp"

namespace smartfi::application::testing {

class FixedClock : public Clock {
  public:
    explicit FixedClock(domain::Date today) : today_{today} {}

    domain::Date today() const override { return today_; }

    void set(domain::Date today) { today_ = today; }

  private:
    domain::Date today_;
};

}  // namespace smartfi::application::testing
