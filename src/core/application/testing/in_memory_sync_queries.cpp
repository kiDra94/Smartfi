/**
 * @file    in_memory_sync_queries.cpp
 * @brief   SyncQueries for tests - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/testing/in_memory_sync_queries.hpp"

namespace smartfi::application::testing {

namespace {

template <class T, class Rows>
void collect(const Rows& rows, const domain::Uuid& book_id, std::int64_t cursor,
             std::vector<T>& out) {
    for (const auto& [id, row] : rows) {
        if (row.value.book_id() == book_id && row.sync_seq > cursor) {
            out.push_back(row.value);
        }
    }
}

}  // namespace

ChangeSet InMemorySyncQueries::changes_since(const domain::Uuid& book_id,
                                             std::int64_t cursor) {
    const InMemoryState& state = database_.state();
    ChangeSet changes;
    const auto book = state.books.find(book_id);
    if (book == state.books.end()) {
        return changes;
    }
    changes.cursor = book->second.current_sync_seq;
    if (book->second.sync_seq > cursor) {
        changes.book = book->second.book;
    }
    for (const auto& [key, row] : state.members) {
        if (key.first == book_id && row.sync_seq > cursor) {
            changes.members.push_back({key.second, row.value});
        }
    }
    collect(state.accounts, book_id, cursor, changes.accounts);
    collect(state.entries, book_id, cursor, changes.entries);
    collect(state.recurring_entries, book_id, cursor,
            changes.recurring_entries);
    collect(state.budgets, book_id, cursor, changes.budgets);
    for (const auto& [id, row] : state.warnings) {
        if (row.value.book_id == book_id && row.sync_seq > cursor) {
            changes.warnings.push_back(row.value);
        }
    }
    return changes;
}

}  // namespace smartfi::application::testing
