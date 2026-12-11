/**
 * @file    id_generator.hpp
 * @brief   New ids (port)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include "domain/shared/uuid.hpp"

namespace smartfi::application {

class IdGenerator {
  public:
    virtual ~IdGenerator() = default;

    /// A new id; on the server a UUIDv7, ordered by time.
    virtual domain::Uuid next() = 0;
};

}  // namespace smartfi::application
