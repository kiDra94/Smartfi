/**
 * @file    job_warnings.hpp
 * @brief   Warnings of the server jobs and their storage (port)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "domain/shared/date.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::application {

/// What a server job could not do, e.g. a recurring entry in a locked
/// period. Stored per book and sent to the clients with PullChanges.
struct JobWarning {
    domain::Uuid id;
    domain::Uuid book_id;
    /// "recurring_entry_skipped" or "card_settlement_skipped".
    std::string code;
    /// The order or card the warning is about.
    domain::Uuid subject_id;
    /// The day that was not booked.
    domain::Date date;
    /// The reason, e.g. the message of PeriodLocked.
    std::string message;

    bool operator==(const JobWarning&) const = default;
};

class JobWarningRepository {
  public:
    virtual ~JobWarningRepository() = default;

    virtual void add(const JobWarning& warning) = 0;

    /// All warnings of the book, oldest first.
    virtual std::vector<JobWarning> list(const domain::Uuid& book_id) = 0;
};

}  // namespace smartfi::application
