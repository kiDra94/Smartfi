/**
 * @file    db.hpp
 * @brief   Core database logic for SmartFi - Interface
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */

#ifndef DB_HPP
#define DB_HPP

#include "models.hpp"

#include <string>

class Database {
  public:
    explicit Database(const std::string& filename);

    bool load();
    bool save();

    const DB_Data& getData() const { return data_; };
    DB_Data& getMutableData() { return data_; };
    int getNextId(const std::string& target) const;
    void ProcessStandingOrders(Database& db);

  private:
    std::string filename_;
    DB_Data data_;
};

#endif
