/**
 * @file    budget.hpp
 * @brief   A spending limit for an expense account (aggregate root)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <optional>

#include "domain/shared/date.hpp"
#include "domain/shared/domain_error.hpp"
#include "domain/shared/money.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

/// The amount is not above 0, or valid_to is before valid_from.
class InvalidBudget : public DomainError {
  public:
    using DomainError::DomainError;
};

/// Spelled like the database enum budget_period.
enum class BudgetPeriod { Monthly, Yearly };

/// A range of days, both ends included.
/// A budget can only be set on an Expense account. Checked by the
/// application layer, which knows the accounts.
class BudgetRequiresExpenseAccount : public DomainError {
  public:
    using DomainError::DomainError;
};

struct DateRange {
    Date from;
    Date to;

    bool operator==(const DateRange&) const = default;
};

/// A spending limit for an expense account per month or per year, valid from
/// a date and optionally until a date. That the account is an expense account
/// is checked by the application layer.
class Budget {
  public:
    /// Throws InvalidBudget if amount <= 0 or valid_to < valid_from.
    static Budget create(Uuid id, Uuid book_id, Uuid account_id,
                         BudgetPeriod period, Money amount, Date valid_from,
                         std::optional<Date> valid_to = std::nullopt);

    Uuid id() const noexcept;
    Uuid book_id() const noexcept;
    Uuid account_id() const noexcept;
    BudgetPeriod period() const noexcept;
    Money amount() const noexcept;
    Date valid_from() const noexcept;
    const std::optional<Date>& valid_to() const noexcept;
    bool is_deleted() const noexcept;
    std::int32_t version() const noexcept;

    /// The month or the year (depending on the period) that contains the date.
    DateRange period_range(Date date) const;

    /// valid_from <= date, and date <= valid_to if there is one.
    bool is_valid_on(Date date) const noexcept;

    /// Same rules as create(). Increases the version.
    void change(Money amount, Date valid_from, std::optional<Date> valid_to);

    /// Tombstone. Later calls change nothing.
    void remove();

  private:
    Budget(Uuid id, Uuid book_id, Uuid account_id, BudgetPeriod period,
           Money amount, Date valid_from, std::optional<Date> valid_to);

    Uuid id_;
    Uuid book_id_;
    Uuid account_id_;
    BudgetPeriod period_;
    Money amount_;
    Date valid_from_;
    std::optional<Date> valid_to_;
    bool deleted_ = false;
    std::int32_t version_ = 1;
};

}  // namespace smartfi::domain
