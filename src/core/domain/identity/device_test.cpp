/**
 * @file    device_test.cpp
 * @brief   Tests for Device and the DeviceRepository interface
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/identity/device.hpp"

#include <catch2/catch_test_macros.hpp>
#include <type_traits>

#include "domain/identity/device_repository.hpp"

using smartfi::domain::Device;
using smartfi::domain::DeviceRepository;
using smartfi::domain::DomainError;
using smartfi::domain::InvalidDeviceName;
using smartfi::domain::Uuid;

namespace {

const Uuid kDevice = Uuid::parse("00000000-0000-7000-8000-000000000001");
const Uuid kUser = Uuid::parse("00000000-0000-7000-8000-000000000002");

class FakeDeviceRepository : public DeviceRepository {
  public:
    std::optional<Device> find(const Uuid&) override { return std::nullopt; }
    std::optional<Device> find_by_token_hash(std::string_view) override {
        return std::nullopt;
    }
    std::vector<Device> list_for_user(const Uuid&) override { return {}; }
    void add(const Device&) override {}
    void save(const Device&) override {}
};

}  // namespace

TEST_CASE("Device: create keeps the values", "[domain]") {
    const Device device = Device::create(kDevice, kUser, " Laptop ", "abc123");
    REQUIRE(device.id() == kDevice);
    REQUIRE(device.user_id() == kUser);
    REQUIRE(device.name() == "Laptop");
    REQUIRE(device.token_hash() == "abc123");
    REQUIRE_FALSE(device.is_revoked());
}

TEST_CASE("Device: an empty name throws InvalidDeviceName", "[domain]") {
    REQUIRE_THROWS_AS(Device::create(kDevice, kUser, "", "x"),
                      InvalidDeviceName);
    REQUIRE_THROWS_AS(Device::create(kDevice, kUser, "  \t", "x"),
                      InvalidDeviceName);
    REQUIRE_THROWS_AS(Device::create(kDevice, kUser, "", "x"), DomainError);
}

TEST_CASE("Device: revoke", "[domain]") {
    Device device = Device::create(kDevice, kUser, "Phone", "x");
    device.revoke();
    REQUIRE(device.is_revoked());
    device.revoke();  // twice changes nothing
    REQUIRE(device.is_revoked());
}

TEST_CASE("DeviceRepository: is an interface that can be implemented",
          "[domain]") {
    STATIC_REQUIRE(std::is_abstract_v<DeviceRepository>);
    STATIC_REQUIRE_FALSE(std::is_abstract_v<FakeDeviceRepository>);
    FakeDeviceRepository repository;
    REQUIRE(repository.list_for_user(kUser).empty());
}
