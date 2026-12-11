/**
 * @file    credit_card_terms.cpp
 * @brief   Stichtag, Abbuchungstag, settlement account and limit of a card -
 *          Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/ledger/credit_card_terms.hpp"

namespace smartfi::domain {

namespace {

Money checked_limit(Money limit) {
    if (limit <= Money::from_cents(0)) {
        throw InvalidCreditCardTerms{"the credit limit must be above 0, not " +
                                     limit.format()};
    }
    return limit;
}

/// The first day of the month that is `months` away from the date's month.
Date first_of_month(Date date, int months) {
    return Date::from_ymd(date.year(), date.month(), 1).add_months(months);
}

}  // namespace

CreditCardTerms::CreditCardTerms(DayOfMonth statement_day,
                                 DayOfMonth payment_day,
                                 Uuid settlement_account, Money limit)
    : statement_day_{statement_day},
      payment_day_{payment_day},
      settlement_account_{settlement_account},
      limit_{checked_limit(limit)} {}

DayOfMonth CreditCardTerms::statement_day() const noexcept {
    return statement_day_;
}

DayOfMonth CreditCardTerms::payment_day() const noexcept {
    return payment_day_;
}

Uuid CreditCardTerms::settlement_account() const noexcept {
    return settlement_account_;
}

Money CreditCardTerms::limit() const noexcept {
    return limit_;
}

Date CreditCardTerms::statement_date_on_or_before(Date date) const {
    const Date this_month = statement_day_.in(date.year(), date.month());
    if (this_month <= date) {
        return this_month;
    }
    const Date previous = first_of_month(date, -1);
    return statement_day_.in(previous.year(), previous.month());
}

Date CreditCardTerms::payment_date_for(Date statement_date) const {
    const Date same_month =
        payment_day_.in(statement_date.year(), statement_date.month());
    if (same_month > statement_date) {
        return same_month;
    }
    const Date next = first_of_month(statement_date, 1);
    return payment_day_.in(next.year(), next.month());
}

Date CreditCardTerms::statement_date_after(Date statement_date,
                                           int months) const {
    const Date month = first_of_month(statement_date, months);
    return statement_day_.in(month.year(), month.month());
}

}  // namespace smartfi::domain
