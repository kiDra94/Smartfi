/**
 * @file    uuid_test.cpp
 * @brief   Tests for Uuid
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/shared/uuid.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <string>
#include <unordered_map>

using smartfi::domain::DomainError;
using smartfi::domain::InvalidUuid;
using smartfi::domain::Uuid;

namespace {

// the UUIDv7 example from RFC 9562, appendix A.6
constexpr const char* kV7 = "017f22e2-79b0-7cc3-98c4-dc0c0c07398f";
constexpr const char* kV4 = "f47ac10b-58cc-4372-a567-0e02b2c3d479";

}  // namespace

TEST_CASE("Uuid: parse and to_string round trip", "[domain]") {
    REQUIRE(Uuid::parse(kV7).to_string() == kV7);
    REQUIRE(Uuid::parse(kV4).to_string() == kV4);
    REQUIRE(Uuid::parse("00000000-0000-0000-0000-000000000000").to_string() ==
            "00000000-0000-0000-0000-000000000000");
}

TEST_CASE("Uuid: parse accepts upper case, to_string is lower case",
          "[domain]") {
    const Uuid upper = Uuid::parse("017F22E2-79B0-7CC3-98C4-DC0C0C07398F");
    REQUIRE(upper.to_string() == kV7);
    REQUIRE(upper == Uuid::parse(kV7));
    REQUIRE(Uuid::parse("017f22E2-79b0-7Cc3-98C4-dc0c0C07398f") == upper);
}

TEST_CASE("Uuid: parse reads the bytes in order", "[domain]") {
    const Uuid id = Uuid::parse("00112233-4455-6677-8899-aabbccddeeff");
    const Uuid::Bytes expected{0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                               0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff};
    REQUIRE(id.bytes() == expected);
    REQUIRE(Uuid::from_bytes(expected) == id);
}

TEST_CASE("Uuid: parse rejects anything else", "[domain]") {
    const std::string text = GENERATE(
        // wrong length
        "", "017f22e2-79b0-7cc3-98c4-dc0c0c07398",
        "017f22e2-79b0-7cc3-98c4-dc0c0c07398f0",
        "017f22e279b07cc398c4dc0c0c07398f",
        "{017f22e2-79b0-7cc3-98c4-dc0c0c07398f}",
        // hyphens in the wrong place
        "017f22e27-9b0-7cc3-98c4-dc0c0c07398f",
        "017f22e2-79b07-cc3-98c4-dc0c0c07398f",
        "017f22e2-79b0-7cc39-8c4-dc0c0c07398f",
        "017f22e2-79b0-7cc3-98c4d-c0c0c07398f",
        "017f22e2_79b0_7cc3_98c4_dc0c0c07398f",
        // characters that are not hex digits
        "017f22e2-79b0-7cc3-98c4-dc0c0c07398g",
        "g17f22e2-79b0-7cc3-98c4-dc0c0c07398f",
        "017f22e2-79b0-7cc3-98c4-dc0c0c0 398f",
        "017f22e2-79b0-7cc3-98c4-dc0c0c07398-");
    CAPTURE(text);
    REQUIRE_THROWS_AS(Uuid::parse(text), InvalidUuid);
}

TEST_CASE("Uuid: InvalidUuid is a domain error", "[domain]") {
    REQUIRE_THROWS_AS(Uuid::parse("nope"), DomainError);
}

TEST_CASE("Uuid: version is the version nibble", "[domain]") {
    REQUIRE(Uuid::parse(kV7).version() == 7);
    REQUIRE(Uuid::parse(kV4).version() == 4);
    REQUIRE(Uuid::parse("00000000-0000-0000-0000-000000000000").version() == 0);
}

TEST_CASE("Uuid: == and <", "[domain]") {
    const Uuid a = Uuid::parse("00000000-0000-7000-8000-000000000001");
    const Uuid b = Uuid::parse("00000000-0000-7000-8000-000000000002");
    const Uuid c = Uuid::parse("01000000-0000-7000-8000-000000000000");
    REQUIRE(a == Uuid::parse("00000000-0000-7000-8000-000000000001"));
    REQUIRE(a != b);
    REQUIRE(a < b);
    REQUIRE(b < c);  // the first byte counts most, like the UUIDv7 time
    REQUIRE_FALSE(b < a);
}

TEST_CASE("Uuid: works as a key in std::unordered_map", "[domain]") {
    std::unordered_map<Uuid, int> map;
    map[Uuid::parse(kV7)] = 7;
    map[Uuid::parse(kV4)] = 4;
    map[Uuid::parse("017F22E2-79B0-7CC3-98C4-DC0C0C07398F")] += 10;

    REQUIRE(map.size() == 2);
    REQUIRE(map.at(Uuid::parse(kV7)) == 17);
    REQUIRE(map.at(Uuid::parse(kV4)) == 4);
    REQUIRE(map.count(Uuid::parse("00000000-0000-0000-0000-000000000000")) ==
            0);
}

TEST_CASE("Uuid: equal ids have the same hash", "[domain]") {
    const std::hash<Uuid> hash;
    REQUIRE(hash(Uuid::parse(kV7)) == hash(Uuid::parse(kV7)));
    REQUIRE(hash(Uuid::parse(kV7)) != hash(Uuid::parse(kV4)));
}
