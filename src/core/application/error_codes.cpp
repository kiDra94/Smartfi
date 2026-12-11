/**
 * @file    error_codes.cpp
 * @brief   Stable codes for the errors - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/error_codes.hpp"

#include "application/errors.hpp"
#include "domain/identity/book.hpp"
#include "domain/identity/device.hpp"
#include "domain/identity/member_role.hpp"
#include "domain/identity/user.hpp"
#include "domain/ledger/account.hpp"
#include "domain/ledger/account_subtype.hpp"
#include "domain/ledger/account_type.hpp"
#include "domain/ledger/credit_card_terms.hpp"
#include "domain/ledger/journal_entry.hpp"
#include "domain/ledger/posting.hpp"
#include "domain/ledger/posting_policy.hpp"
#include "domain/planning/budget.hpp"
#include "domain/planning/cash_forecast.hpp"
#include "domain/planning/recurrence_schedule.hpp"
#include "domain/shared/account_name.hpp"
#include "domain/shared/date.hpp"
#include "domain/shared/day_of_month.hpp"
#include "domain/shared/money.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::application {

namespace {

template <class T>
bool is(const std::exception& error) {
    return dynamic_cast<const T*>(&error) != nullptr;
}

}  // namespace

std::string error_code(const std::exception& error) {
    using namespace domain;
    if (is<AccountArchived>(error)) {
        return "account_archived";
    }
    if (is<AccountCannotBeItsOwnParent>(error)) {
        return "account_cannot_be_its_own_parent";
    }
    if (is<AccountFromOtherBook>(error)) {
        return "account_from_other_book";
    }
    if (is<AlreadyReversed>(error)) {
        return "already_reversed";
    }
    if (is<BudgetRequiresExpenseAccount>(error)) {
        return "budget_requires_expense_account";
    }
    if (is<CannotReverseReversal>(error)) {
        return "cannot_reverse_reversal";
    }
    if (is<InvalidAccountName>(error)) {
        return "invalid_account_name";
    }
    if (is<InvalidBudget>(error)) {
        return "invalid_budget";
    }
    if (is<InvalidCreditCardTerms>(error)) {
        return "invalid_credit_card_terms";
    }
    if (is<InvalidDate>(error)) {
        return "invalid_date";
    }
    if (is<InvalidDayOfMonth>(error)) {
        return "invalid_day_of_month";
    }
    if (is<InvalidDeviceName>(error)) {
        return "invalid_device_name";
    }
    if (is<InvalidDisplayName>(error)) {
        return "invalid_display_name";
    }
    if (is<InvalidEmail>(error)) {
        return "invalid_email";
    }
    if (is<InvalidForecastRange>(error)) {
        return "invalid_forecast_range";
    }
    if (is<InvalidLineNumber>(error)) {
        return "invalid_line_number";
    }
    if (is<InvalidMoney>(error)) {
        return "invalid_money";
    }
    if (is<InvalidParentAccount>(error)) {
        return "invalid_parent_account";
    }
    if (is<InvalidRecurrence>(error)) {
        return "invalid_recurrence";
    }
    if (is<InvalidUuid>(error)) {
        return "invalid_uuid";
    }
    if (is<LockDateMovesBackward>(error)) {
        return "lock_date_moves_backward";
    }
    if (is<MoneyOverflow>(error)) {
        return "money_overflow";
    }
    if (is<PeriodLocked>(error)) {
        return "period_locked";
    }
    if (is<SubtypeNotAllowedForType>(error)) {
        return "subtype_not_allowed_for_type";
    }
    if (is<TooFewPostings>(error)) {
        return "too_few_postings";
    }
    if (is<UnbalancedEntry>(error)) {
        return "unbalanced_entry";
    }
    if (is<UnknownAccount>(error)) {
        return "unknown_account";
    }
    if (is<UnknownAccountSubtype>(error)) {
        return "unknown_account_subtype";
    }
    if (is<UnknownAccountType>(error)) {
        return "unknown_account_type";
    }
    if (is<UnknownMemberRole>(error)) {
        return "unknown_member_role";
    }
    if (is<ZeroPosting>(error)) {
        return "zero_posting";
    }
    if (is<NotFound>(error)) {
        return "not_found";
    }
    if (is<Conflict>(error)) {
        return "conflict";
    }
    if (is<Forbidden>(error)) {
        return "forbidden";
    }
    if (is<InvalidCredentials>(error)) {
        return "invalid_credentials";
    }
    if (is<DomainError>(error)) {
        return "invalid";
    }
    return "internal_error";
}

}  // namespace smartfi::application
