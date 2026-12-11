/**
 * @file    run_due_recurring_entries.cpp
 * @brief   Server job: book every recurring entry that is due -
 *          Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/planning/run_due_recurring_entries.hpp"

#include "application/ledger/account_support.hpp"
#include "domain/ledger/journal_entry.hpp"
#include "domain/ledger/posting_policy.hpp"
#include "domain/planning/recurring_entry.hpp"

namespace smartfi::application {

namespace {

std::vector<domain::Uuid> due_orders(UnitOfWork& uow,
                                     const domain::Uuid& book_id,
                                     domain::Date today) {
    std::vector<domain::Uuid> result;
    for (const auto& order : uow.recurring_entries().list(book_id)) {
        if (!order.due_dates_until(today).empty()) {
            result.push_back(order.id());
        }
    }
    return result;
}

}  // namespace

RunDueRecurringEntriesResult RunDueRecurringEntries::execute() {
    RunDueRecurringEntriesResult result;
    const domain::Date today = clock_.today();

    std::vector<domain::Book> books;
    {
        auto uow = transactions_.begin();
        books = uow->books().list_all();
    }
    for (const domain::Book& book : books) {
        std::vector<domain::Uuid> orders;
        {
            auto uow = transactions_.begin();
            orders = due_orders(*uow, book.id(), today);
        }
        for (const domain::Uuid& order_id : orders) {
            auto uow = transactions_.begin();
            auto order = uow->recurring_entries().find(book.id(), order_id);
            const auto current = uow->books().find(book.id());
            if (!order || !current) {
                continue;
            }
            const std::int32_t loaded = order->version();
            AccountCache accounts{*uow, book.id()};
            int booked = 0;
            std::vector<JobWarning> warnings;
            for (const domain::Date& date : order->due_dates_until(today)) {
                const domain::JournalEntry entry =
                    domain::JournalEntry::create(
                        ids_.next(), book.id(), date, order->description(),
                        order->lines(), domain::EntrySource::Recurring)
                        .with_recurring_ref({order->id(), date});
                try {
                    domain::PostingPolicy::check(entry, *current,
                                                 accounts.lookup());
                    uow->entries().add(entry);
                    ++booked;
                } catch (const domain::DomainError& e) {
                    const JobWarning warning{
                        ids_.next(), book.id(), "recurring_entry_skipped",
                        order->id(), date,      e.what()};
                    uow->warnings().add(warning);
                    warnings.push_back(warning);
                }
                order->mark_executed(date);
            }
            if (!uow->recurring_entries().save(*order, loaded)) {
                continue;  // changed meanwhile; the next run catches up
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
