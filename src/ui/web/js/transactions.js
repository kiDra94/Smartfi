/**
 * @file    transactions.js
 * @brief   Transactionslist for SmartFi
 * @author  Drazen Plavsic
 * @date    2026-06-13
 */

// debugging tool
// document.getElementById('debugging').innerHTML = `<pre>${JSON.stringify(orders, null, 2,)}</pre>`

const todayT = new Date();
const currentDayT = todayT.getDate();
const currentMonthT = todayT.getMonth() + 1;

let transactionsData = null;
let allTransactions = [];
let categoriesMap = {};
let accountMap = {};

let currentSortColumn = null;
let currentSortDirection = "asc";

let activeFilters = {
    category: "",
    month: "",
    account: "",
    type: ""
};
let filterListenersAttached = false;

window.initTransactions = function(data) {
    try {
        if(!data) return;
        transactionsData = typeof data === 'string' ? JSON.parse(data) : data;

        mapCatName();
        mapAccounttName();
        buildAllTransactions();

        populateFilterDropdowns();
        if (!filterListenersAttached) {
            setupFilterListeners();
            filterListenersAttached = true;
        }

        renderTransactionsLists();
		//document.getElementById('tr-debugging').innerHTML = `<pre>${JSON.stringify(allTransactions, null, 2,)}</pre>`


    } catch (error) {
        document.getElementById('transactions').innerHTML = `
            <div style="background: #da4453; color: white; padding: 20px; border-radius: 8px; margin-bottom: 20px;">
                <h2 style="margin-top: 0; font-size: 18px;">🚨 JavaScript Crash!</h2>
                <p>Die Transactions ist an einer bestimmten Stelle abgestürzt:</p>
                <pre style="background: rgba(0,0,0,0.2); padding: 10px; border-radius: 4px; overflow-x: auto; font-size: 12px;">${error.name}: ${error.message}\n\n${error.stack}</pre>
            </div>
        `;
    }
};


function renderTransactionsLists() {
    if (!allTransactions || Object.keys(allTransactions).length === 0) return;
    const container = document.getElementById('tx-body');

    const filtered = getFilteredTransactions();
    if (!filtered || filtered.length === 0) {
        container.innerHTML = `
            <tr>
                <td colspan="8" style="text-align: center; color: var(--kde-text-inactive, #888); padding: 32px; font-size: 13px;">
                    No transactions match the selected filters.
                </td>
            </tr>
        `;
        return;
    }

    let html = ``;
    for(const trans of filtered) {
        html += `
            <tr>
                <td>${trans.date}</td>
                <td>${trans.comment || "-"}</td>
                <td>${trans.categoryName}</td>
                <td>${trans.fromAccountName}</td>
                <td>${trans.toAccountName}</td>
                <td style="text-align: right; font-variant-numeric: tabular-nums;">
                    € ${Number(trans.amount).toFixed(2)}
                </td>
                <td>
                    <span style="
                        display: inline-block;
                        min-width: 74px;
                        text-align: center;
                        padding: 4px 10px;
                        border-radius: 999px;
                        font-size: 11px;
                        font-weight: 600;
                        letter-spacing: 0.2px;
                        color: ${trans.type === 'Income' ? '#1f6f43' : '#8f2d38'};
                        background: ${trans.type === 'Income' ? 'rgba(39, 174, 96, 0.14)' : 'rgba(218, 68, 83, 0.14)'};
                        border: 1px solid ${trans.type === 'Income' ? 'rgba(39, 174, 96, 0.28)' : 'rgba(218, 68, 83, 0.28)'};
                    ">
                        ${trans.type}
                    </span>
                </td>
                <td>
                    <div style="display: flex; gap: 6px; align-items: center; white-space: nowrap;">
                        <button data-id="${trans._id}" onclick="editTransaction(this)" style="
                            padding: 5px 10px;
                            border: 1px solid rgba(0,0,0,0.14);
                            border-radius: 6px;
                            background: #f2f2f2;
                            color: #222;
                            font-size: 12px;
                            font-weight: 500;
                            cursor: pointer;
                        ">Edit</button>
                        <button data-id="${trans._id}" onclick="deleteTransaction(this)" style="
                            padding: 5px 10px;
                            border: 1px solid rgba(218, 68, 83, 0.28);
                            border-radius: 6px;
                            background: rgba(218, 68, 83, 0.10);
                            color: #8f2d38;
                            font-size: 12px;
                            font-weight: 500;
                            cursor: pointer;
                        ">Delete</button>
                    </div>
                </td>
            </tr>
        `;
    }
    container.innerHTML = html;
}

/*
 * UPDATE FUNCTIONs
 */

window.addSingleTransaction = function(trans) {
    const formattedTx = {
        ...trans,
        categoryName: categoriesMap[trans.categoryId] || "Unknown Category",
        fromAccountName: accountMap[trans.from_account] || "Unknown From Account",
        toAccountName: accountMap[trans.to_account] || "Unknown To Account"
    };

    allTransactions.push(formattedTx);
    populateFilterDropdowns();

    if (currentSortColumn) {
        const currentDir = currentSortDirection;
        currentSortDirection = currentDir === "asc" ? "desc" : "asc";
        let colIndex = 0;
        switch(currentSortColumn) {
            case "date": colIndex = 0; break;
            case "comment": colIndex = 1; break;
            case "categoryName": colIndex = 2; break;
            case "toAccountName": colIndex = 3; break;
            case "fromAccountName": colIndex = 4; break;
            case "amount": colIndex = 5; break;
            case "type": colIndex = 6; break;
        }
        sortTable(colIndex);
    } else {
        renderTransactionsLists();
    }
};

window.addSingleAccount = function(acc) {
    accountMap[acc._id] = acc.name;
    populateFilterDropdowns();
};

/*
 * HELPER FUNCTIONS
*/

function mapCatName() {
	if(dashboardData.categories) {
		for(const cat of dashboardData.categories) {
			categoriesMap[cat._id] = cat.name;
		}
	}
}

function mapAccounttName() {
	if(transactionsData.accounts) {
		for(const acc of transactionsData.accounts) {
			accountMap[acc._id] = acc.name;
		}
	}
}

function buildAllTransactions() {
    if (transactionsData.transactions) {
        allTransactions = transactionsData.transactions.map(trans => {
            const catId = trans.categoryId;
            const fromAccId = trans.from_account;
            const toAccId = trans.to_account;

            return {
                ...trans,
                categoryName: categoriesMap[catId] || "Unknown Category",
                fromAccountName: accountMap[fromAccId] || "Unknown From Account",
                toAccountName: accountMap[toAccId] || "Unknown To Account"
            };
        });
    }
}

function sortTable(columnIndex) {
    let field = "";

    switch (columnIndex) {
        case 0:
            field = "date";
            break;
        case 1:
            field = "comment";
            break;
        case 2:
            field = "categoryName";
            break;
        case 3:
            field = "toAccountName";
            break;
        case 4:
            field = "fromAccountName";
            break;
        case 5:
            field = "amount";
            break;
        case 6:
            field = "type";
            break;
        default:
            return;
    }

    if (currentSortColumn === field) {
        currentSortDirection = currentSortDirection === "asc" ? "desc" : "asc";
    } else {
        currentSortColumn = field;
        currentSortDirection = "asc";
    }

    allTransactions.sort((a, b) => {
        let result = 0;

        if (field === "amount") {
            result = a.amount - b.amount;
        } else if (field === "date") {
            result = a.date.localeCompare(b.date);
        } else {
            result = (a[field] || "").localeCompare(b[field] || "");
        }

        return currentSortDirection === "asc" ? result : -result;
    });

    renderTransactionsLists();
}

function populateFilterDropdowns() {
    const catSelect = document.getElementById('filter-category');
    if (catSelect) {
        const savedCat = catSelect.value;
        const catNames = Object.values(categoriesMap).sort((a, b) => a.localeCompare(b));
        catSelect.innerHTML = '<option value="">All</option>';
        for (const name of catNames) {
            const opt = document.createElement('option');
            opt.value = name;
            opt.textContent = name;
            catSelect.appendChild(opt);
        }
        if (savedCat) catSelect.value = savedCat;
    }

    const monthSelect = document.getElementById('filter-month');
    if (monthSelect) {
        const savedMonth = monthSelect.value;
        const monthsSet = new Set();
        for (const trans of allTransactions) {
            if (trans.date && trans.date.length >= 7) {
                monthsSet.add(trans.date.substring(0, 7)); // "YYYY-MM"
            }
        }
        const sortedMonths = Array.from(monthsSet).sort().reverse();
        monthSelect.innerHTML = '<option value="">All</option>';
        for (const ym of sortedMonths) {
            const [year, month] = ym.split('-');
            const label = new Date(parseInt(year), parseInt(month) - 1, 1)
                .toLocaleString('default', { month: 'long', year: 'numeric' });
            const opt = document.createElement('option');
            opt.value = ym;
            opt.textContent = label;
            monthSelect.appendChild(opt);
        }
        if (savedMonth) monthSelect.value = savedMonth;
    }

    const accSelect = document.getElementById('filter-account');
    if (accSelect) {
        const savedAcc = accSelect.value;
        const accNames = Object.values(accountMap).sort((a, b) => a.localeCompare(b));
        accSelect.innerHTML = '<option value="">All</option>';
        for (const name of accNames) {
            const opt = document.createElement('option');
            opt.value = name;
            opt.textContent = name;
            accSelect.appendChild(opt);
        }
        if (savedAcc) accSelect.value = savedAcc;
    }
}

function setupFilterListeners() {
    const filterIds = ['filter-category', 'filter-month', 'filter-account', 'filter-type'];
    for (const id of filterIds) {
        const el = document.getElementById(id);
        if (!el) continue;
        const filterKey = id.replace('filter-', '');
        el.addEventListener('change', function() {
            activeFilters[filterKey] = this.value;
            renderTransactionsLists();
        });
    }
}


function getFilteredTransactions() {
    return allTransactions.filter(trans => {
        if (activeFilters.category && trans.categoryName !== activeFilters.category) {
            return false;
        }
        if (activeFilters.month) {
            if (!trans.date || !trans.date.startsWith(activeFilters.month)) {
                return false;
            }
        }
        if (activeFilters.account) {
            const matchFrom = trans.fromAccountName === activeFilters.account;
            const matchTo   = trans.toAccountName   === activeFilters.account;
            if (!matchFrom && !matchTo) return false;
        }
        if (activeFilters.type && trans.type !== activeFilters.type) {
            return false;
        }

        return true;
    });
}
