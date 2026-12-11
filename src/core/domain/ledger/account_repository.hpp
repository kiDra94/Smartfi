/**
 * @file    account_repository.hpp
 * @brief   Storage of accounts (interface)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "domain/ledger/account.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

class AccountRepository {
  public:
    virtual ~AccountRepository() = default;

    virtual std::optional<Account> find(const Uuid& book_id,
                                        const Uuid& id) = 0;

    /// All accounts of the book, archived ones included.
    virtual std::vector<Account> list(const Uuid& book_id) = 0;

    virtual void add(const Account& account) = 0;

    /// Stores the account if the stored version is still expected_version
    /// (optimistic locking). Returns false if someone else changed it first.
    virtual bool save(const Account& account,
                      std::int32_t expected_version) = 0;
};

}  // namespace smartfi::domain
