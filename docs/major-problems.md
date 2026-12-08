# SmartFi – Major Problems

Analysis of the `development` branch (as of commit `98c80ed`).
The goal is a desktop app for Debian that tracks personal spending using
**double-entry bookkeeping (doppelte Buchhaltung)**. This list covers only the
problems that stop the app from reaching that goal or that put your data at risk.

---

## 1. The app does not do double-entry bookkeeping

The data model is a single-entry "income/expense list" that has accounts attached:

```cpp
struct Transaction {
    std::string type;   // "Income" / "Expense"
    int categoryId;
    double amount;
    int from_account;
    int to_account;     // 0 = "none"
};
```

- **Categories are not accounts.** In double-entry bookkeeping, "Groceries" or
  "Salary" are accounts (expense/income accounts) just like "Bank" or "Wallet".
  Here they are a separate `Category` table, so a booking never has two sides.
- **No debit/credit (Soll/Haben).** No posting is ever checked against the rule
  that the sum of debits equals the sum of credits. Nothing makes the books balance.
- **No account types.** `Account` has no notion of Asset / Liability / Equity /
  Income / Expense. A credit card (a liability) is a separate struct
  (`CreditCard.current_balance`) and is not part of the ledger.
- **Transfers are impossible.** You can't move money from Bank to Wallet. An
  "Expense" only uses `from_account`, and an "Income" only uses `to_account`.
  This shows in `mockdb.json`: the **Wallet balance is −5 437.49 €**, because
  cash withdrawals can't be recorded as transfers.
- **No opening balance booking.** An account's starting balance is typed straight
  into `Account.balance` instead of being booked against an equity account
  (Eröffnungsbilanz).

**Direction:** Replace `Transaction` with a journal entry
(`JournalEntry { id, date, text, postings[] }`, `Posting { accountId, amount }`,
where the postings sum to 0). Make categories into accounts of type
Income or Expense. Calculate every balance from the postings.

---

## 2. Account balances are stored and updated by hand, so they drift

`Account.balance` is stored in the JSON file and changed by hand in only one place
(creating a new transaction in `SmartfiToolBar::openTransactionDialog`):

| Action                                         | Balance updated? |
|------------------------------------------------|------------------|
| New transaction                                | yes              |
| **Edit** transaction (amount/account/type)     | **no**           |
| **Delete** transaction                         | **no**           |
| Standing order booked automatically (`ProcessStandingOrders`) | **no** |
| Edit account → balance field overwrites the value | yes, without any booking |
| "Income" with *To Account* = "None" (the dialog default) | **lost**, because it is added to account 0 |
| "Expense" with a *To Account* selected         | the target account is ignored |

Each of these makes the stored balance disagree with the transactions, and
nothing ever recalculates it. The dashboard repeats the same mistake in JS:
`addSingleTransactionDashboard` changes `totalBalance` step by step, and edits
and deletes never reach the dashboard.

**Direction:** Don't store balances. Calculate them from the ledger. This one
change fixes the whole table.

---

## 3. Real data can be lost or overwritten

- **A corrupt file is wiped at startup.** If `load()` fails (for example, a JSON
  syntax error), it falls back to an empty `DB_Data`. Then
  `ProcessStandingOrders()` sees an empty `last_run_date` and calls `save()`
  straight away. The broken file, which could still be repaired, is replaced by
  an empty database.
- **Saving is not atomic.** `save()` opens the real file with `std::ofstream`,
  which empties it first, and then writes into it. If the app crashes or the
  power goes out during the write, you're left with a half-written or empty file.
  There is no backup either.
  → Write to `file.tmp` and then `rename()` it over the real file, and keep a
  rolling `.bak` copy.
- **The working data is the mock file in the build folder.** `app.cpp` opens
  `"mockdb.json"` relative to the *current working directory*, and CMake runs
  `file(COPY src/mockdb.json ...)` every time it configures. So:
  - running cmake again can **overwrite your real bookings** with the mock data;
  - starting the binary from another directory quietly creates a new, empty
    database;
  - `rm -rf build` deletes all your data.

  → Store user data in `~/.local/share/smartfi/` (XDG, use
  `wxStandardPaths::GetUserDataDir()`), and seed it from the mock file only
  when you explicitly ask for that.
- **Fields are silently dropped on save.** The accounts in `mockdb.json` have
  `openning_date` and `is_fav`, but the `Account` struct (and
  `NLOHMANN_DEFINE_TYPE_...`) doesn't know these fields. They disappear on the
  first `save()`. `Account.category` is in the struct but not in the data.

---

## 4. Money is stored as `double`

All amounts are `double` (C++) and JS `Number`. The rounding error is already
visible: the Wallet balance recalculated from the mock transactions is
`-5437.489999999999`. Bookkeeping needs exact sums, and double-entry
specifically needs `debits − credits == 0` to hold exactly.

**Direction:** Store amounts as **integer cents** (`int64_t`), both in JSON and
in memory, and format them only for display.

---

## 5. There is no logic layer. Business rules live in the UI (twice)

- `src/logic/smartfi_logic.cpp` / `.hpp` / `_test.cpp` are **empty**.
- Creating, editing and deleting bookings, and updating balances, is done inside
  `SmartfiToolBar` (a widget class). The WebView reaches it through
  `static_cast<SmartfiToolBar*>(mainFrame->GetToolBar())`.
- The financial numbers (total balance, income/expense of the month, predicted
  balance) are calculated **again in JavaScript** (`dashboard.js`), with
  different rules from the C++ side.
- The only tests check JSON loading (`db_test.cpp`). There are no tests for
  any bookkeeping rule.

The result: no single place defines what a booking is or what a balance is, so
the double-entry rules from section 1 have nowhere to live and nothing to test them.

**Direction:** Add a `Ledger` / service class in `src/logic` that:

- handles every write (`book()`, `reverse()`, `transfer()`);
- checks that each booking balances;
- calculates balances and reports.

The UI (toolbar, dialogs, WebView bridge) only calls that class, and JS only
displays the numbers C++ sends it. Write Catch2 tests for the ledger.

---

## 6. Dashboard numbers are misleading

Taken from `dashboard.js`:

- "Income/Expenses" use the **latest month that has data**, not the current
  month. So if you haven't booked anything yet this month, it shows the
  previous month.
- "Available" = income − expenses of that month. It has nothing to do with the
  money actually in your accounts.
- "Predicted balance" starts from that "available" value, not from the real
  account balances.
- Standing orders count as "future" whenever `billing_day > today`, even when
  they are `active: false`.
- A credit card's `current_balance` is a manually maintained number and is not
  connected to any transactions.

Once balances come from a real ledger (sections 1, 2 and 5), these numbers
should be calculated in C++ and sent to the page ready to display.

---

## Suggested order of work

1. Protect the data (section 3): use an XDG data path, atomic save with a
   backup, and never save after a failed load.
2. Store money as integer cents (section 4).
3. Build the ledger model and logic class with tests (sections 1 and 5).
4. Calculate balances and dashboard numbers from the ledger, and remove stored
   balances (sections 2 and 6).
5. Change the dialogs to work with postings (from account → to account), with
   transfers built in.
