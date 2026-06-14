/**
 * @file    smartfi_sidebar.cpp
 * @brief   Navigation sidebar for SmartFi - Implementation
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */
#include "smartfi_sidebar.hpp"
#include "smartfi_content.hpp"

SmartfiSidebar::SmartfiSidebar(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxSize(200, -1)) {

    wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);

    wxButton* btnDashboard = new wxButton(this, wxID_ANY, "Dashboard");
    wxButton* btnTransactions = new wxButton(this, wxID_ANY, "Transactions");
    wxButton* btnCategories = new wxButton(this, wxID_ANY, "Categories");

    sizer->Add(btnDashboard, 0, wxEXPAND | wxALL, 5);
    sizer->Add(btnTransactions, 0, wxEXPAND | wxALL, 5);
    sizer->Add(btnCategories, 0, wxEXPAND | wxALL, 5);

    SetSizer(sizer);

    btnDashboard->Bind(wxEVT_BUTTON, &SmartfiSidebar::OnDashboard, this);
    btnTransactions->Bind(wxEVT_BUTTON, &SmartfiSidebar::OnTransactions, this);
    btnCategories->Bind(wxEVT_BUTTON, &SmartfiSidebar::OnCategories, this);
}

void SmartfiSidebar::OnDashboard(wxCommandEvent& event) {
    if(contentPanel_) {
        contentPanel_->showDashboard();
        contentPanel_->updateData();
    }
}
void SmartfiSidebar::OnTransactions(wxCommandEvent& event) {
    if(contentPanel_) {
        contentPanel_->showTransaction();
    }
}
void SmartfiSidebar::OnCategories(wxCommandEvent& event) { /* ... */ }
