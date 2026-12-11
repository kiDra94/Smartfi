/**
 * @file    account_name_test.cpp
 * @brief   Tests for AccountName
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/shared/account_name.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <string>

using smartfi::domain::AccountName;
using smartfi::domain::DomainError;
using smartfi::domain::InvalidAccountName;

TEST_CASE("AccountName: is trimmed", "[domain]") {
    REQUIRE(AccountName{"  Bank "}.value() == "Bank");
    REQUIRE(AccountName{"\tGroceries\n"}.value() == "Groceries");
    REQUIRE(AccountName{"Car  Fuel"}.value() == "Car  Fuel");
    REQUIRE(AccountName{"Bank"}.value() == "Bank");
}

TEST_CASE("AccountName: empty or only spaces throws", "[domain]") {
    const std::string text = GENERATE("", " ", "     ", "\t\n", " \r\n ");
    CAPTURE(text);
    REQUIRE_THROWS_AS(AccountName{text}, InvalidAccountName);
    REQUIRE_THROWS_AS(AccountName{text}, DomainError);
}

TEST_CASE("AccountName: 80 characters are fine, 81 throw", "[domain]") {
    REQUIRE(AccountName{std::string(80, 'a')}.value().size() == 80);
    REQUIRE(AccountName{"  " + std::string(80, 'a') + "  "}.value().size() ==
            80);
    REQUIRE_THROWS_AS(AccountName{std::string(81, 'a')}, InvalidAccountName);
}

TEST_CASE("AccountName: counts characters, not bytes", "[domain]") {
    std::string umlauts;
    for (int i = 0; i < 80; ++i) {
        umlauts += "\xC3\x96";  // Ö, 2 bytes
    }
    REQUIRE(AccountName{umlauts}.value().size() == 160);
    REQUIRE_THROWS_AS(AccountName{umlauts + "x"}, InvalidAccountName);
    REQUIRE(AccountName{"Österreich"}.value() == "Österreich");
}

TEST_CASE("AccountName: equality", "[domain]") {
    REQUIRE(AccountName{" Bank"} == AccountName{"Bank "});
    REQUIRE_FALSE(AccountName{"Bank"} == AccountName{"bank"});
}
