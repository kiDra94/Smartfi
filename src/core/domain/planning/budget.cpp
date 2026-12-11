/**
 * @file    budget.cpp
 * @brief   A spending limit for an expense account (aggregate root) -
 *          Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/planning/budget.hpp"

namespace smartfi::domain {

namespace {

void check(Money amount, Date valid_from, const std::optional<Date>& valid_to) {
    if (amount <= Money::from_cents(0)) {
        throw InvalidBudget{"the budget must be above 0, not " +
                            amount.format()};
    }
    if (valid_to && *valid_to < valid_from) {
        throw InvalidBudget{"valid_to " + valid_to->to_string() +
                            " is before valid_from " + valid_from.to_string()};
    }
}

}  // namespace

Budget Budget::create(Uuid id, Uuid book_id, Uuid account_id,
                      BudgetPeriod period, Money amount, Date valid_from,
                      std::optional<Date> valid_to) {
    check(amount, valid_from, valid_to);
    return Budget{id,     book_id,    account_id, period,
                  amount, valid_from, valid_to};
}

Budget::Budget(Uuid id, Uuid book_id, Uuid account_id, BudgetPeriod period,
               Money amount, Date valid_from, std::optional<Date> valid_to)
    : id_{id},
      book_id_{book_id},
      account_id_{account_id},
      period_{period},
      amount_{amount},
      valid_from_{valid_from},
      valid_to_{valid_to} {}

Uuid Budget::id() const noexcept {
    return id_;
}
Uuid Budget::book_id() const noexcept {
    return book_id_;
}
Uuid Budget::account_id() const noexcept {
    return account_id_;
}
BudgetPeriod Budget::period() const noexcept {
    return period_;
}
Money Budget::amount() const noexcept {
    return amount_;
}
Date Budget::valid_from() const noexcept {
    return valid_from_;
}
const std::optional<Date>& Budget::valid_to() const noexcept {
    return valid_to_;
}
bool Budget::is_deleted() const noexcept {
    return deleted_;
}
std::int32_t Budget::version() const noexcept {
    return version_;
}

DateRange Budget::period_range(Date date) const {
    if (period_ == BudgetPeriod::Yearly) {
        return {Date::from_ymd(date.year(), 1, 1),
                Date::from_ymd(date.year(), 12, 31)};
    }
    return {Date::from_ymd(date.year(), date.month(), 1),
            Date::from_ymd(date.year(), date.month(),
                           Date::days_in_month(date.year(), date.month()))};
}

bool Budget::is_valid_on(Date date) const noexcept {
    return valid_from_ <= date && (!valid_to_ || date <= *valid_to_);
}

void Budget::change(Money amount, Date valid_from,
                    std::optional<Date> valid_to) {
    check(amount, valid_from, valid_to);
    amount_ = amount;
    valid_from_ = valid_from;
    valid_to_ = valid_to;
    ++version_;
}

void Budget::remove() {
    if (deleted_) {
        return;
    }
    deleted_ = true;
    ++version_;
}

}  // namespace smartfi::domain
