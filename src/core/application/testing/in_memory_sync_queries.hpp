/**
 * @file    in_memory_sync_queries.hpp
 * @brief   SyncQueries for tests, on the in-memory database
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include "application/ports/sync_queries.hpp"
#include "application/testing/in_memory_unit_of_work.hpp"

namespace smartfi::application::testing {

class InMemorySyncQueries : public SyncQueries {
  public:
    explicit InMemorySyncQueries(const InMemoryDatabase& database)
        : database_{database} {}

    ChangeSet changes_since(const domain::Uuid& book_id,
                            std::int64_t cursor) override;

  private:
    const InMemoryDatabase& database_;
};

}  // namespace smartfi::application::testing
