# UI handoff specs

What M7 (desktop) and M8 (phone) need to build every screen of [`ui-screens.md`](ui-screens.md). The approved screenshots and the mockups are the visual source of truth; this file says what the pictures cannot: sizes, tokens, states, behaviour, edge cases, keyboard and screen reader.

- **Mockup:** `design/mockups/<id>.html`, open it through a local server (`python3 -m http.server --directory design`). WebView pages switch state with `?state=<name>` and theme with `?theme=dark`. Native and phone pages show all states side by side, with panels for tab order, keyboard, messages and behaviour.
- **Approved PNG:** `design/approved/<ID>-<theme>-<width>.png`.
- **Messages:** the final German wording and the error code of every message is in the "Meldungen" panel of the mockup. Use it word for word; the English texts are translated from it with the glossary in [`backend-architecture.md`](backend-architecture.md) §3 ("Words of the UI").
- **Mock data:** "today" in all mockups is Tuesday 22.12.2026, the lock date of the book "Privat" is 30.11.2026.

## 1. Shared rules

### 1.1 Tokens

All values come from `design/tokens.css`, exported to `shared/theme.css` for Tailwind (`--color-surface` → `bg-surface`, `--radius-lg` → `rounded-lg`, …). Never use a raw colour or a Tailwind default colour (they are switched off). Native wx dialogs use the system theme and take only the semantic colours below for amounts and states.

| Group | Tokens | Use |
|---|---|---|
| Surfaces | `bg`, `surface`, `surface-sunken`, `sidebar`, `hover`, `selected` | window background, cards and inputs, sunken areas (day headers, segment track), navigation and native frame, hover, selected row / nav item |
| Text | `text`, `text-muted`, `text-disabled`, `link` | body, secondary text and labels, disabled controls, links and text in the accent colour |
| Lines | `line`, `border` | separators inside cards, borders of inputs and checkboxes |
| Accent | `accent`, `accent-hover`, `accent-soft`, `on-accent`, `focus` | primary button, its hover, selected backgrounds (current page, selected row in a tree), text on the accent, focus ring |
| Amounts | `income`, `expense`, `transfer`, `negative`, `warning`, `estimated` | `+` amounts, `−` amounts, `⇄` transfers, values below 0, card debt and budgets from 80 %, estimated card payment (italic, dashed underline) |
| States | `negative-soft`, `warning-soft`, `success`, `sync-pending`, `sync-rejected` | error banner and danger button, warning banner, "Synchronisiert" dot, waiting badge, rejected status |
| Charts | `chart-income`, `chart-expense`, `chart-grid`, `chart-1` … `chart-6` | bars and lines; the categorical colours in this order, never cycled |
| Type | `text-xs` 12/16, `text-sm` 13/18, `text-base` 14/20, `text-md` 15/22, `text-lg` 17/24, `text-xl` 20/28, `text-2xl` 26/32, `text-3xl` 32/38; `font-sans` Inter, `font-mono`; weights 400 / 500 / 600 / 700 | body is `text-base`; page titles `text-2xl` 700; KPI values `text-3xl` 700 |
| Spacing | `--spacing` 4 px, all gaps are multiples (Tailwind `p-4` = 16 px) | |
| Shape | `radius-sm` 6, `radius-md` 9, `radius-lg` 14, `radius-full`; `shadow-card`, `shadow-popover` | badges / small buttons, buttons / inputs / nav items, cards / dialogs / sheets; cards, menus and sheets |
| Sizes | `size-control` 36 px, `size-touch` 44 px | height of buttons and inputs on the desktop, minimum tap target on the phone |

Amounts always use `font-variant-numeric: tabular-nums`, are right aligned in lists and tables and never wrap (`white-space: nowrap`).

### 1.2 Components

Everything is in `design/components.css` and shown with all states in `design/mockups/components.html` (approved as Figma frames 301-2 / 298-2).

| Component | Spec |
|---|---|
| Button | height `size-control`, padding 0 16, `radius-md`, 500. Variants: primary (`accent` / `on-accent`), secondary (`surface-sunken`), ghost (`link`, transparent), danger (`negative-soft` / `negative`, hover inverts). Disabled: `surface-sunken` / `text-disabled`. Touch: `size-touch`, `text-md`. FAB: 56 × 56, `radius-full`, `shadow-popover`. One primary button per area. |
| Input | height `size-control`, 1 px `border`, `radius-md`, padding 0 12. Hover: border `text-muted`. Focus: border `focus` + 3 px ring `focus` 30 %. Error: border `negative` + 3 px ring `negative` 18 %, the message below in `text-xs` 500 `negative`. Amount input: right aligned, 600, tabular, `€` as suffix. Phone: `size-touch` and 16 px font (no zoom on iOS); the big amount field is 64 px with `text-3xl`. |
| Field | label (`text-sm` 500) above the control, gap 6; hint below in `text-xs` `text-muted`. |
| Segment | track `surface-sunken`, padding 3, gap 2; option padding 5 12; selected option `surface` + `shadow-card` + 600. Touch variant: 44 px high, options fill the width. |
| Tabs | gap 22, selected: `text` 600 with a 2 px `accent` underline. |
| Card | `surface`, `radius-lg`, `shadow-card`, padding 18 20; head with title (`text-md` 600) and an optional ghost link on the right, 12 below. |
| KPI | label `text-muted` 500, value `text-3xl` 700 tabular, note `text-sm` `text-muted`. Negative: 4 px `negative-soft` bar at the top, value `negative`. Card debt: value `warning`. |
| Entry row | grid `56px 1fr auto 110px`, padding 10 16, 1 px `line` between rows. Number `text-xs` muted; text 500, sub line `text-sm` muted; badges; amount. Reversal: `↳ Storno: …` on `surface-sunken`; reversed entry: muted and the amount struck through; waiting entry: no number, badge "↻ wartet". |
| Table | header `text-xs` 600 uppercase muted, cells padding 10, 1 px `line`. Negative row: `negative-soft` 60 %. |
| Badge | `text-xs` 600, padding 2 8, `radius-sm`; neutral, warning, negative, pending (`accent-soft` / `sync-pending`), ok (`success`). |
| Sync status | dot 8 px + `text-sm` muted. Synced: `success` dot, "Synchronisiert · 18:42". Waiting: `sync-pending` dot, "1 wartet auf Sync". Rejected: `sync-rejected` 600, underlined, opens `D-REJECTED`. Offline: `text-disabled` dot. |
| Banner | padding 12 16, `radius-md`. Info `accent-soft`, warning `warning-soft` with a `warning` icon, error `negative-soft`. Title 600, text below, action as ghost link on the right, `✕` closes. |
| Menu | `surface`, `shadow-popover`, `radius-lg`, padding 6; group title `text-xs` 600 uppercase muted; item padding 7 10, `radius-sm`, active `accent-soft`; separator 1 px `line`. |
| Progress (budget) | 8 px track `surface-sunken`; fill `accent` below 80 %, `warning` from 80 %, `negative` over 100 % (full width); always with the percentage and the rest as text. |
| Empty state | centred icon in a 56 px `accent-soft` circle with `link` glyph, title `text-lg` 600, text `text-muted` max 360 px, one primary button. |
| Pager | under long desktop lists: padding 8 12 8 16, 1 px `line` on top, `text-sm`. Left "1–50 von 143" (`text-muted`, tabular, no wrap). Page buttons 32 × 32, `radius-md`; current page `accent-soft` / `link` 600; "‹" disabled on the first and "›" on the last page (`text-disabled`); at most 7 slots: first, last, current ± 1 and "…". Page size 136 × 32 select: 25, 50, 100, 200 (default 50). Hidden when there is only one page. |
| Load more | phone only: full width touch button "Weitere 50 laden" (or the rest, "Weitere 43 laden") and the counter "50 von 143 Buchungen" below in `text-sm` muted; when all are loaded only the text "Alle 143 Buchungen geladen". |
| Focus ring | every control: 2 px `focus` outline, offset 2 px (−2 px inside lists), only on `:focus-visible`. |

### 1.3 Behaviour for all screens

- **Validation:** errors appear after the action ("Speichern", "Anmelden"), not while typing; the field turns red, the message is below it, the focus jumps to the first wrong field. A server error that belongs to no field is a banner at the top of the dialog or page.
- **Busy:** an action that waits for the server disables the form and shows a spinner in its button with the label plus " …" ("Anmelden …"). Show the spinner only after 300 ms, so fast answers do not flicker. Timeout 10 s, then the "Server nicht erreichbar" message.
- **Conflict (`conflict`, HTTP 409):** the message of the dialog ("Jemand hat … inzwischen geändert. Lade es neu …"), the values stay in the form, "Speichern" stays enabled.
- **Confirmations:** dangerous actions ask first. The button names the action ("Stornieren", "Archivieren", "Verwerfen"), never "OK"; the safe button gets the default focus.
- **Numbers and dates:** amounts with two decimals and the currency after the number, German `3.892,00 €`, English `€3,892.00`; minus is the real `−` (U+2212). Dates in lists `Di, 22.12.`, in fields `22.12.2026`; English `Tue 22 Dec`, `22/12/2026`. Use the locale of the UI language (wxLocale on the desktop, `Intl` in the PWA), not of the system.
- **Language:** German by default, English as the second language (D24). English texts are up to 30 % longer: labels may wrap to a second line in dialogs, buttons may not; give buttons a minimum width, not a fixed one.
- **Long names:** account and book names (max 80 characters) are cut with "…" in lists, menus and the toolbar, with the full name as tooltip (desktop) or on the detail (phone). Descriptions of entries are cut after one line in lists.
- **Large amounts:** up to 999.999.999,99 € must fit KPIs and table columns without wrapping; KPI values get smaller (`text-2xl`) in the compact window.
- **Motion:** hover and press 120 ms ease-out; menus and popovers fade and scale from 0.98 in 150 ms ease-out; phone sheets slide up in 250 ms `cubic-bezier(.32,.72,0,1)` and down in 200 ms; toasts fade in 150 ms and stay 4 s. With `prefers-reduced-motion: reduce` only fades, no movement. Nothing else is animated (no counting numbers, no animated charts).
- **Screen reader (WebView and PWA):** every icon-only control has an `aria-label`; amounts are read with their sign and currency ("minus 42,30 Euro"); status changes (sync status, toasts, "Gespeichert") are in an `aria-live="polite"` region; errors are linked to their field with `aria-describedby` and set `aria-invalid="true"`; dialogs and sheets are `role="dialog"` with `aria-modal="true"`, keep the focus inside and give it back to the control that opened them.
- **Native wx dialogs:** a label is a `wxStaticText` created right before its control (GTK takes it as the accessible name), the tab order is the creation order as listed in the mockup, the default button reacts to Enter (Ctrl+Enter in dialogs with a multi-line field), Esc cancels.

## 2. Desktop (M7)

The main window is native (title, menu bar, toolbar, status bar) with a WebView inside (navigation and pages). Default size 1000 × 800, minimum 900 × 640. Width ≥ 1200 px is the "wide" layout, below it the "compact" layout. Native dialogs follow the system theme (GTK; Breeze on KDE) and are shown as light wireframes; the WebView follows the system theme unless the user picks one in `D-SETTINGS`.

### D-SHELL Hauptfenster

**Sources:** mockup `d-dash.html` (the frame is drawn by `design/mockups/shell.js`, `?state=bookmenu` opens the book switcher) · PNG `D-SHELL-{light,dark}-1440.png`, `D-DASH-{light,dark}-{1440,1000}.png` · issues M7-1, M7-8, M7-15.

**Layout (top to bottom):**

| Part | Size | Content |
|---|---|---|
| Title bar | system | "SmartFi – <Buch>" |
| Menu bar | system | Datei, Buch, Buchung, Ansicht, Hilfe |
| Toolbar | 50 px, `sidebar`, 1 px `line` below | "＋ Neue Buchung" (primary), "⇄ Umbuchung", "▤ Konto", "↻ Dauerauftrag", separator, book switcher (button with the book's letter icon, name and ▼), flexible space, sync status |
| WebView | rest | navigation 220 px (`sidebar`, 1 px `line` right, padding 14 10) and the page (`bg`, padding 24 32 32, gap 20) |
| Status bar | 26 px, `sidebar`, 1 px `line` on top, `text-xs` | `wxStatusBar` with 2 fields: "SmartFi" (`text` 600, stretches) and the date and time on the right (`text-muted`, tabular) |

**Navigation:** items Übersicht ◉, Buchungen ≡, Konten ▤, Berichte ▥; padding 9 14, `radius-md`, active `selected` 600. At the bottom in `text-xs` muted: 'Buch „Privat“' and "gesperrt bis 30.11.2026" (only when a lock date is set).

**Compact (< 1200 px):** navigation 64 px with icons only (44 × 44 items, name as tooltip), the bottom text hidden; toolbar buttons show only their icon except "Neue Buchung"; page padding 18 20 24, gap 16.

**Status bar:** the clock updates on the minute (wxTimer aligned to the next full minute). German "Dienstag, 22.12.2026 · 18:45", English "Tuesday, 22/12/2026 · 18:45"; 24-hour time in both.

**Book switcher:** menu 280 px under the button: group "Bücher" with every book (letter icon, name, ✓ on the current one), separator, "＋ Neues Buch …", "Umbenennen …", "Sperrdatum …" (the last two only for the owner, `D-BOOK`). Choosing a book reloads every page with that book; the choice is remembered per device.

**Sync status:** as in 1.2. "1 abgelehnt" opens `D-REJECTED`; F5 or the click on "Synchronisiert" syncs now.

**Keyboard:** Ctrl+N Neue Buchung, Ctrl+T Umbuchung, Ctrl+1 … 4 the pages, Alt+B the "Buch" menu, Ctrl+, settings, F5 sync. Menu mnemonics with Alt.

**Edge cases:** no book yet (first login creates "Privat"); book name longer than the toolbar slot: cut with "…"; offline: the sync status shows "Offline · Stand 14:05", all pages stay usable.

**Accessibility:** the WebView is one tab stop after the toolbar; inside it the navigation is a `nav` landmark with `aria-current="page"`, the page content a `main` landmark with the page title as `h1`.

### D-LOGIN Anmeldung

**Sources:** `d-login.html` · `D-LOGIN-light-1600.png` · M7-2.

**Layout:** dialog 420 px, padding 28 32; logo 52 px, title "Bei SmartFi anmelden" `text-xl` 700, subline muted; fields Server, E-Mail, Passwort (with "Anzeigen" inside), Gerätename with hint; full width primary "Anmelden".

**States:** standard · input errors after "Anmelden" · signing in (all fields disabled, spinner) · wrong password (error banner at the top, password emptied and focused) · server not reachable (banner, focus in "Server").

**Behaviour:** the server field is empty only on the first start, later prefilled; then the focus starts in E-Mail. The device name is prefilled with the host name. "Anmelden" checks the fields first (URL must start with `http://` or `https://`), then calls the server. Success closes the dialog and starts the first sync (`D-SHELL` shows "Synchronisiere …"). Esc while signing in cancels the request; Esc otherwise quits the app.

**Edge cases:** a trailing `/` in the server URL is removed; email is trimmed and compared without case; a 401 during a later sync opens this dialog with email and device name prefilled and the message "Dieses Gerät wurde abgemeldet. Bitte melde dich neu an."

**Keyboard:** Enter signs in, Alt+A shows the password, Esc as above. Tab order as in the mockup (1–6).

### D-ENTRY Buchung

**Sources:** `d-entry.html` · `D-ENTRY-light-1600.png` · M7-5, M7-10.

**Layout:** dialog 548 px. On top a segment with the modes Ausgabe, Einnahme, Umbuchung, Erweitert. Simple modes: big amount (right aligned, `€`), Datum, Beschreibung, the two account fields (labels follow the mode: "Wofür" / "Bezahlt mit", "Woher" / "Auf Konto", "Von" / "Nach"), Notiz; under the paying account the line "Verfügbar danach: 3.235,20 €" (only for bank and cash accounts). "Erweitert": Datum, Beschreibung and a table Konto / Soll / Haben with a footer showing the difference. Buttons: "Abbrechen", "Speichern" (primary).

**States:** standard · errors after "Speichern" · income · transfer with the same account on both sides · advanced not balanced ("Differenz 2,50 €", Speichern disabled) · advanced balanced · correction (title "Buchung #0142 korrigieren", note that the original gets reversed) · cancel with changes (asks "Änderungen verwerfen?").

**Behaviour:**
- The amount has the focus. Typing in Beschreibung suggests earlier descriptions (up to 5, newest first); picking one also fills both accounts.
- The paying account is prefilled with the favourite; account lists show favourites first, then the rest grouped by type; archived accounts are not offered.
- Switching from a simple mode to "Erweitert" takes the values over as two rows; back is only possible with exactly two rows.
- "Korrigieren" (from `D-ENTRIES`) opens the dialog with the old values; saving reverses the original and books the new entry in one step.
- Offline the entry is saved locally and waits for sync; the entry number comes from the server.

**Edge cases:** amount 0, more than 2 decimals or over the limit; the same account twice in a transfer; a date before the lock date (`period_locked`); an archived account in a correction; a reversal cannot be corrected.

**Keyboard:** Ctrl+Enter save, Esc cancel, Alt+1 … 4 mode, + / − date ±1 day, H today; in "Erweitert" Ctrl+Plus adds a row, Ctrl+Del removes it, Ctrl+B balances the rest into the current row, Tab in the last cell adds a row.

### D-ACCOUNT Konto

**Sources:** `d-account.html` · `D-ACCOUNT-light-1600.png` · M7-6.

**Layout:** dialog 548 px. Name, Kontenart, Unterart, "Liegt unter", Nummer, Saldo + "Stand am", for credit cards a group Stichtag, Abbuchungstag, Abrechnungskonto, Limit, then Favorit; buttons "Archivieren …" (left, only when editing), "Abbrechen", "Anlegen" / "Speichern".

**States:** new bank account · new credit card (card fields shown) · errors after "Anlegen" · edit · archive confirmation.

**Behaviour:** Unterart offers only the subtypes of the chosen Kontenart; "Liegt unter" only accounts of the same type; "Abrechnungskonto" only asset accounts. The opening balance is booked against "Anfangsbestand" on "Stand am" (default today); for a credit card the label is "Kartenschuld". Accounts are never deleted, only archived; an archived account keeps its entries and leaves all selection lists.

**Edge cases:** name empty or longer than 80 characters; an account as its own parent; days outside 1–31 (a day after the month's end means the last day); limit ≤ 0; conflict when someone else changed the account.

**Keyboard:** Ctrl+Enter save, Esc cancel, Ctrl+Del archive.

### D-RECUR Daueraufträge

**Sources:** `d-recur.html` · `D-RECUR-light-1600.png` · M7-7.

**Layout:** list window 760 px: table with Beschreibung, Rhythmus, nächster Termin, Konto, Betrag and an "Aktiv" switch; "Neu" on top. Edit dialog 548 px: the mode segment and amount / description / accounts as in `D-ENTRY`, then Rhythmus (einmalig, wöchentlich, monatlich, jährlich), "alle n", "am Tag", Beginn, Ende, Aktiv; buttons "Löschen …", "Abbrechen", "Speichern".

**States:** list · empty list (empty state with "Neu") · edit monthly · new one-off payment · errors after "Speichern" · delete confirmation.

**Behaviour:** weekly runs on the weekday of the start and hides "am Tag"; yearly uses "am Tag" in the month of the start (29.02. becomes 28.02. in other years); one-off hides "Ende". Only fixed amounts; "Erweitert" for several rows. The server books due dates and catches up missed ones; a date in a locked period is skipped and shown as a warning banner on `D-DASH`.

**Keyboard:** list: arrows move, Enter opens, Space toggles "Aktiv", Del deletes, Ctrl+N new, Esc closes; dialog: Ctrl+Enter save.

### D-BUDGET Budget

**Sources:** `d-budget.html` · `D-BUDGET-light-1600.png` · M7-14.

**Layout:** dialog 468 px: Ausgabenkonto, Zeitraum (segment monatlich / jährlich), Betrag (label "pro Monat" / "pro Jahr"), Gültig ab, Gültig bis (optional); buttons "Entfernen …" (only when editing), "Abbrechen", "Anlegen" / "Speichern".

**States:** new · errors · edit · remove confirmation.

**Behaviour:** opened from `D-REPORTS` ("Budget festlegen" or "Ändern" in a row; from a row the account is prefilled). "Gültig ab" defaults to the 1st of next month. Sub-accounts count towards the budget of their parent.

**Edge cases:** only expense accounts; amount ≤ 0; "Gültig bis" before "Gültig ab"; conflict.

### D-BOOK Buch

**Sources:** `d-book.html` · `D-BOOK-light-1600.png` · M7-15.

**Layout:** dialogs 520 px: "Neues Buch" (Name, Vorlage as radio list Privat / Leer), "Umbenennen" (Name), "Sperrdatum" (Gesperrt bis, explanation, "Sperren").

**Behaviour:** after "Anlegen" the app switches to the new book. The lock date can only move forward; it applies to all devices at once, and waiting entries before it are rejected at the next sync. Rename and lock date only for the owner (`forbidden` otherwise).

**Keyboard:** Ctrl+Enter confirm, Esc cancel, arrows in the template list.

### D-SETTINGS Einstellungen

**Sources:** `d-settings.html` · `D-SETTINGS-light-1600.png` · M7-16.

**Layout:** window 640 px with a page list on the left (Allgemein, Geräte, Konto). Allgemein: Sprache (Deutsch, English), Darstellung (System, Hell, Dunkel), "Synchronisieren" with the time of the last sync. Geräte: one row per device (icon 36 px, name, last sync, "Dieses Gerät" or "Abmelden"). Konto: email, "Von diesem Gerät abmelden".

**States:** general · devices · log out another device (confirmation) · devices while the server is not reachable (message, list empty) · account · log out with waiting entries (warning that they are lost).

**Behaviour:** the language changes after a restart (hint below the choice); the theme at once. Logging out another device takes effect at that device's next sync. The own device is only logged out on "Konto".

**Keyboard:** Ctrl+, opens, Ctrl+PgUp / PgDn switch pages, F5 syncs, Esc closes.

### D-REJECTED Abgelehnte Buchungen

**Sources:** `d-rejected.html` · `D-REJECTED-light-1600.png` · M7-4.

**Layout:** window 720 px: one row per rejected entry with date, description, accounts, amount and the reason (from the server code, final wording in the mockup), "Neu buchen" and "Verwerfen …" per row.

**States:** list · "Neu buchen" opens `D-ENTRY` with the old values · discard confirmation · all done (empty state, the sync status goes back to normal).

**Behaviour:** for `period_locked` the date in `D-ENTRY` is moved to the first open day; for `already_reversed` there is only "Verwerfen". After saving, the row disappears and the new entry waits for sync as usual. The list belongs to this device.

**Keyboard:** ↑ / ↓ rows, Enter "Neu buchen", Del "Verwerfen", Esc closes; the focus starts on the first "Neu buchen".

### D-DASH Übersicht

**Sources:** `d-dash.html` (`?state=negative`, `bookmenu`, `empty`) · `D-DASH-{light,dark}-{1440,1000}.png` · M7-9.

**Layout (wide):** head with title and the range segment "Verfügbar bis": Monatsende, Abbuchung 28.12. (next card payment), 30 Tage, Datum …. Under it the job warnings (banner, one per warning, closable). Row of 4 KPIs (`g4`): Verfügbar gesamt, Kartenschuld (with a meter of the used limit), Einnahmen <Monat>, Ausgaben <Monat>. Then `g-main` (1.6 : 1): card "Verfügbar je Konto" (table Konto, Saldo heute, Geplant bis …, Verfügbar …; note that savings and cards are not included) beside "Kommende Zahlungen" (date tile, description, badge "einmalig", account, amount); then "Einnahmen und Ausgaben" (bar chart of the last 6 months, legend, "Als Tabelle anzeigen") beside "Budgets <Monat>" (progress per budget, "Alle Budgets").

**Compact:** KPIs in 2 columns, the main grid in one column; the chart and the budget card are hidden (`wide-only`), the reports page has them.

**States:** default · negative (Verfügbar below 0: KPI with the negative bar and "Zu wenig Geld am 28.12.", the account row in `negative` with "⚠ wird negativ") · book switcher open · empty (no accounts: welcome empty state with "Konto anlegen").

**Behaviour:** the chosen range stays until the app closes; "Datum …" allows tomorrow up to 366 days ahead. Waiting entries are already in all values. Clicking a KPI or row opens the matching page (Konten, Buchungen filtered by the account). The warning banner's action opens the related dialog (e.g. `D-RECUR`).

**Edge cases:** no credit card: the card debt KPI shows "Keine Kreditkarte" muted; no budgets: the budget card shows a link "Budget festlegen"; no upcoming payments: "Keine Zahlungen bis 28.12."; estimated card payments in `estimated` style.

**Accessibility:** the chart has a hidden table (the "Als Tabelle anzeigen" toggle shows it), bars have `aria-label` "Dezember: Einnahmen 2.100,00 €, Ausgaben 1.734,50 €".

### D-ENTRIES Buchungen

**Sources:** `d-entries.html` (`?state=reverse`, `reconcile`, `empty`) · `D-ENTRIES-{light,dark}-{1440,1000}.png` · M7-10, M7-17.

**Layout:** head with title and "Abstimmen …". Filters (height 34): search 220 px, account 170 px, period 170 px (default "Alle Zeiträume"), type segment Alle / Ausgaben / Einnahmen / Umbuchungen (wide only), check "Stornierte zeigen". Below a grid `1fr 340px`: the list card and the detail card of the selected entry (wide only). The list card fills the height: day headers (`text-xs` 600 muted on `surface-sunken`) and entry rows scroll inside it; the pager stays at its bottom.

**Detail card:** number and date, description `text-lg`, posting table Konto / Soll / Haben, key–value rows Erfasst (device and time), Sync, Abgestimmt, buttons "Stornieren" (danger) and "Korrigieren", the hint that entries are never changed. In the compact window the two buttons appear inside the selected row instead.

**Paging:** `ListEntries` with `limit` = page size and `offset`; the pager as in 1.2. Changing a filter or the page size goes back to page 1; changing the page scrolls the list to the top and keeps the selection only if the entry is on the new page. The page size is remembered per device. Waiting entries of this device are shown on top of page 1 and not counted in the total.

**States:** default · reverse confirmation (modal 420 px: "Buchung #0142 stornieren?", the counter entry with today's date, "Abbrechen" / "Stornieren") · reconcile (bar with account, statement balance, date, ticked sum and difference; a checkbox per row; older reconciled entries folded into one row; "Fertig" enabled only at difference 0) · empty.

**Behaviour:** reversals and corrections never change an entry: "Stornieren" books the counter entry, "Korrigieren" opens `D-ENTRY` (see there). A reversal and a reversed entry offer no actions. Double click or Enter opens the detail; in the compact window Enter opens `D-ENTRY` in read mode.

**Edge cases:** search without results ("Keine Buchungen für „xyz“" with "Filter zurücksetzen"); 0 entries with filters vs. no entries at all (empty state only for the latter); very long descriptions cut in the row, full in the detail.

**Keyboard and screen reader:** the list is a `listbox` (↑ / ↓ select, Home / End, Enter opens, Del reverses with confirmation); the pager is a `nav` with `aria-label="Seiten"` and `aria-current="page"`; the range text is `aria-live="polite"`.

### D-ACCOUNTS Konten

**Sources:** `d-accounts.html` (`?state=archived`, `empty`) · `D-ACCOUNTS-{light,dark}-{1440,1000}.png` · M7-12.

**Layout:** head with title, search 220 px, switch "Archivierte zeigen", primary "＋ Konto anlegen". One card with a tree table: Konto (favourite star, letter icon, name, for cards the limit muted), Nummer and Unterart (wide only), Saldo, actions. Group rows per account type on `surface-sunken` 700 with the sum (Einnahmen / Ausgaben "seit 01.01."). Child accounts indented 34 px with a tree line.

**States:** default · archived shown (rows in `text-muted` with the badge "archiviert") · empty (empty state "Noch keine Konten").

**Behaviour:** ★ toggles the favourite (favourites are on top of every account list); a selected row (`accent-soft`) shows "Bearbeiten" and "Archivieren"; double click opens `D-ACCOUNT`. No paging: the tree comes whole from the server.

**Edge cases:** a parent with archived children shows the children only with the switch on; balances of parents include their children; a card with debt shows the debt as positive amount in its group "Verbindlichkeiten".

**Accessibility:** the table is a `treegrid`: ← / → collapse and expand, Space toggles the favourite, Enter edits.

### D-REPORTS Berichte

**Sources:** `d-reports.html` (`?state=budgets`, `budgetsempty`) · `D-REPORTS-{light,dark}-{1440,1000}.png` · M7-13, M7-14.

**Layout:** head with title and a month picker (‹ Dezember 2026 ›). Tabs Monatsbericht / Budgets.
- **Monatsbericht:** 3 KPIs Einnahmen, Ausgaben, Ergebnis ("17 % gespart"); tables "Ausgaben nach Konto" and "Einnahmen nach Konto" with Konto, Betrag, a bar and Anteil; children indented and muted; a total row (700, 2 px line on top). Note on what counts.
- **Budgets:** line with the periods and "＋ Budget festlegen"; table Ausgabenkonto, Zeitraum, Budget, Ausgegeben, Stand (progress 160 px min with text), Rest, actions "Ändern" / "Entfernen" on the selected row.

**States:** monthly report · budgets · no budgets (empty state with "Budget festlegen").

**Behaviour:** only booked amounts; transfers between own accounts do not count; a reversed entry and its reversal cancel out. The month picker cannot go past the current month. Budgets: monthly ones for the chosen month, yearly ones for its year; sorted by the highest limit.

**Edge cases:** a month without entries shows zeros and "Keine Ausgaben im Dezember"; a budget over 100 % shows the negative rest; Anteil rounds to whole percent and the rows may not add up to exactly 100 % (the total row shows 100 %).

## 3. Phone (M8)

The PWA at 390 × 844 (iPhone size; it must also work from 360 px). Light and dark follow the system unless set in `P-SETTINGS`.

**Platform (M8-1):**
- `<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover, interactive-widget=resizes-content">`, never `user-scalable=no`.
- App frame `100dvh`; header `padding-top: env(safe-area-inset-top)`, tab bar and sheets `padding-bottom: env(safe-area-inset-bottom)`.
- `theme-color` per colour scheme (`--color-bg` light and dark).
- `-webkit-tap-highlight-color: transparent`, feedback with `:active`; hover only inside `@media (hover: hover) and (pointer: fine)`.
- `overscroll-behavior: none` on `html`, `contain` on lists and sheets.
- Inputs 16 px; `inputmode` and `enterkeyhint` as noted per screen.
- Every tap target at least 44 × 44 (`size-touch`).

**Frame:** header with the book switcher and the sync status in one row (`text-sm`), the large title (`text-2xl` 700) and optional search; scrolling content with padding 4 16 16 and gap 12; the tab bar Übersicht, Buchungen, Warteschlange, Einstellungen (active in `link`, badge on Warteschlange: `sync-pending` blue = waiting, `sync-rejected` red = rejected); the FAB "+" 56 px, 16 px above the tab bar, on Übersicht and Buchungen. Lists end with 88 px of space so the last row can scroll above the FAB. Sheets: grab handle, dangerous action on top, "Abbrechen" at the bottom in the thumb zone.

### P-LOGIN Anmeldung

**Sources:** `p-login.html` · `P-LOGIN-{light,dark}-2240.png` · M8-3.

**Layout:** logo, title "Bei SmartFi anmelden", the server host as info line, fields E-Mail, Passwort ("Anzeigen" as 44 px toggle inside), Gerätename; "Anmelden" as full width touch button at the bottom (above the keyboard when it is open); language switch "Deutsch · English" (two 44 px targets) at the top.

**States:** empty · typing the email · wrong password · missing input · signing in · server not reachable · device was logged out.

**Behaviour:** no server field: the server is the one the PWA was loaded from. The device name is prefilled with "iPhone" or "Android". After success the app goes to `P-DASH` and starts the first sync. After "device logged out" email and device name stay prefilled.

**Inputs:** email `type="email" autocapitalize="none" autocorrect="off" autocomplete="username" enterkeyhint="next"`; password `autocomplete="current-password" enterkeyhint="go"` (signs in).

### P-DASH Übersicht

**Sources:** `p-dash.html` · `P-DASH-{light,dark}-2240.png` · M8-4.

**Layout:** header; job warnings as one-line banners (tap opens the explanation as sheet); "Verfügbar" card with the touch segment of the range and the amount `text-3xl`; the card debt directly below (stays visible while the list scrolls); the list "Verfügbar je Konto"; the next payments.

**States:** online with a job warning · offline with "Offline · Stand 14:05" and 2 waiting entries (marked ↻) · not enough money (negative amount and "Zu wenig Geld am 28.12.") · book switcher sheet · no accounts (empty state: accounts are created on the desktop).

**Behaviour:** "Verfügbar" covers Girokonto and Bargeld up to the chosen day; the range stays until the app closes; "Datum …" tomorrow up to 366 days ahead. New books only on the desktop.

### P-QUICK Schnellbuchung

**Sources:** `p-quick.html` · `P-QUICK-{light,dark}-2240.png` · M8-5.

**Layout:** top bar "Abbrechen" and the type segment (Ausgabe, Einnahme, Umbuchung); big amount field (64 px, `inputmode="decimal"`, comma); Beschreibung with suggestions; the recent expense / income accounts as chips (44 px) and "Mehr …"; "Bezahlt mit" / "Auf Konto" / "Von" / "Nach"; Datum "Heute"; the action bar with "Speichern" at the bottom (`padding-bottom: calc(12px + env(safe-area-inset-bottom))`, above the keyboard when it is open).

**States:** typing the amount · filled in · description with a suggestion · transfer with the same account · offline with a missing amount · "Neu buchen" from the outbox (prefilled, with a note) · account search sheet · saved (toast, back to `P-DASH`).

**Behaviour:** at most 3 fields plus the account; the date is optional. A suggestion also sets the account and "Bezahlt mit". The type and the paying account are remembered. "Speichern" saves locally, puts the entry into the outbox and sends at once when online. Entries with more than 2 rows, corrections and new accounts are desktop only.

### P-OUTBOX Warteschlange

**Sources:** `p-outbox.html` · `P-OUTBOX-{light,dark}-2240.png` · M8-6.

**Layout:** header with "Jetzt senden" (disabled offline); waiting entries with "↻ wartet"; rejected entries with the reason and the row actions "Neu buchen" and "Verwerfen" (each 44 px high).

**States:** offline with 2 waiting · back online, sending ("Wird synchronisiert …") · 2 rejected · discard confirmation (sheet) · all sent (empty state).

**Behaviour:** every saved entry comes here first and has its own id (UUIDv7), so sending twice creates no duplicate. Sending happens when the app opens, when the connection comes back and every 5 minutes. "Neu buchen" opens `P-QUICK` with the old values; without a useful rebooking (already reversed) only "Verwerfen". The tab badge stays red until every rejected entry is handled.

### P-ENTRIES Buchungen

**Sources:** `p-entries.html` · `P-ENTRIES-{light,dark}-2240.png` · M8-7.

**Layout:** header with search (`enterkeyhint="search"`); entries grouped by day ("Heute, Di 22.12."); rows with description, accounts and number, amount on the right; at the end "Weitere 50 laden" (see 1.2).

**States:** list · end of the list · swipe left (action "Stornieren" 112 px) · reverse confirmation (sheet) · reversed (toast "Buchung #0142 storniert", 4 s, no undo) · search with results · long press on a reversal ("Ein Storno kann nicht storniert werden." and a link to the original) · no entries.

**Behaviour:** search in description, account, amount and number; newest first. 50 entries per load (`limit=50`, `offset`); the button names the rest when fewer remain; no automatic loading while scrolling. Swipe or long press shows "Stornieren", which always opens the confirmation; the reversal is booked with today's date, also for entries before the lock date; offline it goes into the outbox. Reversals, reversed and waiting entries offer no "Stornieren"; correcting is desktop only.

**Touch:** rows `touch-action: pan-y` so vertical scrolling stays with the browser.

### P-SETTINGS Einstellungen

**Sources:** `p-settings.html` · `P-SETTINGS-{light,dark}-2240.png` · M8-3.

**Layout:** grouped rows (44 px+): Sprache (Deutsch / English), Darstellung (System / Hell / Dunkel), "Jetzt synchronisieren" with the last sync time, the server and the device name as info; "Abmelden" at the end, set apart, in `negative`.

**States:** German · English · log out with waiting entries (warning sheet) · log out with everything sent (short confirmation) · offline (sync row disabled with "Offline · wird nachgeholt, sobald du online bist").

**Behaviour:** the language changes at once and only for this device (default: the phone's language, else German). "System" follows `prefers-color-scheme`; "Hell" / "Dunkel" set `data-theme` and `theme-color`. "Abmelden" logs out only this phone and deletes its local data; other devices are logged out on the desktop.
