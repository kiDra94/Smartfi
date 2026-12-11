/**
 * @file    get_account_balances.cpp
 * @brief   Query: every account of a book with its balance - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/reporting/get_account_balances.hpp"

#include <map>

namespace smartfi::application {

std::vector<AccountBalance> GetAccountBalances::execute(
    const UserContext& user, const domain::Uuid& book_id,
    std::optional<domain::Date> as_of) {
    std::vector<domain::Account> accounts;
    {
        auto uow = transactions_.begin();
        require_role(*uow, user, book_id, domain::MemberRole::Viewer);
        accounts = uow->accounts().list(book_id);
    }
    std::map<domain::Uuid, domain::Money> sums;
    for (const AccountSum& sum :
         queries_.sums(book_id, std::nullopt, as_of.value_or(clock_.today()))) {
        sums.emplace(sum.account_id, sum.sum);
    }
    std::vector<AccountBalance> result;
    for (domain::Account& account : accounts) {
        domain::Money balance = domain::Money::from_cents(0);
        if (const auto it = sums.find(account.id()); it != sums.end()) {
            balance = domain::display_sign(account.type()) < 0 ? -it->second
                                                               : it->second;
        }
        result.push_back({std::move(account), balance});
    }
    return result;
}

}  // namespace smartfi::application
