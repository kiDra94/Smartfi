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

const DB_Data& Database::getData() const {
    return data_;
}
