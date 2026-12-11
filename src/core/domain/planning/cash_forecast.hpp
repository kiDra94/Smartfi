/**
 * @file    cash_forecast.hpp
 * @brief   "Verfügbar": the money left once everything still to come is paid
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "domain/ledger/account_subtype.hpp"
#include "domain/ledger/credit_card_terms.hpp"
#include "domain/planning/recurring_entry.hpp"
#include "domain/shared/date.hpp"
#include "domain/shared/domain_error.hpp"
#include "domain/shared/money.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

/// until is before today or more than 366 days after it.
class InvalidForecastRange : public DomainError {
  public:
    using DomainError::DomainError;
};

/// An account the forecast is shown for (cash, bank or savings).
struct ForecastAccount {
    Uuid id;
    std::string name;
    AccountSubtype subtype;
};

/// A booked posting on one of the accounts, also with a future date.
struct ForecastPosting {
    Uuid account_id;
    Date date;
    Money amount;
    std::string description;
};

/// A credit card account. Its postings are part of ForecastInput::postings.
struct ForecastCard {
    Uuid id;
    std::string name;
    CreditCardTerms terms;
    /// The Stichtage whose settlement is already booked (external_ref
    /// "card-settlement:<card>:<statement date>").
    std::vector<Date> settled_statements;
};

/// Everything the calculation needs; collected by the application layer.
struct ForecastInput {
    Date today;
    Date until;
    std::vector<ForecastAccount> accounts;
    std::vector<ForecastPosting> postings;
    std::vector<RecurringEntry> recurring_entries;
    std::vector<ForecastCard> cards = {};
};

enum class UpcomingKind { Recurring, Entry, CardSettlement };

/// One outflow that is still to come. The amount is negative.
struct UpcomingItem {
    Date date;
    UpcomingKind kind;
    std::string description;
    Money amount;
    bool estimated = false;

    bool operator==(const UpcomingItem&) const = default;
};

struct AccountForecast {
    Uuid account_id;
    std::string name;
    AccountSubtype subtype;
    /// The sum of the postings up to and including today.
    Money balance;
    /// Sorted by date.
    std::vector<UpcomingItem> upcoming;
    /// balance plus the (negative) upcoming amounts.
    Money available;
    /// available is below 0.
    bool negative;
};

/// The next debit of a card from its settlement account.
struct NextPayment {
    Date date;
    Money amount;
    bool estimated;

    bool operator==(const NextPayment&) const = default;
};

struct CardForecast {
    Uuid account_id;
    std::string name;
    /// What is owed on the card: all booked card postings up to until, also
    /// purchases that are paid after the range.
    Money owed;
    /// limit - owed.
    Money remaining_limit;
    /// The first settlement after today with an amount above 0.
    std::optional<NextPayment> next_payment;
};

struct ForecastResult {
    Date until;
    std::vector<AccountForecast> accounts;
    /// The sum of available over the payment accounts (cash and bank).
    Money total_available;
    /// The sum of owed over all cards. Always shown next to "Verfügbar".
    Money total_card_debt = Money::from_cents(0);
    std::vector<CardForecast> credit_cards = {};
};

/// The "Verfügbar" calculation from backend-architecture.md 7.4, as a pure
/// function. Only outflows count: expected income is ignored.
///
/// Card settlements are subtracted from the settlement account when their
/// payment date is in (today, until]. A Stichtag that has passed gives the
/// exact amount (or nothing if the settlement is booked already); a future
/// Stichtag gives an estimate from the card postings, the recurring charges
/// on the card and the earlier settlements paid in between.
class CashForecast {
  public:
    /// Throws InvalidForecastRange unless today <= until <= today + 366.
    static ForecastResult calculate(const ForecastInput& input);
};

}  // namespace smartfi::domain
