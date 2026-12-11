/**
 * @file    card_statement.hpp
 * @brief   What a credit card statement says: Stichtag, Abbuchung, amount
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <vector>

#include "domain/ledger/credit_card_terms.hpp"
#include "domain/shared/date.hpp"
#include "domain/shared/money.hpp"

namespace smartfi::domain {

/// One posting on the card account, reduced to what the statement needs.
/// Purchases are credits on the card (negative), payments debits (positive).
struct CardPosting {
    Date date;
    Money amount;
};

/// The statement of a card for one Stichtag.
struct Statement {
    Date statement_date;
    Date payment_date;
    Money amount_due;

    bool operator==(const Statement&) const = default;
};

/// Kreditkartenabrechnung, as a pure calculation on the card's postings.
class CardStatement {
  public:
    /// What is owed on the card at the end of the date: minus the sum of the
    /// card postings up to and including the date. Can be negative when the
    /// card is overpaid.
    static Money owed_at_end_of(const std::vector<CardPosting>& card_postings,
                                Date date);

    /// What the statement asks for: owed at the end of the Stichtag, postings
    /// after it are ignored. 0 if the card is at 0 or overpaid.
    static Money amount_due(const std::vector<CardPosting>& card_postings,
                            Date statement_date);

    /// The latest statement on or before the date, with its payment date and
    /// amount due.
    static Statement latest(const CreditCardTerms& terms,
                            const std::vector<CardPosting>& card_postings,
                            Date date);
};

}  // namespace smartfi::domain
