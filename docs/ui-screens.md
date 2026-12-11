# UI screen inventory

Every screen of the desktop app (M7) and the phone app (M8) has an ID. The ID is used in the user flows (`ui-flows.md`), in the mockup file names (`design/mockups/<id>.html`), in the approved screenshots (`design/approved/<id>-<theme>-<width>.png`), in the handoff specs (`ui-handoff.md`) and in the M7 / M8 issues.

- `D-…` is a desktop screen, `P-…` a phone screen.
- **Native** screens are wx dialogs. They follow the system theme (GTK, Breeze on KDE), so they are designed as wireframes with exact layout, texts and states.
- **WebView** and **PWA** screens use the shared design system (`design/tokens.css` → `shared/theme.css`) and are designed pixel-exact, light and dark.

How the designs are made and approved is described in [`design/README.md`](../design/README.md).

## Desktop (wxWidgets)

| ID | Screen (UI text) | Kind | Content | Built in |
|----|------------------|------|---------|----------|
| `D-SHELL` | Hauptfenster | Native + WebView | Menu bar, toolbar (Neue Buchung, Umbuchung, Konto, Dauerauftrag), sync status, the WebView with its navigation (Übersicht, Buchungen, Berichte) | M7-1, M7-8 |
| `D-LOGIN` | Anmeldung | Native | Server URL, email, password; wrong password, server not reachable | M7-2 |
| `D-ENTRY` | Buchung | Native | Simple modes Ausgabe / Einnahme / Umbuchung, advanced mode with several lines and the remaining difference; also opened for "Korrigieren" with the old values | M7-5, M7-10 |
| `D-ACCOUNT` | Konto | Native | Name, Kontenart, Kontounterart, parent account, opening balance; credit card fields (Stichtag, Abbuchungstag, Abrechnungskonto, limit) only for credit cards | M7-6 |
| `D-RECUR` | Daueraufträge | Native | List of the recurring entries; create, edit, deactivate; "geplante Einmalzahlung" (`once`) | M7-7 |
| `D-REJECTED` | Abgelehnte Buchungen | Native | Items the server rejected during sync, with the reason; book again with a new date | M7-4 |
| `D-DASH` | Übersicht | WebView | Balances, "Verfügbar bis <Datum>" per account and in total, range picker, card debt (always visible), negative state, upcoming payments, charts, budgets; empty state without accounts | M7-9 |
| `D-ENTRIES` | Buchungen | WebView | Entry list with filters; reversals and corrections shown as such; actions "Stornieren" (with confirmation) and "Korrigieren"; empty state without entries | M7-10 |
| `D-REPORTS` | Berichte | WebView | Monthly report (income and expense per account, net result) and budget status | – (see below) |

## Phone (Vue PWA)

| ID | Screen (UI text) | Content | Built in |
|----|------------------|---------|----------|
| `P-LOGIN` | Anmeldung | Email, password; the server is the one the PWA was loaded from | M8-3 |
| `P-DASH` | Übersicht | "Verfügbar" with range picker, card debt (always visible), balances; offline banner "Stand <Uhrzeit>" | M8-4 |
| `P-QUICK` | Schnellbuchung | Ausgabe / Einnahme / Umbuchung with at most 3 fields + account, reachable with the thumb | M8-5 |
| `P-OUTBOX` | Warteschlange | Entries waiting to sync, rejected items with the reason and a way to fix them | M8-6 |
| `P-ENTRIES` | Buchungen | Latest entries with search; "Stornieren" with a confirmation | M8-7 |

## Gaps

These screens are designed in M6 but no M7 / M8 issue builds them yet:

- `D-REPORTS` (monthly report and budget status). The use cases exist (`MonthlyReport`, `BudgetStatus`).
- Setting and removing budgets (`SetBudget`, `RemoveBudget`) has no screen at all yet.

## Figma frames

File: [SmartFi](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye). Each pushed page becomes its own frame.

| Frame | Node | Source |
|-------|------|--------|
| Cover (screen inventory) | [5-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=5-2) | `design/mockups/cover.html` |
| Style variant A, light / dark | [1-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=1-2), [3-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=3-2) | `design/explorations/2026-12-style/` |
| Style variant B (chosen), light / dark | [4-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=4-2), [2-2](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye?node-id=2-2) | `design/explorations/2026-12-style/` |
