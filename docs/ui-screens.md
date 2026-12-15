# UI screen inventory

Every screen of the desktop app (M7) and the phone app (M8) has an ID. The ID is used in the user flows (`ui-flows.md`), in the mockup file names (`design/mockups/<id>.html`), in the approved screenshots (`design/approved/<id>-<theme>-<width>.png`), in the handoff specs (`ui-handoff.md`) and in the M7 / M8 issues.

- `D-…` is a desktop screen, `P-…` a phone screen.
- **Native** screens are wx dialogs. They follow the system theme (GTK, Breeze on KDE), so they are designed as wireframes with exact layout, texts and states.
- **WebView** and **PWA** screens use the shared design system (`design/tokens.css` → `shared/theme.css`) and are designed pixel-exact, light and dark.

How the designs are made and approved is described in [`design/README.md`](../design/README.md).

## Desktop (wxWidgets)

| ID | Screen (UI text) | Kind | Content | Built in |
|----|------------------|------|---------|----------|
| `D-SHELL` | Hauptfenster | Native + WebView | Menu bar, toolbar (Neue Buchung, Umbuchung, Konto, Dauerauftrag), sync status, book switcher, the WebView with its navigation (Übersicht, Buchungen, Konten, Berichte), a native status bar (`wxStatusBar`) with "SmartFi" on the left and the weekday, date and time on the right (format of the UI language, updated every minute) | M7-1, M7-8, M7-15 |
| `D-LOGIN` | Anmeldung | Native | Server URL, email, password; wrong password, server not reachable | M7-2 |
| `D-ENTRY` | Buchung | Native | Simple modes Ausgabe / Einnahme / Umbuchung, advanced mode with several lines and the remaining difference; also opened for "Korrigieren" with the old values | M7-5, M7-10 |
| `D-ACCOUNT` | Konto | Native | Name, Kontenart, Kontounterart, parent account, opening balance; credit card fields (Stichtag, Abbuchungstag, Abrechnungskonto, limit) only for credit cards | M7-6 |
| `D-RECUR` | Daueraufträge | Native | List of the recurring entries; create, edit, deactivate; "geplante Einmalzahlung" (`once`) | M7-7 |
| `D-BUDGET` | Budget | Native | Expense account, monthly or yearly, amount, valid from / to; remove | M7-14 |
| `D-BOOK` | Buch | Native | New book with its template (Privat / Unternehmen), rename, Sperrdatum | M7-15 |
| `D-SETTINGS` | Einstellungen | Native | Language (Deutsch / English), devices with "Abmelden" for each, log out | M7-16 |
| `D-REJECTED` | Abgelehnte Buchungen | Native | Items the server rejected during sync, with the reason; book again with a new date | M7-4 |
| `D-DASH` | Übersicht | WebView | Balances, "Verfügbar bis <Datum>" per account and in total, range picker, card debt (always visible), negative state, upcoming payments, charts, budgets, warnings of the server jobs; empty state without accounts | M7-9 |
| `D-ENTRIES` | Buchungen | WebView | Entry list with filters, 50 entries per page (25, 50, 100 or 200) with a pager under the list that stays visible while the list scrolls; reversals and corrections shown as such; actions "Stornieren" (with confirmation) and "Korrigieren"; reconcile mode for one account ("abgestimmt"); empty state without entries | M7-10, M7-17 |
| `D-ACCOUNTS` | Konten | WebView | Chart of accounts as a tree with balances, favourites, archived accounts on request; "Bearbeiten", "Archivieren" | M7-12 |
| `D-REPORTS` | Berichte | WebView | Monthly report with month picker (income and expense per account, net result) and budget status with "Budget festlegen" | M7-13, M7-14 |

## Phone (Vue PWA)

| ID | Screen (UI text) | Content | Built in |
|----|------------------|---------|----------|
| `P-LOGIN` | Anmeldung | Email, password; the server is the one the PWA was loaded from | M8-3 |
| `P-DASH` | Übersicht | "Verfügbar" with range picker, card debt (always visible), balances; offline banner "Stand <Uhrzeit>" | M8-4 |
| `P-QUICK` | Schnellbuchung | Ausgabe / Einnahme / Umbuchung with at most 3 fields + account, reachable with the thumb | M8-5 |
| `P-OUTBOX` | Warteschlange | Entries waiting to sync, rejected items with the reason and a way to fix them | M8-6 |
| `P-ENTRIES` | Buchungen | Entries with search, 50 at a time with "Weitere 50 laden" at the end of the list; "Stornieren" with a confirmation | M8-7 |
| `P-SETTINGS` | Einstellungen | Language, log out, last sync | M8-3 |

Every use case of the application layer that a user triggers has a screen. Not in the UI on purpose: `CreateUser` (server CLI only) and the server jobs (`RunDueRecurringEntries`, `RunDueCardSettlements`), whose warnings appear on `D-DASH`.

## Figma frames

File: [SmartFi](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye). Each pushed page becomes its own frame.

The nodes below are the review round of #96. Frames of the same screens with lower node numbers are older rounds and can be deleted in Figma.

| Frame | Node | Source |
|-------|------|--------|
| Cover (screen inventory) | [9-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=9-2) (the first version 5-2 can be deleted) | `design/mockups/cover.html` |
| Foundations (tokens), light / dark | [22-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=22-2), [23-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=23-2) | `design/mockups/foundations.html` |
| Components, light / dark | [126-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=126-2), [132-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=132-2) | `design/mockups/components.html` |
| `D-LOGIN` wireframe (native, light) | [34-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=34-2) | `design/mockups/d-login.html` |
| `D-ENTRY` wireframe (native, light) | [142-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=142-2) | `design/mockups/d-entry.html` |
| `D-ACCOUNT` wireframe (native, light) | [123-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=123-2) | `design/mockups/d-account.html` |
| `D-RECUR` wireframe (native, light) | [124-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=124-2) | `design/mockups/d-recur.html` |
| `D-BUDGET` wireframe (native, light) | [32-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=32-2) | `design/mockups/d-budget.html` |
| `D-BOOK` wireframe (native, light) | [30-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=30-2) | `design/mockups/d-book.html` |
| `D-SETTINGS` wireframe (native, light) | [122-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=122-2) | `design/mockups/d-settings.html` |
| `D-REJECTED` wireframe (native, light) | [121-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=121-2) | `design/mockups/d-rejected.html` |
| `D-DASH` (WebView, with the D-SHELL frame) | [130-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=130-2) 1440 light: default<br>[129-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=129-2) 1440 dark: negative<br>[128-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=128-2) 1000 light: book switcher open (D-SHELL)<br>[127-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=127-2) 1000 dark: empty (no accounts) | `design/mockups/d-dash.html` |
| `D-ENTRIES` (WebView) | [131-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=131-2) 1440 light: default with detail panel<br>[139-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=139-2) 1440 dark: reverse confirmation<br>[138-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=138-2) 1000 light: reconcile<br>[140-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=140-2) 1000 dark: empty (no entries) | `design/mockups/d-entries.html` |
| `D-ACCOUNTS` (WebView) | [133-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=133-2) 1440 light: archived shown<br>[135-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=135-2) 1440 dark: default<br>[137-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=137-2) 1000 light: default<br>[136-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=136-2) 1000 dark: empty (no accounts) | `design/mockups/d-accounts.html` |
| `D-REPORTS` (WebView) | [55-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=55-2) 1440 light: monthly report<br>[58-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=58-2) 1440 dark: budget status<br>[59-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=59-2) 1000 light: budget status<br>[134-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=134-2) 1000 dark: no budgets | `design/mockups/d-reports.html` |
| `P-LOGIN` (phone, all states), light / dark | [110-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=110-2), [115-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=115-2) | `design/mockups/p-login.html` |
| `P-DASH` (phone, all states), light / dark | [114-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=114-2), [119-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=119-2) | `design/mockups/p-dash.html` |
| `P-QUICK` (phone, all states), light / dark | [113-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=113-2), [141-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=141-2) | `design/mockups/p-quick.html` |
| `P-OUTBOX` (phone, all states), light / dark | [111-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=111-2), [117-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=117-2) | `design/mockups/p-outbox.html` |
| `P-ENTRIES` (phone, all states), light / dark | [112-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=112-2), [118-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=118-2) | `design/mockups/p-entries.html` |
| `P-SETTINGS` (phone, all states), light / dark | [109-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=109-2), [116-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=116-2) | `design/mockups/p-settings.html` |
| Style variant A, light / dark | [1-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=1-2), [3-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=3-2) | `design/explorations/2026-12-style/` |
| Style variant B (chosen), light / dark | [4-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=4-2), [2-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=2-2) | `design/explorations/2026-12-style/` |
