/**
 * @file    update_account.hpp
 * @brief   Use case: change name, parent, card terms or favorite of an account
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "application/authorization.hpp"
#include "application/ports/unit_of_work.hpp"
#include "domain/ledger/credit_card_terms.hpp"

namespace smartfi::application {

/// Only the fields that are set are changed.
struct UpdateAccountCommand {
    domain::Uuid book_id;
    domain::Uuid id;
    /// The version the client has seen.
    std::int32_t version;
    std::optional<std::string> name = std::nullopt;
    /// Set to move the account; an empty inner value moves it to the top.
    std::optional<std::optional<domain::Uuid>> parent_id = std::nullopt;
    std::optional<domain::CreditCardTerms> card_terms = std::nullopt;
    std::optional<bool> favorite = std::nullopt;
};

/// Needs the role editor. An old version throws Conflict (optimistic lock),
/// a name of another active account Conflict as well. Returns the new
/// version.
class UpdateAccount {
  public:
    explicit UpdateAccount(UnitOfWorkFactory& transactions)
        : transactions_{transactions} {}

    std::int32_t execute(const UserContext& user,
                         const UpdateAccountCommand& command);

  private:
    UnitOfWorkFactory& transactions_;
};

}  // namespace smartfi::application
