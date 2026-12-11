/**
 * @file    cash_forecast.cpp
 * @brief   "Verfügbar": the money left once everything still to come is paid
 *          - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/planning/cash_forecast.hpp"

#include <algorithm>
#include <map>

#include "domain/planning/card_statement.hpp"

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

struct Settlement {
    Date statement;
    Date payment;
    Money amount;
    bool estimated;
};

Date next_statement(const CreditCardTerms& terms, Date statement, int months) {
    const Date month = Date::from_ymd(statement.year(), statement.month(), 1)
                           .add_months(months);
    return terms.statement_day().in(month.year(), month.month());
}

/// The recurring charges on the card (all lines on it, summed), on every due
/// date in (today, horizon].
std::vector<CardPosting> planned_card_postings(const ForecastInput& input,
                                               const Uuid& card_id,
                                               Date horizon) {
    std::vector<CardPosting> planned;
    const Date first_day = input.today.add_days(1);
    for (const RecurringEntry& entry : input.recurring_entries) {
        if (!entry.is_active() || entry.is_deleted() || !entry.next_due()) {
            continue;
        }
        Money amount = Money::from_cents(0);
        for (const Posting& line : entry.lines()) {
            if (line.account_id == card_id) {
                amount = amount + line.amount;
            }
        }
        if (amount.is_zero()) {
            continue;
        }
        const Date from = std::max(*entry.next_due(), first_day);
        for (const Date& date : entry.schedule().occurrences(from, horizon)) {
            planned.push_back({date, amount});
        }
    }
    return planned;
}

/// Every settlement of the card with a payment date after today and a
/// Stichtag up to the horizon, in order.
std::vector<Settlement> card_settlements(const ForecastInput& input,
                                         const ForecastCard& card,
                                         const std::vector<CardPosting>& booked,
                                         Date horizon) {
    const CreditCardTerms& terms = card.terms;
    const std::vector<CardPosting> planned =
        planned_card_postings(input, card.id, horizon);
    const Money zero = Money::from_cents(0);

    std::vector<Settlement> result;
    // one statement before the latest one, in case its payment is still open
    Date statement = next_statement(
        terms, terms.statement_date_on_or_before(input.today), -1);
    for (; statement <= horizon;
         statement = next_statement(terms, statement, 1)) {
        const Date payment = terms.payment_date_for(statement);
        if (payment <= input.today) {
            continue;
        }
        if (statement <= input.today) {
            const auto& settled = card.settled_statements;
            if (std::find(settled.begin(), settled.end(), statement) !=
                settled.end()) {
                continue;
            }
            result.push_back({statement, payment,
                              CardStatement::amount_due(booked, statement),
                              false});
            continue;
        }
        // estimate: simulate the card up to the end of the Stichtag
        Money owed = CardStatement::owed_at_end_of(booked, statement);
        for (const CardPosting& posting : planned) {
            if (posting.date <= statement) {
                owed = owed - posting.amount;
            }
        }
        for (const Settlement& earlier : result) {
            if (earlier.payment <= statement) {
                owed = owed - earlier.amount;
            }
        }
        result.push_back({statement, payment, owed > zero ? owed : zero, true});
    }
    return result;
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

    // card settlements, by settlement account
    std::map<Uuid, std::vector<UpcomingItem>> settlement_items;
    for (const ForecastCard& card : input.cards) {
        std::vector<CardPosting> booked;
        for (const ForecastPosting& posting : input.postings) {
            if (posting.account_id == card.id) {
                booked.push_back({posting.date, posting.amount});
            }
        }
        // look a bit past until, so next_payment is found as well
        const Date horizon = std::max(input.until, input.today.add_days(62));
        const std::vector<Settlement> settlements =
            card_settlements(input, card, booked, horizon);

        CardForecast forecast{
            card.id, card.name,
            CardStatement::owed_at_end_of(booked, input.until),
            Money::from_cents(0), std::nullopt};
        forecast.remaining_limit = card.terms.limit() - forecast.owed;
        for (const Settlement& settlement : settlements) {
            if (settlement.amount.is_zero()) {
                continue;
            }
            if (!forecast.next_payment) {
                forecast.next_payment =
                    NextPayment{settlement.payment, settlement.amount,
                                settlement.estimated};
            }
            if (settlement.payment <= input.until) {
                settlement_items[card.terms.settlement_account()].push_back(
                    {settlement.payment, UpcomingKind::CardSettlement,
                     card.name, -settlement.amount, settlement.estimated});
            }
        }
        result.total_card_debt = result.total_card_debt + forecast.owed;
        result.credit_cards.push_back(std::move(forecast));
    }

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
        if (const auto it = settlement_items.find(account.id);
            it != settlement_items.end()) {
            forecast.upcoming.insert(forecast.upcoming.end(),
                                     it->second.begin(), it->second.end());
        }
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
