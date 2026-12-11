/**
 * @file    in_memory_reporting_queries.cpp
 * @brief   ReportingQueries for tests - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/testing/in_memory_reporting_queries.hpp"

#include <algorithm>
#include <map>
#include <string_view>

namespace smartfi::application::testing {

namespace {

char lower(char c) {
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

bool contains(std::string_view text, std::string_view part) {
    if (part.empty()) {
        return true;
    }
    if (part.size() > text.size()) {
        return false;
    }
    for (std::size_t i = 0; i + part.size() <= text.size(); ++i) {
        bool match = true;
        for (std::size_t j = 0; j < part.size() && match; ++j) {
            match = lower(text[i + j]) == lower(part[j]);
        }
        if (match) {
            return true;
        }
    }
    return false;
}

bool matches(const domain::JournalEntry& entry, const EntryFilter& filter) {
    if ((filter.from && entry.date() < *filter.from) ||
        (filter.to && entry.date() > *filter.to)) {
        return false;
    }
    const auto& postings = entry.postings();
    if (filter.account_id &&
        std::none_of(postings.begin(), postings.end(), [&](const auto& p) {
            return p.account_id == *filter.account_id;
        })) {
        return false;
    }
    return contains(entry.description(), filter.text) ||
           std::any_of(postings.begin(), postings.end(), [&](const auto& p) {
               return contains(p.memo, filter.text);
           });
}

}  // namespace

std::vector<AccountSum> InMemoryReportingQueries::sums(
    const domain::Uuid& book_id, std::optional<domain::Date> from,
    domain::Date to) {
    std::map<domain::Uuid, domain::Money> totals;
    for (const auto& [id, row] : database_.state().entries) {
        const domain::JournalEntry& entry = row.value;
        if (entry.book_id() != book_id || entry.date() > to ||
            (from && entry.date() < *from)) {
            continue;
        }
        for (const auto& posting : entry.postings()) {
            auto [it, added] = totals.try_emplace(posting.account_id,
                                                  domain::Money::from_cents(0));
            it->second = it->second + posting.amount;
        }
    }
    std::vector<AccountSum> result;
    for (const auto& [account_id, sum] : totals) {
        result.push_back({account_id, sum});
    }
    return result;
}

EntryPage InMemoryReportingQueries::list_entries(const domain::Uuid& book_id,
                                                 const EntryFilter& filter) {
    std::vector<domain::JournalEntry> found;
    for (const auto& [id, row] : database_.state().entries) {
        if (row.value.book_id() == book_id && matches(row.value, filter)) {
            found.push_back(row.value);
        }
    }
    std::sort(found.begin(), found.end(), [](const auto& a, const auto& b) {
        return a.date() != b.date() ? a.date() > b.date()
                                    : a.number() > b.number();
    });
    EntryPage page{{}, static_cast<std::int64_t>(found.size())};
    const auto begin = static_cast<std::size_t>(std::max(filter.offset, 0));
    const auto end =
        std::min(found.size(),
                 begin + static_cast<std::size_t>(std::max(filter.limit, 0)));
    for (std::size_t i = begin; i < end; ++i) {
        page.entries.push_back(found[i]);
    }
    return page;
}

std::vector<PostingRow> InMemoryReportingQueries::postings_of(
    const domain::Uuid& book_id, const std::vector<domain::Uuid>& account_ids) {
    std::vector<PostingRow> result;
    for (const auto& [id, row] : database_.state().entries) {
        const domain::JournalEntry& entry = row.value;
        if (entry.book_id() != book_id) {
            continue;
        }
        for (const auto& posting : entry.postings()) {
            if (std::find(account_ids.begin(), account_ids.end(),
                          posting.account_id) != account_ids.end()) {
                result.push_back({entry.id(), posting.account_id, entry.date(),
                                  posting.amount, entry.description(),
                                  entry.external_ref()});
            }
        }
    }
    std::stable_sort(result.begin(), result.end(),
                     [](const PostingRow& a, const PostingRow& b) {
                         return a.date < b.date;
                     });
    return result;
}

}  // namespace smartfi::application::testing
