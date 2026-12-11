/**
 * @file    chart_template.cpp
 * @brief   The accounts a new book starts with - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/books/chart_template.hpp"

namespace smartfi::application {

std::vector<TemplateAccount> chart_template(domain::BookKind kind) {
    using domain::AccountSubtype;
    using domain::AccountType;
    if (kind == domain::BookKind::Business) {
        return {
            {"Bank", AccountType::Asset, AccountSubtype::Bank},
            {kOpeningBalancesName, AccountType::Equity,
             AccountSubtype::General},
        };
    }
    return {
        {"Bank", AccountType::Asset, AccountSubtype::Bank},
        {"Wallet", AccountType::Asset, AccountSubtype::Cash},
        {kOpeningBalancesName, AccountType::Equity, AccountSubtype::General},
        {"Salary", AccountType::Income, AccountSubtype::General},
        {"Other Income", AccountType::Income, AccountSubtype::General},
        {"Rent", AccountType::Expense, AccountSubtype::General},
        {"Utilities", AccountType::Expense, AccountSubtype::General},
        {"Groceries", AccountType::Expense, AccountSubtype::General},
        {"Transport", AccountType::Expense, AccountSubtype::General},
        {"Insurance", AccountType::Expense, AccountSubtype::General},
        {"Leisure", AccountType::Expense, AccountSubtype::General},
        {"Other Expenses", AccountType::Expense, AccountSubtype::General},
    };
}

}  // namespace smartfi::application
