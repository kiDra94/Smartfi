/**
 * @file    smartfi_ui.cpp
 * @brief   Main window and layout of SmartFi - Implementation
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */
#include <wx/wxprec.h>

#ifndef WX_PRECOMP
#include <wx/statline.h>
#include <wx/wx.h>
#endif

#include "smartfi_content.hpp"
#include "smartfi_menubar.hpp"
#include "smartfi_sidebar.hpp"
#include "smartfi_toolbar.hpp"
#include "smartfi_ui.hpp"

SmartfiUI::SmartfiUI(const wxString& title, Database* db)
    : wxFrame(nullptr, wxID_ANY, title), data_(db) {

    SetMenuBar(new SmartfiMenuBar());
    SetToolBar(new SmartfiToolBar(this));

    wxPanel* panel = new wxPanel(this);

    wxBoxSizer* verticalSizer = new wxBoxSizer(wxVERTICAL);
    wxStaticLine* seperationLineTop = new wxStaticLine(
        panel, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
    wxStaticLine* seperationLineBottom = new wxStaticLine(
        panel, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
    verticalSizer->Add(seperationLineTop, 0, wxEXPAND);

    wxBoxSizer* contentSizer = new wxBoxSizer(wxHORIZONTAL);

    SmartfiSidebar* sidebar = new SmartfiSidebar(panel);
    contentPanel_ = new SmartFIContent(panel);

    sidebar->SetContentPanel(contentPanel_);
    contentPanel_->SetDatabase(data_);

    wxStaticLine* seperationLineV = new wxStaticLine(
        panel, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
    contentSizer->Add(sidebar, 0, wxEXPAND | wxRIGHT, 1);
    contentSizer->Add(seperationLineV, 0, wxEXPAND);
    contentSizer->Add(contentPanel_, 1, wxEXPAND);
    verticalSizer->Add(contentSizer, 1, wxEXPAND);
    verticalSizer->Add(seperationLineBottom, 0, wxEXPAND);

    panel->SetSizer(verticalSizer);

    CreateStatusBar();
    SetStatusText("Welcome to SMARTFI!");
}

SmartfiUI::~SmartfiUI() {
    delete data_;
}
