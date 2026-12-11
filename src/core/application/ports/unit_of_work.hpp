/**
 * @file    unit_of_work.hpp
 * @brief   One transaction with access to all repositories (port)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <memory>

#include "application/ports/job_warnings.hpp"
#include "domain/identity/book_repository.hpp"
#include "domain/identity/device_repository.hpp"
#include "domain/identity/user_repository.hpp"
#include "domain/ledger/account_repository.hpp"
#include "domain/ledger/journal_entry_repository.hpp"
#include "domain/planning/budget_repository.hpp"
#include "domain/planning/recurring_entry_repository.hpp"

namespace smartfi::application {

/// One transaction. Every write of a commit gets one shared sync_seq per book,
/// and new entries get gapless Belegnummern per book. Without commit() nothing
/// is stored (the destructor rolls back).
class UnitOfWork {
  public:
    virtual ~UnitOfWork() = default;

    virtual domain::BookRepository& books() = 0;
    virtual domain::AccountRepository& accounts() = 0;
    virtual domain::JournalEntryRepository& entries() = 0;
    virtual domain::RecurringEntryRepository& recurring_entries() = 0;
    virtual domain::BudgetRepository& budgets() = 0;
    virtual domain::UserRepository& users() = 0;
    virtual domain::DeviceRepository& devices() = 0;
    virtual JobWarningRepository& warnings() = 0;

    virtual void commit() = 0;
};

/// Starts transactions.
class UnitOfWorkFactory {
  public:
    virtual ~UnitOfWorkFactory() = default;

    virtual std::unique_ptr<UnitOfWork> begin() = 0;
};

}  // namespace smartfi::application
