/**
 * @file    credit_card_terms.hpp
 * @brief   Stichtag, Abbuchungstag, settlement account and limit of a card
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include "domain/shared/date.hpp"
#include "domain/shared/day_of_month.hpp"
#include "domain/shared/domain_error.hpp"
#include "domain/shared/money.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

/// The terms of a credit card are not valid, or a card is missing them.
class InvalidCreditCardTerms : public DomainError {
  public:
    using DomainError::DomainError;
};

/// Kartenkonditionen. The statement closes at the end of the Stichtag
/// (statement_day). The amount owed at that moment is debited from the
/// settlement account on the next Abbuchungstag (payment_day).
///
/// That the settlement account is an Asset account is checked by the
/// application layer, because it needs to look up another account.
class CreditCardTerms {
  public:
    /// Throws InvalidCreditCardTerms if the limit is not above 0.
    CreditCardTerms(DayOfMonth statement_day, DayOfMonth payment_day,
                    Uuid settlement_account, Money limit);

    DayOfMonth statement_day() const noexcept;
    DayOfMonth payment_day() const noexcept;
    Uuid settlement_account() const noexcept;
    Money limit() const noexcept;

    /// The latest Stichtag on or before the date.
    Date statement_date_on_or_before(Date date) const;

    /// The first Abbuchungstag strictly after the statement date, also when
    /// it is in the next month (Stichtag 28th, Abbuchung 5th).
    Date payment_date_for(Date statement_date) const;

    /// The Stichtag `months` months after (or before, if negative) the given
    /// Stichtag; the day is clamped in short months, so the 31st stays the
    /// 31st where the month has one.
    Date statement_date_after(Date statement_date, int months = 1) const;

    bool operator==(const CreditCardTerms&) const = default;

  private:
    DayOfMonth statement_day_;
    DayOfMonth payment_day_;
    Uuid settlement_account_;
    Money limit_;
};

}  // namespace smartfi::domain
