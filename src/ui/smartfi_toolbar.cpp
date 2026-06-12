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
#include "smartfi_dialog.hpp"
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
    SmartfiDialog dialog(this);
    SmartfiUI* mainFrame = static_cast<SmartfiUI*>(GetParent());
    Database& db = mainFrame->getData();
    if (dialog.ShowModal() == wxID_OK) {
        Account newAccount;
        newAccount._id = db.getNextId("accounts");
        newAccount.name = dialog.GetDesc();
        newAccount.category = dialog.GetCategory();
        newAccount.balance = dialog.GetAmount();
        wxMessageBox("New account saved!",
                     "About Nothing", wxOK | wxICON_INFORMATION);
        db.getMutableData().accounts.push_back(newAccount);
        db.save();
    }
};
void SmartfiToolBar::onSave(wxCommandEvent& event) { /* ... */ };
