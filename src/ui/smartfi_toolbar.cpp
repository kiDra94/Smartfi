/**
 * @file    smartfi_toolbar.cpp
 * @brief   Tool bar for SmartFi - Implementation
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */
#include "smartfi_toolbar.hpp"
#include <wx/artprov.h>
#include <wx/wx.h>
#include <algorithm>
#include <vector>
#include "smartfi_dialog.hpp"
#include "smartfi_dialog_category.hpp"
#include "smartfi_dialog_transaction.hpp"
#include "smartfi_dialog_standing_orders.hpp"
#include "smartfi_ui.hpp"

enum ToolID { TransactionTool = 1, StandingOrderTool, AccountTool };

SmartfiToolBar::SmartfiToolBar(wxFrame* parent) : wxToolBar(parent, wxID_ANY) {

    AddTool(static_cast<int>(ToolID::TransactionTool), "New Transaction",
            wxArtProvider::GetBitmap(wxART_REPORT_VIEW), "Add new transaction");
    AddTool(static_cast<int>(ToolID::StandingOrderTool), "New Standing Order",
            wxArtProvider::GetBitmap(wxART_EXECUTABLE_FILE), "Add new standing order");
    AddTool(static_cast<int>(ToolID::AccountTool), "New Account",
            wxArtProvider::GetBitmap(wxART_LIST_VIEW), "Add new account");
    Realize();

    Bind(wxEVT_TOOL, &SmartfiToolBar::onNewAccount, this,
         static_cast<int>(ToolID::AccountTool));
    Bind(wxEVT_TOOL, &SmartfiToolBar::onNewTransaction, this,
         static_cast<int>(ToolID::TransactionTool));
    Bind(wxEVT_TOOL, &SmartfiToolBar::onNewStandingOrder, this,
         static_cast<int>(ToolID::StandingOrderTool));
}

void SmartfiToolBar::onNewAccount(wxCommandEvent& event) {
    openAccountDialog(-1);
    // testing delete:
    // deleteAccount(3);
};

void SmartfiToolBar::onNewTransaction(wxCommandEvent& event) {
    openTransactionDialog(-1);
};

void SmartfiToolBar::onNewStandingOrder(wxCommandEvent& event) {
    openStandingOrderDialog(-1);
}

void SmartfiToolBar::openAccountDialog(int accountId) {
    SmartfiUI* mainFrame = static_cast<SmartfiUI*>(GetParent());
    Database& db = mainFrame->getData();
    Account* accountToEdit = nullptr;

    if (accountId != -1) {
        for (auto& acc : db.getMutableData().accounts) {
            if (acc._id == accountId) {
                accountToEdit = &acc;
                break;
            }
        }
    }

    SmartfiDialog dialog(this, accountToEdit);
    if (dialog.ShowModal() == wxID_OK) {
        if (accountToEdit != nullptr) {
            accountToEdit->name = dialog.GetDesc().ToStdString();
            accountToEdit->category = dialog.GetCategory().ToStdString();
            accountToEdit->balance = dialog.GetAmount();

            wxMessageBox("Account changes saved!", "Success",
                         wxOK | wxICON_INFORMATION);
        } else {
            Account newAccount;
            newAccount._id = db.getNextId("accounts");
            newAccount.name = dialog.GetDesc();
            newAccount.category = dialog.GetCategory();
            newAccount.balance = dialog.GetAmount();
            wxMessageBox("New account saved!", "About Nothing",
                         wxOK | wxICON_INFORMATION);
            db.getMutableData().accounts.push_back(newAccount);
        }
        db.save();
    }
}

void SmartfiToolBar::openTransactionDialog(int transactionId)  {
    SmartfiUI* mainFrame = static_cast<SmartfiUI*>(GetParent());
    Database& db = mainFrame->getData();
    Transaction* transactionToEdit = nullptr;

    if (transactionId != -1) {
        for (auto& trans : db.getMutableData().transactions) {
            if (trans._id == transactionId) {
                transactionToEdit = &trans;
                break;
            }
        }
    }

    SmartfiDialogTransaction dialog(this, db, transactionToEdit);
    if (dialog.ShowModal() == wxID_OK) {
        if (transactionToEdit != nullptr) {
            transactionToEdit->date = dialog.GetDate();
            transactionToEdit->type = dialog.GetType();
            transactionToEdit->categoryId = dialog.GetCategoryId();
            transactionToEdit->amount = dialog.GetAmount();
            transactionToEdit->comment = dialog.GetComment();
            transactionToEdit->from_account = dialog.GetFromAcc();
            transactionToEdit->to_account = dialog.GetToAcc();

            wxMessageBox("Transaction changes saved!", "Success",
                         wxOK | wxICON_INFORMATION);
        } else {
            Transaction newTransaction;
            newTransaction._id = db.getNextId("transactions");
            newTransaction.date = dialog.GetDate();
            newTransaction.type = dialog.GetType();
            newTransaction.categoryId = dialog.GetCategoryId();
            newTransaction.amount = dialog.GetAmount();
            newTransaction.comment = dialog.GetComment();
            newTransaction.from_account = dialog.GetFromAcc();
            newTransaction.to_account = dialog.GetToAcc();
            wxMessageBox("New transaction saved!", "About Nothing",
                         wxOK | wxICON_INFORMATION);
            db.getMutableData().transactions.push_back(newTransaction);
        }
        db.save();
    }
}

void SmartfiToolBar::openStandingOrderDialog(int standingOrderId)  {
    SmartfiUI* mainFrame = static_cast<SmartfiUI*>(GetParent());
    Database& db = mainFrame->getData();
    StandingOrder* standingOrderToEdit = nullptr;

    if (standingOrderId != -1) {
        for (auto& stand : db.getMutableData().standing_orders) {
            if (stand._id == standingOrderId) {
                standingOrderToEdit = &stand;
                break;
            }
        }
    }

    SmartfiDialogStandingOrder dialog(this, db, transactionToEdit);
    if (dialog.ShowModal() == wxID_OK) {
        if (transactionToEdit != nullptr) {
            transactionToEdit->date = dialog.GetDate();
            transactionToEdit->type = dialog.GetType();
            transactionToEdit->categoryId = dialog.GetCategoryId();
            transactionToEdit->amount = dialog.GetAmount();
            transactionToEdit->comment = dialog.GetComment();
            transactionToEdit->from_account = dialog.GetFromAcc();
            transactionToEdit->to_account = dialog.GetToAcc();

            wxMessageBox("Transaction changes saved!", "Success",
                         wxOK | wxICON_INFORMATION);
        } else {
            Transaction newTransaction;
            newTransaction._id = db.getNextId("transactions");
            newTransaction.date = dialog.GetDate();
            newTransaction.type = dialog.GetType();
            newTransaction.categoryId = dialog.GetCategoryId();
            newTransaction.amount = dialog.GetAmount();
            newTransaction.comment = dialog.GetComment();
            newTransaction.from_account = dialog.GetFromAcc();
            newTransaction.to_account = dialog.GetToAcc();
            wxMessageBox("New transaction saved!", "About Nothing",
                         wxOK | wxICON_INFORMATION);
            db.getMutableData().transactions.push_back(newTransaction);
        }
        db.save();
    }
}


bool SmartfiToolBar::deleteAccount(int accountId) {

    SmartfiUI* mainFrame = static_cast<SmartfiUI*>(GetParent());
    Database& db = mainFrame->getData();

    std::vector<Account>& vec_acc = db.getMutableData().accounts;
    auto to_delete = std::find_if(
        vec_acc.begin(), vec_acc.end(),
        [&accountId](Account& acc) { return acc._id == accountId; });
    if (to_delete != vec_acc.end()) {
        vec_acc.erase(to_delete);

        db.save();
        return true;
    }
    return false;
}

bool SmartfiToolBar::deleteTransaction(int transactionId) {

    SmartfiUI* mainFrame = static_cast<SmartfiUI*>(GetParent());
    Database& db = mainFrame->getData();

    std::vector<Transaction>& vec_trans = db.getMutableData().transactions;
    auto to_delete = std::find_if(
        vec_trans.begin(), vec_trans.end(),
        [&transactionId](Transaction& trans) { return trans._id == transactionId; });
    if (to_delete != vec_trans.end()) {
        vec_trans.erase(to_delete);

        db.save();
        return true;
    }
    return false;
}

bool SmartfiToolBar::deleteStandingOrder(int standingOrderId) {

    SmartfiUI* mainFrame = static_cast<SmartfiUI*>(GetParent());
    Database& db = mainFrame->getData();

    std::vector<StandingOrder>& vec_standing = db.getMutableData().standing_orders;
    auto to_delete = std::find_if(
        vec_standing.begin(), vec_standing.end(),
        [&standingOrderId](StandingOrder& standing) { return standing._id == standingOrderId; });
    if (to_delete != vec_standing.end()) {
        vec_standing.erase(to_delete);

        db.save();
        return true;
    }
    return false;
}

