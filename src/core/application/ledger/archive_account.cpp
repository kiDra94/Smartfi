/**
 * @file    archive_account.cpp
 * @brief   Use case: archive an account - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/ledger/archive_account.hpp"

#include "application/errors.hpp"
#include "application/ledger/account_support.hpp"

namespace smartfi::application {

void ArchiveAccount::execute(const UserContext& user,
                             const domain::Uuid& book_id,
                             const domain::Uuid& account_id) {
    auto uow = transactions_.begin();
    require_role(*uow, user, book_id, domain::MemberRole::Editor);
    domain::Account account = get_account(*uow, book_id, account_id);
    if (account.is_archived()) {
        return;
    }
    const std::int32_t version = account.version();
    account.archive();
    if (!uow->accounts().save(account, version)) {
        throw Conflict{"the account was changed in the meantime"};
    }
    uow->commit();
}

}  // namespace smartfi::application
