/**
 * @file    in_memory_unit_of_work.cpp
 * @brief   UnitOfWork for tests - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/testing/in_memory_unit_of_work.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

namespace smartfi::application::testing {

using domain::Account;
using domain::Book;
using domain::Budget;
using domain::Device;
using domain::JournalEntry;
using domain::MemberRole;
using domain::RecurringEntry;
using domain::User;
using domain::Uuid;
using Table = InMemoryUnitOfWork::Table;

namespace {

class Books : public domain::BookRepository {
  public:
    explicit Books(InMemoryUnitOfWork& uow) : uow_{uow} {}

    std::optional<Book> find(const Uuid& id) override {
        const auto& books = uow_.working().books;
        const auto it = books.find(id);
        if (it == books.end()) {
            return std::nullopt;
        }
        return it->second.book;
    }

    std::vector<Book> list_for_user(const Uuid& user_id) override {
        std::vector<Book> result;
        for (const auto& [key, role] : uow_.working().members) {
            if (key.second == user_id) {
                if (auto book = find(key.first)) {
                    result.push_back(*book);
                }
            }
        }
        return result;
    }

    void add(const Book& book, const Uuid& owner_id) override {
        auto& state = uow_.working();
        if (!state.books.emplace(book.id(), BookRow{book}).second) {
            throw std::logic_error{"duplicate book id"};
        }
        state.members.insert_or_assign(std::pair{book.id(), owner_id},
                                       Row<MemberRole>{MemberRole::Owner});
        uow_.touched({Table::Book, book.id(), book.id(), book.id()});
        uow_.touched({Table::Member, book.id(), owner_id, book.id()});
    }

    void save(const Book& book) override {
        auto& books = uow_.working().books;
        const auto it = books.find(book.id());
        if (it == books.end()) {
            throw std::logic_error{"save of an unknown book"};
        }
        it->second.book = book;
        uow_.touched({Table::Book, book.id(), book.id(), book.id()});
    }

    std::vector<Book> list_all() override {
        std::vector<Book> result;
        for (const auto& [id, row] : uow_.working().books) {
            result.push_back(row.book);
        }
        return result;
    }

    std::optional<MemberRole> role_of(const Uuid& book_id,
                                      const Uuid& user_id) override {
        const auto& members = uow_.working().members;
        const auto it = members.find({book_id, user_id});
        if (it == members.end()) {
            return std::nullopt;
        }
        return it->second.value;
    }

  private:
    InMemoryUnitOfWork& uow_;
};

class Accounts : public domain::AccountRepository {
  public:
    explicit Accounts(InMemoryUnitOfWork& uow) : uow_{uow} {}

    std::optional<Account> find(const Uuid& book_id, const Uuid& id) override {
        const auto& accounts = uow_.working().accounts;
        const auto it = accounts.find(id);
        if (it == accounts.end() || it->second.value.book_id() != book_id) {
            return std::nullopt;
        }
        return it->second.value;
    }

    std::vector<Account> list(const Uuid& book_id) override {
        std::vector<Account> result;
        for (const auto& [id, row] : uow_.working().accounts) {
            if (row.value.book_id() == book_id) {
                result.push_back(row.value);
            }
        }
        return result;
    }

    void add(const Account& account) override {
        if (!uow_.working()
                 .accounts.emplace(account.id(), Row<Account>{account})
                 .second) {
            throw std::logic_error{"duplicate account id"};
        }
        uow_.touched(
            {Table::Account, account.id(), account.id(), account.book_id()});
    }

    bool save(const Account& account, std::int32_t expected_version) override {
        auto& accounts = uow_.working().accounts;
        const auto it = accounts.find(account.id());
        if (it == accounts.end() ||
            it->second.value.version() != expected_version) {
            return false;
        }
        it->second.value = account;
        uow_.touched(
            {Table::Account, account.id(), account.id(), account.book_id()});
        return true;
    }

  private:
    InMemoryUnitOfWork& uow_;
};

class Entries : public domain::JournalEntryRepository {
  public:
    explicit Entries(InMemoryUnitOfWork& uow) : uow_{uow} {}

    std::optional<JournalEntry> find(const Uuid& book_id,
                                     const Uuid& id) override {
        const auto& entries = uow_.working().entries;
        const auto it = entries.find(id);
        if (it == entries.end() || it->second.value.book_id() != book_id) {
            return std::nullopt;
        }
        return it->second.value;
    }

    bool is_reversed(const Uuid& book_id, const Uuid& id) override {
        for (const auto& [entry_id, row] : uow_.working().entries) {
            if (row.value.book_id() == book_id && row.value.reverses() == id) {
                return true;
            }
        }
        return false;
    }

    bool exists_external_ref(const Uuid& book_id,
                             std::string_view external_ref) override {
        for (const auto& [entry_id, row] : uow_.working().entries) {
            if (row.value.book_id() == book_id &&
                row.value.external_ref() == external_ref) {
                return true;
            }
        }
        return false;
    }

    std::int64_t add(const JournalEntry& entry) override {
        auto& state = uow_.working();
        const auto book = state.books.find(entry.book_id());
        if (book == state.books.end()) {
            throw std::logic_error{"entry for an unknown book"};
        }
        const std::int64_t number = book->second.next_entry_number;
        if (!state.entries
                 .emplace(entry.id(), Row<JournalEntry>{entry.numbered(number)})
                 .second) {
            throw std::logic_error{"duplicate entry id"};
        }
        ++book->second.next_entry_number;
        uow_.touched({Table::Entry, entry.id(), entry.id(), entry.book_id()});
        return number;
    }

    std::vector<JournalEntry> list_for_account(
        const Uuid& book_id, const Uuid& account_id) override {
        std::vector<JournalEntry> result;
        for (const auto& [id, row] : uow_.working().entries) {
            const auto& postings = row.value.postings();
            if (row.value.book_id() == book_id &&
                std::any_of(postings.begin(), postings.end(),
                            [&](const domain::Posting& posting) {
                                return posting.account_id == account_id;
                            })) {
                result.push_back(row.value);
            }
        }
        std::sort(result.begin(), result.end(),
                  [](const JournalEntry& a, const JournalEntry& b) {
                      return a.date() != b.date() ? a.date() < b.date()
                                                  : a.number() < b.number();
                  });
        return result;
    }

    void save_reconciliation(const JournalEntry& entry) override {
        auto& entries = uow_.working().entries;
        const auto it = entries.find(entry.id());
        if (it == entries.end() ||
            it->second.value.postings().size() != entry.postings().size()) {
            throw std::logic_error{"reconciliation of an unknown entry"};
        }
        JournalEntry stored = it->second.value;
        for (const auto& posting : entry.postings()) {
            stored = stored.reconciled(posting.line_no, posting.reconciled_on);
        }
        it->second.value = stored;
        uow_.touched({Table::Entry, entry.id(), entry.id(), entry.book_id()});
    }

  private:
    InMemoryUnitOfWork& uow_;
};

/// find / list / add / save with a version check, for recurring entries and
/// budgets.
template <class T, Table kTable>
class Versioned {
  public:
    Versioned(InMemoryUnitOfWork& uow,
              std::map<Uuid, Row<T>> InMemoryState::* rows)
        : uow_{uow}, rows_{rows} {}

    std::optional<T> find_row(const Uuid& book_id, const Uuid& id) {
        const auto& rows = uow_.working().*rows_;
        const auto it = rows.find(id);
        if (it == rows.end() || it->second.value.book_id() != book_id) {
            return std::nullopt;
        }
        return it->second.value;
    }

    std::vector<T> list_rows(const Uuid& book_id) {
        std::vector<T> result;
        for (const auto& [id, row] : uow_.working().*rows_) {
            if (row.value.book_id() == book_id && !row.value.is_deleted()) {
                result.push_back(row.value);
            }
        }
        return result;
    }

    void add_row(const T& value) {
        if (!(uow_.working().*rows_)
                 .emplace(value.id(), Row<T>{value})
                 .second) {
            throw std::logic_error{"duplicate id"};
        }
        uow_.touched({kTable, value.id(), value.id(), value.book_id()});
    }

    bool save_row(const T& value, std::int32_t expected_version) {
        auto& rows = uow_.working().*rows_;
        const auto it = rows.find(value.id());
        if (it == rows.end() ||
            it->second.value.version() != expected_version) {
            return false;
        }
        it->second.value = value;
        uow_.touched({kTable, value.id(), value.id(), value.book_id()});
        return true;
    }

  private:
    InMemoryUnitOfWork& uow_;
    std::map<Uuid, Row<T>> InMemoryState::* rows_;
};

class RecurringEntries : public domain::RecurringEntryRepository {
  public:
    explicit RecurringEntries(InMemoryUnitOfWork& uow)
        : rows_{uow, &InMemoryState::recurring_entries} {}

    std::optional<RecurringEntry> find(const Uuid& book_id,
                                       const Uuid& id) override {
        return rows_.find_row(book_id, id);
    }
    std::vector<RecurringEntry> list(const Uuid& book_id) override {
        return rows_.list_rows(book_id);
    }
    void add(const RecurringEntry& entry) override { rows_.add_row(entry); }
    bool save(const RecurringEntry& entry,
              std::int32_t expected_version) override {
        return rows_.save_row(entry, expected_version);
    }

  private:
    Versioned<RecurringEntry, Table::RecurringEntry> rows_;
};

class Budgets : public domain::BudgetRepository {
  public:
    explicit Budgets(InMemoryUnitOfWork& uow)
        : rows_{uow, &InMemoryState::budgets} {}

    std::optional<Budget> find(const Uuid& book_id, const Uuid& id) override {
        return rows_.find_row(book_id, id);
    }
    std::vector<Budget> list(const Uuid& book_id) override {
        return rows_.list_rows(book_id);
    }
    void add(const Budget& budget) override { rows_.add_row(budget); }
    bool save(const Budget& budget, std::int32_t expected_version) override {
        return rows_.save_row(budget, expected_version);
    }

  private:
    Versioned<Budget, Table::Budget> rows_;
};

class Warnings : public JobWarningRepository {
  public:
    explicit Warnings(InMemoryUnitOfWork& uow) : uow_{uow} {}

    void add(const JobWarning& warning) override {
        if (!uow_.working()
                 .warnings.emplace(warning.id, Row<JobWarning>{warning})
                 .second) {
            throw std::logic_error{"duplicate warning id"};
        }
        uow_.touched({Table::Warning, warning.id, warning.id, warning.book_id});
    }

    std::vector<JobWarning> list(const Uuid& book_id) override {
        std::vector<JobWarning> result;
        for (const auto& [id, row] : uow_.working().warnings) {
            if (row.value.book_id == book_id) {
                result.push_back(row.value);
            }
        }
        return result;
    }

  private:
    InMemoryUnitOfWork& uow_;
};

class Users : public domain::UserRepository {
  public:
    explicit Users(InMemoryUnitOfWork& uow) : uow_{uow} {}

    std::optional<User> find(const Uuid& id) override {
        const auto& users = uow_.working().users;
        const auto it = users.find(id);
        if (it == users.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    std::optional<User> find_by_email(std::string_view email) override {
        const std::string normalized = User::normalize_email(email);
        for (const auto& [id, user] : uow_.working().users) {
            if (user.email() == normalized) {
                return user;
            }
        }
        return std::nullopt;
    }

    void add(const User& user) override {
        if (find_by_email(user.email()) ||
            !uow_.working().users.emplace(user.id(), user).second) {
            throw std::logic_error{"duplicate user"};
        }
    }

  private:
    InMemoryUnitOfWork& uow_;
};

class Devices : public domain::DeviceRepository {
  public:
    explicit Devices(InMemoryUnitOfWork& uow) : uow_{uow} {}

    std::optional<Device> find(const Uuid& id) override {
        const auto& devices = uow_.working().devices;
        const auto it = devices.find(id);
        if (it == devices.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    std::optional<Device> find_by_token_hash(
        std::string_view token_hash) override {
        for (const auto& [id, device] : uow_.working().devices) {
            if (device.token_hash() == token_hash) {
                return device;
            }
        }
        return std::nullopt;
    }

    std::vector<Device> list_for_user(const Uuid& user_id) override {
        std::vector<Device> result;
        for (const auto& [id, device] : uow_.working().devices) {
            if (device.user_id() == user_id) {
                result.push_back(device);
            }
        }
        return result;
    }

    void add(const Device& device) override {
        if (!uow_.working().devices.emplace(device.id(), device).second) {
            throw std::logic_error{"duplicate device id"};
        }
    }

    void save(const Device& device) override {
        uow_.working().devices.insert_or_assign(device.id(), device);
    }

  private:
    InMemoryUnitOfWork& uow_;
};

}  // namespace

struct InMemoryUnitOfWork::Repositories {
    explicit Repositories(InMemoryUnitOfWork& uow)
        : books{uow},
          accounts{uow},
          entries{uow},
          recurring_entries{uow},
          budgets{uow},
          users{uow},
          devices{uow},
          warnings{uow} {}

    Books books;
    Accounts accounts;
    Entries entries;
    RecurringEntries recurring_entries;
    Budgets budgets;
    Users users;
    Devices devices;
    Warnings warnings;
};

InMemoryUnitOfWork::InMemoryUnitOfWork(InMemoryDatabase& database)
    : database_{database},
      working_{database.state()},
      repositories_{std::make_unique<Repositories>(*this)} {}

InMemoryUnitOfWork::~InMemoryUnitOfWork() = default;

domain::BookRepository& InMemoryUnitOfWork::books() {
    return repositories_->books;
}
domain::AccountRepository& InMemoryUnitOfWork::accounts() {
    return repositories_->accounts;
}
domain::JournalEntryRepository& InMemoryUnitOfWork::entries() {
    return repositories_->entries;
}
domain::RecurringEntryRepository& InMemoryUnitOfWork::recurring_entries() {
    return repositories_->recurring_entries;
}
domain::BudgetRepository& InMemoryUnitOfWork::budgets() {
    return repositories_->budgets;
}
domain::UserRepository& InMemoryUnitOfWork::users() {
    return repositories_->users;
}
domain::DeviceRepository& InMemoryUnitOfWork::devices() {
    return repositories_->devices;
}
JobWarningRepository& InMemoryUnitOfWork::warnings() {
    return repositories_->warnings;
}

void InMemoryUnitOfWork::commit() {
    if (committed_) {
        throw std::logic_error{"commit() called twice"};
    }
    // one new sync_seq per book that was written to
    std::map<Uuid, std::int64_t> seq_of_book;
    for (const Change& change : changes_) {
        if (seq_of_book.contains(change.book_id)) {
            continue;
        }
        const auto book = working_.books.find(change.book_id);
        if (book == working_.books.end()) {
            throw std::logic_error{"write for an unknown book"};
        }
        seq_of_book[change.book_id] = ++book->second.current_sync_seq;
    }
    for (const Change& change : changes_) {
        const std::int64_t seq = seq_of_book.at(change.book_id);
        switch (change.table) {
            case Table::Book:
                working_.books.at(change.id).sync_seq = seq;
                break;
            case Table::Member:
                working_.members.at({change.id, change.second}).sync_seq = seq;
                break;
            case Table::Account:
                working_.accounts.at(change.id).sync_seq = seq;
                break;
            case Table::Entry:
                working_.entries.at(change.id).sync_seq = seq;
                break;
            case Table::RecurringEntry:
                working_.recurring_entries.at(change.id).sync_seq = seq;
                break;
            case Table::Budget:
                working_.budgets.at(change.id).sync_seq = seq;
                break;
            case Table::Warning:
                working_.warnings.at(change.id).sync_seq = seq;
                break;
        }
    }
    database_.state() = working_;
    committed_ = true;
}

}  // namespace smartfi::application::testing
