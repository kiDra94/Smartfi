/**
 * @file    push_changes.cpp
 * @brief   Use case: apply a batch of offline changes - Implementation
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#include "application/sync/push_changes.hpp"

#include <type_traits>

#include "application/error_codes.hpp"
#include "application/errors.hpp"
#include "application/ledger/archive_account.hpp"
#include "application/planning/activate_recurring_entry.hpp"
#include "application/planning/deactivate_recurring_entry.hpp"
#include "application/planning/remove_budget.hpp"
#include "application/planning/remove_recurring_entry.hpp"
#include "domain/shared/domain_error.hpp"

namespace smartfi::application {

namespace {

/// The id an item is about, for the result of a rejected item.
domain::Uuid item_id(const PushItem& item) {
    return std::visit(
        [](const auto& i) -> domain::Uuid {
            using T = std::decay_t<decltype(i)>;
            if constexpr (std::is_same_v<T, ReverseEntryCommand>) {
                return i.reversal_id;
            } else if constexpr (std::is_same_v<T, CorrectEntryCommand>) {
                return i.correction_id;
            } else if constexpr (std::is_same_v<T, ReconcilePostingCommand>) {
                return i.entry_id;
            } else if constexpr (std::is_same_v<T, ArchiveAccountItem>) {
                return i.account_id;
            } else if constexpr (std::is_same_v<T, OpenAccountCommand> ||
                                 std::is_same_v<T,
                                                CreateRecurringEntryCommand>) {
                return *i.id;  // filled in before
            } else {
                return i.id;
            }
        },
        item);
}

/// The order of the alternatives in PushItem.
std::string item_kind(const PushItem& item) {
    static_assert(std::variant_size_v<PushItem> == 12);
    switch (item.index()) {
        case 0:
            return "entry";
        case 1:
            return "reversal";
        case 2:
            return "correction";
        case 3:
            return "reconciliation";
        case 4:
        case 5:
        case 6:
            return "account";
        case 7:
        case 8:
        case 9:
            return "recurring_entry";
        default:
            return "budget";
    }
}

PushStatus created(bool created) {
    return created ? PushStatus::Created : PushStatus::Duplicate;
}

}  // namespace

std::vector<PushResult> PushChanges::execute(
    const UserContext& user, const domain::Uuid& book_id,
    const std::vector<PushItem>& items) {
    {
        auto uow = transactions_.begin();
        require_role(*uow, user, book_id, domain::MemberRole::Editor);
    }
    std::vector<PushResult> results;
    for (PushItem item : items) {
        // the client should send ids; give one if it did not, so the result
        // can name the row
        if (auto* c = std::get_if<OpenAccountCommand>(&item); c && !c->id) {
            c->id = ids_.next();
        }
        if (auto* c = std::get_if<CreateRecurringEntryCommand>(&item);
            c && !c->id) {
            c->id = ids_.next();
        }
        try {
            results.push_back(apply(user, book_id, item));
        } catch (const domain::DomainError& e) {
            results.push_back({item_kind(item), item_id(item),
                               PushStatus::Rejected, std::nullopt, std::nullopt,
                               error_code(e), e.what()});
        } catch (const ApplicationError& e) {
            results.push_back({item_kind(item), item_id(item),
                               PushStatus::Rejected, std::nullopt, std::nullopt,
                               error_code(e), e.what()});
        }
    }
    return results;
}

PushResult PushChanges::apply(const UserContext& user,
                              const domain::Uuid& book_id, PushItem item) {
    const std::string kind = item_kind(item);
    std::visit(
        [&](auto& i) {
            if constexpr (requires { i.book_id; }) {
                i.book_id = book_id;
            }
        },
        item);

    if (auto* c = std::get_if<BookEntryCommand>(&item)) {
        const auto r = BookEntry{transactions_}.execute(user, *c);
        return {kind, r.id, created(r.created), r.number};
    }
    if (auto* c = std::get_if<ReverseEntryCommand>(&item)) {
        const auto r = ReverseEntry{transactions_}.execute(user, *c);
        return {kind, r.id, created(r.created), r.number};
    }
    if (auto* c = std::get_if<CorrectEntryCommand>(&item)) {
        const auto r = CorrectEntry{transactions_}.execute(user, *c);
        return {kind, c->correction_id, created(r.created),
                r.correction_number};
    }
    if (auto* c = std::get_if<ReconcilePostingCommand>(&item)) {
        bool same = false;
        {
            auto uow = transactions_.begin();
            if (const auto entry = uow->entries().find(book_id, c->entry_id)) {
                for (const auto& posting : entry->postings()) {
                    same = same || (posting.line_no == c->line_no &&
                                    posting.reconciled_on == c->reconciled_on);
                }
            }
        }
        ReconcilePosting{transactions_}.execute(user, *c);
        return {kind, c->entry_id, created(!same)};
    }
    if (auto* c = std::get_if<OpenAccountCommand>(&item)) {
        if (c->id) {
            auto uow = transactions_.begin();
            if (const auto stored = uow->accounts().find(book_id, *c->id)) {
                if (stored->name().value() !=
                        domain::AccountName{c->name}.value() ||
                    stored->type() != c->type ||
                    stored->subtype() != c->subtype) {
                    throw Conflict{"the account id is used with other content"};
                }
                return {kind, *c->id, PushStatus::Duplicate, std::nullopt,
                        stored->version()};
            }
        }
        const auto r =
            OpenAccount{transactions_, ids_, clock_}.execute(user, *c);
        return {kind, r.account_id, PushStatus::Created, std::nullopt, 1};
    }
    if (auto* c = std::get_if<UpdateAccountCommand>(&item)) {
        const auto version = UpdateAccount{transactions_}.execute(user, *c);
        return {kind, c->id, created(version != c->version), std::nullopt,
                version};
    }
    if (auto* c = std::get_if<ArchiveAccountItem>(&item)) {
        bool archived_before = false;
        {
            auto uow = transactions_.begin();
            const auto account = uow->accounts().find(book_id, c->account_id);
            archived_before = account && account->is_archived();
        }
        ArchiveAccount{transactions_}.execute(user, book_id, c->account_id);
        return {kind, c->account_id, created(!archived_before)};
    }
    if (auto* c = std::get_if<CreateRecurringEntryCommand>(&item)) {
        if (c->id) {
            auto uow = transactions_.begin();
            if (const auto stored =
                    uow->recurring_entries().find(book_id, *c->id)) {
                if (stored->description() != c->description ||
                    stored->lines() != c->lines ||
                    !(stored->schedule() == c->schedule)) {
                    throw Conflict{
                        "the recurring entry id is used with other content"};
                }
                return {kind, *c->id, PushStatus::Duplicate, std::nullopt,
                        stored->version()};
            }
        }
        const auto id =
            CreateRecurringEntry{transactions_, ids_}.execute(user, *c);
        return {kind, id, PushStatus::Created, std::nullopt, 1};
    }
    if (auto* c = std::get_if<ChangeRecurringEntryCommand>(&item)) {
        const auto version =
            ChangeRecurringEntry{transactions_}.execute(user, *c);
        return {kind, c->id, created(version != c->version), std::nullopt,
                version};
    }
    if (auto* c = std::get_if<RecurringEntryStateItem>(&item)) {
        std::int32_t version = c->version;
        switch (c->action) {
            case RecurringEntryStateItem::Action::Activate:
                version = ActivateRecurringEntry{transactions_}.execute(
                    user, book_id, c->id, c->version);
                break;
            case RecurringEntryStateItem::Action::Deactivate:
                version = DeactivateRecurringEntry{transactions_}.execute(
                    user, book_id, c->id, c->version);
                break;
            case RecurringEntryStateItem::Action::Remove:
                version = RemoveRecurringEntry{transactions_}.execute(
                    user, book_id, c->id, c->version);
                break;
        }
        return {kind, c->id, created(version != c->version), std::nullopt,
                version};
    }
    if (auto* c = std::get_if<SetBudgetCommand>(&item)) {
        if (!c->version) {
            auto uow = transactions_.begin();
            if (const auto stored = uow->budgets().find(book_id, c->id)) {
                const bool same = !stored->is_deleted() &&
                                  stored->account_id() == c->account_id &&
                                  stored->period() == c->period &&
                                  stored->amount() == c->amount &&
                                  stored->valid_from() == c->valid_from &&
                                  stored->valid_to() == c->valid_to;
                if (same) {
                    return {kind, c->id, PushStatus::Duplicate, std::nullopt,
                            stored->version()};
                }
            }
        }
        const auto version = SetBudget{transactions_}.execute(user, *c);
        return {kind, c->id, PushStatus::Created, std::nullopt, version};
    }
    const auto& c = std::get<RemoveBudgetItem>(item);
    RemoveBudget{transactions_}.execute(user, book_id, c.id, c.version);
    return {kind, c.id, PushStatus::Created, std::nullopt, c.version + 1};
}

}  // namespace smartfi::application
