/**
 * @file    cash_forecast.cpp
 * @brief   "Verfügbar": the money left once everything still to come is paid
 *          - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/planning/cash_forecast.hpp"

#include <algorithm>

namespace smartfi::domain {

namespace {

constexpr int kMaxDays = 366;

bool is_shown(AccountSubtype subtype) noexcept {
    return subtype == AccountSubtype::Cash || subtype == AccountSubtype::Bank ||
           subtype == AccountSubtype::Savings;
}

/// The (negative) lines of a recurring entry on the account, summed.
Money outflow_on(const RecurringEntry& entry, const Uuid& account_id) {
    Money sum = Money::from_cents(0);
    for (const Posting& line : entry.lines()) {
        if (line.account_id == account_id &&
            line.amount < Money::from_cents(0)) {
            sum = sum + line.amount;
        }
    }
    return sum;
}

std::vector<UpcomingItem> recurring_items(const ForecastInput& input,
                                          const Uuid& account_id) {
    std::vector<UpcomingItem> items;
    const Date first_day = input.today.add_days(1);
    for (const RecurringEntry& entry : input.recurring_entries) {
        if (!entry.is_active() || entry.is_deleted() || !entry.next_due()) {
            continue;
        }
        const Money amount = outflow_on(entry, account_id);
        if (amount.is_zero()) {
            continue;
        }
        const Date from = std::max(*entry.next_due(), first_day);
        for (const Date& date :
             entry.schedule().occurrences(from, input.until)) {
            items.push_back(
                {date, UpcomingKind::Recurring, entry.description(), amount});
        }
    }
    return items;
}

}  // namespace

ForecastResult CashForecast::calculate(const ForecastInput& input) {
    if (input.until < input.today ||
        input.today.days_until(input.until) > kMaxDays) {
        throw InvalidForecastRange{"the forecast must end between " +
                                   input.today.to_string() +
                                   " and 366 days "
                                   "later, not on " +
                                   input.until.to_string()};
    }

    ForecastResult result{input.until, {}, Money::from_cents(0)};
    for (const ForecastAccount& account : input.accounts) {
        if (!is_shown(account.subtype)) {
            continue;
        }
        AccountForecast forecast{account.id,
                                 account.name,
                                 account.subtype,
                                 Money::from_cents(0),
                                 recurring_items(input, account.id),
                                 Money::from_cents(0),
                                 false};
        for (const ForecastPosting& posting : input.postings) {
            if (posting.account_id != account.id) {
                continue;
            }
            if (posting.date <= input.today) {
                forecast.balance = forecast.balance + posting.amount;
            } else if (posting.date <= input.until &&
                       posting.amount < Money::from_cents(0)) {
                forecast.upcoming.push_back({posting.date, UpcomingKind::Entry,
                                             posting.description,
                                             posting.amount});
            }
        }
        std::stable_sort(forecast.upcoming.begin(), forecast.upcoming.end(),
                         [](const UpcomingItem& a, const UpcomingItem& b) {
                             return a.date < b.date;
                         });
        forecast.available = forecast.balance;
        for (const UpcomingItem& item : forecast.upcoming) {
            forecast.available = forecast.available + item.amount;
        }
        forecast.negative = forecast.available < Money::from_cents(0);
        if (is_payment_account(account.subtype)) {
            result.total_available =
                result.total_available + forecast.available;
        }
        result.accounts.push_back(std::move(forecast));
    }
    return result;
}

}  // namespace smartfi::domain
