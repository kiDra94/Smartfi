/**
 * @file    posting.cpp
 * @brief   One line of an entry and the rules every set of lines follows -
 *          Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "domain/ledger/posting.hpp"

#include <set>

namespace smartfi::domain {

void check_postings(const std::vector<Posting>& postings) {
    if (postings.size() < 2) {
        throw TooFewPostings{"an entry needs at least 2 postings, not " +
                             std::to_string(postings.size())};
    }
    for (const Posting& posting : postings) {
        if (posting.amount.is_zero()) {
            throw ZeroPosting{"line " + std::to_string(posting.line_no) +
                              " has the amount 0"};
        }
    }
    std::set<int> line_numbers;
    for (const Posting& posting : postings) {
        if (posting.line_no < 1 ||
            !line_numbers.insert(posting.line_no).second) {
            throw InvalidLineNumber{"invalid or duplicate line number " +
                                    std::to_string(posting.line_no)};
        }
    }
    Money sum = Money::from_cents(0);
    for (const Posting& posting : postings) {
        sum = sum + posting.amount;
    }
    if (!sum.is_zero()) {
        throw UnbalancedEntry{"the postings add up to " + sum.format() +
                              " instead of 0"};
    }
}

}  // namespace smartfi::domain
