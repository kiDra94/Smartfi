/**
 * @file    db.cpp
 * @brief   Core database logic for SmartFi - Implementation
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */

#include "db.hpp"

#include <fstream>
#include <iostream>

Database::Database(const std::string& filename) : filename_(filename) {}

bool Database::load() {
    std::ifstream file(filename_);

    if (!file.is_open()) {
        std::cerr << "Warning: file " << filename_
                  << " is missing. Initializing empty database.\n";
        data_ = DB_Data{};
        return false;
    }

    if (file.peek() == std::ifstream::traits_type::eof()) {
        std::cerr << "Error: file " << filename_
                  << " is empty (0 Bytes). Initializing empty database.\n";
        data_ = DB_Data{};
        return false;
    }

    try {
        nlohmann::json j;
        file >> j;  // read as raw JSON
        data_ = j.get<DB_Data>();
        return true;
    } catch (const nlohmann::json::exception& e) {
        // synthax-error in json-file:
        std::cerr << "JSON parsing error: " << e.what()
                  << ". Initializing empty database.\n";
        data_ = DB_Data{};
        return false;
    }
}

bool Database::save() {
    std::ofstream file(filename_);
    if (!file.is_open())
        return false;

    nlohmann::json j = data_;
    file << j.dump(4);
    return true;
}

// helper function
template <typename T>
int calcNextId(const std::vector<T>& vec) {
    if (vec.empty()) {
        return 1;
    }
    auto maxIt =
        std::max_element(vec.begin(), vec.end(), [](const T& a, const T& b) {
            return a._id < b._id;
        });

    return maxIt->_id + 1;
}

int Database::getNextId(const std::string& target) const {
    if (target == "categories") {
        return calcNextId(data_.categories);
    }
    else if (target == "accounts") {
        return calcNextId(data_.accounts);
    }
    else if (target == "transactions") {
        return calcNextId(data_.transactions);
    }
    else if (target == "standing_orders") {
        return calcNextId(data_.standing_orders);
    }
    else if (target == "credit_cards") {
        return calcNextId(data_.credit_cards);
    }
    else if (target == "budgets") {
        return calcNextId(data_.budgets);
    }
    return 1;
}

