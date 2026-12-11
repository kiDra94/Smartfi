/**
 * @file    list_entries.cpp
 * @brief   Query: the entries of a book - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/reporting/list_entries.hpp"

#include <algorithm>

namespace smartfi::application {

EntryPage ListEntries::execute(const UserContext& user,
                               const domain::Uuid& book_id,
                               EntryFilter filter) {
    {
        auto uow = transactions_.begin();
        require_role(*uow, user, book_id, domain::MemberRole::Viewer);
    }
    filter.limit = std::clamp(filter.limit, 1, kMaxLimit);
    filter.offset = std::max(filter.offset, 0);
    return queries_.list_entries(book_id, filter);
}

}  // namespace smartfi::application
