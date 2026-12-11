/**
 * @file    monthly_report.cpp
 * @brief   Query: income, expense and asset changes of one month -
 *          Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/reporting/monthly_report.hpp"

#include <algorithm>
#include <map>

#include "domain/ledger/account.hpp"

namespace smartfi::application {

namespace {

void sort_by_name(std::vector<ReportLine>& lines) {
    std::sort(lines.begin(), lines.end(),
              [](const ReportLine& a, const ReportLine& b) {
                  return a.name < b.name;
              });
}

}  // namespace

MonthlyReportResult MonthlyReport::execute(const UserContext& user,
                                           const domain::Uuid& book_id,
                                           int year, unsigned month) {
    const domain::Date first = domain::Date::from_ymd(year, month, 1);
    const domain::Date last = domain::Date::from_ymd(
        year, month, domain::Date::days_in_month(year, month));

    std::map<domain::Uuid, domain::Account> accounts;
    {
        auto uow = transactions_.begin();
        require_role(*uow, user, book_id, domain::MemberRole::Viewer);
        for (auto& account : uow->accounts().list(book_id)) {
            accounts.emplace(account.id(), std::move(account));
        }
    }

    const domain::Money zero = domain::Money::from_cents(0);
    MonthlyReportResult result{year, month, {}, {}, {}, zero, zero, zero};
    for (const AccountSum& sum : queries_.sums(book_id, first, last)) {
        const auto it = accounts.find(sum.account_id);
        if (it == accounts.end() || sum.sum.is_zero()) {
            continue;
        }
        const domain::Account& account = it->second;
        const domain::Money amount =
            domain::display_sign(account.type()) < 0 ? -sum.sum : sum.sum;
        const ReportLine line{account.id(), account.name().value(), amount};
        switch (account.type()) {
            case domain::AccountType::Income:
                result.income.push_back(line);
                result.total_income = result.total_income + amount;
                break;
            case domain::AccountType::Expense:
                result.expense.push_back(line);
                result.total_expense = result.total_expense + amount;
                break;
            case domain::AccountType::Asset:
                result.asset_changes.push_back(line);
                break;
            default:
                break;
        }
    }
    sort_by_name(result.income);
    sort_by_name(result.expense);
    sort_by_name(result.asset_changes);
    result.net = result.total_income - result.total_expense;
    return result;
}

}  // namespace smartfi::application
