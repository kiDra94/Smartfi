# SmartFi – Work Plan

This file is the source for the GitHub **milestones** and **issues**. Each
`### Mx-y` section below becomes one issue, and each `## Mx` heading becomes a
milestone. The technical details live in `docs/` (`backend-architecture.md`,
`database-schema.md`, `erd.dbml`). This file only says **what** to do, in
**which order**, and **when it is done**.

**Size:** `S` ≤ ½ day · `M` ≤ 2 days. Anything bigger has been split up.
**Depends on:** these issues must be merged first. Issues without a dependency
on each other can be worked on in parallel.

---

## Definition of Done – applies to every issue

An issue counts as done only when **all** of these hold, in addition to the
issue's own checklist:

1. Work happens on a branch `feature/<issue-no>/<ShortName>` and is merged into
   `development` with a pull request that contains `Closes #<issue-no>`.
2. Every new or changed `name.cpp` / `name.hpp` has a `name_test.cpp` in the
   same folder. The only exceptions are pure interfaces listed in
   `tools/test_exempt.txt`, `main.cpp` and `application/testing/`.
3. `cmake --build build` finishes **without warnings**: `-Wall -Wextra
   -Wconversion -Werror` are on for all new targets.
4. `ctest --test-dir build` and `tools/check_tests.sh` pass. Once M0-3 is
   merged, the CI run on the PR is green.
5. The code is formatted with the project's `.clang-format`, and every file
   has the project's header comment (`@file`, `@brief`, `@author`, `@date`).
6. `src/core` contains no `#include <wx/...>`, no libpqxx and no HTTP code.
7. If the implementation deviates from `docs/` (a new error type, a changed
   rule or field), the matching doc is updated **in the same PR**.
8. Money is never `double`, and dates are never strings inside the domain.
9. **UI issues (M7, M8):** the issue links its mockup in `design/mockups/` and its approved screenshot in `design/approved/`. The PR shows a screenshot of the result next to the approved one. Any deviation is either fixed or first changed in the mockup and approved again; the mockup stays the reference.

---

## Skills – which one helps where

Claude Code skills that are installed and useful for this plan. Call them by
name, e.g. `/design:ux-copy`. Skills not listed here (small-business, Shopify,
SwiftUI, Expo, …) are not relevant for SmartFi.

| Where | Skill | What for |
|---|---|---|
| Before M1 (once) | `engineering:testing-strategy` | Agree on the test approach (domain, application, integration) before writing the first tests |
| Every PR | `code-review` | Review the change for bugs before merging |
| Every PR (optional) | `simplify` | Clean up the change (reuse, simpler code) |
| Architecture deviations | `engineering:architecture` | Write down a decision when the implementation has to differ from `docs/` |
| M5-13, M5-14, M7-2, M8-3 | `security-review` | Password hashing, tokens, login, token storage on the devices |
| M5-2, M5-20 | `engineering:deploy-checklist` | Checklist for the Proxmox / Docker deployment |
| M5-2, M5-20 | `engineering:documentation` | Write `docs/deployment.md` |
| Bugs anywhere | `engineering:debug` | Structured debugging |
| M6-1, M6-3, M6-5 – M6-8 | `figma:figma-create-new-file` and the Figma MCP tool `generate_figma_design` | Create the Figma file and push the HTML mockups into it for review |
| M6-3, M6-5 | `design:design-system` | Tokens and component library |
| M6-3, M6-7 | `dataviz` | Colour palette and design of charts (income/expense, forecast) |
| M6-5, M6-6, M6-9 | `design:ux-copy` | Labels, error messages, empty states, wording such as "Kartenschuld" |
| M6-8, M8 | `mobile-native` | Phone details: safe areas, 100vh bug, input zoom, tap highlight |
| M6-9 | `design:accessibility-review`, `design:design-critique` | WCAG AA check and design review |
| M6-10 | `design:design-handoff` | Specs for the developers (spacing, tokens, states, behaviour) |
| M7 | `run` | Start the wx app and check the change in the running app |
| M8 (optional) | `animate`, `emil-design-eng` | Small transitions (sync status, saving an entry) |
| M8 | `claude-in-chrome` | Test the PWA in the browser (offline mode, install prompt) |

The Figma MCP server must be authenticated once before M6 (`mcp__plugin_figma_figma__authenticate`). The Figma account is on the free Starter plan with a View seat: writing into a file (`create_new_file`, `generate_figma_design`) is unlimited, but reading (`get_screenshot`, `get_design_context`, …) is limited to about 20 calls a month, and editing in Figma with `use_figma` is not available. That is why the designs live in the repo (`design/`) and Figma is only used to review and approve them (see M6).

---

## M0 – Project foundation

### M0-1 Split CMake into `smartfi_core` + tests · `S` (#29)
**Depends on:** –
**Scope:** add a `smartfi_core` static library (`src/core/**`, sources
collected automatically, `*_test.cpp` excluded) and a `smartfi_core_tests`
executable registered with `catch_discover_tests`. The existing wx target
`smartfi` stays as it is and must keep building.
**DoD:**
- [ ] `cmake -B build && cmake --build build` builds `smartfi` and `smartfi_core_tests`.
- [ ] One placeholder test in `src/core` (e.g. `src/core/version.hpp` + `version_test.cpp`) shows up in `ctest -N` and passes.
- [ ] A new `foo.cpp` / `foo_test.cpp` pair in `src/core` is picked up without editing CMake (verified once by hand).
- [ ] `-Werror` is set on the new targets only; the old wx code is not affected.

### M0-2 Script to check that every file has a test · `S` (#30)
**Depends on:** M0-1
**Scope:** `tools/check_tests.sh` and `tools/test_exempt.txt` as described in `backend-architecture.md` §10.3.
**DoD:**
- [ ] Exit code 0 on the current tree.
- [ ] Exit code 1 and the line `missing test: <path>` when a `.cpp` without `_test.cpp` is added (verified once by hand, then removed).
- [ ] A path listed in `test_exempt.txt` is skipped.
- [ ] `README.md` explains how to run the script.

### M0-3 CI with GitHub Actions · `S` (#31)
**Depends on:** M0-2
**Scope:** a workflow inside a `debian:trixie` container that installs the
packages, builds, runs `ctest` and runs `tools/check_tests.sh`. Triggers:
- `pull_request` targeting `development` or `main`: checks every feature
  branch (`feature/<issue-no>/…`) before it is merged;
- `push` to `development` or `main`: runs again **after every merge**, on the
  merged result.

Branch protection on `development` and `main` requires this check to pass
before a pull request can be merged.
**DoD:**
- [ ] Opening a PR from a `feature/…` branch into `development` starts the workflow, and the result is shown on the PR.
- [ ] Merging that PR starts the workflow again on `development`, and it is green.
- [ ] A merge from `development` into `main` starts the workflow on `main`.
- [ ] A deliberately failing test makes it red, and the PR cannot be merged (checked on a throw-away branch, which is deleted afterwards).
- [ ] Branch protection on `development` and `main` requires the CI check.
- [ ] The CI badge is in `README.md`.

---

## M1 – Domain: shared value objects

### M1-1 `DomainError` + `Money` · `M` (#32)
**Depends on:** M0-1
**Scope:** `domain/shared/domain_error.hpp` (base class `DomainError :std::runtime_error`) and `domain/shared/money.{hpp,cpp}` as in
`backend-architecture.md` §6.1.
**DoD:**
- [ ] `Money::parse` accepts `"12.34"`, `"-5"`, `"0.5"`, `"0"`, `"-0.01"` → 1234, -500, 50, 0, -1 cents.
- [ ] `Money::parse` throws `InvalidMoney` for `""`, `"abc"`, `"1.234"`, `"1e5"`, `"12,34"`, `" 1"`, `"--1"` and values outside the `int64` range.
- [ ] `format()` returns `"12.34"`, `"-0.50"`, `"0.00"`.
- [ ] `+`, `-` and unary `-` throw `MoneyOverflow` at the `int64` limits (tested with `INT64_MAX` / `INT64_MIN`).
- [ ] Comparisons (`<`, `==`, …) and `is_zero()` are tested.
- [ ] No `double` or `float` anywhere in the code.

### M1-2 `Uuid` · `S` (#33)
**Depends on:** M1-1
**DoD:**
- [ ] `Uuid::parse` accepts the canonical 36-character form in upper and lower case; `to_string()` always returns lower case.
- [ ] Wrong length, wrong hyphen positions or non-hex characters throw `InvalidUuid`.
- [ ] `==`, `<` and `std::hash<Uuid>` work, tested with `std::unordered_map<Uuid, int>`.
- [ ] `version()` returns the version nibble (7 for a known UUIDv7 test value).

### M1-3 `Date` · `M` (#34)
**Depends on:** M1-1
**Scope:** a wrapper around `std::chrono::year_month_day`.
**DoD:**
- [ ] `Date::parse("2026-12-08")` works; `"2026-02-30"`, `"2026-2-3"`, `"08.12.2026"` and `""` throw `InvalidDate`.
- [ ] `to_string()` returns ISO `YYYY-MM-DD`.
- [ ] `add_days` across month and year boundaries (`2026-12-31 + 1 = 2027-01-01`).
- [ ] `add_months` clamps to the end of the month (`2026-01-31 + 1 month = 2026-02-28`, `2028-01-31 + 1 = 2028-02-29`).
- [ ] `days_in_month` is correct for leap years 2024 and 2000 and the non-leap years 2026 and 2100.
- [ ] Comparisons and `days_until(other)` are tested.

### M1-4 `DayOfMonth` · `S` (#35)
**Depends on:** M1-3
**DoD:**
- [ ] Constructing with 0 or 32 throws `InvalidDayOfMonth`; 1 and 31 work.
- [ ] `DayOfMonth(31).in(2026, 2)` = `2026-02-28`, `.in(2028, 2)` = `2028-02-29`, `.in(2026, 4)` = `2026-04-30`.
- [ ] `DayOfMonth(15).in(2026, 2)` = `2026-02-15`.

---

## M2 – Domain: ledger

### M2-1 `AccountType` + `AccountSubtype` · `S` (#36)
**Depends on:** M1-1
**DoD:**
- [ ] `display_sign` is +1 for `Asset`/`Expense` and −1 for `Liability`/`Equity`/`Income`.
- [ ] `is_allowed_for(subtype, type)` follows the matrix in `database-schema.md` ("Constraints not expressible in DBML"), with one test per allowed pair and at least one forbidden pair per subtype.
- [ ] `is_payment_account()` is true only for `Cash` and `Bank`.
- [ ] `to_string` / `parse` round-trip all values using the database spelling (`"asset"`, `"credit_card"`, …); unknown text throws.

### M2-2 `CreditCardTerms` · `M` (#37)
**Depends on:** M1-2, M1-4
**DoD:**
- [ ] A limit ≤ 0 throws `InvalidCreditCardTerms`.
- [ ] `statement_date_on_or_before(2026-12-25)` with Stichtag 20 = `2026-12-20`; for `2026-12-19` it is `2026-11-20`.
- [ ] `payment_date_for(2026-12-20)` with Abbuchung 28 = `2026-12-28`.
- [ ] Stichtag 28 and Abbuchung 5: `payment_date_for(2026-12-28)` = `2027-01-05`.
- [ ] Stichtag = Abbuchung (both 15): the payment falls in the **next** month (strictly after the Stichtag).
- [ ] Stichtag 31 in February: the statement date is `2026-02-28`.

### M2-3 `Account` aggregate · `M` (#38)
**Depends on:** M2-1, M2-2
**Scope:** `AccountName` (trimmed, 1–80 characters) plus `Account` with
`open`, `rename`, `move_under`, `change_card_terms`, `set_favorite`, `archive`.
**DoD:**
- [ ] `open` with a subtype that doesn't fit the type throws `SubtypeNotAllowedForType`.
- [ ] `CreditCard` without terms, or terms on any other subtype, throws `InvalidCreditCardTerms`.
- [ ] Names that are empty, only spaces, or 81 characters long throw `InvalidAccountName`; `"  Bank "` becomes `"Bank"`.
- [ ] There is no way to change `type` (no setter, checked in review).
- [ ] Every change increases `version` by 1; `archive()` on an archived account changes nothing.
- [ ] `move_under(self)` throws.

### M2-4 `JournalEntry::create` · `M` (#39)
**Depends on:** M1-2, M1-3
**DoD:**
- [ ] Fewer than 2 postings → `TooFewPostings`; an amount of 0 → `ZeroPosting`; sum ≠ 0 → `UnbalancedEntry`.
- [ ] The same account twice in one entry is **allowed** (tested with the 10 %/20 % VAT example from `backend-architecture.md` §10.2).
- [ ] Duplicate or < 1 `line_no` → `InvalidLineNumber`.
- [ ] `number()` is empty after `create`; `source` defaults to `Manual`.
- [ ] The class has no setters (checked in review).

### M2-5 Reversal and correction · `S` (#40)
**Depends on:** M2-4
**DoD:**
- [ ] `make_reversal` negates every amount, keeps the line numbers, sets `reverses = original id` and uses the description `"Storno: <original>"`.
- [ ] Reversing a reversal → `CannotReverseReversal`.
- [ ] `make_correction` sets `corrects = original id` and applies the same rules as `create` (tested with an unbalanced correction).

### M2-6 `Book` aggregate · `S` (#41)
**Depends on:** M1-3, M2-3 (reuses `AccountName`)
**DoD:**
- [ ] `lock_until(d)` sets the lock date; an earlier date than the current one throws `LockDateMovesBackward`.
- [ ] `is_locked(d)` is true for `d ≤ locked_until` and false for later dates and when no lock date is set.
- [ ] `rename` uses the same name rules as `AccountName`.

### M2-7 `PostingPolicy` · `S` (#42)
**Depends on:** M2-3, M2-4, M2-6
**DoD:**
- [ ] Unknown account → `UnknownAccount`; an account from another book → `AccountFromOtherBook`; an archived account → `AccountArchived`.
- [ ] Entry date ≤ lock date → `PeriodLocked`.
- [ ] A valid entry passes; tests use a small in-test account lookup (no repository needed).

### M2-8 Repository interfaces (ledger + identity) · `S` (#43)
**Depends on:** M2-3, M2-4, M2-6
**Scope:** pure interfaces `BookRepository`, `AccountRepository`,
`JournalEntryRepository`, `UserRepository`, `DeviceRepository` plus the
`User` and `Device` entities.
**DoD:**
- [ ] The headers contain only pure virtual functions and are listed in `tools/test_exempt.txt`.
- [ ] `User` (email lower-cased and trimmed, display name not empty) and `Device` (name not empty, `revoke()`, `is_revoked()`) have tests.
- [ ] Everything compiles without wx, pqxx or HTTP.

---

## M3 – Domain: planning

### M3-1 `RecurrenceSchedule` · `M` (#44)
**Depends on:** M1-4
**DoD:**
- [ ] Monthly on day 31 from 2026-01-31: `occurrences(2026-01-01, 2026-04-30)` = Jan 31, Feb 28, Mar 31, Apr 30.
- [ ] `repeat_every = 3` (quarterly) and weekly (same weekday as `start_date`) are tested.
- [ ] Yearly from 2028-02-29: the 2029 occurrence is `2029-02-28`.
- [ ] `once`: exactly one occurrence on `start_date`.
- [ ] `end_date` is respected; nothing before `start_date` is returned.

### M3-2 `RecurringEntry` aggregate · `M` (#45)
**Depends on:** M3-1, M2-4
**DoD:**
- [ ] Lines follow the posting rules (≥ 2 lines, no 0, sum 0); this reuses the code from M2-4 instead of copying it.
- [ ] `due_dates_until(today)` returns all occurrences from `next_due` up to and including today (catch-up), and nothing when the entry is inactive or deleted.
- [ ] `mark_executed(d)` moves `next_due` to the next occurrence after `d`; with `once` the entry becomes inactive.
- [ ] `change_terms` replaces **all** lines and increases `version`.
- [ ] `remove()` sets the deleted flag; later calls are no-ops.

### M3-3 `Budget` aggregate · `S` (#46)
**Depends on:** M1-3, M1-1
**DoD:**
- [ ] amount ≤ 0 → error; `valid_to < valid_from` → error.
- [ ] `period_range(date)` returns the month or the year that contains `date`.
- [ ] `is_valid_on(date)` respects `valid_from` and `valid_to`.

### M3-4 `CardStatement` · `S` (#47)
**Depends on:** M2-2, M2-4
**DoD:**
- [ ] `amount_due(card_postings, statement_date)` = what is owed at the end of the Stichtag (postings after the Stichtag are ignored).
- [ ] A card that is overpaid or at 0 → amount due 0.
- [ ] The example from `database-schema.md` ("Credit card month") results in 111.99.

### M3-5 `CashForecast` part 1: balances and recurring outflows · `M` (#48)
**Depends on:** M3-2, M2-1
**Scope:** pure function with input and output structs as in `backend-architecture.md` §7.4, still without credit cards.
**DoD:**
- [ ] `balance` only counts postings with a date ≤ today.
- [ ] Only **negative** lines on the account count as outflows; recurring income is ignored.
- [ ] Future-dated booked entries in `(today, until]` with a negative posting are included.
- [ ] `once` entries in the range are included.
- [ ] `upcoming` is sorted by date; `available = balance − Σ upcoming`; `warning = "negative"` when it is below 0.
- [ ] `total_available` contains only `cash` + `bank` accounts (savings appear per account but not in the total).

### M3-6 `CashForecast` part 2: credit cards · `M` (#49)
**Depends on:** M3-5, M3-4
**DoD:**
- [ ] Stichtag already passed → exact amount, `estimated = false`; already settled (settlement exists) → no item.
- [ ] Stichtag in the future → `estimated = true`.
- [ ] The Netflix example from §7.4 (until 15.02.) results in exactly two items: 73.98 on 28.12. and 13.99 on 28.01. (no double counting).
- [ ] Purchases after the last Stichtag in the range are **not** subtracted but are included in `owed`.
- [ ] `total_card_debt`, `remaining_limit` and `next_payment` are filled; a card with 0 owed creates no item.
- [ ] The example from §7.4 (1,000 € → −222.50 €) is a test.

### M3-7 Repository interfaces (planning) · `S` (#50)
**Depends on:** M3-2, M3-3
**DoD:**
- [ ] `RecurringEntryRepository` and `BudgetRepository` are pure interfaces and listed in `tools/test_exempt.txt`.

---

## M4 – Application layer (in memory, no database)

### M4-1 Ports and in-memory test doubles · `M` (#51)
**Depends on:** M2-8, M3-7
**Scope:** ports from §7.1 and their test implementations in
`application/testing/`.
**DoD:**
- [ ] The `InMemoryUnitOfWork` stamps every write of a commit with one shared `sync_seq` per book and assigns gapless entry numbers, the same as the server does.
- [ ] Rollback (no `commit()`) leaves no change behind (tested).
- [ ] `FixedClock`, `SequentialIdGenerator`, `PlainTextPasswordHasher` and `PredictableTokenService` exist.
- [ ] A helper `require_role(uow, user, book, role)` throws `Forbidden` (tested for viewer/editor/owner).

### M4-2 `CreateUser` + `Login` · `S` (#52)
**Depends on:** M4-1
**DoD:**
- [ ] `CreateUser` stores only the hash, not the password; a duplicate email → `Conflict`.
- [ ] `Login` with the right password creates a device and returns the token once; only the token hash is stored.
- [ ] Wrong password or unknown email → `InvalidCredentials` (the same error for both).

### M4-3 `ListDevices` + `RevokeDevice` + token check · `S` (#53)
**Depends on:** M4-2
**DoD:**
- [ ] `AuthenticateToken(token)` returns the user for a valid device and throws for an unknown or revoked one.
- [ ] A user can only list and revoke their own devices (`Forbidden` otherwise).

### M4-4 `CreateBook` + `RenameBook` + `SetLockDate` · `M` (#54)
**Depends on:** M4-1
**DoD:**
- [ ] `CreateBook` creates the owner membership and the `personal` default accounts (list defined in the issue PR, incl. `Equity:Opening Balances`).
- [ ] `SetLockDate` only moves forward and needs the `owner` or `accountant` role.
- [ ] Listing books returns only books the user is a member of.

### M4-5 `OpenAccount` + `UpdateAccount` + `ArchiveAccount` · `M` (#55)
**Depends on:** M4-4
**DoD:**
- [ ] An opening balance books an entry against `Equity:Opening Balances` with `source = opening_balance`.
- [ ] `UpdateAccount` with an old `version` → `Conflict`.
- [ ] The settlement account of a credit card must be an `Asset` of the same book.
- [ ] A name that is already used by an active account in the book → `Conflict`.

### M4-6 `BookEntry` · `M` (#56)
**Depends on:** M4-5
**DoD:**
- [ ] A valid entry is stored and gets the next Belegnummer (1, 2, 3 … per book).
- [ ] The same id with the same content → `created = false`, same number, nothing stored twice.
- [ ] The same id with different content → `Conflict`.
- [ ] `PostingPolicy` errors are passed through unchanged.
- [ ] A `viewer` gets `Forbidden`.

### M4-7 `ReverseEntry` + `CorrectEntry` + `ReconcilePosting` · `M` (#57)
**Depends on:** M4-6
**DoD:**
- [ ] A second reversal of the same entry → `AlreadyReversed`.
- [ ] `CorrectEntry` stores the reversal **and** the replacement in one commit; if the replacement is invalid, neither is stored.
- [ ] `ReconcilePosting` only changes `reconciled_on` and bumps the entry's `sync_seq`.

### M4-8 Recurring entry use cases · `S` (#58)
**Depends on:** M4-5, M3-2
**DoD:**
- [ ] Create, change (replaces all lines), activate, deactivate and remove work; a change with an old `version` → `Conflict`.
- [ ] All accounts in the lines belong to the book and are not archived.

### M4-9 `RunDueRecurringEntries` · `M` (#59)
**Depends on:** M4-8, M4-6
**DoD:**
- [ ] With a `FixedClock` three months after `next_due`, all three occurrences are booked (catch-up) with `source = recurring` and `recurring_date` set.
- [ ] Running it twice books nothing new.
- [ ] An occurrence in a locked period is not booked; it is returned as a warning, and the other occurrences are still booked.

### M4-10 `RunDueCardSettlements` · `M` (#60)
**Depends on:** M4-6, M3-4
**DoD:**
- [ ] On the payment day it books card `+amount`, settlement account `−amount`, with `source = card_settlement` and `external_ref = card-settlement:{card}:{statement_date}`.
- [ ] Running it twice books nothing new; amount 0 → no entry.
- [ ] If the server missed a payment day, it books it on the next run (catch-up).

### M4-11 Budget use cases · `S` (#61)
**Depends on:** M4-5, M3-3
**DoD:**
- [ ] `SetBudget` rejects accounts that are not `Expense` (`BudgetRequiresExpenseAccount`).
- [ ] Overlapping validity ranges for the same account and period → `Conflict`.
- [ ] `RemoveBudget` sets the tombstone.

### M4-12 `ReportingQueries` + `GetAccountBalances` + `ListEntries` · `M` (#62)
**Depends on:** M4-6
**DoD:**
- [ ] Balances use the display sign (salary positive, card debt positive as "owed").
- [ ] `as_of` ignores later postings.
- [ ] `ListEntries` filters by date range, account and text, and pages with `limit`/`offset`, newest first.

### M4-13 `MonthlyReport` + `BudgetStatus` · `S` (#63)
**Depends on:** M4-12, M4-11
**DoD:**
- [ ] The monthly report adds up income and expense per account, and the net result equals income − expense.
- [ ] A budget on a parent account includes the postings of all child accounts.
- [ ] Budget status shows limit, spent amount and percentage (integer math, no `double`).

### M4-14 `GetCashForecast` · `S` (#64)
**Depends on:** M4-12, M3-6
**DoD:**
- [ ] `until` ≤ today or more than 366 days ahead → error; default = today + 30 days.
- [ ] The result for the §7.4 example data matches the domain test from M3-6.

### M4-15 `PushChanges` · `M` (#65)
**Depends on:** M4-7, M4-8, M4-11
**DoD:**
- [ ] Every item gets its own result: `created`, `duplicate` or `rejected` with an error code.
- [ ] One rejected item (e.g. `period_locked`) doesn't stop the other items (savepoint per item).
- [ ] Sending the same batch twice gives `duplicate` for all entries and changes nothing.

### M4-16 `PullChanges` · `S` (#66)
**Depends on:** M4-15
**DoD:**
- [ ] Returns exactly the rows with `sync_seq > cursor` of that book (accounts, entries with postings, recurring entries with lines, budgets, members, tombstones), plus the new cursor.
- [ ] Rows of other books never appear.
- [ ] Warnings from the daily jobs (M4-9) are included.

---

## M5 – Server

### M5-1 Server skeleton: config, CLI, `/health` · `S` (#67)
**Depends on:** M0-1
**DoD:**
- [ ] `smartfi_server serve` starts cpp-httplib on `SMARTFI_LISTEN` (default `127.0.0.1:8080`); `GET /health` returns `200 {"status":"ok"}`.
- [ ] A missing required environment variable ends the program with exit code ≠ 0 and a clear message.
- [ ] `smartfi_server --help` lists `serve`, `migrate` and `create-user`.

### M5-2 Proxmox: container, PostgreSQL, Tailscale · `M` (#68) *(ops, can be done in parallel)*
**Depends on:** –
**DoD:**
- [ ] A Debian 13 LXC with Docker is running on Proxmox.
- [ ] A PostgreSQL 17 container with a persistent volume is running; the passwords are **not** in git.
- [ ] Tailscale is installed; from the laptop, `pg_isready -h <host>` succeeds over the tailnet and fails without Tailscale.
- [ ] `docs/deployment.md` describes the setup (no passwords in it).

### M5-3 DB connection, `MigrationRunner`, integration test setup · `M` (#69)
**Depends on:** M5-1
**DoD:**
- [ ] `smartfi_server migrate` runs all `db/migrations/NNNN_*.sql` that are not yet in `schema_migrations`, in order and in one transaction each.
- [ ] Running it a second time does nothing.
- [ ] Integration tests read `SMARTFI_TEST_DB_URL`, roll back after each test, and are **skipped** (not failed) when the variable is not set.
- [ ] A local PostgreSQL for tests can be started with one command (documented in README, e.g. `docker run …`).

### M5-4 Migration 0001: identity tables and roles · `S` (#70)
**Depends on:** M5-3
**Scope:** `users`, `books`, `book_members`, `devices` and the roles
`smartfi_owner` / `smartfi_app`. `0001_init.sql` may still be extended in
M5-5 and M5-6 until the first deployment (M5-14).
**DoD:**
- [ ] Integration tests: duplicate email fails; a `book_members` row for an unknown book fails.

### M5-5 Migration 0001: ledger tables, triggers, rights · `M` (#71)
**Depends on:** M5-4
**Scope:** `accounts`, `journal_entries`, `postings` with all constraints from `database-schema.md` that concern these tables.
**DoD (each point is an integration test):**
- [ ] An unbalanced entry fails at `COMMIT`; a balanced one with 3 lines works.
- [ ] As `smartfi_app`: `UPDATE postings SET amount_cents …` fails; `UPDATE postings SET reconciled_on …` works and increases `journal_entries.sync_seq`; `DELETE` fails.
- [ ] An entry dated on or before `books.locked_until` fails.
- [ ] A posting to an account of another book fails (composite FK).
- [ ] A subtype that doesn't fit the type, and credit card fields on a non-card account, fail.
- [ ] An account placed under a parent of another type fails.

### M5-6 Migration 0001: planning tables · `S` (#72)
**Depends on:** M5-5
**DoD (integration tests):**
- [ ] Unbalanced recurring lines fail at `COMMIT`.
- [ ] `once` with `end_date ≠ start_date` fails.
- [ ] Overlapping budgets for the same account and period fail (`EXCLUDE`).
- [ ] The same `(recurring_entry_id, recurring_date)` twice fails.

### M5-7 `PgUnitOfWork` · `M` (#73)
**Depends on:** M5-6, M4-1
**DoD:**
- [ ] Every write transaction runs `UPDATE books … RETURNING` first and stamps all rows with that `sync_seq`.
- [ ] Two parallel transactions on the same book get sequence numbers in commit order (integration test with two connections).
- [ ] Entry numbers are gapless even after a rollback in between (test: commit, rollback, commit → 1, 2).
- [ ] The destructor rolls back if `commit()` was not called; savepoints work.

### M5-8 Postgres repositories: book, user, device · `S` (#74)
**Depends on:** M5-7
**DoD:**
- [ ] Save + load round-trips every field (one integration test per repository).
- [ ] Only prepared statements are used (checked in review).

### M5-9 Postgres repository: account · `S` (#75)
**Depends on:** M5-7
**DoD:**
- [ ] Round-trip including credit card terms; `save` with an old `version` → `Conflict`.

### M5-10 Postgres repository: journal entry · `M` (#76)
**Depends on:** M5-9
**DoD:**
- [ ] Round-trip with postings in `line_no` order; `add` assigns the number from the book counter.
- [ ] `is_reversed` and `exists_external_ref` are tested.
- [ ] The application tests of M4-6 and M4-7 also pass against PostgreSQL (the same test cases with the Pg unit of work).

### M5-11 Postgres repositories: recurring entry, budget · `S` (#77)
**Depends on:** M5-9
**DoD:**
- [ ] Round-trip; changing a recurring entry replaces all lines in the database; tombstones are stored.

### M5-12 `PgReportingQueries` · `M` (#78)
**Depends on:** M5-10, M5-11
**DoD:**
- [ ] Balances, entry list, monthly report, budget status, forecast input data and pull data return the same results as the in-memory version for the same test data.
- [ ] The balance query uses the index on `postings (book_id, account_id)` (`EXPLAIN` checked once and noted in the PR).

### M5-13 Security: Argon2id, tokens, UUIDv7, clock · `S` (#79)
**Depends on:** M5-1
**DoD:**
- [ ] `verify(password, hash(password))` is true; a wrong password is false; two hashes of the same password differ (salt).
- [ ] Tokens are 32 random bytes as base64url; `hash(token)` is SHA-256 hex.
- [ ] Generated UUIDs have version 7 and increase over time.
- [ ] `SystemClock::today()` uses `SMARTFI_TIMEZONE` (test: 23:30 UTC on 31.12. is already 01.01. in Vienna).

### M5-14 HTTP: router, JSON, errors, auth · `M` (#80)
**Depends on:** M5-13, M4-3
**DoD:**
- [ ] `POST /api/v1/auth/login`, `/logout`, `GET /auth/devices` and `DELETE /auth/devices/{id}` work as in §8.1.
- [ ] Every other route without a valid token → `401`.
- [ ] Errors are mapped exactly as in the §8.4 table (one test per row).
- [ ] Amounts in JSON are strings; a JSON number for an amount → `400`.
- [ ] After 5 failed logins in a row, further attempts get `429` for a short time.

### M5-15 HTTP: book and account routes · `S` (#81)
**Depends on:** M5-14, M4-5
**DoD:**
- [ ] All book and account routes from §8.2, with success and error cases tested in-process.

### M5-16 HTTP: entry routes · `S` (#82)
**Depends on:** M5-14, M4-7
**DoD:**
- [ ] `PUT /entries/{id}` returns `201` the first time and `200` with the same number on repeat; `reverse`, `correct` and `reconciled-on` work.
- [ ] The example request from §8.3 works unchanged.

### M5-17 HTTP: planning and report routes · `M` (#83)
**Depends on:** M5-14, M4-11, M4-13, M4-14
**DoD:**
- [ ] Recurring entry and budget routes, monthly and budget reports, and `/reports/forecast?until=` work.
- [ ] The forecast response has exactly the fields of the example in §7.4 (incl. `total_card_debt`).

### M5-18 HTTP: sync routes · `S` (#84)
**Depends on:** M5-14, M4-16
**DoD:**
- [ ] `POST /sync/push` returns the result list from §8.3; `GET /sync/pull?since=` returns changes and the cursor.

### M5-19 Daily jobs · `S` (#85)
**Depends on:** M4-9, M4-10, M5-12
**DoD:**
- [ ] At startup and every day at 00:05 (`SMARTFI_TIMEZONE`), recurring entries and then card settlements run for every book.
- [ ] An error in one book is logged and doesn't stop the other books.

### M5-20 Docker + deployment to Proxmox · `M` (#86)
**Depends on:** M5-2, M5-18, M5-19
**DoD:**
- [ ] A multi-stage `Dockerfile` and a `docker-compose.yml` (server + PostgreSQL) exist; `docker compose up` starts both.
- [ ] On Proxmox, `https://<host>.<tailnet>.ts.net/health` returns `200` from the laptop and the phone; there is no port forwarding on the router.
- [ ] `migrate` and `create-user` were run, and logging in with `curl` works.
- [ ] A nightly `pg_dump` runs, and restoring it into an empty database was tested once (steps in `docs/deployment.md`).

### M5-21 Import `mockdb.json` · `M` (#87)
**Depends on:** M5-10, M5-11
**DoD:**
- [ ] `smartfi_server import-legacy --file mockdb.json --user <email>` creates the book "Private" with accounts, entries, recurring entries, budgets and the credit card as described in §14.
- [ ] Afterwards, the balances of Bank and Photography Fund match the old values exactly.
- [ ] Problems (e.g. the negative Wallet) are printed as a list; running the import a second time is refused.

---

## M6 – UI design (desktop + phone)

All screens of both frontends are designed **before** any UI code is written. The designs are HTML/CSS mockups in `design/` in the repo; they are the source of truth. They are pushed into the Figma file "SmartFi" with `generate_figma_design`, where they are reviewed and approved; approved screens are saved as PNGs in `design/approved/`. Nothing is ever read back from Figma (see the Figma note under "Skills").

Both apps share one design system. Its tokens (`design/tokens.css`) become `shared/theme.css`, which the wx WebView and the PWA both use. Native wx dialogs follow the GTK theme, so they are designed as **wireframes with exact layout, texts and states**, not as pixel-perfect mock-ups. The style is variant B ("libadwaita style": Inter, soft cards, rounded corners), the UI is German with English as the second language (decisions D22 – D24).

### M6-1 Figma file, design folder and screen inventory · `S` (#88)
**Depends on:** –
**Skills:** `figma:figma-create-new-file`
**DoD:**
- [ ] A Figma design file "SmartFi" exists; its link is in `README.md`.
- [ ] `design/README.md` explains the workflow: mockups in `design/mockups/`, pushing them into Figma, review and approval there, approved PNGs in `design/approved/`, and why Figma is never read.
- [ ] `docs/ui-screens.md` has the screen inventory: every screen of M7 and M8 with a name and an ID (e.g. `D-DASH`, `P-QUICK`). The same inventory is a `Cover` frame in Figma (`design/mockups/cover.html`).
- [ ] The decisions are in the decision log: design workflow (repo first, Figma for review), style (variant B) and UI language (German, English second).

### M6-2 User flows · `S` (#89)
**Depends on:** M6-1
**DoD:**
- [ ] `docs/ui-flows.md` has one Mermaid flow each for: first login, booking an expense, transfer between accounts, correcting and reversing an entry, setting up a recurring entry, setting up a credit card, changing the forecast range, offline booking with a rejected item, setting a budget, reconciling an account with the bank statement, switching and creating a book, revoking a lost device.
- [ ] Every step in a flow refers to a screen ID from the inventory; screens missing from the inventory are added there.

### M6-3 Foundations: design tokens · `M` (#90)
**Depends on:** M6-1
**Skills:** `design:design-system`, `dataviz`
**DoD:**
- [ ] `design/tokens.css` defines colours (light **and** dark), typography, spacing and radius as CSS variables named like the planned Tailwind `@theme` variables (`--color-*`, `--font-*`, `--text-*`, `--radius-*`, …).
- [ ] Semantic colours exist: `income`, `expense`, `transfer`, `warning`, `negative`, `estimated`, `sync-pending`, `sync-rejected`.
- [ ] A chart palette is defined and checked with the `dataviz` validator.
- [ ] All text/background combinations pass WCAG AA contrast, checked by a script in `tools/`.
- [ ] A `Foundations` frame shows all tokens (`design/mockups/foundations.html`, light and dark) and is pushed into Figma.

### M6-4 Export tokens to `shared/theme.css` · `S` (#91)
**Depends on:** M6-3
**DoD:**
- [ ] A script in `tools/` writes `shared/theme.css` from `design/tokens.css`: every token as a Tailwind `@theme` variable with the same name, including dark mode.
- [ ] A check fails when `shared/theme.css` is out of date.
- [ ] `README.md` explains how to update the file after a change of the tokens.

### M6-5 Component library · `M` (#92)
**Depends on:** M6-3
**Skills:** `design:design-system`, `design:ux-copy`
**DoD:**
- [ ] `design/mockups/components.html` shows all components with all variants and states (default, hover, focus, disabled, error), styled **only** with the tokens from M6-3:
  button, amount input (accepts `12,34`, negative display), account picker, date field, balance card,
  "Available" card, **card debt field**, entry row (normal / reversal / reversed / waiting for sync / rejected),
  sync status badge, empty state, error banner / toast, chart card.
- [ ] Each component has a short description of when to use it.
- [ ] The page is pushed into Figma (light and dark).

### M6-6 Desktop: native wx dialogs (wireframes) · `M` (#93)
**Depends on:** M6-5, M6-2
**Skills:** `design:ux-copy`
**DoD:**
- [ ] Wireframes in `design/mockups/` for: login, transaction (simple modes expense / income / transfer and the advanced mode with the remaining difference), account (credit card fields only for cards), recurring entry, budget, book (new book with its template, rename, lock date), settings (language, devices with "revoke", log out), list of rejected sync items. They are pushed into Figma.
- [ ] Each dialog shows its error states and validation messages with the final wording.
- [ ] Tab order and keyboard shortcuts are annotated.

### M6-7 Desktop: WebView screens · `M` (#94)
**Depends on:** M6-5
**Skills:** `dataviz`
**DoD:**
- [ ] Mockups at 1000 × 800 (current window size) and 1440 × 900, light and dark, pushed into Figma.
- [ ] Dashboard: balances, "Available until <date>" per account and in total, range picker, **card debt always visible**, negative state, charts, warnings of the server jobs (skipped automatic bookings).
- [ ] Transaction list: filters, reversals and corrections shown as such, actions "Reverse" and "Correct", reconciling postings of one account ("abgestimmt").
- [ ] Accounts: the chart of accounts as a tree with balances, favourites, archived accounts hidden by default, actions "Edit" and "Archive".
- [ ] Reports: monthly report (month picker) and budget status, with the way to set, change and remove budgets.
- [ ] Empty states (no accounts, no entries) are designed.

### M6-8 Phone screens (PWA) · `M` (#95)
**Depends on:** M6-5, M6-2
**Skills:** `mobile-native`
**DoD:**
- [ ] Mockups at 390 × 844, light and dark, pushed into Figma: login, dashboard ("Available" + card debt), quick entry, outbox / rejected items, entry list with reverse confirmation, settings (language, log out), offline banner "as of <time>".
- [ ] Quick entry needs at most 3 fields + account; the main actions are reachable with the thumb (annotated).
- [ ] Safe areas and the on-screen keyboard are taken into account (annotated).

### M6-9 Design review and approval · `S` (#96)
**Depends on:** M6-6, M6-7, M6-8
**Skills:** `design:accessibility-review`, `design:design-critique`, `design:ux-copy`
**DoD:**
- [ ] Accessibility review done: contrast AA, touch targets ≥ 44 px on the phone, focus states visible.
- [ ] Every finding of the critique is either fixed or turned into its own issue.
- [ ] All UI texts use the terms of the glossary (`backend-architecture.md` §3) consistently.
- [ ] The screens are approved in Figma, and the approved PNGs are in `design/approved/` (`<screen-id>-<theme>-<width>.png`).

### M6-10 Handoff specs · `S` (#97)
**Depends on:** M6-9
**Skills:** `design:design-handoff`
**DoD:**
- [ ] `docs/ui-handoff.md` has a spec for every screen: spacing, tokens, states, behaviour, edge cases.
- [ ] Every UI issue in M7 and M8 links its mockup, its approved PNG and its spec in the issue description.

---

## M7 – Desktop app (wxWidgets)

UI issues in this milestone are built from the approved mockups and the handoff specs (M6-10). WebView screens are built from the HTML mockups in `design/mockups/`; native wx dialogs are built by hand following their wireframe and spec.

### M7-1 Move the wx app to `src/desktop` · `S` (#98)
**Depends on:** M0-1
**DoD:**
- [ ] The app builds and runs exactly as before from `src/desktop`; no behaviour changes.

### M7-2 API client + login dialog · `M` (#99)
**Depends on:** M7-1, M5-14, M6-10
**Skills:** `security-review`
**DoD:**
- [ ] The login dialog matches the approved screen `D-LOGIN`.
- [ ] On the first start a login dialog appears (server URL, email, password); the token is stored in `~/.config/smartfi/` with file permissions `0600`.
- [ ] A wrong password shows an error message; no password is stored.
- [ ] HTTP calls use `wxWebRequest` and don't block the UI.

### M7-3 Local SQLite store · `M` (#100)
**Depends on:** M7-1, M4-1
**DoD:**
- [ ] SQLite implementations of the repository and reporting ports pass the same application tests as the in-memory ones.
- [ ] The database is stored in `~/.local/share/smartfi/` and written atomically.

### M7-4 Sync client · `M` (#101)
**Depends on:** M7-2, M7-3, M5-18
**DoD:**
- [ ] New entries go to an outbox first and are pushed when the server is reachable; pull runs at startup and every 5 minutes.
- [ ] Rejected items appear in a list in the UI and can be booked again with a new date.
- [ ] Offline booking works; after reconnecting, laptop and server have the same balances.

### M7-5 Transaction dialog with the new model · `M` (#102)
**Depends on:** M7-3, M6-10
**Skills:** `run`
**DoD:**
- [ ] Layout, texts and error messages match the approved wireframes from M6-6.
- [ ] Three simple modes (expense, income, transfer: from account → to account) create balanced 2-line entries.
- [ ] An "advanced" mode allows several lines and shows the remaining difference; Save is only enabled at 0.
- [ ] Amounts typed with a comma (`12,34`) are accepted.

### M7-6 Account dialog with subtypes and credit card terms · `S` (#103)
**Depends on:** M7-3, M6-10
**DoD:**
- [ ] Layout, texts and error messages match the approved wireframes from M6-6.
- [ ] The subtype list only offers subtypes allowed for the chosen type; credit card fields appear only for credit cards.
- [ ] An opening balance is booked as an opening balance entry.

### M7-7 Recurring entry dialog · `S` (#104)
**Depends on:** M7-3, M6-10
**DoD:**
- [ ] Layout, texts and error messages match the approved wireframes from M6-6.
- [ ] Create, edit and deactivate; `once` is offered as "planned one-time payment".

### M7-8 Tailwind build + theme for the WebView · `S` (#105)
**Depends on:** M7-1, M6-4
**DoD:**
- [ ] The Tailwind standalone CLI runs as a CMake step and writes `style.css` into the build folder; it imports `shared/theme.css`.
- [ ] Inline `style="…"` blocks in `transactions.js` are replaced by Tailwind classes using the theme tokens.
- [ ] Light and dark mode follow the system setting.

### M7-9 Dashboard: balances, "Verfügbar", card debt · `M` (#106)
**Depends on:** M7-3, M7-8, M4-14, M6-10
**Skills:** `dataviz`, `run`
**DoD:**
- [ ] Matches the approved screen `D-DASH` at 1000 × 800 and 1440 × 900.
- [ ] Balances per account, "Available until <date>" per account and in total, with a date picker for the range.
- [ ] The **card debt field is always visible** next to "Available" (D21).
- [ ] A negative available value is highlighted.
- [ ] Warnings of the server jobs (e.g. a skipped recurring entry) are shown until they are dismissed.

### M7-10 Transaction list: reverse and correct instead of edit/delete · `S` (#107)
**Depends on:** M7-5, M7-8, M6-10
**DoD:**
- [ ] Matches the approved screen `D-ENTRIES`.
- [ ] "Delete" is replaced by "Reverse", and "Edit" by "Correct" (opens the dialog with the old values).
- [ ] Reversed entries and their reversals are shown as such.
- [ ] The `smartfi://` URL trick is replaced by `AddScriptMessageHandler`.

### M7-11 Remove the old data model · `S` (#108)
**Depends on:** M7-4, M7-9, M7-10
**DoD:**
- [ ] `src/logic/models.hpp`, `db.cpp`, `db_test.cpp` and the copying of `mockdb.json` in CMake are gone.
- [ ] No code uses `Account.balance` or the old `Transaction` struct any more.

### M7-12 Accounts page · `S` (#162)
**Depends on:** M7-6, M7-8
**Skills:** `run`
**DoD:**
- [ ] Matches the approved screen `D-ACCOUNTS`.
- [ ] The chart of accounts is shown as a tree with balances; archived accounts are hidden unless "Archivierte anzeigen" is on.
- [ ] Favourites can be set; "Bearbeiten" opens `D-ACCOUNT`, "Archivieren" asks for a confirmation.

### M7-13 Reports page: monthly report and budget status · `S` (#163)
**Depends on:** M7-3, M7-8, M4-13
**Skills:** `dataviz`, `run`
**DoD:**
- [ ] Matches the approved screen `D-REPORTS`.
- [ ] Monthly report with a month picker: income and expense per account, totals and net result.
- [ ] Budget status for the chosen month: limit, spent, remaining and percentage; exceeded budgets are highlighted.

### M7-14 Budget dialog · `S` (#164)
**Depends on:** M7-13
**DoD:**
- [ ] Layout, texts and error messages match the approved wireframe `D-BUDGET`.
- [ ] A budget can be set, changed and removed from the reports page; only expense accounts are offered.

### M7-15 Books: switch, create, rename, lock date · `S` (#165)
**Depends on:** M7-4
**DoD:**
- [ ] Layout, texts and error messages match the approved wireframe `D-BOOK` and the book switcher in `D-SHELL`.
- [ ] The book switcher lists all books of the user; a new book is created with the template "Privat" or "Unternehmen".
- [ ] The owner can rename the book; owner and accountant can set the lock date (Sperrdatum).

### M7-16 Settings: language, devices, log out · `S` (#166)
**Depends on:** M7-2
**DoD:**
- [ ] Layout and texts match the approved wireframe `D-SETTINGS`.
- [ ] The language can be switched between German and English; it applies after a restart at the latest.
- [ ] The user's devices are listed; another device can be revoked, and "Abmelden" revokes this one and shows the login again.

### M7-17 Reconcile postings · `S` (#167)
**Depends on:** M7-10
**DoD:**
- [ ] Matches the reconcile mode of the approved screen `D-ENTRIES`.
- [ ] With one account chosen, each posting can be marked as reconciled with a date and unmarked again; the reconciled balance is shown.

---

## M8 – Phone app (Vue PWA)

All screens are built from the approved mockups and the handoff specs (M6-10); phone-specific details follow `mobile-native`.

### M8-1 Project setup · `S` (#109)
**Depends on:** M5-20, M6-4
**DoD:**
- [ ] Vite + Vue 3 + Tailwind + DaisyUI in `pwa/`, imports `shared/theme.css` (light + dark).
- [ ] Manifest and service worker are present; the app can be installed on the phone from `https://<host>.ts.net` and opens offline (empty state).

### M8-2 Vue component library · `M` (#110)
**Depends on:** M8-1, M6-10
**DoD:**
- [ ] Every component from M6-5 that the phone screens use exists as a Vue component with the same variants and states.
- [ ] Each component has a unit test (Vitest) for its states.

### M8-3 Login · `S` (#111)
**Depends on:** M8-2
**Skills:** `security-review`
**DoD:**
- [ ] Matches the approved screen `P-LOGIN`.
- [ ] The login form stores the device token in IndexedDB; logout revokes the device on the server.
- [ ] The settings screen (`P-SETTINGS`) switches the language and logs out.

### M8-4 Dashboard · `S` (#112)
**Depends on:** M8-3
**Skills:** `mobile-native`
**DoD:**
- [ ] Matches the approved screen `P-DASH` (light + dark).
- [ ] Shows balances, "Available" with a range picker, and the **card debt** (always visible).
- [ ] Offline, the last loaded data is shown with "as of <time>".

### M8-5 Quick entry + outbox · `M` (#113)
**Depends on:** M8-3
**Skills:** `mobile-native`
**DoD:**
- [ ] Matches the approved screen `P-QUICK`.
- [ ] Expense, income and transfer can be entered in under 10 seconds (3 fields + account); amounts with a comma (`12,34`) work; the page doesn't zoom when an input is focused.
- [ ] Offline entries are stored in the IndexedDB outbox and are shown with the number of entries waiting to sync.

### M8-6 Sync · `S` (#114)
**Depends on:** M8-5
**Skills:** `claude-in-chrome`
**DoD:**
- [ ] Matches the approved screen `P-OUTBOX`.
- [ ] The outbox is pushed when the app goes online; rejected items are shown and can be fixed.
- [ ] An entry made offline on the phone appears on the laptop after both have synced (tested once with the browser in offline mode).

### M8-7 Entry list + reverse · `S` (#115)
**Depends on:** M8-6
**DoD:**
- [ ] Matches the approved screen `P-ENTRIES`.
- [ ] The latest entries with search; reversing needs a confirmation.
