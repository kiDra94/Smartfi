/**
 * @file    recurring_entry_repository.hpp
 * @brief   Storage of recurring entries (interface)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "domain/planning/recurring_entry.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

class RecurringEntryRepository {
  public:
    virtual ~RecurringEntryRepository() = default;

    virtual std::optional<RecurringEntry> find(const Uuid& book_id,
                                               const Uuid& id) = 0;

    /// All recurring entries of the book that are not deleted.
    virtual std::vector<RecurringEntry> list(const Uuid& book_id) = 0;

    virtual void add(const RecurringEntry& entry) = 0;

    /// Stores the entry (all lines are replaced) if the stored version is
    /// still expected_version. Returns false if someone else changed it first.
    virtual bool save(const RecurringEntry& entry,
                      std::int32_t expected_version) = 0;
};

}  // namespace smartfi::domain
