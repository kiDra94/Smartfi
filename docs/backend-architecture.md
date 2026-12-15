# SmartFi – Backend Architecture Plan

**Status:** Ready for development · **Date:** 2026-12-08

This document describes the SmartFi backend: a C++ REST server that keeps
your finances using **double-entry bookkeeping (doppelte Buchhaltung)**. It is
built with **Domain-Driven Design (DDD)** and stores its data in **PostgreSQL**
on a Proxmox homelab. The wxWidgets desktop app and a Vue PWA (phone) are its
clients.

**Related documents**

| Document | Content |
|---|---|
| [`database-schema.md`](database-schema.md) + [`erd.dbml`](erd.dbml) | **Source of truth for the data model.** This document does not repeat the schema. |
| [`planned-features.md`](planned-features.md) | Agreed features that are not in v1 (receipts, VAT, contacts, tags, …) |
| [`major-problems.md`](major-problems.md) | Why the old data model is replaced |

All decisions made so far are listed in the [decision log (§15)](#15-decision-log).
The work plan is not part of this document: it is tracked as GitHub issues.

---

## 1. Goals and non-goals

**Goals**

- Correct double-entry bookkeeping. Every journal entry balances, and every
  balance is calculated from the postings. Nothing is stored and updated by hand.
- One place for the rules. The domain and application layers live in a C++
  library, `smartfi_core`, that both the server and the wx app link.
- Several devices with offline use. Clients create entries offline and sync
  them later without duplicates or conflicts.
- A **cash forecast** ("Verfügbar"): how much money is left once the fixed
  costs and credit card bills that are still to come have been debited (§7.4).
- Every function is unit-tested. Tests live next to the code they test (§10).

**Non-goals for v1** (the schema is ready for them; see `planned-features.md`)

- Receipts/attachments, VAT, fiscal year closing, contacts, tags, bank import.
- Sharing a book with other users (one owner per book in v1).
- More than one currency. Everything is EUR.

---

## 2. System overview

```
 ┌──────────────────────┐        ┌──────────────────────┐
 │ wx desktop (laptop)  │        │ Vue PWA (phone)      │
 │ links smartfi_core   │        │ display + input only │
 │ full copy in SQLite  │        │ outbox + cached data │
 └──────────┬───────────┘        └──────────┬───────────┘
            │      HTTPS (Tailscale)        │
            └──────────────┬────────────────┘
                           ▼
              ┌──────────────────────────┐
              │ smartfi_server (C++)     │  Proxmox LXC / Docker
              │ HTTP → application →     │  + daily jobs: recurring entries,
              │ domain ← infrastructure  │    credit card settlements
              └────────────┬─────────────┘
                           ▼
              ┌──────────────────────────┐
              │ PostgreSQL 17            │
              └──────────────────────────┘
```

- **TLS** is handled by `tailscale serve` (or Caddy) in front of the server.
  The C++ server only speaks plain HTTP on `127.0.0.1`.
- **Authentication:** log in once per device with email + password. The server
  returns a random **device token**, and the device sends it as
  `Authorization: Bearer <token>` from then on (§8.1). Tailscale also restricts
  who can reach the server at all.
- **The server is the source of truth.** Clients hold copies (laptop) or an
  outbox (phone).
- **Only the server books automatic entries**, i.e. recurring entries and credit
  card settlements. That way two devices can never book the rent twice.

---

## 3. Ubiquitous language

The same word must mean the same thing in code, API, database and conversation.

| Term (code)          | Deutsch                 | Meaning |
|----------------------|-------------------------|---------|
| `Book`               | Buch / Mandant          | A separate set of books, e.g. "Private" or "Photography Business". Everything belongs to one book. |
| `Account`            | Konto                   | Something you can post to: Bank, Wallet, Credit Card, Groceries, Salary, … |
| `AccountType`        | Kontenart               | `Asset`, `Liability`, `Equity`, `Income`, `Expense` |
| `AccountSubtype`     | Kontounterart           | `Cash`, `Bank`, `Savings`, `CreditCard`, … (controls UI and forecast) |
| `JournalEntry`       | Buchung / Buchungssatz  | One business event (e.g. "Groceries at Billa"). Has a date, a text and ≥ 2 postings. |
| `EntryNumber`        | Belegnummer             | Gapless number per book, assigned by the server when it stores the entry. |
| `Posting`            | Buchungszeile           | One line of an entry: account + signed amount. **Debit = positive, Credit = negative.** |
| `Money`              | Betrag                  | An amount in integer cents (`int64_t`). Never `double`. |
| `Reversal`           | Storno                  | A new entry that cancels an existing one by negating its postings (`reverses_id`). |
| `Correction`         | Korrektur               | Reversal + replacement entry (`corrects_id` → original). Entries are **never edited**. |
| `OpeningBalance`     | Eröffnungsbilanz        | Entry that books an account's starting amount against `Equity:Opening Balances`. |
| `RecurringEntry`     | Dauerauftrag            | Template with a **fixed amount** that the server books on each due date. `Once` = planned one-time payment. |
| `CreditCardTerms`    | Kartenkonditionen       | `statement_day` (**Stichtag**), `payment_day` (**Abbuchungstag**), `settlement_account` (**Abrechnungskonto**), limit. |
| `CardSettlement`     | Kreditkartenabrechnung  | Entry booked by the server on the payment day: card account debited, settlement account credited. |
| `CashForecast`       | Verfügbar / Prognose    | Balance today minus all outflows due until a chosen date. Calculated, never stored. |
| `Budget`             | Budget                  | Spending limit for an expense account per month or year. |
| `Balance`            | Saldo                   | Sum of an account's postings. Calculated, never stored. |
| `LockDate`           | Sperrdatum              | No entries on or before this date (`books.locked_until`). |
| `Device`             | Gerät                   | A logged-in client (laptop, phone) with its own revocable token. |

**Words of the UI.** These terms appear only in the interface (desktop and phone). The UI uses them and no synonyms; the English column is the English UI language.

| Deutsch (UI)          | English (UI)     | Meaning |
|-----------------------|------------------|---------|
| Ausgabe / Einnahme    | Expense / Income | Quick entry with one expense or income account and one paying account. |
| Umbuchung             | Transfer         | Entry between two `Asset` accounts (or paying off a card from the bank). |
| Verfügbar (bis …)     | Available (until …) | The `CashForecast` up to the chosen date, always shown with the date. |
| Kartenschuld          | Card debt        | Display balance of a `CreditCard` account; always shown next to "Verfügbar" (D21). |
| Anfangsbestand        | Opening balance  | The `Equity:Opening Balances` account; the entry booked against it is the Eröffnungsbilanz. |
| Abrechnungskonto      | Settlement account | `settlement_account` of the `CreditCardTerms`; the card bill is debited from it. |
| Storniert / Storno    | Reversed / Reversal | An entry that has been reversed / the `Reversal` entry itself. |
| Warteschlange         | Outbox           | Entries created offline on this device that are not on the server yet. |
| Wartet                | Waiting          | State of an entry in the outbox; it has no `EntryNumber` yet. |
| Abgelehnt             | Rejected         | The server refused an entry from the outbox; it is shown with the reason. |
| Sync / Synchronisiert | Sync / Synced    | Push of the outbox and pull of the changes; "Synchronisiert" = nothing is waiting. |
| Stand <Uhrzeit>       | As of <time>     | Time of the last successful sync, shown while offline. |
| Unterart              | Subtype          | Short label for `AccountSubtype` in forms and lists. |

**How the old concepts map to the new model**

| Old model                | New model |
|--------------------------|-----------|
| Bank, Wallet, Savings    | `Asset` account (subtype `Bank`, `Cash`, `Savings`) |
| Credit card              | `Liability` account, subtype `CreditCard` + `CreditCardTerms` |
| Category "Groceries"     | `Expense` account |
| Category "Salary"        | `Income` account |
| Initial account balance  | `OpeningBalance` entry against `Equity:Opening Balances` |
| Standing order           | `RecurringEntry` with ≥ 2 lines (expenses **and** income) |
| "Transfer" (missing before) | Entry between two `Asset` accounts |

**Display sign:** the raw balance is the sum of the postings, with debits
positive. Asset and Expense accounts are shown as they are. Liability, Equity
and Income accounts are shown with the sign flipped, so a salary appears as
+2 500 € and an open credit card bill as 342.50 € owed.

---

## 4. Bounded contexts

| Context      | Responsibility | Core of the product? |
|--------------|----------------|----------------------|
| **Ledger**   | Accounts, journal entries, reversals, corrections, reconciliation, balances | **Yes (core domain)** |
| **Planning** | Recurring entries, credit card settlements, budgets, cash forecast | Supporting |
| **Reporting**| Read-only views: balances, entry lists, monthly report, budget status, forecast | Supporting (read side) |
| **Identity** | Users, books, members, devices, login | Generic |
| **Sync**     | Push and pull between devices, idempotency, per-book cursors | Generic |

**Rules between contexts**

- Planning books entries only through Ledger's application services. For
  example, the recurring job calls `BookEntry` with `source = recurring`.
- Reporting reads the database directly (CQRS-lite). It never changes data,
  and it may use SQL that is optimised for reading. Pure calculations, such as
  the cash forecast, live in the domain so they can be unit-tested.
- Every use case except login runs **inside one book**. The application layer
  checks that the calling user is a member with a suitable role.

---

## 5. Layers and the dependency rule

```
   api (HTTP, CLI)        ──►  application  ──►  domain
   infrastructure         ──►  application  ──►  domain
```

| Layer | Contains | May depend on | Must NOT depend on |
|-------|----------|---------------|--------------------|
| **domain** | Entities, value objects, aggregates, domain services, repository *interfaces*, domain errors | C++ standard library only | wxWidgets, libpqxx, HTTP, nlohmann/json |
| **application** | Use cases (commands and queries), ports (`UnitOfWork`, `Clock`, `IdGenerator`, `PasswordHasher`, …), DTOs | domain | wxWidgets, libpqxx, HTTP |
| **infrastructure** | PostgreSQL repositories, migrations, clock, UUID and token generation, Argon2, config, jobs | application, domain, libpqxx, libargon2, OpenSSL | HTTP layer |
| **api** | HTTP routes, JSON mapping, auth middleware, error mapping, CLI commands | application | domain internals (it only uses DTOs) |
| **composition root** | `main.cpp`: builds the objects and connects them | everything | – |

**Consequence:** `domain` and `application` together form `smartfi_core`. The
wx app links the same library and supplies its own infrastructure (SQLite
repositories, an HTTP client for sync).

> **Required refactor:** the current `models.hpp` and `db.cpp` use
> `wxDateTime`. The core must not depend on wxWidgets, so dates become
> `std::chrono::year_month_day` (C++20).

---

## 6. Domain model

### 6.1 Value objects (`domain/shared`)

Value objects are immutable, compared by their value, and checked when they are created.

| Value object | Representation | Invariants / behaviour |
|--------------|---------------|------------|
| `Money` | `int64_t cents` | Overflow-checked `+`, `-`, unary `-`. `parse("12.34")` and `format()` without `double`. |
| `Uuid` | 16 bytes | `parse`/`to_string`, created by an `IdGenerator` (UUIDv7, ordered by time) |
| `Date` | `std::chrono::year_month_day` | Must be valid. ISO `YYYY-MM-DD` parse and format, `add_days`, `add_months` |
| `DayOfMonth` | `uint8_t` 1–31 | `in(year, month)` → the real date; 31 in a 30-day month = the 30th |
| `AccountType` | `enum class` | Plus `display_sign(AccountType)` |
| `AccountSubtype` | `enum class` | `is_allowed_for(AccountType)`, `is_payment_account()` (cash, bank) |
| `AccountName` | `std::string` | Trimmed, 1–80 characters, not empty |

```cpp
// domain/shared/money.hpp (sketch)
class Money {
  public:
    static Money from_cents(std::int64_t cents);
    static Money parse(std::string_view text);      // "12.34", "-5", "0.5"
    std::int64_t cents() const noexcept;
    std::string format() const;                     // "12.34"
    Money operator+(Money other) const;             // throws MoneyOverflow
    Money operator-(Money other) const;
    Money operator-() const;
    bool is_zero() const noexcept;
    auto operator<=>(const Money&) const = default;
  private:
    explicit Money(std::int64_t cents);
    std::int64_t cents_;
};
```

### 6.2 Aggregates

**`Book`** (aggregate root, Identity)

- Fields: `id`, `name`, `kind`, `base_currency`, `locked_until`
- Behaviour: `rename(name)`, `lock_until(date)` (can only move forward),
  `is_locked(date) → bool`
- The counters `current_sync_seq` and `next_entry_number` are infrastructure
  concerns and are not part of the domain object.

**`Account`** (aggregate root, Ledger)

- Fields: `id`, `book_id`, `parent_id`, `number`, `name`, `type`, `subtype`,
  `credit_card_terms` (optional), `is_favorite`, `archived`, `version`
- Behaviour: `open(...)`, `rename(name)`, `move_under(parent)`, `change_card_terms(terms)`, `set_favorite(bool)`, `archive()`. A call that changes nothing (same name, archiving twice, …) leaves `version` as it is.
- Invariants:
  - `type` never changes, and `subtype` must fit `type`.
  - `credit_card_terms` is present **only** for subtype `CreditCard`.
  - An archived account receives no new postings. Accounts are never deleted.

**`CreditCardTerms`** (value object, Ledger)

- `statement_day: DayOfMonth`, `payment_day: DayOfMonth`,
  `settlement_account: Uuid` (must be an `Asset`), `limit: Money` (> 0)
- `statement_date_on_or_before(date)` returns the latest Stichtag.
- `statement_date_after(statement_date, months = 1)` returns the Stichtag one (or more) months later; the day is clamped in short months, so a Stichtag on the 31st stays on the 31st where the month has one.
- `payment_date_for(statement_date)` returns the first `payment_day` strictly
  after the statement date. This also works when the payment is in the
  following month, e.g. Stichtag on the 28th and Abbuchung on the 5th.

**`JournalEntry`** (aggregate root, Ledger), the heart of the system

- Fields: `id`, `book_id`, `number` (optional until the server stores it),
  `date`, `description`, `postings`, `source`, `reverses` (optional id),
  `corrects` (optional id), `recurring_ref` (optional: recurring id + date),
  `external_ref` (optional)
- Created only through the factory `JournalEntry::create(...)`, which checks:
  1. at least 2 postings;
  2. no posting has amount 0;
  3. **the postings add up to 0** (it balances).

  The **same account may appear more than once**, for example lines with
  different VAT rates.
- **Immutable** once created. No setters. `with_recurring_ref(ref)`, `with_external_ref(ref)` and `numbered(n)` return changed copies for the server jobs and the repository.
- `make_reversal(new_id, date)` returns an entry with negated postings (same line numbers and memos), the description `"Storno: <original description>"`, source `Manual` and `reverses = id`. A reversal cannot be reversed again (`CannotReverseReversal`). A second reversal of the same entry is `AlreadyReversed`; the application layer checks it, because it needs the other entries.
- `reconciled(line_no, date)` returns a copy with `reconciled_on` of one line set or cleared (`InvalidLineNumber` for an unknown line). This is the only change a stored entry allows.
- `make_correction(new_id, date, description, postings)` returns the
  replacement entry with `corrects = id`. The use case books it together with
  the reversal.

```cpp
// domain/ledger/journal_entry.hpp (sketch)
struct Posting { int line_no; Uuid account_id; Money amount; std::string memo;
                 std::optional<Date> reconciled_on; };

class JournalEntry {
  public:
    static JournalEntry create(Uuid id, Uuid book_id, Date date, std::string description,
                               std::vector<Posting> postings,
                               EntrySource source = EntrySource::Manual);
    JournalEntry make_reversal(Uuid new_id, Date date) const;
    JournalEntry make_correction(Uuid new_id, Date date, std::string description,
                                 std::vector<Posting> postings) const;
    // getters only …
};
```

**`RecurringEntry`** (aggregate root, Planning)

- Fields: `id`, `book_id`, `description`, `lines` (same rules as postings:
  ≥ 2, none 0, sum 0), `schedule` (`frequency`, `repeat_every`,
  `day_of_month`, `start_date`, `end_date`), `next_due`, `active`, `deleted`,
  `version`
- Behaviour: `change_terms(...)` (replaces all lines), `activate()`,
  `deactivate()`, `remove()` (tombstone), `due_dates_until(date)`,
  `mark_executed(date)` (moves `next_due` forward; with `Once` it deactivates)
- The amount is always **fixed**. Bills whose amount changes are booked manually.
- The lines use `Posting` and `check_postings` from the ledger, the same rules as journal entries.
- `change_terms` keeps the position: `next_due` becomes the first due date of the new schedule that is not before the old `next_due`, so no date is booked twice. Every real change (also `mark_executed`) increases `version`.

**`Budget`** (aggregate root, Planning)

- Fields: `id`, `book_id`, `account_id`, `period` (`Monthly`/`Yearly`),
  `amount` (> 0), `valid_from`, `valid_to`
- Invariant: the account must be of type `Expense`. The application layer
  checks this, because it involves another aggregate.
- Behaviour: `period_range(date)` (the month or year that contains the date), `is_valid_on(date)`, `change(amount, valid_from, valid_to)`, `remove()` (tombstone). An amount ≤ 0 or `valid_to < valid_from` throws `InvalidBudget`.

### 6.3 Domain services (pure functions, no I/O)

| Service | Purpose |
|---------|---------|
| `PostingPolicy` | Checks an entry before it is booked: every account exists, belongs to the same book and isn't archived, and the date is after the book's lock date. |
| `RecurrenceSchedule` | Works out the occurrence dates of a schedule between two dates (handles the "31st = last day" rule and `repeat_every`). |
| `CardStatement` | For a card and a date: the statement date, the payment date, and the **amount due** from the card's postings up to the statement date (`latest`). `owed_at_end_of(postings, date)` = minus the sum of the card postings up to and including the date; `amount_due` is that value at the Stichtag, but never below 0. |
| `CashForecast` | The "Verfügbar" calculation (§7.4). Takes balances, recurring entries, card data and future-dated entries as plain input data, and returns per-account and total results. |

### 6.4 Domain errors

All errors inherit from `DomainError : std::runtime_error`:

- `UnbalancedEntry`, `TooFewPostings`, `ZeroPosting`, `InvalidLineNumber`
- `UnknownAccount`, `AccountArchived`, `AccountFromOtherBook`, `SubtypeNotAllowedForType`, `UnknownAccountType`, `UnknownAccountSubtype`, `AccountCannotBeItsOwnParent`, `InvalidParentAccount`
- `InvalidCreditCardTerms`, `InvalidMoney`, `MoneyOverflow`, `InvalidUuid`, `InvalidDate`,
  `InvalidDayOfMonth`, `InvalidAccountName`
- `PeriodLocked`, `LockDateMovesBackward`, `AlreadyReversed`, `CannotReverseReversal`,
  `CorrectionRequiresReversal`, `BudgetRequiresExpenseAccount`
- `InvalidEmail`, `InvalidDisplayName`, `InvalidDeviceName`, `UnknownMemberRole`
- `InvalidRecurrence`, `InvalidBudget`, `InvalidForecastRange`

The application layer adds `NotFound`, `Conflict`, `Forbidden` and
`InvalidCredentials`. The HTTP layer turns these into status codes (§8.4).

### 6.5 Repository interfaces (in the domain layer)

Pure interfaces: only pure virtual functions, listed in `tools/test_exempt.txt`. The test of each entity holds a small fake that implements the interface, so every header is compiled.

| Interface | Functions |
|---|---|
| `BookRepository` | `find(id)`, `list_for_user(user_id)`, `list_all()` (for the server jobs), `add(book, owner_id)` (also the owner membership), `save(book)`, `role_of(book_id, user_id) → optional MemberRole` |
| `AccountRepository` | `find(book_id, id)`, `list(book_id)`, `add(account)`, `save(account, expected_version) → bool` (false if the stored version changed: optimistic locking) |
| `JournalEntryRepository` | `find(book_id, id)`, `is_reversed(book_id, id)`, `exists_external_ref(book_id, ref)`, `add(entry) → number` (append only, returns the Belegnummer), `save_reconciliation(entry)` (only `reconciled_on`, bumps the entry's `sync_seq`), `list_for_account(book_id, account_id)` (entries with a posting on the account, oldest first) |
| `UserRepository` | `find(id)`, `find_by_email(email)`, `add(user)` |
| `DeviceRepository` | `find(id)`, `find_by_token_hash(hash)`, `list_for_user(user_id)`, `add(device)`, `save(device)` |
| `RecurringEntryRepository` | `find(book_id, id)`, `list(book_id)` (not deleted), `add(entry)`, `save(entry, expected_version) → bool` (replaces all lines) |
| `BudgetRepository` | `find(book_id, id)`, `list(book_id)` (not deleted), `add(budget)`, `save(budget, expected_version) → bool` |

```cpp
// domain/ledger/journal_entry_repository.hpp
class JournalEntryRepository {
  public:
    virtual ~JournalEntryRepository() = default;
    virtual std::optional<JournalEntry> find(const Uuid& book_id, const Uuid& id) = 0;
    virtual bool is_reversed(const Uuid& book_id, const Uuid& id) = 0;
    virtual bool exists_external_ref(const Uuid& book_id, std::string_view external_ref) = 0;
    virtual std::int64_t add(const JournalEntry& entry) = 0;   // returns the Belegnummer
};
```

**Entities behind the identity repositories**

- `User`: `id`, `email` (trimmed and lower-cased, must contain `@` with text on both sides, no spaces), `display_name` (trimmed, not empty), `password_hash`. Errors `InvalidEmail`, `InvalidDisplayName`.
- `Device`: `id`, `user_id`, `name` (trimmed, not empty), `token_hash`, `revoke()`, `is_revoked()`. Error `InvalidDeviceName`.

### 6.6 Domain events

`AccountOpened`, `AccountArchived`, `JournalEntryBooked`,
`JournalEntryReversed`, `RecurringEntryExecuted`, `CardSettled`.
v1 doesn't need an event bus. Events are recorded on the aggregate and are
used for logging and, later, notifications ("Miete wurde gebucht").

---

## 7. Application layer

### 7.1 Ports (interfaces the application needs from the outside world)

| Port | Purpose | Server implementation | Test implementation |
|------|---------|-----------------------|---------------------|
| `UnitOfWork` | Begin, commit or roll back a transaction; gives access to repositories; stamps `sync_seq` | `PgUnitOfWork` (libpqxx `pqxx::work`) | `InMemoryUnitOfWork` |
| `JobWarningRepository` (via `UnitOfWork::warnings()`) | `add(warning)`, `list(book_id)` for the warnings of the server jobs | `PgJobWarningRepository` | part of `InMemoryUnitOfWork` |
| `Clock` | `today()` in the configured time zone (Europe/Vienna) | `SystemClock` | `FixedClock` |
| `IdGenerator` | `next()` → `Uuid` | `UuidV7Generator` | `SequentialIdGenerator` |
| `PasswordHasher` | `hash(password)`, `verify(password, hash)` | `Argon2idPasswordHasher` (libargon2) | `PlainTextPasswordHasher` |
| `TokenService` | `new_token()` → random 32 bytes (base64url), `hash(token)` → SHA-256 | `OpenSslTokenService` | `PredictableTokenService` |
| `ReportingQueries` | Read models, outside a `UnitOfWork`: `sums(book, from, to)` (raw sum per account), `list_entries(book, filter)` (page + total), `postings_of(book, accounts)` (postings with date, description and `external_ref`, also future-dated ones) | `PgReportingQueries` (SQL) | `InMemoryReportingQueries` |
| `SyncQueries` | `changes_since(book, cursor)`: every row of the book with `sync_seq > cursor` as a `ChangeSet`, outside a `UnitOfWork` | `PgSyncQueries` (one query per table, `WHERE book_id = ? AND sync_seq > ?`) | `InMemorySyncQueries` |

**Roles.** `MemberRole` is `viewer < editor < accountant < owner`; each role may do everything the roles before it may do. Every use case on a book starts with `require_role(uow, user, book_id, role)`, which throws `Forbidden` if the user is not a member or the role is too low. A book that does not exist is `Forbidden` too, so nobody learns which book ids exist.

**Errors of the application layer** (`application/errors.hpp`, all derived from `ApplicationError`): `NotFound` (404), `Conflict` (409, an old `version` or an id / name that is taken), `Forbidden` (403), `InvalidCredentials` (401, the same for a wrong email, password or token). Domain rule violations stay `DomainError`. `error_code(e)` (`application/error_codes`) turns every error into a stable snake_case code (`PeriodLocked` → `period_locked`, `Conflict` → `conflict`, other domain errors → `invalid`, anything else → `internal_error`); sync results and HTTP answers use these codes.

**Test doubles** (`application/testing/`):

- `InMemoryUnitOfWork` works on a copy of an `InMemoryDatabase`. `commit()` writes the copy back and stamps every row it wrote with one new `sync_seq` per book; without `commit()` the copy is thrown away. Belegnummern are counted per book in the copy, so a rollback leaves no gap.
- `FixedClock` (a set day), `SequentialIdGenerator` (`00000000-0000-7000-8000-000000000001`, …), `PlainTextPasswordHasher` (`hash("x") = "plain:x"`), `PredictableTokenService` (`token-1`, `token-2`, …; `hash(t) = "hash:" + t`).

### 7.2 Use cases

Each use case is one class with one `execute()` method, in one file with one test file.

**Identity**

| Use case | Effect |
|----------|--------|
| `CreateUser` | Only from the server CLI. Hashes the password with Argon2id. An email that is already used (in any upper / lower case) is a `Conflict`. |
| `Login` | Checks email and password, creates a `Device` and returns the token **once**. The server only stores the hash. A wrong password and an unknown email give the same `InvalidCredentials`. |
| `AuthenticateToken` | Runs before every request: finds the device by the hash of the token and returns user and device. An unknown or revoked token is `InvalidCredentials`. |
| `ListDevices`, `RevokeDevice` | Shows the user's own devices and revokes one of them; a device of another user is `Forbidden`, an unknown one `NotFound`. A revoked token is rejected at once. |
| `CreateBook` | Creates the book, the owner membership and the default chart of accounts in one commit (see below). |
| `ListBooks` | The books the user is a member of, with any role. |
| `RenameBook`, `SetLockDate` | `RenameBook` needs the `owner` role. `SetLockDate` needs `accountant` or `owner` and only moves forward. |

Default chart of accounts (`application/books/chart_template`):

| Template | Accounts |
|----------|----------|
| `personal` | Asset: Bank (`bank`), Wallet (`cash`). Equity: Opening Balances. Income: Salary, Other Income. Expense: Rent, Utilities, Groceries, Transport, Insurance, Leisure, Other Expenses. |
| `business` | Bank and Opening Balances only, until the business features come. |

`Equity:Opening Balances` is the `Equity` account named "Opening Balances"; opening balances are booked against it.

**Ledger**

| Use case | Input | Effect |
|----------|-------|--------|
| `OpenAccount` | optional client id, name, type, subtype, optional card terms, parent, number, opening balance + date (default today) | Creates the account. An opening balance other than 0 (entered as shown, e.g. a card that owes 200 € is +200) is booked against `Equity:Opening Balances` with `source = opening_balance` in the same commit; if that account was renamed or archived, a new one is opened. |
| `UpdateAccount` | id, version, name / parent / card terms / favorite | Optimistic lock on `version`: an old version is a `Conflict`. Only the given fields change; no change keeps the version. |
| `ArchiveAccount` | id | Archiving twice changes nothing. |

Account rules that need other accounts (`application/ledger/account_support`):

- The name is unique among the **active** accounts of the book, upper / lower case ignored (`Conflict`).
- The parent is an active account of the same book and type, and not the account itself or one of its children (`InvalidParentAccount`).
- The settlement account of a credit card is an active `Asset` of the same book (`InvalidCreditCardTerms`).
| `BookEntry` | id (client UUID), date, description, postings | Checks with `PostingPolicy` and stores the entry; the server assigns the Belegnummer. **Idempotent:** if the same id already exists with identical content (date, description, source, references and postings incl. memos), it returns the stored Belegnummer with `created = false`; with different content it raises `Conflict`. Needs the role `editor`; a failed entry uses no Belegnummer. |
| `ReverseEntry` | entry id, new id, date | Storno. A second reversal of the same entry is `AlreadyReversed`; the same reversal sent again returns it with `created = false`. |
| `CorrectEntry` | entry id, reversal id, correction id, date, description, postings | Reversal + replacement (`corrects_id`) in **one** transaction: if one of them is invalid, neither is stored. An entry that is reversed already is `AlreadyReversed`. |
| `ReconcilePosting` | entry id, line no, date or null | Sets `reconciled_on`, the only allowed change to a stored entry. Allowed in a locked period too, since no amount changes. The same date again changes nothing. |

**Planning**

| Use case | Effect |
|----------|--------|
| `CreateRecurringEntry`, `ChangeRecurringEntry`, `ActivateRecurringEntry`, `DeactivateRecurringEntry`, `RemoveRecurringEntry` | Manage the order (a change replaces all lines). Need the role `editor`. All accounts of the lines must be active accounts of the book (`UnknownAccount`, `AccountArchived`), also when an order is activated again. Every change except create needs the `version` the client has seen (old version → `Conflict`). A removed order is `NotFound` for every later call; its tombstone stays for sync. |
| `RunDueRecurringEntries` | Takes `Clock::today()` and the schedule, books one entry per due date (`source = recurring`) and calls `mark_executed`. If the server was down, it catches up on the missed dates. The unique key (`recurring_entry_id`, `recurring_date`) makes a second run harmless. **Server only.** |
| `RunDueCardSettlements` | For each credit card whose payment date has been reached: amount due = what was owed at the end of the Stichtag. If it's > 0, it books card `+amount`, settlement account `−amount` (`source = card_settlement`, `external_ref = card-settlement:{card}:{statement_date}`). Idempotent through `external_ref`. **Server only.** The entry is dated on the payment day, described as `<card> statement <Stichtag>`. Missed payment days are caught up, at most one year back, oldest first, so each later bill already counts the earlier settlement. A settlement that cannot be booked becomes a `JobWarning` (`card_settlement_skipped`) once. |
| `SetBudget`, `RemoveBudget` | Need the role `editor`. `SetBudget` creates the budget for a new client id and changes it for a known one (then with `version`; account and period cannot change). The account must be an active `Expense` account of the book (`BudgetRequiresExpenseAccount`). Overlapping validity of two budgets with the same account and period is a `Conflict`. `RemoveBudget` sets the tombstone. |

If an automatic booking cannot be booked, e.g. because it falls into a locked period (the server was down for a long time) or an account was archived, it is not booked. Instead the job stores a `JobWarning` (`id`, `book_id`, `code` such as `recurring_entry_skipped`, `subject_id` of the order or card, the `date` that was skipped, `message`) in the table `job_warnings`. It gets a `sync_seq` like every other row, so `PullChanges` reports it to the clients. The order still moves on to its next date, so the other dates are booked and the warning is not repeated.

`RunDueRecurringEntries` handles each order in its own transaction. If the order was changed meanwhile (version), it is left for the next run.

**Reporting (queries)**

| Query | Returns |
|-------|---------|
| `GetAccountBalances(as_of)` | Every account (archived ones included) with its balance up to `as_of` (default today), shown with the display sign: a salary and a card debt ("owed") are positive. Role `viewer`. |
| `ListEntries(filter)` | Entries filtered by date range, account and text (description or memo, case ignored), newest first (date, then Belegnummer). `limit` 1–200 (default 50), `offset`, and the `total` without paging. Role `viewer`. |
| `MonthlyReport(year, month)` | Income and expense per account (with the display sign, sorted by name), their totals, net result = income − expense, and the change per asset account. Role `viewer`. |
| `BudgetStatus(year, month)` | For each budget whose validity overlaps the month: limit, amount spent in its month (or year for a yearly budget) on the account **and all accounts below it**, remaining, and the percentage in integer math (`spent × 100 / limit`, rounded toward 0, can be above 100). Highest limit first. Role `viewer`. |
| `GetCashForecast(until)` | The "Verfügbar" values (§7.4). `until` defaults to today + 30 days, must be after today and at most 366 days ahead (`InvalidForecastRange`). Collects the active cash, bank and savings accounts, the credit cards, their postings, the recurring entries, and the Stichtage already settled (from `external_ref`). Role `viewer`. |

**Sync**

| Use case | Effect |
|----------|--------|
| `PushChanges` | A batch from a client (new entries, reversals, corrections, account, recurring and budget changes, reconciliations). Needs the role `editor` for the whole batch; every item belongs to the book of the batch. **Each item is applied on its own** (its own transaction, i.e. the savepoint per item) through the matching use case, in order. The result lists every item as `created` (applied now), `duplicate` (applied before, nothing changed) or `rejected` with an `error_code` (e.g. `period_locked`). New rows with a client id that exists with the same content are `duplicate`, so the same batch sent twice changes nothing; a versioned change sent again has an old version and is a `conflict`. |
| `PullChanges(book, cursor)` | Everything in the book with `sync_seq > cursor`: the book itself (renamed or locked), members, accounts, entries with their postings, recurring entries with their lines, budgets, tombstones (removed recurring entries and budgets with `deleted_at`), the warnings of the server jobs (e.g. skipped automatic bookings), and the new cursor (the book's highest `sync_seq`). Cursor 0 returns the whole book. Rows of other books never appear. Role `viewer`. |

### 7.3 Example use case

```cpp
// application/ledger/book_entry.cpp (sketch)
BookEntryResult BookEntry::execute(const UserContext& user, const BookEntryCommand& cmd) {
    auto tx = uow_factory_.begin(cmd.book_id);          // UPDATE books … current_sync_seq + 1
    require_role(*tx, user, cmd.book_id, Role::Editor);

    if (auto existing = tx->entries().find(cmd.book_id, cmd.id)) {
        if (same_content(*existing, cmd)) return {cmd.id, existing->number(), /*created=*/false};
        throw Conflict("entry id already used with different content");
    }

    auto book  = tx->books().get(cmd.book_id);
    auto entry = JournalEntry::create(cmd.id, cmd.book_id, cmd.date, cmd.description,
                                      to_postings(cmd.postings));
    PostingPolicy::check(entry, book, tx->accounts());   // same book, not archived, not locked
    tx->entries().add(entry);                            // assigns the gapless Belegnummer
    tx->commit();
    return {cmd.id, entry.number(), /*created=*/true};
}
```

### 7.4 Cash forecast ("Verfügbar")

**Question it answers:** *"How much money do I really have once everything that
is still to come has been debited?"*

**Example**

Today is 22.12. The Visa Stichtag (20.12.) has passed, so its bill is known exactly.

```
  Bank today                                  1,000.00 €
− Electricity (recurring, in 4 days)            −80.00 €
− Rent (recurring, in 4 days)                  −800.00 €
− Visa bill (Stichtag 20th, Abbuchung 28th)    −342.50 €
= Available until 28.12.                       −222.50 €   ⚠ negative
```

**Rules (decided)**

| Rule | Decision |
|------|----------|
| Time range | **Chosen by the user** with `until` (default today + 30 days, max. 366 days) |
| What is subtracted | **Only outflows.** Expected income (e.g. salary) is not counted. |
| Shown for | **Each account** with subtype `cash` or `bank` (also `savings`), plus a **total** over the payment accounts (`cash` + `bank`) |
| Real balance | Not changed. "Available" is shown **next to** the balance. |
| Credit card debt | Only settlements whose **payment date lies in the range** are subtracted. In addition, every client **always shows the total open card debt** (`total_card_debt`) next to "Available", including amounts that are debited after the range. |

**Calculation for one account A**, for the range `(today, until]`:

1. `balance` = the sum of A's postings with `entry_date ≤ today`.
2. **Recurring outflows:** for each active recurring entry, every occurrence
   date in the range whose line on A is negative. Planned one-time payments
   (`frequency = once`) are included here as well.
3. **Future-dated entries:** entries already booked with a date in the range,
   where the posting on A is negative.
4. **Credit card settlements:** every credit card with
   `settlement_account = A` and a payment date in the range:
   - Stichtag already passed (`≤ today`): the amount comes exactly from the
     ledger (owed at the end of the Stichtag), unless a settlement for it has
     already been booked.
   - Stichtag still in the future: an **estimate** of what will be owed at the
     end of that Stichtag. The calculation simulates the card account day by
     day: owed today, plus recurring outflows charged to the card and
     future-dated card entries up to the Stichtag, **minus the settlements of
     earlier statements that are paid in between**. Without that last step, a
     range that covers two payment dates would subtract the first bill twice.
     It is marked `estimated: true`.
   - Purchases dated after the last Stichtag in the range belong to a payment
     outside the range. They are **not** subtracted from A, but they do show up
     in the card's `owed` value.

   Example (today 08.12., until 15.02., Stichtag 20th, Abbuchung 28th, card owed
   59.99, Netflix 13.99 on the card every 15th): 28.12. → 73.98 (59.99 + 13.99),
   28.01. → 13.99 (only the Netflix charge from 15.01.; the 73.98 were already
   paid on 28.12.).
5. `available = balance − Σ(items from 2–4)`. If the result is below 0, a
   `warning: "negative"` is added.

Credit card accounts are also returned with `owed`, `remaining_limit` and `next_payment {date, amount, estimated}`. `total_card_debt` is the sum of `owed` over all cards.

- `owed` = minus the sum of all **booked** card postings up to `until`, so purchases booked with a future date are included even when they are paid after the range.
- `remaining_limit` = limit − `owed`.
- `next_payment` = the first settlement after today with an amount above 0, even if it is after `until`.
- Which statements are settled already comes in as `ForecastCard::settled_statements` (the Stichtage of booked entries with `external_ref = card-settlement:{card}:{date}`).
- Recurring entries with a line on the card (e.g. Netflix) count in the estimate with all their card lines.

**UI requirement (wx app and PWA):** wherever "Available" is shown, a field
**"Card debt" (Kartenschuld)** with `total_card_debt` must always be visible
next to it, even if no card payment falls into the selected range. Example:

```
Available until 15.01.     1,234.56 €
Card debt (open)             842.50 €   ← always visible
```

**Response (sketch)**

```json
{
  "until": "2026-12-28",
  "accounts": [
    {
      "account_id": "…", "name": "Bank", "balance": "1000.00",
      "upcoming": [
        { "date": "2026-12-26", "kind": "recurring",       "description": "Electricity", "amount": "-80.00" },
        { "date": "2026-12-26", "kind": "recurring",       "description": "Rent",        "amount": "-800.00" },
        { "date": "2026-12-28", "kind": "card_settlement", "description": "Visa",        "amount": "-342.50", "estimated": false }
      ],
      "available": "-222.50",
      "warning": "negative"
    }
  ],
  "total_available": "-222.50",
  "total_card_debt": "342.50",
  "credit_cards": [
    { "account_id": "…", "name": "Visa", "owed": "342.50", "remaining_limit": "2657.50",
      "next_payment": { "date": "2026-12-28", "amount": "342.50", "estimated": false } }
  ]
}
```

**Domain types** (`domain/planning/cash_forecast.hpp`): `ForecastInput` (`today`, `until`, accounts, postings, recurring entries) goes into `CashForecast::calculate`, which returns `ForecastResult` (`until`, one `AccountForecast` per cash/bank/savings account, `total_available`). Upcoming amounts are negative, as in the JSON above, so `available = balance + Σ upcoming`. The flag `negative` becomes `"warning": "negative"` in the response. A recurring entry counts from `max(next_due, today + 1)`, so dates the server has already booked are not counted twice. `until` before today or more than 366 days ahead throws `InvalidForecastRange`.

The calculation itself is the pure domain service `CashForecast`. That means
it is tested with simple input data and no database. The query
`GetCashForecast` only collects that input through `ReportingQueries`.

---

## 8. API layer (HTTP and CLI)

**Library:** [cpp-httplib](https://github.com/yhirose/cpp-httplib), a single
header, fetched with CMake `FetchContent`. JSON is handled with
`nlohmann/json`, which the project already has.

### 8.1 Authentication

| Method | Path | Use case |
|--------|------|----------|
| `POST` | `/api/v1/auth/login` | `Login`: `{ "email", "password", "device_name" }` → `{ "token", "device_id", "user" }` (the token is shown only once) |
| `POST` | `/api/v1/auth/logout` | Revokes the current device |
| `GET`  | `/api/v1/auth/devices` | `ListDevices` |
| `DELETE` | `/api/v1/auth/devices/{id}` | `RevokeDevice` |

- Every other route needs `Authorization: Bearer <token>`. The server hashes
  the token (SHA-256) and looks up a device that isn't revoked.
- Failed logins are slowed down (in-memory back-off per email and IP).
- **CLI** (on the server): `smartfi_server create-user --email … --name …`
  (asks for the password), `smartfi_server migrate`, `smartfi_server serve`.

### 8.2 Endpoints (v1)

All routes start with `/api/v1`. Book-specific routes start with `/books/{bookId}`.

| Method | Path | Use case |
|--------|------|----------|
| `GET`/`POST` | `/books` | List books / `CreateBook` |
| `PATCH` | `/books/{b}` | `RenameBook`, `SetLockDate` |
| `GET`  | `/books/{b}/accounts` | `GetAccountBalances` |
| `POST` | `/books/{b}/accounts` | `OpenAccount` |
| `PATCH`| `/books/{b}/accounts/{id}` | `UpdateAccount` (needs `version`) |
| `POST` | `/books/{b}/accounts/{id}/archive` | `ArchiveAccount` |
| `GET`  | `/books/{b}/entries?from=&to=&account=&q=&limit=&offset=` | `ListEntries` |
| `PUT`  | `/books/{b}/entries/{id}` | `BookEntry` (PUT because the client picks the id, so repeating it is safe) |
| `POST` | `/books/{b}/entries/{id}/reverse` | `ReverseEntry` |
| `POST` | `/books/{b}/entries/{id}/correct` | `CorrectEntry` |
| `PUT`  | `/books/{b}/entries/{id}/postings/{line}/reconciled-on` | `ReconcilePosting` |
| `GET`/`PUT`/`DELETE` | `/books/{b}/recurring-entries[/{id}]` | Planning use cases |
| `GET`/`PUT`/`DELETE` | `/books/{b}/budgets[/{id}]` | Planning use cases |
| `GET`  | `/books/{b}/reports/monthly?year=&month=` | `MonthlyReport` |
| `GET`  | `/books/{b}/reports/budgets?year=&month=` | `BudgetStatus` |
| `GET`  | `/books/{b}/reports/forecast?until=YYYY-MM-DD` | `GetCashForecast` |
| `POST` | `/books/{b}/sync/push` | `PushChanges` |
| `GET`  | `/books/{b}/sync/pull?since=<cursor>` | `PullChanges` |
| `GET`  | `/health` | No auth. Returns status and database connectivity. |

### 8.3 Examples

**Booking groceries paid in cash**

```http
PUT /api/v1/books/{b}/entries/0193b2c4-7e1a-7c3e-9a51-2f6d8e0b4a11
Authorization: Bearer …
Content-Type: application/json

{
  "date": "2026-12-08",
  "description": "Billa",
  "postings": [
    { "line_no": 1, "account_id": "<Expense:Groceries>", "amount": "23.40" },
    { "line_no": 2, "account_id": "<Asset:Wallet>",      "amount": "-23.40" }
  ]
}
```

Response `201`: `{ "id": "0193b2c4-…", "number": 812 }`

Amounts travel as **decimal strings** ("23.40"), never as JSON numbers, so
there is no floating-point rounding on any client. Clients can still show a
simple "from account → to account, amount" form and turn it into the two postings.

**Sync push with one rejected item**

```json
{
  "results": [
    { "kind": "entry", "id": "0193…a1", "status": "created",   "number": 813 },
    { "kind": "entry", "id": "0193…a2", "status": "duplicate", "number": 790 },
    { "kind": "entry", "id": "0193…a3", "status": "rejected",
      "error": { "code": "period_locked", "message": "2026-02-28 is on or before the lock date 2026-02-28" } }
  ],
  "cursor": 1234
}
```

The client keeps rejected items in a list that the user has to resolve, for
example by booking them again with a new date.

### 8.4 Error mapping

| Error | HTTP | Body |
|-------|------|------|
| `DomainError` (any) | `422 Unprocessable Entity` | `{ "error": "unbalanced_entry", "message": "…" }` |
| `NotFound` | `404` | same shape |
| `Conflict` / optimistic lock failure | `409` | same shape |
| Invalid JSON or missing field | `400` | same shape |
| Missing, wrong or revoked token; `InvalidCredentials` | `401` | – |
| `Forbidden` (not a member, role too low) | `403` | same shape |
| Too many login attempts | `429` | – |
| Anything else | `500` | Error id only. The details go to the log. |

---

## 9. Infrastructure

### 9.1 Database

The schema, constraints and the contents of migration `0001_init.sql` are
defined in [`database-schema.md`](database-schema.md) and [`erd.dbml`](erd.dbml).

**Write pattern for every transaction that changes a book:**

```sql
BEGIN;
UPDATE books
   SET current_sync_seq  = current_sync_seq + 1,
       next_entry_number = next_entry_number + :new_entries
 WHERE id = :book_id
RETURNING current_sync_seq, next_entry_number - :new_entries AS first_number;
-- … inserts/updates stamped with that sync_seq, entries numbered from first_number …
COMMIT;   -- the books row stays locked until here → gapless numbers, no sync gaps
```

**Append-only:** the runtime role `smartfi_app` has `INSERT` and `SELECT` on
`journal_entries` and `postings`, but `UPDATE` only on
`postings.reconciled_on` and `journal_entries.sync_seq`, and no `DELETE`.
A guard trigger also rejects changes to any other column. Migrations run as
`smartfi_owner`.

### 9.2 Components

| Component | Notes |
|-----------|-------|
| `PgConnectionFactory` | Reads `SMARTFI_DB_URL`. One connection per request is fine for a single user. |
| `PgUnitOfWork` | Wraps `pqxx::work`, runs the book `UPDATE … RETURNING` and stamps `sync_seq`. Rolls back in its destructor if `commit()` was never called. Offers savepoints for `PushChanges`. |
| `PgBookRepository`, `PgAccountRepository`, `PgJournalEntryRepository`, `PgRecurringEntryRepository`, `PgBudgetRepository`, `PgUserRepository`, `PgDeviceRepository` | Convert between table rows and aggregates. Use prepared statements only. |
| `PgReportingQueries` | Read-side SQL, e.g. balances: `SELECT account_id, SUM(amount_cents) … GROUP BY account_id`, plus the input data for the forecast. |
| `MigrationRunner` | Runs `db/migrations/NNNN_*.sql` in order and records them in `schema_migrations`. Started with `smartfi_server migrate` or at startup. |
| `DailyJobs` | At startup and every day at 00:05 (Europe/Vienna): `RunDueRecurringEntries`, then `RunDueCardSettlements`, for every book. |
| `Argon2idPasswordHasher` | libargon2, with parameters from the config (default m = 64 MiB, t = 3, p = 1) |
| `OpenSslTokenService` | `RAND_bytes` for tokens, SHA-256 for `token_hash` |
| `SystemClock`, `UuidV7Generator` | – |
| `Config` | Environment variables: `SMARTFI_DB_URL`, `SMARTFI_LISTEN` (default `127.0.0.1:8080`), `SMARTFI_TIMEZONE` (default `Europe/Vienna`), `SMARTFI_LOG_LEVEL` |

### 9.3 Sync protocol

1. Clients create **UUIDv7 ids** themselves, so no id collisions are possible.
2. **Push:** the client sends its outbox in batches to `/books/{b}/sync/push`.
   Each item is applied with the same rules as the matching use case, in its
   own savepoint. An entry whose id the server already has is reported as
   `duplicate`, so sending the same batch again is safe. Rejected items come
   back with a reason.
3. **Pull:** per book, the client stores the last `cursor` (the highest
   `sync_seq` it has seen) and asks for everything newer. Thanks to the
   per-book counter, no change can be skipped (see `database-schema.md`).
4. **Conflicts:**
   - Entries can't conflict because they never change.
   - Accounts, recurring entries and budgets use `version`. On `409` the client
     pulls, shows the server state and lets the user retry.
   - Deletions arrive as tombstones (`deleted_at`).
5. **Automatic bookings** (recurring entries, card settlements) are created
   only by the server. Clients receive them through pull.
6. **Offline storage per client:**
   - Laptop (wx): a full copy in SQLite, using the same `smartfi_core`, so
     reports and the forecast also work offline.
   - Phone (PWA): an outbox for new entries plus the last balances and the last
     forecast as a cache in IndexedDB.

---

## 10. Testing

### 10.1 Rules

1. **Every function has unit tests.**
2. The tests for `name.cpp` / `name.hpp` live in **`name_test.cpp` in the same
   directory**:
   ```
   src/core/domain/shared/money.hpp
   src/core/domain/shared/money.cpp
   src/core/domain/shared/money_test.cpp
   ```
   A header-only file (e.g. `account_type.hpp`) still gets `account_type_test.cpp`.
3. Framework: **Catch2 v3** (already in the project). One `TEST_CASE` per
   behaviour, named `"<Class>: <behaviour>"`, tagged with the layer:
   `[domain]`, `[application]`, `[infrastructure]`, `[http]`.
4. **Domain tests** use plain values only, with no mocks and no I/O.
   The cash forecast, card statements and recurrence schedules get
   table-driven tests covering month ends, leap years and Stichtag/Abbuchung
   spanning two months.
5. **Application tests** use the in-memory implementations of the ports
   (`InMemoryUnitOfWork`, `FixedClock`, `SequentialIdGenerator`, …). These live
   in `src/core/application/testing/`.
6. **Infrastructure tests** (PostgreSQL repositories) are also named
   `*_test.cpp`, but they are tagged `[integration]` and need
   `SMARTFI_TEST_DB_URL`. Each test runs in a transaction that is rolled back
   at the end. If the variable isn't set, the tests are skipped.
7. **HTTP tests** start the router in-process with fake use cases and send
   requests with the cpp-httplib client.
8. Exceptions to rule 1:
   - `main.cpp` (composition root);
   - the `application/testing/` helpers;
   - **pure interfaces** (headers with only pure virtual functions, such as
     `account_repository.hpp` or `clock.hpp`). These are listed one path per
     line in `tools/test_exempt.txt`, so every exception is a visible,
     reviewed decision.

### 10.2 Example

```cpp
// src/core/domain/ledger/journal_entry_test.cpp
#include "domain/ledger/journal_entry.hpp"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("JournalEntry: rejects entries that do not balance", "[domain]") {
    const auto book = test_uuid(0), groceries = test_uuid(1), wallet = test_uuid(2);
    REQUIRE_THROWS_AS(
        JournalEntry::create(test_uuid(10), book, Date::parse("2026-12-08"), "Billa",
                             {{1, groceries, Money::parse("23.40"), ""},
                              {2, wallet,    Money::parse("-23.00"), ""}}),
        UnbalancedEntry);
}

TEST_CASE("JournalEntry: the same account may appear twice", "[domain]") {
    const auto book = test_uuid(0), groceries = test_uuid(1), bank = test_uuid(2);
    REQUIRE_NOTHROW(
        JournalEntry::create(test_uuid(11), book, Date::parse("2026-12-08"), "Billa",
                             {{1, groceries, Money::parse("10.00"), "10 % VAT items"},
                              {2, groceries, Money::parse("5.00"),  "20 % VAT items"},
                              {3, bank,      Money::parse("-15.00"), ""}}));
}
```

### 10.3 Making sure no test file is missing

`tools/check_tests.sh` runs locally and in CI. It fails if any source file has no matching test file:

- It looks at every `.cpp` and `.hpp` below `src/core` and `src/server` (folders that don't exist yet are skipped).
- `main.cpp`, `*_test.cpp` and everything below a `testing/` folder are left out.
- For `name.cpp` or `name.hpp` it expects `name_test.cpp` in the same folder, otherwise it prints `missing test: <path>`.
- Paths listed in `tools/test_exempt.txt` (one per line, relative to the repository root, `#` starts a comment) are skipped.
- Exit code 0 when nothing is missing, 1 otherwise. It can be run from any folder inside the repository.

---

## 11. Directory layout

```
smartfi/
├── CMakeLists.txt
├── db/
│   └── migrations/
│       └── 0001_init.sql
├── docs/
├── tools/
│   ├── check_tests.sh
│   └── test_exempt.txt
└── src/
    ├── core/                                 ← library smartfi_core (no wx, no pqxx, no http)
    │   ├── domain/
    │   │   ├── shared/      money, uuid, date, day_of_month, account_name,
    │   │   │                domain_error (+ *_test.cpp)
    │   │   ├── identity/    book, user, device, member_role,
    │   │   │                book_repository, user_repository, device_repository (+ *_test.cpp)
    │   │   ├── ledger/      account, account_type, account_subtype, credit_card_terms,
    │   │   │                posting, journal_entry, posting_policy,
    │   │   │                account_repository, journal_entry_repository (+ *_test.cpp)
    │   │   └── planning/    recurring_entry, recurrence_schedule, card_statement,
    │   │                    cash_forecast, budget,
    │   │                    recurring_entry_repository, budget_repository (+ *_test.cpp)
    │   └── application/
    │       ├── errors, error_codes, authorization (+ *_test.cpp)
    │       ├── ports/       unit_of_work, clock, id_generator, password_hasher,
    │       │                token_service, reporting_queries, sync_queries,
    │       │                job_warnings
    │       ├── identity/    create_user, login, authenticate_token,
    │       │                list_devices, revoke_device (+ *_test.cpp)
    │       ├── books/       create_book, list_books, rename_book, set_lock_date,
    │       │                chart_template, book_lookup (+ *_test.cpp)
    │       ├── ledger/      open_account, update_account, archive_account, book_entry,
    │       │                reverse_entry, correct_entry, reconcile_posting,
    │       │                account_support, entry_lookup (+ *_test.cpp)
    │       ├── planning/    create_recurring_entry, change_recurring_entry, …,
    │       │                run_due_recurring_entries, run_due_card_settlements,
    │       │                set_budget, remove_budget (+ *_test.cpp)
    │       ├── reporting/   get_account_balances, list_entries, monthly_report,
    │       │                budget_status, get_cash_forecast (+ *_test.cpp)
    │       ├── sync/        push_changes, pull_changes (+ *_test.cpp)
    │       └── testing/     in_memory_unit_of_work, in_memory_reporting_queries,
    │                        in_memory_sync_queries, fixed_clock, sequential_id_generator,
    │                        plain_text_password_hasher, predictable_token_service,
    │                        test_context, test_book, test_entries,
    │                        test_recurring_entries (fixtures for the tests)
    ├── server/                               ← executable smartfi_server
    │   ├── infrastructure/
    │   │   ├── postgres/    pg_unit_of_work, pg_*_repository, pg_reporting_queries,
    │   │   │                pg_sync_queries,
    │   │   │                migration_runner (+ *_test.cpp)
    │   │   ├── security/    argon2id_password_hasher, openssl_token_service (+ *_test.cpp)
    │   │   └── system/      system_clock, uuid_v7_generator, config, daily_jobs (+ *_test.cpp)
    │   ├── api/
    │   │   ├── http/        router, auth_middleware, error_mapper, json_mapping,
    │   │   │                auth_routes, book_routes, account_routes, entry_routes,
    │   │   │                planning_routes, report_routes, sync_routes (+ *_test.cpp)
    │   │   └── cli/         cli (create-user, migrate, serve) (+ *_test.cpp)
    │   └── main.cpp
    └── desktop/                              ← the existing wx app (moves here once it uses smartfi_core)
```

File names are `snake_case`, one class per file, and the file is named after the class.

---

## 12. Build (CMake sketch)

```cmake
cmake_minimum_required(VERSION 3.24)
project(smartfi VERSION 2.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)
FetchContent_Declare(Catch2  GIT_REPOSITORY https://github.com/catchorg/Catch2.git GIT_TAG v3.11.0)
FetchContent_Declare(httplib GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git GIT_TAG <current release>)
FetchContent_MakeAvailable(Catch2 httplib)
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(CTest)
include(Catch)

find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX   REQUIRED IMPORTED_TARGET libpqxx)
pkg_check_modules(ARGON2 REQUIRED IMPORTED_TARGET libargon2)
find_package(OpenSSL REQUIRED)

# helper: split a folder into sources and tests
function(smartfi_collect dir out_srcs out_tests)
    file(GLOB_RECURSE all CONFIGURE_DEPENDS ${dir}/*.cpp)
    set(tests ${all})
    list(FILTER all   EXCLUDE REGEX "(_test\\.cpp|/main\\.cpp)$")
    list(FILTER tests INCLUDE REGEX "_test\\.cpp$")
    set(${out_srcs} ${all} PARENT_SCOPE)
    set(${out_tests} ${tests} PARENT_SCOPE)
endfunction()

# core
smartfi_collect(src/core CORE_SRCS CORE_TESTS)
add_library(smartfi_core STATIC ${CORE_SRCS})
target_include_directories(smartfi_core PUBLIC src/core)
target_compile_options(smartfi_core PRIVATE -Wall -Wextra -Wconversion -Werror)

add_executable(smartfi_core_tests ${CORE_TESTS})
target_link_libraries(smartfi_core_tests PRIVATE smartfi_core Catch2::Catch2WithMain)
catch_discover_tests(smartfi_core_tests)

# server
smartfi_collect(src/server SERVER_SRCS SERVER_TESTS)
add_library(smartfi_server_lib STATIC ${SERVER_SRCS})
target_include_directories(smartfi_server_lib PUBLIC src/server)
target_link_libraries(smartfi_server_lib PUBLIC smartfi_core PkgConfig::PQXX PkgConfig::ARGON2
                                                OpenSSL::Crypto httplib::httplib)

add_executable(smartfi_server src/server/main.cpp)
target_link_libraries(smartfi_server PRIVATE smartfi_server_lib)

add_executable(smartfi_server_tests ${SERVER_TESTS})
target_link_libraries(smartfi_server_tests PRIVATE smartfi_server_lib Catch2::Catch2WithMain)
catch_discover_tests(smartfi_server_tests)
```

The existing wx target stays as it is until the desktop app is switched to the
new model; from then on it links `smartfi_core`.
Set the cpp-httplib tag to its current release when the build is set up.

Debian packages:
`sudo apt install build-essential cmake pkg-config libpqxx-dev libargon2-dev libssl-dev postgresql-client`.

---

## 13. Deployment on Proxmox

- **Container:** an LXC container (Debian 13) with Docker, or two LXC
  containers (server + PostgreSQL).
- **Docker:** a multi-stage `Dockerfile` (stage 1: build with `debian:trixie`
  plus the dev packages; stage 2: `debian:trixie-slim` with the binary, the
  runtime libraries and `db/migrations`) and a `docker-compose.yml` with
  `postgres:17` and `smartfi_server`. Set `TZ`/`SMARTFI_TIMEZONE` to
  `Europe/Vienna` so the daily jobs run at local midnight.
- **Network:** the server listens on `127.0.0.1:8080`, and
  `tailscale serve --https=443 http://127.0.0.1:8080` exposes it inside your
  tailnet. **No port forwarding on the router.**
- **Backups:** a nightly `pg_dump` into a folder that Proxmox Backup (or
  `rsync`) copies to another disk or machine. Practise restoring once.
- **Database roles:** `smartfi_owner` runs the migrations, and `smartfi_app`
  is used at runtime with the restricted rights from §9.1.
- **First start:** `smartfi_server migrate`, then `smartfi_server create-user`,
  then log in from the laptop and create the first book.

---

## 14. Migrating the existing data

A one-time importer turns `mockdb.json` into the new model. It is built as a
use case (`ImportLegacyJson`), so it gets tests like everything else.

| Old | New |
|-----|-----|
| everything | One book "Private" (`personal`) owned by the importing user |
| `categories[type=Expense]` | `Expense` accounts |
| `categories[type=Income]` | `Income` accounts |
| `accounts` | `Asset` accounts (subtype `cash` for Wallet, `bank` for Bank, `savings` for funds) + `OpeningBalance` entries if needed |
| `credit_cards` | `Liability` account, subtype `credit_card`: `payment_day` = old `billing_day`, `settlement_account` = old `accountId`; the importer asks for the `statement_day` |
| `transactions[type=Expense]` | Entry: debit the expense account, credit `from_account` |
| `transactions[type=Income]` | Entry: debit `to_account`, credit the income account |
| `standing_orders` | `RecurringEntry` (monthly, 2 lines: expense account `+amount`, account `−amount`) |
| `budgets` | `Budget` (monthly) on the matching expense account |

Imported entries get `source = import` and Belegnummern in date order. The
importer reports problems it can't fix automatically. For example, the
negative Wallet balance of −5 437.49 € comes from transfers that were never
recorded, and someone has to book those by hand.

---

## 15. Decision log

Decided on 2026-12-08.

| # | Topic | Decision |
|---|-------|----------|
| D1 | Recurring entries | Booked **automatically by the server** with a **fixed amount** (Austrian Teilbeträge). Bills with a varying amount are entered manually. |
| D2 | Credit card | **Stichtag + Abbuchungstag**: `statement_day`, `payment_day`, `settlement_account_id` on the card account. The server books the settlement automatically. |
| D3 | Forecast range | **Chosen by the user** (`until`, default 30 days) |
| D4 | Forecast content | **Only outflows**, no expected income |
| D5 | Forecast scope | **Per account + total** of the payment accounts |
| D6 | One-time planned payments | Recurring entry with `frequency = once` (no extra table) |
| D7 | v1 scope | **Core tables**; tax, contacts and tags follow as their own migrations; referencing columns are already there |
| D8 | Receipts | **Not in v1**, moved to `planned-features.md`; storage location decided later |
| D9 | Append-only exceptions | **Column-level GRANTs + guard trigger** (`reconciled_on`, `sync_seq`) |
| D10 | Belegnummer | **Gapless per book** via `books.next_entry_number` |
| D11 | Corrections | `journal_entries.corrects_id` → original |
| D12 | Offline entry in a locked period | **Reject that one item and report it**; everything else is accepted |
| D13 | Tags | **Editable after booking** (metadata with its own `sync_seq` + tombstone) |
| D14 | Offline storage | **Laptop full copy (SQLite), phone outbox + cache** |
| D15 | Database access | **libpqxx with hand-written SQL** in repositories (no ORM) |
| D16 | Language standard | **C++20 + exceptions** (`DomainError`) |
| D17 | Device login | **Email + password → device token** (Argon2id; users created via CLI) |
| D18 | Source of truth | **`erd.dbml` + `database-schema.md`** for the data model |
| D19 | Documentation language | **English** (code is English as well) |
| D20 | Changing tax rates | **`valid_from` / `valid_to` on `tax_codes`** |
| D21 | Card debt in the forecast | **Combination:** only card settlements whose payment date lies in the range are subtracted; the **total open card debt is always shown** next to "Available" in every client |
| D22 | UI design workflow | **Mockups in the repo, Figma only for review.** The designs are HTML/CSS mockups in `design/`; they are pushed into the Figma file "SmartFi" with `generate_figma_design`, approved there, and the apps are built from the mockups and the approved screenshots. Figma is never read (the Starter plan allows only about 20 reads a month and no editing through the MCP server). See `design/README.md`. |
| D23 | UI style | **Variant B, "libadwaita style"** (chosen on 2026-12-11 from two variants in `design/explorations/2026-12-style/`): Inter, cards with soft shadows instead of borders, rounded corners, generous spacing, large amounts. The native wx dialogs keep the system theme. |
| D24 | UI language | **German by default, English as the second language.** All UI texts go through translation files from the start; the German terms of the glossary (§3) are the reference wording. |

Still open (not blocking v1): where receipts are stored (see `planned-features.md`).
