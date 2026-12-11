/**
 * @file    sequential_id_generator.hpp
 * @brief   Ids for tests: ...0001, ...0002, ...
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>

#include "application/ports/id_generator.hpp"

namespace smartfi::application::testing {

/// Gives the version-7 ids 00000000-0000-7000-8000-<n as 12 hex digits>,
/// counting up from `first`.
class SequentialIdGenerator : public IdGenerator {
  public:
    explicit SequentialIdGenerator(std::uint64_t first = 0x1000)
        : next_{first} {}

    domain::Uuid next() override { return id(next_++); }

    /// The id the generator gives for n.
    static domain::Uuid id(std::uint64_t n) {
        domain::Uuid::Bytes bytes{0, 0, 0, 0, 0, 0, 0x70, 0, 0x80, 0};
        for (int i = 0; i < 6; ++i) {
            bytes[static_cast<std::size_t>(15 - i)] =
                static_cast<std::uint8_t>((n >> (8 * i)) & 0xff);
        }
        return domain::Uuid::from_bytes(bytes);
    }

  private:
    std::uint64_t next_;
};

}  // namespace smartfi::application::testing
