#ifndef MODELS_HPP
#define MODELS_HPP

#include <optional>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include <wx/datetime.h>

struct Category {
    std::string _id;
    std::string description;
    std::string type; // income, expense
    bool is_fav;
};

// prevent error by initializing empty json-keys with default values:
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Category, _id, description, type,
                                                is_fav)

struct Account {
    std::string _id;
    std::string name;
    double balance = 0.0;
    
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Account, _id, name, 
                                                balance)

struct Transaction {
    std::string _id;
    std::string date; // date!
    std::string type; // filters categorys!! --> income, expense
    std::string categoryId; // in Category
    double amount = 0.0;
    std::string comment;
    std::string from_account; // dropdown
    std::optional<std::string> to_account;  // allows 'null' in json
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Transaction, _id, date,
                                                categoryId, type, amount,
                                                 comment, from_account,
                                                to_account)

struct StandingOrder {
    std::string _id;
    std::string description;
    std::string categoryId;
    double amount = 0.0;
    std::string accountId;
    int billing_day = 1; // --> turns to date
    bool active = false;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(StandingOrder, _id, description,
                                                amount,  accountId,
                                                categoryId, billing_day,
                                                active)

struct CreditCard {
    std::string _id;
    std::string name;
    std::string accountId;
    double limit = 0.0;
    int billing_day = 1;
    double current_balance = 0.0;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(CreditCard, _id, name,
                                                accountId, limit, billing_day,
                                                 current_balance)

struct Budget {
    std::string _id;
    std::string categoryId;
    double limit = 0.0;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Budget, _id, categoryId, limit
                                                )

struct DB_Data {
    std::vector<Category> categories;
    std::vector<Account> accounts;
    std::vector<Transaction> transactions;
    std::vector<StandingOrder> standing_orders;
    std::vector<CreditCard> credit_cards;
    std::vector<Budget> budgets;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(DB_Data, categories, accounts,
                                                transactions, standing_orders,
                                                credit_cards, budgets)

#endif
