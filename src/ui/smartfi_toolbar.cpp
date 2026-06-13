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
#include "smartfi_ui.hpp"

enum ToolID { New = 1, Save };

SmartfiToolBar::SmartfiToolBar(wxFrame* parent) : wxToolBar(parent, wxID_ANY) {

    AddTool(static_cast<int>(ToolID::New), "New Account",
            wxArtProvider::GetBitmap(wxART_LIST_VIEW));
    AddTool(static_cast<int>(ToolID::Save), "Save",
            wxArtProvider::GetBitmap(wxART_FILE_SAVE));
    Realize();

    Bind(wxEVT_TOOL, &SmartfiToolBar::onNew, this,
         static_cast<int>(ToolID::New));
    Bind(wxEVT_TOOL, &SmartfiToolBar::onSave, this,
         static_cast<int>(ToolID::Save));
}

void SmartfiToolBar::onNew(wxCommandEvent& event) {
    openAccountDialog(-1);
    // testing delete:
    // deleteAccount(3);
};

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

void SmartfiToolBar::onSave(wxCommandEvent& event) { /* ... */ }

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


