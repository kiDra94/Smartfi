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
let futureStandingOrders = 0;
let openCreditCardExpenses = 0;
let expensesPerCategory = {};
let incomePerCategory = {};
let categoriesName = {};

const today = new Date();
const currentDay = today.getDate();
const currentMonth = today.getMonth() + 1;

window.initDashboard = function(data) {
	if(!data) return;
    dashboardData = data;

	totalBalance = 0;
	totalIncome = 0;
	totalExpenses = 0;;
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
    // debug tool !
	// document.getElementById('top-categories-container').innerHTML =
 //    `<pre>${JSON.stringify(dashboardData.categories, null, 2)}</pre>`;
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
            if(sto.day_of_month > currentDay) {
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

















