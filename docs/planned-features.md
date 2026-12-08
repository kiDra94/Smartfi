# SmartFi – Planned Features

Features that are agreed on but **not part of v1**. They are kept here so the
design ideas are not lost. Each one must be added without breaking existing
tables (new tables / nullable columns only).

Status legend: 💡 idea · 📐 designed (ready to implement) · ⏳ waiting for a dependency

---

## 1. Receipts / attachments (Belege) — 📐 ⏳ server running

**Why:** Businesses must keep receipts for every booking (Belegpflicht, BAO § 131/132).
Private users want a photo of the invoice next to the booking.

**Waiting for:** the server on Proxmox (≈ 1 month). Storage location is still open:

| Option | Notes |
|---|---|
| Folder on the Proxmox disk (`/var/lib/smartfi/attachments/{book_id}/{id}`) | Simplest; must be included in backups |
| MinIO (S3-compatible) on Proxmox | One more container; scales better |

**Flow**

1. User takes a photo / uploads a PDF → row in `attachments` with `entry_id = NULL` (receipt inbox).
2. When the receipt is booked, `entry_id` is set to the new entry.
3. From then on the link is immutable (trigger) and the attachment can no longer be deleted.
4. If the entry is corrected (Storno + replacement with `corrects_id`), the receipt stays on the original;
   clients follow `corrects_id` to show it on the replacement as well.

**Table design (from the former ERD draft)**

```dbml
Table attachments {
  id          uuid        [pk]
  book_id     uuid        [not null, ref: > books.id]
  entry_id    uuid        [note: 'null = inbox receipt; once set, immutable by DB trigger (Belegpflicht)']
  file_name   text        [not null]
  mime_type   text        [not null]
  size_bytes  bigint      [not null]
  sha256      char(64)    [not null, note: 'detects duplicate uploads']
  storage_key text        [not null, note: 'storage path "{book_id}/{id}" – file content is NOT in the DB']
  uploaded_by uuid        [not null, ref: > users.id]
  uploaded_at timestamptz [not null, default: `now()`]
  deleted_at  timestamptz [note: 'tombstone; allowed only while entry_id IS NULL']
  sync_seq    bigint      [not null]

  indexes {
    (book_id, entry_id)
    (book_id, sha256)
    (book_id, sync_seq)
  }
}

Ref: attachments.(book_id, entry_id) > journal_entries.(book_id, id)
```

**Additional work when implementing**

- Append-only exception: `attachments.entry_id` may change exactly once (`NULL` → entry id).
- Sync: metadata syncs via `sync_seq`; file content is uploaded/downloaded separately
  (`PUT /attachments/{id}/content`, `GET …/content`), the phone uploads only on Wi-Fi if wanted.
- Size limit (e.g. 20 MiB) and allowed MIME types (`image/jpeg`, `image/png`, `application/pdf`).
- Backups must cover the files, not only `pg_dump`.

---

## 2. VAT / tax codes and VAT return (UVA) — 📐

Tables `tax_codes` (with `valid_from` / `valid_to`) and the FKs from `accounts.default_tax_code_id`,
`postings.tax_code_id`, `recurring_entry_lines.tax_code_id` — fully designed in [`erd.dbml`](erd.dbml).
Adds a report "UVA" (sum of net amounts and VAT per tax code and period) and Austrian default codes
(V20, V10, V13, U20, U10, U13, RC20).

## 3. Fiscal years and year-end closing — 📐

Table `fiscal_years` (designed in the ERD). Closing a year books closing entries (`source = closing`)
and locks the period. Until then, `books.locked_until` is the only period lock.

## 4. Contacts — 📐

Table `contacts` (designed in the ERD) and FKs from `journal_entries.contact_id`, `recurring_entries.contact_id`.
Enables reports like "how much did I pay vendor X this year".

## 5. Tags / cost centres — 📐

Tables `tags` and `posting_tags` (designed in the ERD). Decided: tags are editable after booking
(own `sync_seq` + tombstone), they are metadata and not part of the immutable entry.

## 6. Bank import (CSV / camt.053) — 💡

Import bank statements, suggest accounts for each line, book them with `source = import` and
`external_ref = 'bank:{bank_tx_id}'` (the unique index prevents duplicates). Marks the bank postings
as reconciled (`reconciled_on`).

## 7. Sharing books with other users — 💡

The schema already supports it (`book_members` with roles). Missing: invite flow, role checks in the
API, and PostgreSQL Row-Level Security on `book_id`.

## 8. Multiple currencies — 💡

Not planned for now. Would need an original currency + amount on postings and exchange rates;
`books.base_currency` already exists.
