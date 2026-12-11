/**
 * @file    test_context.hpp
 * @brief   All test doubles together, for the use case tests
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include "application/testing/fixed_clock.hpp"
#include "application/testing/in_memory_reporting_queries.hpp"
#include "application/testing/in_memory_sync_queries.hpp"
#include "application/testing/in_memory_unit_of_work.hpp"
#include "application/testing/plain_text_password_hasher.hpp"
#include "application/testing/predictable_token_service.hpp"
#include "application/testing/sequential_id_generator.hpp"

namespace smartfi::application::testing {

/// An empty in-memory database with the test doubles. Today is 08.12.2026.
struct TestContext {
    InMemoryDatabase database;
    InMemoryUnitOfWorkFactory transactions{database};
    FixedClock clock{domain::Date::from_ymd(2026, 12, 8)};
    SequentialIdGenerator ids;
    PlainTextPasswordHasher hasher;
    PredictableTokenService tokens;
    InMemoryReportingQueries queries{database};
    InMemorySyncQueries sync_queries{database};

    /// A transaction to look at the stored data in a test.
    InMemoryUnitOfWork read() { return InMemoryUnitOfWork{database}; }
};

}  // namespace smartfi::application::testing
