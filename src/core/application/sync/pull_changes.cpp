/**
 * @file    pull_changes.cpp
 * @brief   Use case: everything of a book that changed since the cursor -
 *          Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/sync/pull_changes.hpp"

#include <algorithm>

namespace smartfi::application {

ChangeSet PullChanges::execute(const UserContext& user,
                               const domain::Uuid& book_id,
                               std::int64_t cursor) {
    {
        auto uow = transactions_.begin();
        require_role(*uow, user, book_id, domain::MemberRole::Viewer);
    }
    return queries_.changes_since(book_id, std::max<std::int64_t>(cursor, 0));
}

}  // namespace smartfi::application
