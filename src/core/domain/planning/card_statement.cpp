/**
 * @file    card_statement.cpp
 * @brief   What a credit card statement says - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/planning/card_statement.hpp"

namespace smartfi::domain {

Money CardStatement::owed_at_end_of(
    const std::vector<CardPosting>& card_postings, Date date) {
    Money balance = Money::from_cents(0);
    for (const CardPosting& posting : card_postings) {
        if (posting.date <= date) {
            balance = balance + posting.amount;
        }
    }
    return -balance;
}

Money CardStatement::amount_due(const std::vector<CardPosting>& card_postings,
                                Date statement_date) {
    const Money owed = owed_at_end_of(card_postings, statement_date);
    return owed > Money::from_cents(0) ? owed : Money::from_cents(0);
}

Statement CardStatement::latest(const CreditCardTerms& terms,
                                const std::vector<CardPosting>& card_postings,
                                Date date) {
    const Date statement_date = terms.statement_date_on_or_before(date);
    return {statement_date, terms.payment_date_for(statement_date),
            amount_due(card_postings, statement_date)};
}

}  // namespace smartfi::domain
