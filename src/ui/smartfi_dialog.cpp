/**
 * @file    smartfi_dialog.cpp
 * @brief   Dialogs for SmartFi - Implementation
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */

#include "smartfi_dialog.hpp"

SmartfiDialog::SmartfiDialog(wxWindow* parent)
    : wxDialog(parent, wxID_ANY, "New input", wxDefaultPosition, wxSize(200, 300))
    {
        wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);

        wxFlexGridSizer* inputfieldSizer = new wxFlexGridSizer(5,2, 10, 10);
        // Inputtextfields grow with window, column 2 = index 1
        inputfieldSizer->AddGrowableCol(1,1);

        inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Title: "), 0, wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
        wxTextCtrl* descInput_ = new wxTextCtrl(this, wxID_ANY);
        descInput_->SetHint("new account");
        inputfieldSizer->Add(descInput_, 1, wxEXPAND);

        inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Initial amount"), 0, wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
        wxTextCtrl* amountInput_ = new wxTextCtrl(this, wxID_ANY);
        amountInput_->SetHint("starting with");
        inputfieldSizer->Add(amountInput_, 1, wxEXPAND);

        inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Opening date"), 0, wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
        wxDatePickerCtrl* datePicker = new wxDatePickerCtrl(this, wxID_ANY, wxDefaultDateTime, wxDefaultPosition, wxDefaultSize, wxDP_DROPDOWN | wxDP_SHOWCENTURY);
        inputfieldSizer->Add(datePicker, 1, wxEXPAND);

        inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Category: "), 0, wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
        // intializer list for hardcoded types
        wxChoice* typeInput_ = new wxChoice(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, { "cash", "bank account", "savings"});

        inputfieldSizer->Add(typeInput_, 1, wxEXPAND);


        mainSizer->Add(inputfieldSizer, 1, wxEXPAND | wxALL, 20);

        wxBoxSizer* buttonSizer = new wxBoxSizer(wxHORIZONTAL);

        wxButton* btnSave = new wxButton(this, wxID_OK, "Save");
        wxButton* btnCancel = new wxButton(this, wxID_CANCEL, "Cancel");

        buttonSizer->Add(btnSave, 0, wxRIGHT, 10);
        buttonSizer->Add(btnCancel, 0, wxRIGHT, 10);

        mainSizer->Add(buttonSizer, 0, wxBOTTOM | wxRIGHT | wxLEFT, 20);

        SetSizerAndFit(mainSizer);
    };
