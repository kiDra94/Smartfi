# UI user flows

The main flows through the desktop app and the phone app. Every step names the screen it happens on, with the ID from [`ui-screens.md`](ui-screens.md). Texts in quotes are the German UI wording (D24).

- Confirmation questions ("Wirklich stornieren?") are standard message boxes of the screen that asks; they have no ID of their own.
- Errors from the server use the stable error codes (`error_code()`, e.g. `period_locked`); the screen shows the matching message next to the field or as a banner.

## 1. First login

The user account exists already (`CreateUser` runs on the server CLI). After the first sync the app has the user's books.

```mermaid
flowchart LR
    start(["App starts without a token"]) --> login["D-LOGIN · enter server URL, email, password"]
    login -->|"wrong password / server not reachable"| login
    login -->|"Anmelden"| sync["D-SHELL · first sync, status 'Synchronisiere …'"]
    sync -->|"book has no accounts"| empty["D-DASH · empty state 'Noch keine Konten'"]
    sync -->|"book has accounts"| dash["D-DASH · Übersicht"]
    empty -->|"Konto anlegen"| account["D-ACCOUNT · first account with opening balance"]
    account --> dash
```

On the phone: `P-LOGIN` (email and password; the server is the one the PWA was loaded from) → `P-DASH`.

## 2. Booking an expense

```mermaid
flowchart LR
    dash["D-DASH or D-ENTRIES"] -->|"toolbar 'Neue Buchung'"| entry["D-ENTRY · mode 'Ausgabe'"]
    entry --> fill["D-ENTRY · amount, date, text, expense account, paid from"]
    fill -->|"Speichern"| check{"valid?"}
    check -->|"no: amount missing, date locked, …"| fill
    check -->|"yes"| saved["D-ENTRIES · new entry on top, balances updated"]
    saved -.->|"offline"| outbox["D-SHELL · sync status '1 wartet'"]
```

On the phone: `P-DASH` → big "+" button → `P-QUICK` (amount, text, expense account + paid from) → "Speichern" → back to `P-DASH`; offline the entry waits in `P-OUTBOX`.

## 3. Transfer between accounts

```mermaid
flowchart LR
    shell["D-SHELL"] -->|"toolbar 'Umbuchung'"| entry["D-ENTRY · mode 'Umbuchung'"]
    entry --> fill["D-ENTRY · amount, date, from account, to account"]
    fill -->|"same account twice"| fill
    fill -->|"Speichern"| dash["D-DASH · both balances updated"]
```

On the phone: `P-QUICK` with the tab "Umbuchung".

## 4. Correcting and reversing an entry

Entries are never edited (glossary §3): a correction is a reversal plus a new entry.

```mermaid
flowchart LR
    list["D-ENTRIES · select an entry"] -->|"Stornieren"| ask{"'Wirklich stornieren?'"}
    ask -->|"Abbrechen"| list
    ask -->|"Stornieren"| rev["D-ENTRIES · original marked 'storniert', reversal shown below it"]
    list -->|"Korrigieren"| entry["D-ENTRY · opened with the old values, title 'Buchung korrigieren'"]
    entry -->|"Speichern"| corr["D-ENTRIES · original 'storniert', reversal and correction shown"]
    entry -->|"date in a locked period"| entry
    list -.->|"entry is reversed already"| disabled["D-ENTRIES · actions disabled"]
```

On the phone: `P-ENTRIES` → swipe or long press → "Stornieren" → confirmation. Correcting is only offered on the desktop.

## 5. Setting up a recurring entry

```mermaid
flowchart LR
    shell["D-SHELL"] -->|"toolbar 'Dauerauftrag'"| list["D-RECUR · list of the recurring entries"]
    list -->|"Neu"| form["D-RECUR · text, amount, from / to account, frequency, start, end"]
    form -->|"'geplante Einmalzahlung'"| once["D-RECUR · frequency 'einmalig'"]
    form -->|"Speichern"| list2["D-RECUR · new entry in the list, next date shown"]
    once -->|"Speichern"| list2
    list2 --> dash["D-DASH · shows up under 'Anstehend' when due before the forecast date"]
```

## 6. Setting up a credit card

```mermaid
flowchart LR
    shell["D-SHELL"] -->|"toolbar 'Konto'"| acc["D-ACCOUNT · new account"]
    acc --> type["D-ACCOUNT · Kontenart 'Verbindlichkeit', Unterart 'Kreditkarte'"]
    type --> card["D-ACCOUNT · card fields appear: Stichtag, Abbuchungstag, Abrechnungskonto, Limit"]
    card -->|"Abrechnungskonto missing / day invalid"| card
    card -->|"Speichern"| dash["D-DASH · card debt field shows the card"]
    dash --> accounts["D-ACCOUNTS · card in the tree under 'Verbindlichkeiten'"]
```

## 7. Changing the forecast range

```mermaid
flowchart LR
    dash["D-DASH · 'Verfügbar bis 28.12.'"] -->|"range picker"| pick["D-DASH · 'Monatsende', '30 Tage' or a date"]
    pick -->|"date before tomorrow or more than 366 days ahead"| pick
    pick --> recalc["D-DASH · available values, 'Anstehend' list and negative warnings recalculated"]
```

On the phone: the same picker on `P-DASH`. The chosen range is kept until the app is closed.

## 8. Offline booking with a rejected item

```mermaid
flowchart LR
    quick["P-QUICK · offline"] -->|"Speichern"| outbox["P-OUTBOX · '1 Buchung wartet'"]
    outbox -->|"online again"| push["P-OUTBOX · 'Wird synchronisiert …'"]
    push -->|"created / duplicate"| done["P-DASH · entry visible, outbox empty"]
    push -->|"rejected, e.g. period_locked"| rejected["P-OUTBOX · item marked 'abgelehnt' with the reason"]
    rejected -->|"Neu buchen with another date"| quick2["P-QUICK · opened with the old values"]
    rejected -->|"Verwerfen"| done
    quick2 -->|"Speichern"| outbox
```

On the desktop the same happens in the background; rejected items appear in `D-REJECTED` (the sync status in `D-SHELL` shows "1 abgelehnt" and opens it), where "Neu buchen" opens `D-ENTRY` with the old values.

## 9. Setting a budget

```mermaid
flowchart LR
    reports["D-REPORTS · Budgetstatus"] -->|"Budget festlegen"| budget["D-BUDGET · expense account, monthly / yearly, amount, valid from"]
    budget -->|"not an expense account / overlaps another budget"| budget
    budget -->|"Speichern"| status["D-REPORTS · new line with limit, spent, percentage"]
    status -->|"click a budget"| edit["D-BUDGET · change amount or valid to, or 'Löschen'"]
    edit --> status
```

## 10. Reconciling an account with the bank statement

```mermaid
flowchart LR
    list["D-ENTRIES"] -->|"filter one account, 'Abstimmen'"| mode["D-ENTRIES · reconcile mode, a checkbox per posting"]
    mode -->|"tick postings found on the statement"| tick["D-ENTRIES · posting marked 'abgestimmt' with the date"]
    tick --> compare["D-ENTRIES · 'Abgestimmter Saldo' compared with the statement balance"]
    compare -->|"difference ≠ 0"| mode
    compare -->|"difference = 0"| finish["D-ENTRIES · 'Fertig', back to the normal list"]
```

## 11. Switching and creating a book

```mermaid
flowchart LR
    shell["D-SHELL · book switcher 'Privat ▾'"] -->|"choose another book"| dash["D-DASH · of the chosen book"]
    shell -->|"Neues Buch …"| book["D-BOOK · name, template 'Privat' or 'Unternehmen'"]
    book -->|"Anlegen"| dash2["D-DASH · new book with its default accounts"]
    shell -->|"Buch bearbeiten …"| edit["D-BOOK · rename (owner), Sperrdatum (owner, accountant)"]
    edit -->|"Sperrdatum earlier than before"| edit
    edit -->|"Speichern"| dash
```

## 12. Revoking a lost device

```mermaid
flowchart LR
    menu["D-SHELL · menu 'Datei → Einstellungen'"] --> settings["D-SETTINGS · tab 'Geräte'"]
    settings --> list["D-SETTINGS · devices with name and last use"]
    list -->|"Abmelden at the lost phone"| ask{"'Gerät wirklich abmelden?'"}
    ask -->|"Abmelden"| gone["D-SETTINGS · device removed from the list"]
    gone -.->|"the lost phone syncs next time"| plogin["P-LOGIN · token no longer valid"]
    settings -->|"'Abmelden' for this device"| dlogin["D-LOGIN"]
```

On the phone, `P-SETTINGS` → "Abmelden" logs out the phone itself.
