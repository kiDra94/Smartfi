/**
 * @file    in_memory_unit_of_work.hpp
 * @brief   UnitOfWork for tests: a database in memory with real transactions
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <tuple>
#include <utility>

#include "application/ports/unit_of_work.hpp"

namespace smartfi::application::testing {

/// A stored row with the sync_seq of the commit that wrote it last.
template <class T>
struct Row {
    T value;
    std::int64_t sync_seq = 0;
};

struct BookRow {
    domain::Book book;
    std::int64_t sync_seq = 0;
    /// The per-book counters of the books table.
    std::int64_t current_sync_seq = 0;
    std::int64_t next_entry_number = 1;
};

/// Everything the in-memory database stores.
struct InMemoryState {
    std::map<domain::Uuid, BookRow> books;
    /// (book, user) -> role
    std::map<std::pair<domain::Uuid, domain::Uuid>, Row<domain::MemberRole>>
        members;
    std::map<domain::Uuid, Row<domain::Account>> accounts;
    /// Entries are stored with their Belegnummer.
    std::map<domain::Uuid, Row<domain::JournalEntry>> entries;
    std::map<domain::Uuid, Row<domain::RecurringEntry>> recurring_entries;
    std::map<domain::Uuid, Row<domain::Budget>> budgets;
    std::map<domain::Uuid, domain::User> users;
    std::map<domain::Uuid, domain::Device> devices;
    std::map<domain::Uuid, Row<JobWarning>> warnings;
};

/// The data that survives between transactions.
class InMemoryDatabase {
  public:
    const InMemoryState& state() const noexcept { return state_; }
    InMemoryState& state() noexcept { return state_; }

  private:
    InMemoryState state_;
};

/// Works on a copy of the database. commit() writes the copy back and stamps
/// every changed row with one new sync_seq per book; without commit() the copy
/// is thrown away. Belegnummern are taken from the copy, so a rollback leaves
/// no gap.
class InMemoryUnitOfWork : public UnitOfWork {
  public:
    explicit InMemoryUnitOfWork(InMemoryDatabase& database);
    ~InMemoryUnitOfWork() override;

    domain::BookRepository& books() override;
    domain::AccountRepository& accounts() override;
    domain::JournalEntryRepository& entries() override;
    domain::RecurringEntryRepository& recurring_entries() override;
    domain::BudgetRepository& budgets() override;
    domain::UserRepository& users() override;
    domain::DeviceRepository& devices() override;
    JobWarningRepository& warnings() override;

    void commit() override;

    /// What a write touched: (table, id or member key, book).
    enum class Table {
        Book,
        Member,
        Account,
        Entry,
        RecurringEntry,
        Budget,
        Warning
    };
    struct Change {
        Table table;
        domain::Uuid id;
        domain::Uuid second;  // the user for members, otherwise unused
        domain::Uuid book_id;
        auto operator<=>(const Change&) const = default;
    };

    /// For the repositories: the working copy and the change list.
    InMemoryState& working() noexcept { return working_; }
    void touched(Change change) { changes_.insert(change); }

  private:
    struct Repositories;

    InMemoryDatabase& database_;
    InMemoryState working_;
    std::set<Change> changes_;
    bool committed_ = false;
    std::unique_ptr<Repositories> repositories_;
};

class InMemoryUnitOfWorkFactory : public UnitOfWorkFactory {
  public:
    explicit InMemoryUnitOfWorkFactory(InMemoryDatabase& database)
        : database_{database} {}

    std::unique_ptr<UnitOfWork> begin() override {
        return std::make_unique<InMemoryUnitOfWork>(database_);
    }

  private:
    InMemoryDatabase& database_;
};

}  // namespace smartfi::application::testing
