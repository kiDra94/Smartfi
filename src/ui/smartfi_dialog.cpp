/**
 * @file    smartfi_sidebar.cpp
 * @brief   Navigation sidebar for SmartFi - Implementation
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */

#include "smartfi_dialog.hpp"

SmartfiDialog::SmartfiDialog(wxWindow* parent)
    : wxDialog(parent, wxID_ANY, "New input", wxDefaultPosition, wxSize(200, 300))
    {
        wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);

        wxFlexGridSizer* inputfieldSizer = new wxFlexGridSizer(3,2, 10, 10);
        // Inputtextfields grow with window, column 2 = index 1
        inputfieldSizer->AddGrowableCol(1,1);

        inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Label 1"), 0, wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
        wxTextCtrl* input01 = new wxTextCtrl(this, wxID_ANY);
        input01->SetHint("Just a suggestion");
        inputfieldSizer->Add(input01, 1, wxEXPAND);

        inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Label 2"), 0, wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
        wxTextCtrl* input02 = new wxTextCtrl(this, wxID_ANY);
        input01->SetHint("Just a suggestion");
        inputfieldSizer->Add(input02, 1, wxEXPAND);

        inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Date"), 0, wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
        wxDatePickerCtrl* datePicker = new wxDatePickerCtrl(this, wxID_ANY, wxDefaultDateTime, wxDefaultPosition, wxDefaultSize, wxDP_DROPDOWN | wxDP_SHOWCENTURY);
        inputfieldSizer->Add(datePicker, 1, wxEXPAND);

        mainSizer->Add(inputfieldSizer, 1, wxEXPAND | wxALL, 20);

        wxBoxSizer* buttonSizer = new wxBoxSizer(wxHORIZONTAL);

        wxButton* btnSave = new wxButton(this, wxID_OK, "Save");
        wxButton* btnCancel = new wxButton(this, wxID_CANCEL, "Cancel");

        buttonSizer->Add(btnSave, 0, wxRIGHT, 10);
        buttonSizer->Add(btnCancel, 0, wxRIGHT, 10);

        mainSizer->Add(buttonSizer, 0, wxALIGN_RIGHT | wxBottom | wxRIGHT, 20);

        SetSizerAndFit(mainSizer);
    };
