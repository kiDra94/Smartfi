/**
 * @file    uuid.cpp
 * @brief   A 128-bit identifier in the canonical text form - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

namespace {

constexpr std::size_t kTextLength = 36;

bool is_hyphen_position(std::size_t pos) noexcept {
    return pos == 8 || pos == 13 || pos == 18 || pos == 23;
}

/// The value of a hex digit, or -1.
int hex_value(char c) noexcept {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

[[noreturn]] void invalid(std::string_view text) {
    throw InvalidUuid{"not a UUID: \"" + std::string{text} + "\""};
}

}  // namespace

Uuid::Uuid(const Bytes& bytes) noexcept : bytes_{bytes} {}

Uuid Uuid::from_bytes(const Bytes& bytes) noexcept {
    return Uuid{bytes};
}

Uuid Uuid::parse(std::string_view text) {
    if (text.size() != kTextLength) {
        invalid(text);
    }
    Bytes bytes{};
    std::size_t nibble = 0;
    for (std::size_t pos = 0; pos < kTextLength; ++pos) {
        if (is_hyphen_position(pos)) {
            if (text[pos] != '-') {
                invalid(text);
            }
            continue;
        }
        const int value = hex_value(text[pos]);
        if (value < 0) {
            invalid(text);
        }
        auto& byte = bytes[nibble / 2];
        byte = static_cast<std::uint8_t>(nibble % 2 == 0 ? value << 4
                                                         : byte | value);
        ++nibble;
    }
    return Uuid{bytes};
}

const Uuid::Bytes& Uuid::bytes() const noexcept {
    return bytes_;
}

std::string Uuid::to_string() const {
    constexpr std::string_view digits = "0123456789abcdef";
    std::string text;
    text.reserve(kTextLength);
    for (std::size_t i = 0; i < bytes_.size(); ++i) {
        if (i == 4 || i == 6 || i == 8 || i == 10) {
            text += '-';
        }
        text += digits[bytes_[i] >> 4];
        text += digits[bytes_[i] & 0x0f];
    }
    return text;
}

int Uuid::version() const noexcept {
    return bytes_[6] >> 4;
}

}  // namespace smartfi::domain

std::size_t std::hash<smartfi::domain::Uuid>::operator()(
    const smartfi::domain::Uuid& id) const noexcept {
    // FNV-1a over the 16 bytes
    std::uint64_t hash = 14695981039346656037ULL;
    for (const std::uint8_t byte : id.bytes()) {
        hash ^= byte;
        hash *= 1099511628211ULL;
    }
    return static_cast<std::size_t>(hash);
}
