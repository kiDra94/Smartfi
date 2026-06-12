/**
 * @file    db_test.cpp
 * @brief   Core database testing for SmartFi - Implementation
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */

#include "db.hpp"
#include <catch2/catch_test_macros.hpp>
#include <fstream>
#include <filesystem>
// helper for cleaning up:
struct FileCleaner {
    std::string filename;
    explicit FileCleaner(std::string name) : filename(name) {}
    // destructor!
    ~FileCleaner() {
        std::filesystem::remove(filename);
    }
};

TEST_CASE("Database: empty file (0 Bytes)", "[database]") {
    const std::string test_file = "empty_test.json";

    // create file with 0 byte:
    std::ofstream out(test_file);
    FileCleaner cleaner(test_file);
    out.close();

    Database db(test_file);

    // load() returns false:
    REQUIRE(db.load() == false);

    // db exists, but is empty:
    REQUIRE(db.getData().transactions.empty() == true);
    REQUIRE(db.getData().categories.empty() == true);
}

TEST_CASE("Database: missing file", "[database]") {
    // non existing filename
    Database db("does_not_exist_xyz.json");

    REQUIRE(db.load() == false);
    REQUIRE(db.getData().accounts.empty() == true);
}

TEST_CASE("Database: corrupt JSON (synthax)", "[database]") {
    const std::string test_file = "corrupted_test.json";

    // missing bracket in json-file
    FileCleaner cleaner(test_file);
    std::ofstream out(test_file);
    out << "{ \"transactions\": [ { \"amount\": 100.0 } ]";
    out.close();

    Database db(test_file);

    REQUIRE(db.load() == false);
    REQUIRE(db.getData().transactions.empty() == true);
}

TEST_CASE("Database: valid json correctly parsed", "[database]") {
    const std::string test_file = "valid_test.json";
    FileCleaner cleaner(test_file);

    std::ofstream out(test_file);
    out << R"({
        "transactions": [
            {
                "_id": 1,
                "amount": 50.0,
                "from_account": 1,
                "to_account": 0
            }
        ]
    })";
    out.close();

    Database db(test_file);

    REQUIRE(db.load() == true);

    const auto& data = db.getData();
    REQUIRE(data.transactions.size() == 1);

    CHECK(data.transactions[0].amount == 50.0);
    CHECK(data.transactions[0]._id == 1);

    // check for correct parsing of "null"
    CHECK(data.transactions[0].to_account == 0);

    CHECK(data.transactions[0].from_account == 1);
}
