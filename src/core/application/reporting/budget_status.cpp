/**
 * @file    budget_status.cpp
 * @brief   Query: how much of each budget is spent - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/reporting/budget_status.hpp"

#include <algorithm>
#include <map>
#include <set>

#include "domain/ledger/account.hpp"

namespace smartfi::application {

namespace {

/// The account and every account below it.
std::set<domain::Uuid> with_children(
    const domain::Uuid& root,
    const std::multimap<domain::Uuid, domain::Uuid>& children) {
    std::set<domain::Uuid> result{root};
    std::vector<domain::Uuid> open{root};
    while (!open.empty()) {
        const domain::Uuid parent = open.back();
        open.pop_back();
        const auto [begin, end] = children.equal_range(parent);
        for (auto it = begin; it != end; ++it) {
            if (result.insert(it->second).second) {
                open.push_back(it->second);
            }
        }
    }
    return result;
}

}  // namespace

std::int64_t percent_of(domain::Money part, domain::Money whole) {
    const std::int64_t p = part.cents();
    const std::int64_t w = whole.cents();
    // split so that p * 100 cannot overflow for large amounts
    return p / w * 100 + p % w * 100 / w;
}

std::vector<BudgetLine> BudgetStatus::execute(const UserContext& user,
                                              const domain::Uuid& book_id,
                                              int year, unsigned month) {
    const domain::Date first = domain::Date::from_ymd(year, month, 1);
    const domain::Date last = domain::Date::from_ymd(
        year, month, domain::Date::days_in_month(year, month));

    std::vector<domain::Budget> budgets;
    std::multimap<domain::Uuid, domain::Uuid> children;
    {
        auto uow = transactions_.begin();
        require_role(*uow, user, book_id, domain::MemberRole::Viewer);
        budgets = uow->budgets().list(book_id);
        for (const auto& account : uow->accounts().list(book_id)) {
            if (account.parent_id()) {
                children.emplace(*account.parent_id(), account.id());
            }
        }
    }

    std::vector<BudgetLine> result;
    for (const domain::Budget& budget : budgets) {
        const bool overlaps =
            budget.valid_from() <= last &&
            (!budget.valid_to() || first <= *budget.valid_to());
        if (!overlaps) {
            continue;
        }
        const domain::DateRange range = budget.period_range(first);
        const auto accounts = with_children(budget.account_id(), children);
        domain::Money spent = domain::Money::from_cents(0);
        for (const AccountSum& sum :
             queries_.sums(book_id, range.from, range.to)) {
            if (accounts.contains(sum.account_id)) {
                spent = spent + sum.sum;  // expense: debit = spent
            }
        }
        result.push_back({budget, range, budget.amount(), spent,
                          budget.amount() - spent,
                          percent_of(spent, budget.amount())});
    }
    std::stable_sort(result.begin(), result.end(),
                     [](const BudgetLine& a, const BudgetLine& b) {
                         return a.limit > b.limit;
                     });
    return result;
}

}  // namespace smartfi::application
