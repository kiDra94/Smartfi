/**
 * @file    reporting_queries.hpp
 * @brief   Read models for balances, lists and reports (port)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "domain/ledger/journal_entry.hpp"
#include "domain/shared/date.hpp"
#include "domain/shared/money.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::application {

/// The sum of the postings of one account: debit positive, credit negative
/// (no display sign yet).
struct AccountSum {
    domain::Uuid account_id;
    domain::Money sum;

    bool operator==(const AccountSum&) const = default;
};

/// One posting with the data of its entry.
struct PostingRow {
    domain::Uuid entry_id;
    domain::Uuid account_id;
    domain::Date date;
    domain::Money amount;
    std::string description;
    std::optional<std::string> external_ref;

    bool operator==(const PostingRow&) const = default;
};

struct EntryFilter {
    std::optional<domain::Date> from = std::nullopt;
    std::optional<domain::Date> to = std::nullopt;
    /// Only entries with a posting on this account.
    std::optional<domain::Uuid> account_id = std::nullopt;
    /// Part of the description or of a memo, upper / lower case ignored.
    std::string text = {};
    int limit = 50;
    int offset = 0;
};

struct EntryPage {
    /// Newest first: by date, then by Belegnummer.
    std::vector<domain::JournalEntry> entries;
    /// How many entries match the filter without limit and offset.
    std::int64_t total = 0;
};

/// Read-only queries for the reporting use cases. On the server these are
/// SQL queries; they run outside a UnitOfWork.
class ReportingQueries {
  public:
    virtual ~ReportingQueries() = default;

    /// Per account of the book with postings in [from, to] (from empty: since
    /// the beginning), the sum of those postings.
    virtual std::vector<AccountSum> sums(const domain::Uuid& book_id,
                                         std::optional<domain::Date> from,
                                         domain::Date to) = 0;

    virtual EntryPage list_entries(const domain::Uuid& book_id,
                                   const EntryFilter& filter) = 0;

    /// Every posting of the book on one of the accounts, also future-dated
    /// ones, oldest first.
    virtual std::vector<PostingRow> postings_of(
        const domain::Uuid& book_id,
        const std::vector<domain::Uuid>& account_ids) = 0;
};

}  // namespace smartfi::application
