/**
 * @file    run_due_recurring_entries.hpp
 * @brief   Server job: book every recurring entry that is due
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <vector>

#include "application/ports/clock.hpp"
#include "application/ports/id_generator.hpp"
#include "application/ports/job_warnings.hpp"
#include "application/ports/unit_of_work.hpp"

namespace smartfi::application {

struct RunDueRecurringEntriesResult {
    /// Number of entries booked in this run.
    int booked = 0;
    std::vector<JobWarning> warnings;
};

/// Runs on the server only (daily, and at start-up). For every active
/// recurring entry of every book it books one entry per due date up to
/// Clock::today(), so dates missed while the server was down are caught up.
/// The entries have source Recurring and recurring_ref = (order, due date).
///
/// A due date that cannot be booked (locked period, archived account) is
/// skipped: it is stored as a JobWarning and the order moves on, so the
/// other dates are still booked and the warning is not repeated. Each order
/// is one transaction; a second run books nothing new.
class RunDueRecurringEntries {
  public:
    RunDueRecurringEntries(UnitOfWorkFactory& transactions, IdGenerator& ids,
                           const Clock& clock)
        : transactions_{transactions}, ids_{ids}, clock_{clock} {}

    RunDueRecurringEntriesResult execute();

  private:
    UnitOfWorkFactory& transactions_;
    IdGenerator& ids_;
    const Clock& clock_;
};

}  // namespace smartfi::application
