/**
 * @file    run_due_card_settlements.hpp
 * @brief   Server job: book the credit card bills on their payment day
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <string>
#include <vector>

#include "application/ports/clock.hpp"
#include "application/ports/id_generator.hpp"
#include "application/ports/job_warnings.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/shared/date.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::application {

struct RunDueCardSettlementsResult {
    /// Number of settlements booked in this run.
    int booked = 0;
    std::vector<JobWarning> warnings;
};

/// The idempotency key of a settlement: "card-settlement:<card>:<Stichtag>".
std::string card_settlement_ref(const domain::Uuid& card_id,
                                domain::Date statement_date);

/// The part of card_settlement_ref before the Stichtag:
/// "card-settlement:<card>:".
std::string card_settlement_prefix(const domain::Uuid& card_id);

/// Runs on the server only. For every active credit card of every book and
/// every Stichtag whose payment day has been reached, it books
/// card +amount / settlement account -amount on the payment day (source
/// CardSettlement, external_ref = card_settlement_ref). The amount is what
/// was owed at the end of the Stichtag; 0 books nothing.
///
/// Payment days missed while the server was down are caught up, at most one
/// year back. The external_ref makes a second run harmless. A settlement that
/// cannot be booked (locked period, archived settlement account) becomes a
/// JobWarning once.
class RunDueCardSettlements {
  public:
    RunDueCardSettlements(UnitOfWorkFactory& transactions, IdGenerator& ids,
                          const Clock& clock)
        : transactions_{transactions}, ids_{ids}, clock_{clock} {}

    RunDueCardSettlementsResult execute();

  private:
    UnitOfWorkFactory& transactions_;
    IdGenerator& ids_;
    const Clock& clock_;
};

}  // namespace smartfi::application
