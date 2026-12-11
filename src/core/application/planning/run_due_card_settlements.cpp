/**
 * @file    run_due_card_settlements.cpp
 * @brief   Server job: book the credit card bills - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/run_due_card_settlements.hpp"

#include <algorithm>

#include "application/ledger/account_support.hpp"
#include "domain/ledger/account.hpp"
#include "domain/ledger/journal_entry.hpp"
#include "domain/ledger/posting_policy.hpp"
#include "domain/planning/card_statement.hpp"

namespace smartfi::application {

namespace {

constexpr const char* kSkipped = "card_settlement_skipped";

std::vector<domain::CardPosting> card_postings(UnitOfWork& uow,
                                               const domain::Uuid& book_id,
                                               const domain::Uuid& card_id) {
    std::vector<domain::CardPosting> result;
    for (const auto& entry : uow.entries().list_for_account(book_id, card_id)) {
        for (const auto& posting : entry.postings()) {
            if (posting.account_id == card_id) {
                result.push_back({entry.date(), posting.amount});
            }
        }
    }
    return result;
}

bool warned_before(UnitOfWork& uow, const domain::Uuid& book_id,
                   const domain::Uuid& card_id, domain::Date payment) {
    const auto warnings = uow.warnings().list(book_id);
    return std::any_of(warnings.begin(), warnings.end(),
                       [&](const JobWarning& w) {
                           return w.code == kSkipped &&
                                  w.subject_id == card_id && w.date == payment;
                       });
}

}  // namespace

std::string card_settlement_prefix(const domain::Uuid& card_id) {
    return "card-settlement:" + card_id.to_string() + ":";
}

std::string card_settlement_ref(const domain::Uuid& card_id,
                                domain::Date statement_date) {
    return card_settlement_prefix(card_id) + statement_date.to_string();
}

RunDueCardSettlementsResult RunDueCardSettlements::execute() {
    RunDueCardSettlementsResult result;
    const domain::Date today = clock_.today();

    std::vector<domain::Book> books;
    {
        auto uow = transactions_.begin();
        books = uow->books().list_all();
    }
    for (const domain::Book& book : books) {
        std::vector<domain::Account> cards;
        {
            auto uow = transactions_.begin();
            for (const auto& account : uow->accounts().list(book.id())) {
                if (account.credit_card_terms() && !account.is_archived()) {
                    cards.push_back(account);
                }
            }
        }
        for (const domain::Account& card : cards) {
            auto uow = transactions_.begin();
            const auto current = uow->books().find(book.id());
            if (!current) {
                continue;
            }
            const domain::CreditCardTerms& terms = *card.credit_card_terms();
            std::vector<domain::CardPosting> postings =
                card_postings(*uow, book.id(), card.id());
            if (postings.empty()) {
                continue;
            }
            const domain::Date first_posting =
                std::min_element(postings.begin(), postings.end(),
                                 [](const auto& a, const auto& b) {
                                     return a.date < b.date;
                                 })
                    ->date;
            // catch up at most one year
            domain::Date statement = std::max(
                terms.statement_date_on_or_before(first_posting),
                terms.statement_date_on_or_before(today.add_days(-366)));
            AccountCache accounts{*uow, book.id()};
            int booked = 0;
            std::vector<JobWarning> warnings;
            for (; terms.payment_date_for(statement) <= today;
                 statement = terms.statement_date_after(statement)) {
                const domain::Date payment = terms.payment_date_for(statement);
                const std::string ref =
                    card_settlement_ref(card.id(), statement);
                if (uow->entries().exists_external_ref(book.id(), ref)) {
                    continue;
                }
                const domain::Money amount =
                    domain::CardStatement::amount_due(postings, statement);
                if (amount.is_zero()) {
                    continue;
                }
                const domain::JournalEntry entry =
                    domain::JournalEntry::create(
                        ids_.next(), book.id(), payment,
                        card.name().value() + " statement " +
                            statement.to_string(),
                        {{1, card.id(), amount, ""},
                         {2, terms.settlement_account(), -amount, ""}},
                        domain::EntrySource::CardSettlement)
                        .with_external_ref(ref);
                try {
                    domain::PostingPolicy::check(entry, *current,
                                                 accounts.lookup());
                    uow->entries().add(entry);
                    postings.push_back({payment, amount});
                    ++booked;
                } catch (const domain::DomainError& e) {
                    if (warned_before(*uow, book.id(), card.id(), payment)) {
                        continue;
                    }
                    const JobWarning warning{ids_.next(), book.id(), kSkipped,
                                             card.id(),   payment,   e.what()};
                    uow->warnings().add(warning);
                    warnings.push_back(warning);
                }
            }
            uow->commit();
            result.booked += booked;
            result.warnings.insert(result.warnings.end(), warnings.begin(),
                                   warnings.end());
        }
    }
    return result;
}

}  // namespace smartfi::application
