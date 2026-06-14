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

window.initTransactions = function(data) {
    try {
        if(!data) return;
        transactionsData = typeof data === 'string' ? JSON.parse(data) : data;

        mapCatName();
        mapAccounttName();
        buildAllTransactions();

        renderTransactionsLists();
		document.getElementById('tr-debugging').innerHTML = `<pre>${JSON.stringify(allTransactions, null, 2,)}</pre>`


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
    let html = ``;
    for(const trans of allTransactions) {
        html += `
            <tr>
                <td>${trans.date}</td>
                <td>${trans.comment}</td>
                <td>${trans.categoryName}</td>
                <td>${trans.fromAccountName}</td>
                <td>${trans.toAccountName}</td>
                <td>${trans.amount}</td>
                <td>${trans.type}</td>
                <td><button>Edit</button> <button>Delete</button></td>
            </tr>
        `;
    }
    container.innerHTML = html;
}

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
