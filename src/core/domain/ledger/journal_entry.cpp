/**
 * @file    journal_entry.cpp
 * @brief   A balanced booking with two or more postings (aggregate root) -
 *          Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/ledger/journal_entry.hpp"

#include <string>
#include <utility>

namespace smartfi::domain {

JournalEntry JournalEntry::create(Uuid id, Uuid book_id, Date date,
                                  std::string description,
                                  std::vector<Posting> postings,
                                  EntrySource source) {
    check_postings(postings);
    return JournalEntry{
        id, book_id, date, std::move(description), std::move(postings), source};
}

JournalEntry::JournalEntry(Uuid id, Uuid book_id, Date date,
                           std::string description,
                           std::vector<Posting> postings, EntrySource source)
    : id_{id},
      book_id_{book_id},
      date_{date},
      description_{std::move(description)},
      postings_{std::move(postings)},
      source_{source} {}

JournalEntry JournalEntry::make_reversal(Uuid new_id, Date date) const {
    if (reverses_) {
        throw CannotReverseReversal{"a reversal cannot be reversed again"};
    }
    std::vector<Posting> negated = postings_;
    for (Posting& posting : negated) {
        posting.amount = -posting.amount;
    }
    JournalEntry reversal = create(
        new_id, book_id_, date, "Storno: " + description_, std::move(negated));
    reversal.reverses_ = id_;
    return reversal;
}

JournalEntry JournalEntry::make_correction(
    Uuid new_id, Date date, std::string description,
    std::vector<Posting> postings) const {
    JournalEntry correction = create(
        new_id, book_id_, date, std::move(description), std::move(postings));
    correction.corrects_ = id_;
    return correction;
}

JournalEntry JournalEntry::numbered(std::int64_t number) const {
    JournalEntry copy = *this;
    copy.number_ = number;
    return copy;
}

Uuid JournalEntry::id() const noexcept {
    return id_;
}
Uuid JournalEntry::book_id() const noexcept {
    return book_id_;
}
const std::optional<std::int64_t>& JournalEntry::number() const noexcept {
    return number_;
}
Date JournalEntry::date() const noexcept {
    return date_;
}
const std::string& JournalEntry::description() const noexcept {
    return description_;
}
const std::vector<Posting>& JournalEntry::postings() const noexcept {
    return postings_;
}
EntrySource JournalEntry::source() const noexcept {
    return source_;
}
const std::optional<Uuid>& JournalEntry::reverses() const noexcept {
    return reverses_;
}
const std::optional<Uuid>& JournalEntry::corrects() const noexcept {
    return corrects_;
}

const std::optional<RecurringRef>& JournalEntry::recurring_ref()
    const noexcept {
    return recurring_ref_;
}

const std::optional<std::string>& JournalEntry::external_ref() const noexcept {
    return external_ref_;
}

JournalEntry JournalEntry::with_recurring_ref(RecurringRef ref) const {
    JournalEntry copy = *this;
    copy.recurring_ref_ = ref;
    return copy;
}

JournalEntry JournalEntry::with_external_ref(std::string ref) const {
    JournalEntry copy = *this;
    copy.external_ref_ = std::move(ref);
    return copy;
}

JournalEntry JournalEntry::reconciled(int line_no,
                                      std::optional<Date> date) const {
    JournalEntry copy = *this;
    for (Posting& posting : copy.postings_) {
        if (posting.line_no == line_no) {
            posting.reconciled_on = date;
            return copy;
        }
    }
    throw InvalidLineNumber{"the entry has no line " + std::to_string(line_no)};
}

}  // namespace smartfi::domain
