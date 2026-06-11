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
    std::string type;
    bool is_fav;
};

// prevent error by initializing empty json-keys with default values:
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Category, _id, description, type,
                                                is_fav)

struct Account {
    std::string _id;
    std::string name;
    std::string currency;
    double balance = 0.0;
    std::string type;
    bool real = false;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Account, _id, name, currency,
                                                balance, type, real)

struct Transaction {
    std::string _id;
    std::string date;
    std::string categoryId;
    std::string type;
    double amount = 0.0;
    std::string currency;
    std::string comment;
    std::string from_account;
    std::optional<std::string> to_account;  // allows 'null' in json
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Transaction, _id, date,
                                                categoryId, type, amount,
                                                currency, comment, from_account,
                                                to_account)

struct StandingOrder {
    std::string _id;
    std::string description;
    double amount = 0.0;
    std::string currency;
    std::string accountId;
    std::string categoryId;
    int billing_day = 1;
    bool active = false;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(StandingOrder, _id, description,
                                                amount, currency, accountId,
                                                categoryId, billing_day,
                                                active)

struct CreditCard {
    std::string _id;
    std::string name;
    std::string accountId;
    double limit = 0.0;
    int billing_day = 1;
    std::string currency;
    double current_balance = 0.0;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(CreditCard, _id, name,
                                                accountId, limit, billing_day,
                                                currency, current_balance)

struct Budget {
    std::string _id;
    std::string categoryId;
    double limit = 0.0;
    std::string currency;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Budget, _id, categoryId, limit,
                                                currency)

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
