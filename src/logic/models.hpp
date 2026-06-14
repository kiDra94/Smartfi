#ifndef MODELS_HPP
#define MODELS_HPP

#include <wx/datetime.h>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

struct Category {
    int _id;
    std::string name;
    std::string description;
    std::string type;  // income, expense
    bool is_fav;
};

// prevent error by initializing empty json-keys with default values:
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Category, _id, name, description,
                                                type, is_fav)

struct Account {
    int _id;
    std::string name;
    std::string category;
    double balance = 0.0;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Account, _id, name, category, balance)

struct Transaction {
    int _id;
    std::string date;        // date!
    std::string type;        // filters categorys!! --> income, expense
    int categoryId;  // in Category
    double amount = 0.0;
    std::string comment;
    int from_account;               // dropdown
    int to_account;  // allows 'null' in json
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Transaction, _id, date,
                                                categoryId, type, amount,
                                                comment, from_account,
                                                to_account)

struct StandingOrder {
    int _id;
    std::string description;
    int categoryId;
    double amount = 0.0;
    int accountId;
    int billing_day = 1;  // --> turns to date
    bool active = false;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(StandingOrder, _id, description,
                                                amount, accountId, categoryId,
                                                billing_day, active)

struct CreditCard {
    int _id;
    std::string name;
    int accountId;
    double limit = 0.0;
    int billing_day = 1;
    double current_balance = 0.0;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(CreditCard, _id, name,
                                                accountId, limit, billing_day,
                                                current_balance)

struct Budget {
    int _id;
    int categoryId;
    double limit = 0.0;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Budget, _id, categoryId, limit)

struct DB_Data {
    std::string last_run_date = "";
    std::vector<Category> categories;
    std::vector<Account> accounts;
    std::vector<Transaction> transactions;
    std::vector<StandingOrder> standing_orders;
    std::vector<CreditCard> credit_cards;
    std::vector<Budget> budgets;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(DB_Data, last_run_date, categories, accounts,
                                                transactions, standing_orders,
                                                credit_cards, budgets)

#endif
