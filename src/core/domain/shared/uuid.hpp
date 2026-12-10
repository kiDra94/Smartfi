/**
 * @file    uuid.hpp
 * @brief   A 128-bit identifier in the canonical text form
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

#include "domain/shared/domain_error.hpp"

namespace smartfi::domain {

/// The text is not a UUID in the form xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx.
class InvalidUuid : public DomainError {
  public:
    using DomainError::DomainError;
};

/// An id of 16 bytes. New ids come from an IdGenerator (UUIDv7, ordered by
/// time), so comparing two ids compares their creation time.
class Uuid {
  public:
    using Bytes = std::array<std::uint8_t, 16>;

    static Uuid from_bytes(const Bytes& bytes) noexcept;

    /// Accepts the canonical 36-character form, hex digits in upper or lower
    /// case. Anything else throws InvalidUuid.
    static Uuid parse(std::string_view text);

    const Bytes& bytes() const noexcept;

    /// The canonical form in lower case.
    std::string to_string() const;

    /// The version nibble, e.g. 7 for a UUIDv7.
    int version() const noexcept;

    auto operator<=>(const Uuid&) const = default;

  private:
    explicit Uuid(const Bytes& bytes) noexcept;

    Bytes bytes_;
};

}  // namespace smartfi::domain

template <>
struct std::hash<smartfi::domain::Uuid> {
    std::size_t operator()(const smartfi::domain::Uuid& id) const noexcept;
};
