# SmartFi — Database Schema & Architecture

> **Source of truth.** This document and [`erd.dbml`](erd.dbml) define the data model.
> [`backend-architecture.md`](backend-architecture.md) builds on it and does not repeat the schema.

SmartFi uses a PostgreSQL database designed around a single core principle: **every book (`books`) is an isolated tenant**. All domain tables carry a `book_id`, keeping personal finances and business accounting strictly separated within the same database. While v1 targets single-user deployments, the schema is structured to scale to multi-user teams, external accountants, and small businesses without breaking migrations.

## Entity Relationship Diagram

> **Interactive Diagram:** [Open SmartFi ERD on dbdiagram.io](https://dbdiagram.io/d/SmartFi-6b1814fef9ccd170025b2449) — paste the current `erd.dbml` there after changes so the diagram stays in sync.

```mermaid
erDiagram
    %% ── Identity & Tenancy ──
    users {
        uuid id PK
        text email UK
        text display_name
        text password_hash
    }

    books {
        uuid id PK
        text name
        enum kind
        char base_currency
        date locked_until
        bigint current_sync_seq
        int next_entry_number
    }

    book_members {
        uuid book_id PK,FK
        uuid user_id PK,FK
        enum role
        timestamptz deleted_at
        bigint sync_seq
    }

    devices {
        uuid id PK
        uuid user_id FK
        text name
        text token_hash UK
        timestamptz revoked_at
    }

    %% ── Ledger ──
    accounts {
        uuid id PK
        uuid book_id FK
        uuid parent_id FK
        text number
        text name
        enum type
        enum subtype
        smallint statement_day
        smallint payment_day
        uuid settlement_account_id FK
        boolean is_archived
        bigint sync_seq
    }

    journal_entries {
        uuid id PK
        uuid book_id FK
        int number
        date entry_date
        enum source
        uuid reverses_id UK,FK
        uuid corrects_id UK,FK
        uuid recurring_entry_id FK
        text external_ref
        bigint sync_seq
    }

    postings {
        uuid entry_id PK,FK
        smallint line_no PK
        uuid book_id FK
        uuid account_id FK
        bigint amount_cents
        uuid tax_code_id FK
        date reconciled_on
    }

    tax_codes {
        uuid id PK
        uuid book_id FK
        text code
        int rate_bp
        enum direction
        date valid_from
        date valid_to
        uuid tax_account_id FK
        uuid contra_tax_account_id FK
    }

    fiscal_years {
        uuid id PK
        uuid book_id FK
        date start_date
        date end_date
        enum status
    }

    %% ── Context ──
    contacts {
        uuid id PK
        uuid book_id FK
        text name
        enum kind
        text vat_id
    }

    tags {
        uuid id PK
        uuid book_id FK
        text name
        text color
    }

    posting_tags {
        uuid entry_id PK,FK
        smallint line_no PK,FK
        uuid tag_id PK,FK
        uuid book_id FK
        timestamptz deleted_at
        bigint sync_seq
    }

    %% ── Planning ──
    recurring_entries {
        uuid id PK
        uuid book_id FK
        enum frequency
        date next_due
        boolean is_active
        timestamptz deleted_at
        bigint sync_seq
    }

    recurring_entry_lines {
        uuid recurring_entry_id PK,FK
        smallint line_no PK
        uuid book_id FK
        uuid account_id FK
        bigint amount_cents
    }

    budgets {
        uuid id PK
        uuid book_id FK
        uuid account_id FK
        enum period
        bigint amount_cents
        date valid_from
        timestamptz deleted_at
    }

    %% ── Relationships ──
    users ||--o{ book_members : "member of"
    books ||--|{ book_members : "grants access"
    users ||--o{ devices : "registers"

    books ||--o{ accounts : "owns"
    books ||--o{ journal_entries : "contains"
    books ||--o{ tax_codes : "defines"
    books ||--o{ fiscal_years : "tracks"
    books ||--o{ contacts : "stores"
    books ||--o{ tags : "defines"
    books ||--o{ recurring_entries : "schedules"
    books ||--o{ budgets : "sets"

    accounts |o--o{ accounts : "parent"
    accounts |o--o{ accounts : "settles credit card"
    tax_codes |o--o{ accounts : "default tax"
    tax_codes }o--|| accounts : "tax / contra acct"

    journal_entries ||--|{ postings : "has lines"
    journal_entries |o--o| journal_entries : "reverses"
    journal_entries |o--o| journal_entries : "corrects"
    contacts |o--o{ journal_entries : "counterparty"
    accounts ||--o{ postings : "booked on"
    tax_codes |o--o{ postings : "applied to"

    postings ||--o{ posting_tags : "tagged"
    tags ||--o{ posting_tags : "labels"

    recurring_entries ||--|{ recurring_entry_lines : "has lines"
    recurring_entries |o--o{ journal_entries : "generates"
    contacts |o--o{ recurring_entries : "counterparty"
    accounts ||--o{ recurring_entry_lines : "targets"

    accounts ||--o{ budgets : "budgeted by"
```

> **Diagram note:** For visual clarity, audit references (`created_by`, `closed_by`, `created_on_device`) and redundant tenant arrows from `books` to child tables (`postings`, `posting_tags`, `recurring_entry_lines`) are omitted. All book-scoped foreign keys are enforced as composite keys on `(book_id, ...)`. See `erd.dbml` for full column and index details.

---

## Rollout: what migration `0001_init.sql` contains

The ERD is the **target design**. v1 creates only the core; the rest follows as separate migrations without changing existing tables.

| Migration | Tables |
|---|---|
| **0001 – v1 core** | `users`, `books`, `book_members`, `devices`, `accounts`, `journal_entries`, `postings`, `recurring_entries`, `recurring_entry_lines`, `budgets`, `job_warnings` |
| later – business | `tax_codes`, `fiscal_years` (+ FKs from `accounts.default_tax_code_id`, `postings.tax_code_id`, `recurring_entry_lines.tax_code_id`) |
| later – context | `contacts`, `tags`, `posting_tags` (+ FKs from `journal_entries.contact_id`, `recurring_entries.contact_id`) |

The referencing columns (`tax_code_id`, `contact_id`, `default_tax_code_id`) already exist in v1 as nullable columns **without** foreign keys, so adding the tables later is purely additive.

Receipts/attachments are not in the design yet — see [`planned-features.md`](planned-features.md).

---

## Architectural Conventions

* **Identifiers:** Every primary key is a client- or server-generated **UUIDv7**, enabling conflict-free offline record creation.
* **Monetary Values:** All amounts are stored as integer minor units (`bigint` cents). Floating-point types are never used.
* **Double-Entry Invariant:** Debits are positive (`+`), credits are negative (`−`), and all `postings` belonging to a single `journal_entry` must sum to `0` (enforced via a deferred constraint trigger). The simplified personal income/expense mode uses the exact same ledger underneath — categories are simply income and expense accounts.
* **Append-Only Ledger:** `journal_entries` and `postings` are immutable once written (BAO § 131 / GoBD). Corrections are recorded as a reversal entry (`reverses_id` → original) plus a replacement entry (`corrects_id` → original). The only updatable columns are `postings.reconciled_on` and `journal_entries.sync_seq`, enforced by column-level `GRANT`s and a guard trigger (see below).
* **Gapless Document Numbers:** `journal_entries.number` (Belegnummer) is assigned by the server from `books.next_entry_number` in the same `UPDATE books … RETURNING` that increments `current_sync_seq`. Because the book row stays locked until commit, numbers are gapless and in commit order. Offline clients show entries without a number until they are synced.
* **Per-Book Offline Sync:** Each book maintains an atomic `current_sync_seq` counter. Every write increments this counter and stamps the affected rows with the new `sync_seq`. Because the increment locks the book row until commit, sequence numbers become visible in commit order — a client can never skip a change. Clients store one cursor per `book_id` and fetch deltas via `sync_seq > cursor`.
* **Tombstones:** Records that can be deleted (`book_members`, `posting_tags`, `recurring_entries`, `budgets`) use soft deletes (`deleted_at`) so offline clients reliably observe removals during delta sync.
* **Server-Booked Entries:** Recurring entries (fixed amounts) and credit card settlements are booked **only by the server**, so two devices can never book the same rent twice. Idempotency keys: `(recurring_entry_id, recurring_date)` and `external_ref = 'card-settlement:{account_id}:{statement_date}'`.

---

## Table Reference

The 15 tables are organized into four functional domains.

### 1. Identity & Tenancy

Manages authentication, registered sync devices, and book-level access control.

| Table | Purpose | Relationships |
|---|---|---|
| **`users`** | User accounts (email, display name, Argon2id password hash). v1 creates users via the server CLI; there is no public registration. | Linked to books via `book_members` and to client devices via `devices`. |
| **`books`** | Root tenant representing a single accounting book (e.g. *"Personal"* or *"Photography LLC"*). Stores base currency, fiscal year start month, period lock date (`locked_until`), the atomic `current_sync_seq` counter and the gapless `next_entry_number`. | Root entity referenced by `book_id` across all domain tables. |
| **`book_members`** | Many-to-many join table assigning users to books with a role (`owner`, `editor`, `accountant`, `viewer`). In v1, creating a book inserts a single `owner` row. Uses `deleted_at` as a sync tombstone for revoked access. | `book_id` → `books.id`; `user_id` → `users.id`. |
| **`devices`** | Registered client devices (laptop, phone). A device is created by logging in with email + password (`POST /auth/login`); the server returns a random API token once and stores only its SHA-256 hash (`token_hash`). Revocable via `revoked_at`. | `user_id` → `users.id`; referenced by `journal_entries.created_on_device`. |

### 2. Ledger

Core double-entry bookkeeping engine. Every transaction consists of one header (`journal_entries`) and two or more lines (`postings`) summing to zero.

| Table | Purpose | Relationships |
|---|---|---|
| **`accounts`** | Chart of accounts (bank, cash, credit card, expenses, revenue, VAT). In personal mode, income and expense accounts act as spending/income categories. Credit card accounts (`liability` / `credit_card`) additionally carry `statement_day` (Stichtag), `payment_day` (Abbuchungstag), `settlement_account_id` (Abrechnungskonto) and `credit_limit_cents`. Supports optimistic locking (`version`) and archiving (`is_archived`). | Self-referencing `parent_id` → `accounts` (same `book_id` and `type`); `settlement_account_id` → `accounts`; `default_tax_code_id` → `tax_codes` *(later)*. |
| **`journal_entries`** | Immutable transaction header: entry date, gapless document number (`number`), description, source (`manual`, `recurring`, `card_settlement`, `import`, `opening_balance`, `closing`) and idempotency key (`external_ref`). | `reverses_id` → `journal_entries` (Storno → original); `corrects_id` → `journal_entries` (replacement → original); `recurring_entry_id` → `recurring_entries`; `contact_id` → `contacts` *(later)*; `created_by` → `users`; `created_on_device` → `devices`. |
| **`postings`** | Individual debit (`+`) and credit (`−`) lines of a journal entry. The same account may appear multiple times in one entry (e.g. split VAT rates). Updating `reconciled_on` (bank statement matching) bumps `sync_seq` on the parent entry. | `(book_id, entry_id)` → `journal_entries`; `(book_id, account_id)` → `accounts`; `(book_id, tax_code_id)` → `tax_codes` *(later)*. |
| **`tax_codes`** *(later)* | VAT definitions for business books (e.g. `V20`, `U20`, `RC20`) storing rates in basis points (`2000` = 20 %), direction (`input`, `output`, `reverse_charge`) and a validity range (`valid_from`, `valid_to`). A rate change is a new row with the same `code` and a new `valid_from`; the version valid on the entry date is used. Personal books have no tax codes. | `(book_id, tax_account_id)` → `accounts`; `(book_id, contra_tax_account_id)` → `accounts` (required for `reverse_charge`). |
| **`fiscal_years`** *(later)* | Accounting periods (`start_date`, `end_date`) and their status (`open`/`closed`), including who closed them and when. Effective lock date = `max(books.locked_until, latest closed fiscal_years.end_date)`. | `book_id` → `books`; `closed_by` → `users`. |

### 3. Context *(later)*

| Table | Purpose | Relationships |
|---|---|---|
| **`contacts`** | Customers, vendors, or private individuals (name, VAT ID / UID, email, IBAN). Supports archiving and optimistic locking. | Referenced by `journal_entries.contact_id` and `recurring_entries.contact_id`. |
| **`tags`** | User-defined labels for cross-cutting analysis (e.g. *"Vacation 2026"* or *"Project A"* as a cost centre). | Assigned to lines via `posting_tags`. |
| **`posting_tags`** | Join table linking individual postings to tags. Tags are **metadata, not part of the immutable entry**: they can be added or removed after booking (`deleted_at` tombstone, own `sync_seq`). | `(book_id, entry_id, line_no)` → `postings`; `(book_id, tag_id)` → `tags`. |

### 4. Planning

| Table | Purpose | Relationships |
|---|---|---|
| **`recurring_entries`** | Server-booked templates for standing orders with a **fixed amount** (rent, Austrian Teilbeträge for electricity, subscriptions, salary). `frequency = once` models a planned one-time payment. Tracks schedule (`frequency`, `repeat_every`, `day_of_month`), `next_due`, and a tombstone (`deleted_at`). Bills with varying amounts are booked manually instead. | `(book_id, contact_id)` → `contacts` *(later)*. Generated bookings reference back via `journal_entries.(recurring_entry_id, recurring_date)` with a unique constraint. |
| **`recurring_entry_lines`** | Template lines following the same zero-sum rules as `postings`. Always replaced as a whole; every change bumps the parent's `sync_seq` and `version`. | `(book_id, recurring_entry_id)` → `recurring_entries`; `(book_id, account_id)` → `accounts`. |
| **`job_warnings`** | What a server job could not book, e.g. a recurring entry in a locked period: code, the order or card (`subject_id`), the skipped date and the reason. Written only by the server; clients get it with `PullChanges`. | `book_id` → `books`. |
| **`budgets`** | Monthly or yearly spending targets on an expense account (or a parent account for a whole group) with a validity range. | `(book_id, account_id)` → `accounts`. Actuals are computed by summing `postings` on the account and its descendants over the period. |

---

## End-to-End Examples

### Office supplies with 20 % VAT (business book, after the tax migration)

1. **Journal entry:** one `journal_entries` row; the server assigns `number = 57` from `books.next_entry_number`.
2. **Balanced postings** (sum = 0):
   * Line 1: `+10000` → *Office Supplies*, `tax_code_id = V20`
   * Line 2: `+2000` → *Input VAT 20 %* (`tax_codes.tax_account_id`)
   * Line 3: `−12000` → *Bank*
3. **Tagging (optional):** Line 1 gets the tag *"Project A"* — now or any time later.
4. **Sync:** in the same transaction `books.current_sync_seq` becomes e.g. `48`; the entry gets `sync_seq = 48`. Other devices pull `sync_seq > cursor` and receive entry and postings together.

### Credit card month (personal book)

Card *Visa* (`statement_day = 20`, `payment_day = 28`, `settlement_account_id = Bank`):

| Date | Entry | Postings |
|---|---|---|
| 05.12. | Amazon | Expense:Shopping `+4999`, Visa `−4999` |
| 18.12. | Restaurant | Expense:Food `+6200`, Visa `−6200` |
| 22.12. | Spotify | Expense:Subscriptions `+1099`, Visa `−1099` *(after the Stichtag → next statement)* |
| 28.12. | **Card settlement** (server, `source = card_settlement`, `external_ref = card-settlement:{visa}:2026-12-20`) | Visa `+11199`, Bank `−11199` |

---

## Constraints not expressible in DBML

These belong in the SQL migrations:

| Table | Constraint |
|---|---|
| `postings` | `CHECK (amount_cents <> 0)`; deferred constraint trigger: lines of an entry ≥ 2 and sum = 0 |
| `journal_entries`, `postings` | Column-level privileges: the app role gets `INSERT`, `SELECT`, and `UPDATE` only on `postings.reconciled_on` and `journal_entries.sync_seq`; a `BEFORE UPDATE` guard trigger rejects changes to any other column; no `DELETE` |
| `journal_entries` | Trigger: `entry_date` must be after the effective lock date; `reverses_id` and `corrects_id` must not both be set; if `corrects_id` is set, the original must have been reversed |
| `accounts` | `subtype` matches `type` (`cash`/`bank`/`savings`/`receivable` → `asset`; `credit_card`/`payable` → `liability`; `tax` → `asset` or `liability`) |
| `accounts` | `statement_day`, `payment_day`, `settlement_account_id` are NOT NULL iff `subtype = 'credit_card'`, NULL otherwise; days `BETWEEN 1 AND 31`; `credit_limit_cents > 0`; settlement account must be an `asset` |
| `recurring_entries` | `frequency = 'once'` ⇒ `end_date = start_date`; `day_of_month BETWEEN 1 AND 31`; `repeat_every >= 1`; `end_date >= start_date` |
| `recurring_entry_lines` | Deferred trigger: ≥ 2 lines and sum = 0 per recurring entry |
| `budgets` | `amount_cents > 0`; `valid_to >= valid_from`; no overlapping ranges per `(account_id, period)` → `EXCLUDE USING gist` with `daterange` (needs `btree_gist`) |
| `tax_codes` *(later)* | `(direction = 'reverse_charge') = (contra_tax_account_id IS NOT NULL)`; no overlapping validity per `(book_id, code)` → `EXCLUDE USING gist` |
| `fiscal_years` *(later)* | `end_date > start_date`; no overlapping years per book → `EXCLUDE USING gist` |
| Circular FK | `accounts.default_tax_code_id` ↔ `tax_codes.tax_account_id`: create both tables first, then add the FKs with `ALTER TABLE` |

---

## Data Integrity & Multi-Tenant Safeguards

### Composite Foreign Keys on `(book_id, ...)`

All book-internal relationships use composite foreign keys rather than single-column UUID references (for example, `postings.(book_id, account_id)` → `accounts.(book_id, id)`). This provides three guarantees directly at the database level:

* **Strict Tenant Isolation:** A journal entry, posting, tag or recurring template in one book can never reference an account, contact or tax code of another book.
* **Type-Safe Account Hierarchies:** The self-reference on `accounts` uses `(book_id, type, parent_id)` → `accounts.(book_id, type, id)`, so an expense account can never be nested under an income or asset account.
* **Ready for PostgreSQL Row-Level Security (RLS):** Because `book_id` is present on child tables (`postings`, `posting_tags`, `recurring_entry_lines`), RLS policies can evaluate `book_id` directly without `EXISTS` joins.

Composite FKs use PostgreSQL's default `MATCH SIMPLE`: if the optional column (e.g. `parent_id`) is `NULL`, the FK is not checked — exactly the intended behaviour for optional references.
