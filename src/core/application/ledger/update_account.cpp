/**
 * @file    update_account.cpp
 * @brief   Use case: change an account - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/update_account.hpp"

#include <string>

#include "application/errors.hpp"
#include "application/ledger/account_support.hpp"

namespace smartfi::application {

std::int32_t UpdateAccount::execute(const UserContext& user,
                                    const UpdateAccountCommand& command) {
    auto uow = transactions_.begin();
    require_role(*uow, user, command.book_id, domain::MemberRole::Editor);
    domain::Account account = get_account(*uow, command.book_id, command.id);
    if (account.version() != command.version) {
        throw Conflict{"the account was changed in the meantime (version " +
                       std::to_string(account.version()) + ")"};
    }
    if (command.name) {
        account.rename(domain::AccountName{*command.name});
        check_name_is_free(*uow, account);
    }
    if (command.parent_id) {
        account.move_under(*command.parent_id);
        check_parent(*uow, account);
    }
    if (command.card_terms) {
        account.change_card_terms(*command.card_terms);
        check_settlement_account(*uow, account);
    }
    if (command.favorite) {
        account.set_favorite(*command.favorite);
    }
    if (account.version() == command.version) {
        return account.version();  // nothing changed
    }
    if (!uow->accounts().save(account, command.version)) {
        throw Conflict{"the account was changed in the meantime"};
    }
    uow->commit();
    return account.version();
}

}  // namespace smartfi::application
