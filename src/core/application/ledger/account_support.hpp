/**
 * @file    account_support.hpp
 * @brief   Account lookups and the account rules that need other accounts
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <map>

#include "application/ports/id_generator.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/ledger/account.hpp"
#include "domain/ledger/posting_policy.hpp"

namespace smartfi::application {

/// The account of the book, or NotFound.
domain::Account get_account(UnitOfWork& uow, const domain::Uuid& book_id,
                            const domain::Uuid& id);

/// Loads accounts of one book on demand, for PostingPolicy::check. The
/// pointers stay valid as long as the cache lives.
class AccountCache {
  public:
    AccountCache(UnitOfWork& uow, const domain::Uuid& book_id)
        : uow_{uow}, book_id_{book_id} {}

    const domain::Account* find(const domain::Uuid& id);

    domain::PostingPolicy::AccountLookup lookup() {
        return [this](const domain::Uuid& id) {
            return find(id);
        };
    }

  private:
    UnitOfWork& uow_;
    domain::Uuid book_id_;
    std::map<domain::Uuid, domain::Account> accounts_;
};

/// The parent (if any) is an active account of the same book and type, and
/// not the account itself or one of its children. Throws InvalidParentAccount.
void check_parent(UnitOfWork& uow, const domain::Account& account);

/// The settlement account of a credit card is an active Asset of the same
/// book. Throws InvalidCreditCardTerms.
void check_settlement_account(UnitOfWork& uow, const domain::Account& account);

/// No other active account of the book has the same name (upper / lower case
/// ignored). Throws Conflict.
void check_name_is_free(UnitOfWork& uow, const domain::Account& account);

/// The active Equity account "Opening Balances" of the book; it is opened if
/// the user renamed or archived it.
domain::Account opening_balances_account(UnitOfWork& uow, IdGenerator& ids,
                                         const domain::Uuid& book_id);

}  // namespace smartfi::application
