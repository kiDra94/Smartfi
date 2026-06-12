/**
 * @file    dashboard.js
 * @brief   Dashboard rendering and logic for SmartFi
 * @author  Drazen Plavsic
 * @date    2026-06-12
 */

let dashboardData = null;
let incomeExpenseChart = null;
let totalIncome = 0;
let totalExpenses = 0;
let totalBalance = 0;
let latestYear = 0;
let latestMonth = 0;
let expensesPerCategory = {};
let incomePerCategory = {};

window.initDashboard = function(data) {
	if(!data) return;
    dashboardData = data;
	const latest = getLatestMonth();
    latestYear = latest.latestYear;
    latestMonth = latest.latestMonth;

	setTransactionsMetrics(latestYear, latestMonth);
	let totalBalance = setTotalBalance();
	let expensesPerCategory = {};
	let incomePerCategory = {};

    renderBalances();
    renderIncomeExpenseChart();
    // renderTopCategories();
    // renderBudgetProgress();
};

function renderBalances() {
    document.getElementById('kpi-total-balance').textContent = `€ ${totalBalance.toFixed(2)}`;
    document.getElementById('kpi-total-income').textContent = `€ ${totalIncome.toFixed(2)}`;
    document.getElementById('kpi-total-expenses').textContent = `€ ${totalExpenses.toFixed(2)}`;

    const available = totalIncome - totalExpenses;
    document.getElementById('kpi-available-balance').textContent = `€ ${available.toFixed(2)}`;

    const monthText = latestMonth < 10 ? `0${latestMonth}` : `${latestMonth}`;
    document.getElementById('dashboard-month').textContent = `Data from ${monthText}/${latestYear}`;
}

function renderIncomeExpenseChart() {
	if(totalIncome === 0 && totalExpenses === 0) return;
	if(incomeExpenseChart != null) { incomeExpenseChart.destroy() };

	const ctx = document.getElementById('incomeExpenseChart').getContext('2d');

	incomeExpenseChart = new Chart(ctx, {
        type: 'doughnut',
        data: {
            labels: ['Income', 'Expenses'],
            datasets: [{
                data: [totalIncome, totalExpenses],
                backgroundColor: [
                    '#27ae60',
                    '#da4453'
                ]
            }]
        },
        options: {
            responsive: true,
            maintainAspectRatio: false
        }
    });
}

/*
 * HELPER FUNCTIONS
*/

function setTotalBalance() {
    for(const acc of dashboardData.accounts) {
        totalBalance += acc.balance;
    }
}

function getLatestMonth() {
    let latestYear = 0;
    let latestMonth = 0;

    if(dashboardData.transactions && dashboardData.transactions.length > 0) {
        for(const trans of dashboardData.transactions) {
            const dateParts = trans.date.split('-');
            const year = parseInt(dateParts[0], 10);
            const month = parseInt(dateParts[1], 10);

            if(year > latestYear || (year === latestYear && month > latestMonth)) {
                latestMonth = month;
                latestYear = year;
            }
        }
    }
    return { latestYear, latestMonth };
}

function setTransactionsMetrics(latestYear, latestMonth) {
    if (dashboardData.transactions) {
        for (const trans of dashboardData.transactions) {
            const dateParts = trans.date.split('-');
            const transYear = parseInt(dateParts[0], 10);
            const transMonth = parseInt(dateParts[1], 10);

            if (transYear === latestYear && transMonth === latestMonth) {
                if (trans.type === "Income" || trans.type === "income") {
                    totalIncome += trans.amount;
					let catId = trans.categoryId;
					if(incomePerCategory[catId] === undefined) {
						incomePerCategory[catId] = trans.amount;
					} else {
						incomePerCategory[catId] += trans.amount;
					}
                } else {
                    totalExpenses += Math.abs(trans.amount);
					let catId = trans.categoryId;
					if(expensesPerCategory[catId] === undefined) {
						expensesPerCategory[catId] = trans.amount;
					} else {
						expensesPerCategory[catId] += trans.amount;
					}
                }
            }
        }
    }
}
