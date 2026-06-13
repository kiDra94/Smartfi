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

window.initTransactions = function(data) {
    try {
        if(!data) return;
        transactionsData = typeof data === 'string' ? JSON.parse(data) : data;
		document.getElementById('tr-debugging').innerHTML = `<pre>${JSON.stringify(transactionsData, null, 2,)}</pre>`


    } catch (error) {
        document.getElementById('transactions').innerHTML = `
            <div style="background: #da4453; color: white; padding: 20px; border-radius: 8px; margin-bottom: 20px;">
                <h2 style="margin-top: 0; font-size: 18px;">🚨 JavaScript Crash!</h2>
                <p>Das Dashboard ist an einer bestimmten Stelle abgestürzt:</p>
                <pre style="background: rgba(0,0,0,0.2); padding: 10px; border-radius: 4px; overflow-x: auto; font-size: 12px;">${error.name}: ${error.message}\n\n${error.stack}</pre>
            </div>
        `;
    }
};
