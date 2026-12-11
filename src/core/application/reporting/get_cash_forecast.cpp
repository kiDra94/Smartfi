/**
 * @file    get_cash_forecast.cpp
 * @brief   Query: the "Verfügbar" forecast of a book - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/reporting/get_cash_forecast.hpp"

#include <string>

#include "application/planning/run_due_card_settlements.hpp"
#include "domain/ledger/account.hpp"

namespace smartfi::application {

namespace {

bool counts_as_cash(domain::AccountSubtype subtype) {
    return subtype == domain::AccountSubtype::Cash ||
           subtype == domain::AccountSubtype::Bank ||
           subtype == domain::AccountSubtype::Savings;
}

}  // namespace

domain::ForecastResult GetCashForecast::execute(
    const UserContext& user, const domain::Uuid& book_id,
    std::optional<domain::Date> until) {
    const domain::Date today = clock_.today();
    const domain::Date end = until.value_or(today.add_days(kDefaultDays));
    if (end <= today) {
        throw domain::InvalidForecastRange{"the forecast must end after today"};
    }

    domain::ForecastInput input{today, end, {}, {}, {}};
    std::vector<domain::Uuid> account_ids;
    {
        auto uow = transactions_.begin();
        require_role(*uow, user, book_id, domain::MemberRole::Viewer);
        for (const auto& account : uow->accounts().list(book_id)) {
            if (account.is_archived()) {
                continue;
            }
            if (counts_as_cash(account.subtype())) {
                input.accounts.push_back(
                    {account.id(), account.name().value(), account.subtype()});
                account_ids.push_back(account.id());
            } else if (account.credit_card_terms()) {
                input.cards.push_back({account.id(),
                                       account.name().value(),
                                       *account.credit_card_terms(),
                                       {}});
                account_ids.push_back(account.id());
            }
        }
        input.recurring_entries = uow->recurring_entries().list(book_id);
    }

    for (const PostingRow& row : queries_.postings_of(book_id, account_ids)) {
        input.postings.push_back(
            {row.account_id, row.date, row.amount, row.description});
        for (auto& card : input.cards) {
            // card-settlement:<card>:<Stichtag>; the Stichtag is the last part
            const std::string prefix = card_settlement_prefix(card.id);
            if (row.account_id == card.id && row.external_ref &&
                row.external_ref->starts_with(prefix)) {
                card.settled_statements.push_back(domain::Date::parse(
                    row.external_ref->substr(prefix.size())));
            }
        }
    }
    return domain::CashForecast::calculate(input);
}

}  // namespace smartfi::application
