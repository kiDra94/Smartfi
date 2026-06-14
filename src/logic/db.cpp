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
#include <algorithm>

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

// creating standing orders:

void Database::ProcessStandingOrders(Database& db) {
    wxDateTime today = wxDateTime::Today();
    wxDateTime lastRun;
    // look in database for last program start
    std::string last_run_str = db.getData().last_run_date;

    // check if empty and if last_run_date is valid, then setting new last_run_date
    if (last_run_str.empty() || !lastRun.ParseISODate(last_run_str)) {
        db.getMutableData().last_run_date = today.FormatISODate().ToStdString();
        db.save();
        return;
    }

    if (lastRun.IsSameDate(today)) {
        return;
    }

    // create new transactions:
    wxDateTime checkDate = lastRun;
    checkDate.Add(wxDateSpan::Days(1)); // starting the day after last run

    bool transactionsAdded = false;

    while (checkDate <= today) {
        int currentDay = checkDate.GetDay();
        // check day in month: 28,30 or 31
        int daysInMonth = wxDateTime::GetNumberOfDays(checkDate.GetMonth(), checkDate.GetYear());

        for (const auto& order : db.getData().standing_orders) {
            if (!order.active) continue;

            int effectiveBillingDay = std::min(order.billing_day, daysInMonth);

            if (currentDay == effectiveBillingDay) {

                Transaction t;
                t._id = db.getNextId("transactions");
                t.date = checkDate.FormatISODate().ToStdString();

                t.categoryId = order.categoryId;
                t.amount = order.amount;
                t.comment = order.description + " (Auto)";
                t.from_account = order.accountId;

                t.type = "Expense"; // hardcoded
                t.to_account = 0;   // hardcoded

                db.getMutableData().transactions.push_back(t);
                transactionsAdded = true;
            }
        }

        checkDate.Add(wxDateSpan::Days(1));
    }

    db.getMutableData().last_run_date = today.FormatISODate().ToStdString();
    if (transactionsAdded) {
        db.save();
    }
}

