/**
 * @file    dashboard.js
 * @brief   Dashboard rendering and logic for SmartFi
 * @author  Drazen Plavsic
 * @date    2026-06-12
 */

// debugging tool
// document.getElementById('debugging').innerHTML = `<pre>${JSON.stringify(orders, null, 2,)}</pre>`

let dashboardData = null;
let incomeExpenseChart = null;
let expensesCategoryChart = null;
let incomeCategoryChart = null;
let totalIncome = 0;
let totalExpenses = 0;
let totalBalance = 0;
let latestYear = 0;
let latestMonth = 0;
let futureStandingOrders = 0;
let openCreditCardExpenses = 0;
let expensesPerCategory = {};
let incomePerCategory = {};
let categoriesName = {};

const today = new Date();
const currentDay = today.getDate();
const currentMonth = today.getMonth() + 1;

window.initDashboard = function(data) {
    try {
        if(!data) return;
        dashboardData = typeof data === 'string' ? JSON.parse(data) : data;

        totalBalance = 0;
        totalIncome = 0;
        totalExpenses = 0;
        futureStandingOrders = 0;
        openCreditCardExpenses = 0;
        expensesPerCategory = {};
        incomePerCategory = {};
        categoriesName = {};

        const latest = getLatestMonth();
        latestYear = latest.latestYear;
        latestMonth = latest.latestMonth;

        mapCategoriesName();
        setTransactionsMetrics(latestYear, latestMonth);
        setTotalBalance();

        calculateFutureStandingOrders();
        calculateOpenCreditCardBalance();

        renderBalances();
        renderIncomeExpenseChart();
        renderTopCategories();
        renderStandingOrder();
        renderExpensesCategoryChart();
        renderIncomeCategoryChart();

    } catch (error) {
        document.getElementById('dashboard').innerHTML = `
            <div style="background: #da4453; color: white; padding: 20px; border-radius: 8px; margin-bottom: 20px;">
                <h2 style="margin-top: 0; font-size: 18px;">🚨 JavaScript Crash!</h2>
                <p>Das Dashboard ist an einer bestimmten Stelle abgestürzt:</p>
                <pre style="background: rgba(0,0,0,0.2); padding: 10px; border-radius: 4px; overflow-x: auto; font-size: 12px;">${error.name}: ${error.message}\n\n${error.stack}</pre>
            </div>
        `;
    }
};

function renderBalances() {
    document.getElementById('kpi-total-balance').textContent = `€ ${totalBalance.toFixed(2)}`;
    document.getElementById('kpi-total-income').textContent = `€ ${totalIncome.toFixed(2)}`;
    document.getElementById('kpi-total-expenses').textContent = `€ ${totalExpenses.toFixed(2)}`;

    const available = totalIncome - totalExpenses;
    document.getElementById('kpi-available-balance').textContent = `€ ${available.toFixed(2)}`;

    const monthText = latestMonth < 10 ? `0${latestMonth}` : `${latestMonth}`;
    document.getElementById('dashboard-month').textContent = `Data from ${monthText}/${latestYear}`;

    const predictedBalance = available - futureStandingOrders - openCreditCardExpenses;
    document.getElementById('kpi-predicted-balance').textContent = `€ ${predictedBalance.toFixed(2)}`;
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
incomeCategoryChart
function renderTopCategories() {
    let categoryArray = Object.entries(expensesPerCategory);
    categoryArray.sort((a, b) => b[1] - a[1]);
    let topFive = categoryArray.slice(0, 5);

    const container = document.getElementById('top-categories-container');
    container.innerHTML = "";

    for (const item of topFive){
        const catId = parseInt(item[0], 10);
        const amount = item[1];
        const name = categoriesName[catId] || "Unknown Category";

        let budget = null;
        if (dashboardData.budgets) {
            budget = dashboardData.budgets.find(b => b.categoryId === catId);
        }

        const limit = budget ? budget.limit : 0;

        const categoryDiv = document.createElement('div');
        categoryDiv.style.marginBottom = "12px";

        let innerHTML = `
            <div style="display: flex; justify-content: space-between; font-size: 13px; margin-bottom: 4px;">
                <span style="font-weight: 500;">${name}</span>
                <span>€ ${amount.toFixed(2)}</span>
            </div>
        `;

        let percentage = 0;
        if (limit > 0) {
            percentage = (amount / limit) * 100;
        } else if (amount > 0) {
            percentage = 100;
        }

        let barWidth = percentage > 100 ? 100 : percentage;
        let isOverBudget = percentage >= 100 || limit === 0;
        let barColor = isOverBudget ? 'var(--kde-negative)' : 'var(--kde-highlight)';
        let textColor = isOverBudget ? 'var(--kde-negative)' : 'var(--kde-text-inactive)';
        let percentageText = limit > 0 ? percentage.toFixed(0) : ">100";
        innerHTML += `
            <div class="kprogress" style="height: 4px; background: rgba(0,0,0,0.1); border-radius: 2px; overflow: hidden; margin-bottom: 2px;">
                <div class="kprogress-fill" style="width: ${barWidth}%; background: ${barColor}; height: 100%; transition: width 0.3s ease;"></div>
            </div>
            <div style="font-size: 10px; color: ${textColor}; text-align: right;">
                ${percentageText}% of € ${limit.toFixed(2)}
            </div>
        `;
        categoryDiv.innerHTML = innerHTML;
        container.appendChild(categoryDiv);
    }
}

function renderStandingOrder() {
    const container = document.getElementById('standing-orders-container');

    if (!dashboardData.standing_orders || dashboardData.standing_orders.length === 0) {
        container.innerHTML = `<p style="color:var(--kde-text-inactive); font-size: 12px; text-align: center; padding: 12px 0;">No pending orders for this month.</p>`;
        return;
    }
    let orders = [...dashboardData.standing_orders];
    orders.sort((a, b) => a.billing_day - b.billing_day);

    let html = `
        <table class="ktable">
            <thead>
                <tr>
                    <th style="width: 60px;">Day</th>
                    <th>Description</th>
                    <th style="width: 100px;">Status</th>
                    <th style="text-align: right; width: 120px;">Amount</th>
                </tr>
            </thead>
            <tbody>
    `;
    for (const sto of orders) {
        const isPending = sto.billing_day > currentDay;
        const statusText = isPending ? "Pending" : "Paid";

        const badgeClass = isPending ? "sb-neutral" : "sb-positive";
        const amountColor = isPending ? "var(--kde-text)" : "var(--kde-text-disabled)";

        html += `
            <tr>
                <td style="color: var(--kde-text-inactive);">${sto.billing_day}.</td>
                <td style="font-weight: 500;">${sto.description}</td>
                <td><span class="status-badge ${badgeClass}">${statusText}</span></td>
                <td style="text-align: right; color: ${amountColor};">€ ${sto.amount.toFixed(2)}</td>
            </tr>
        `;
    }
    html += `
            </tbody>
        </table>
    `;
    container.innerHTML = html;
}

function renderExpensesCategoryChart() {
	if(!expensesPerCategory || Object.keys(expensesPerCategory).length === 0) return;
	if(expensesCategoryChart != null) { expensesCategoryChart.destroy() };

	const ctx = document.getElementById('expensesCategoryChart').getContext('2d');

    let labelsExp = [];
    let dataExp = [];

    for (const item of Object.entries(expensesPerCategory)){
        const catId = parseInt(item[0], 10);
        const amount = item[1];
        const name = categoriesName[catId] || "Unknown Category"
        labelsExp.push(name);
        dataExp.push(amount);
    }

	incomeExpenseChart = new Chart(ctx, {
        type: 'bar',
        data: {
            labels: labelsExp,
            datasets: [{
                data: dataExp,
                backgroundColor: [
                    '#27ae60',
                    '#da4453'
                ]
            }]
        },
        options: {
            indexAxis: 'y',
        }
    });
}

function renderIncomeCategoryChart() {
	if(!incomePerCategory || Object.keys(incomePerCategory).length === 0) return;
	if(incomeCategoryChart != null) { incomeCategoryChart.destroy() };

	const ctx = document.getElementById('incomeCategoryChart').getContext('2d');

    let labelsExp = [];
    let dataExp = [];

    for (const item of Object.entries(incomePerCategory)){
        const catId = parseInt(item[0], 10);
        const amount = item[1];
        const name = categoriesName[catId] || "Unknown Category"
        labelsExp.push(name);
        dataExp.push(amount);
    }

	incomeExpenseChart = new Chart(ctx, {
        type: 'bar',
        data: {
            labels: labelsExp,
            datasets: [{
                data: dataExp,
                backgroundColor: [
                    '#27ae60',
                    '#da4453'
                ]
            }]
        },
        options: {
            indexAxis: 'y',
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
				const amount = Math.abs(trans.amount);
                const catId = trans.categoryId;
                if (trans.type === "Income" || trans.type === "income") {
                    totalIncome += trans.amount;
					if(incomePerCategory[catId] === undefined) {
						incomePerCategory[catId] = amount;
					} else {
						incomePerCategory[catId] += amount;
					}
                } else {
                    totalExpenses += Math.abs(trans.amount);
					if(expensesPerCategory[catId] === undefined) {
						expensesPerCategory[catId] = amount;
					} else {
						expensesPerCategory[catId] += amount;
					}
                }
            }
        }
    }
}

function mapCategoriesName() {
	if(dashboardData.categories) {
		for(const cat of dashboardData.categories) {
			categoriesName[cat._id] = cat.name;
		}
	}
}

function calculateFutureStandingOrders() {
    if(dashboardData.standing_orders){
        for(const sto of dashboardData.standing_orders) {
            if(sto.billing_day > currentDay) {
                futureStandingOrders += sto.amount;
            }
        }
    }
}

function calculateOpenCreditCardBalance() {
    if(dashboardData.credit_cards){
        for(const cc of dashboardData.credit_cards) {
            if(cc.billing_day > currentDay) {
                openCreditCardExpenses += cc.current_balance;
            }
        }
    }
}
















