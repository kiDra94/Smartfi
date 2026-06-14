/**
 * @file    smartfi_dialog.cpp
 * @brief   Dialogs for SmartFi - Implementation
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */

#include "smartfi_dialog.hpp"
#include <wx/valnum.h>

SmartfiDialog::SmartfiDialog(wxWindow* parent, const Account* accountToEdit)
    : wxDialog(parent, wxID_ANY, "New account", wxDefaultPosition,
               wxDefaultSize, wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER) {
    wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);

    wxFlexGridSizer* inputfieldSizer = new wxFlexGridSizer(0, 2, 10, 10);
    // Inputtextfields grow with window, column 2 = index 1
    inputfieldSizer->AddGrowableCol(1, 1);

    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Title: "), 0,
                         wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    descInput_ = new wxTextCtrl(this, wxID_ANY);
    descInput_->SetHint("new account");
    inputfieldSizer->Add(descInput_, 1, wxEXPAND);

    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Initial amount"), 0,
                         wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    // validator for floating numbers:
    wxFloatingPointValidator<double> amountValidator(2, nullptr, wxNUM_VAL_DEFAULT);
    amountValidator.SetRange(0.0, 99999999.0);
    amountValidator.SetStyle(wxNUM_VAL_DEFAULT | wxNUM_VAL_NO_TRAILING_ZEROES);
    amountInput_ = new wxTextCtrl(this, wxID_ANY);
    amountInput_->SetHint("starting with");
    amountInput_->SetValidator(amountValidator);

    inputfieldSizer->Add(amountInput_, 1, wxEXPAND);

    // inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Opening date"), 0,
    //                      wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    // datePicker_ = new wxDatePickerCtrl(
    //     this, wxID_ANY, wxDateTime::Now(), wxDefaultPosition, wxDefaultSize,
    //     wxDP_DROPDOWN | wxDP_SHOWCENTURY);
    // inputfieldSizer->Add(datePicker_, 1, wxEXPAND);

    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Category: "), 0,
                         wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    wxArrayString choices;
    choices.Add("cash");
    choices.Add("bank account");
    choices.Add("savings");

    categoryInput_ =
        new wxChoice(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, choices);
    categoryInput_->SetSelection(0);

    inputfieldSizer->Add(categoryInput_, 1, wxEXPAND);

    mainSizer->Add(inputfieldSizer, 1, wxEXPAND | wxALL, 20);

    wxBoxSizer* buttonSizer = new wxBoxSizer(wxHORIZONTAL);

    wxButton* btnSave = new wxButton(this, wxID_OK, "Save");
    wxButton* btnCancel = new wxButton(this, wxID_CANCEL, "Cancel");

    buttonSizer->Add(btnSave, 0, wxRIGHT, 10);
    buttonSizer->Add(btnCancel, 0, 0, 0, 0);

    mainSizer->Add(buttonSizer, 0, wxALIGN_RIGHT | wxBOTTOM | wxRIGHT | wxLEFT,
                   20);
    // option edit:
    if (accountToEdit != nullptr) {
        SetTitle("Edit account");
        descInput_->SetValue(accountToEdit->name);
        amountInput_->SetValue(wxString::FromDouble(accountToEdit->balance));
        categoryInput_->SetStringSelection(accountToEdit->category);
    }

    SetMinSize(wxSize(350, 250));
    SetSizer(mainSizer);
};

wxString SmartfiDialog::GetDesc() const {
    return descInput_->GetValue();
}

double SmartfiDialog::GetAmount() const {
    double value{0};
    amountInput_->GetValue().ToDouble(&value);
    return value;
}

wxString SmartfiDialog::GetCategory() const {
    return categoryInput_->GetStringSelection();
}
