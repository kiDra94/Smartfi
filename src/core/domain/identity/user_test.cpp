/**
 * @file    user_test.cpp
 * @brief   Tests for User and the UserRepository interface
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/identity/user.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <string>
#include <type_traits>

#include "domain/identity/user_repository.hpp"

using smartfi::domain::DomainError;
using smartfi::domain::InvalidDisplayName;
using smartfi::domain::InvalidEmail;
using smartfi::domain::User;
using smartfi::domain::UserRepository;
using smartfi::domain::Uuid;

namespace {

const Uuid kUser = Uuid::parse("00000000-0000-7000-8000-000000000001");

User user(std::string_view email, std::string_view name = "Drazen") {
    return User::create(kUser, email, name, "$argon2id$hash");
}

class FakeUserRepository : public UserRepository {
  public:
    std::optional<User> find(const Uuid&) override { return std::nullopt; }
    std::optional<User> find_by_email(std::string_view) override {
        return std::nullopt;
    }
    void add(const User&) override {}
};

}  // namespace

TEST_CASE("User: create keeps the values", "[domain]") {
    const User u = user("drazen@example.com", "Drazen P.");
    REQUIRE(u.id() == kUser);
    REQUIRE(u.email() == "drazen@example.com");
    REQUIRE(u.display_name() == "Drazen P.");
    REQUIRE(u.password_hash() == "$argon2id$hash");
}

TEST_CASE("User: the email is trimmed and lower-cased", "[domain]") {
    REQUIRE(user("  Drazen@Example.COM \n").email() == "drazen@example.com");
    REQUIRE(User::normalize_email(" A@B.at ") == "a@b.at");
}

TEST_CASE("User: the display name is trimmed", "[domain]") {
    REQUIRE(user("a@b.at", "  Drazen ").display_name() == "Drazen");
}

TEST_CASE("User: an invalid email throws InvalidEmail", "[domain]") {
    const std::string email =
        GENERATE("", "   ", "drazen", "@example.com", "drazen@", "a b@c.at");
    CAPTURE(email);
    REQUIRE_THROWS_AS(user(email), InvalidEmail);
    REQUIRE_THROWS_AS(user(email), DomainError);
}

TEST_CASE("User: an empty display name throws InvalidDisplayName", "[domain]") {
    REQUIRE_THROWS_AS(user("a@b.at", ""), InvalidDisplayName);
    REQUIRE_THROWS_AS(user("a@b.at", " \t "), InvalidDisplayName);
}

TEST_CASE("UserRepository: is an interface that can be implemented",
          "[domain]") {
    STATIC_REQUIRE(std::is_abstract_v<UserRepository>);
    STATIC_REQUIRE_FALSE(std::is_abstract_v<FakeUserRepository>);
    FakeUserRepository repository;
    REQUIRE_FALSE(repository.find_by_email("a@b.at"));
}
