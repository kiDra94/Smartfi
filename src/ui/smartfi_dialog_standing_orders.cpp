/**
 * @file    smartfi_dialog_transaction.cpp
 * @brief   Dialogs for SmartFi - Implementation
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */

#include "smartfi_dialog_standing_orders.hpp"
#include <wx/valnum.h>

SmartfiDialogStandingOrder::SmartfiDialogStandingOrder(
    wxWindow* parent, Database& db, const StandingOrder* standingOrderToEdit)
    : wxDialog(parent, wxID_ANY, "New Standing Order", wxDefaultPosition,
               wxDefaultSize, wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER),
      db_(db) {

    wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);
    wxFlexGridSizer* inputfieldSizer = new wxFlexGridSizer(0, 2, 10, 10);
    // Inputtextfields grows with window, column 2 = index 1
    inputfieldSizer->AddGrowableCol(1, 1);

    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Description: "), 0,
                         wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    descInput_ = new wxTextCtrl(this, wxID_ANY);
    inputfieldSizer->Add(descInput_, 1, wxEXPAND);

    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Billing day: "), 0,
                         wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    billingDayInput_ = new wxSpinCtrl(this, wxID_ANY);
    billingDayInput_->SetRange(1, 31);
    billingDayInput_->SetValue(1);
    inputfieldSizer->Add(billingDayInput_, 1, wxEXPAND);

    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Type: "), 0,
                         wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Default: Expense"),
                         0, wxALIGN_LEFT | wxALIGN_CENTER_VERTICAL);

    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Category: "), 0,
                         wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    categoryInput_ = new wxChoice(this, wxID_ANY);
    inputfieldSizer->Add(categoryInput_, 1, wxEXPAND);

    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Amount: "), 0,
                         wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    wxFloatingPointValidator<double> amountValidator(2, nullptr,
                                                     wxNUM_VAL_DEFAULT);
    amountValidator.SetRange(0.0, 99999999.0);
    amountValidator.SetStyle(wxNUM_VAL_DEFAULT | wxNUM_VAL_NO_TRAILING_ZEROES);
    amountInput_ = new wxTextCtrl(this, wxID_ANY);
    amountInput_->SetValidator(amountValidator);
    inputfieldSizer->Add(amountInput_, 1, wxEXPAND);

    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "From Account: "), 0,
                         wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    fromInput_ = new wxChoice(this, wxID_ANY);
    inputfieldSizer->Add(fromInput_, 1, wxEXPAND);

    // add account choices
    for (const auto& acc : db_.getData().accounts) {
        fromInput_->Append(acc.name);
    }
    if (fromInput_->GetCount() > 0)
        fromInput_->SetSelection(0);

    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Active: "), 0,
                         wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    activeInput_ = new wxCheckBox(this, wxID_ANY, "");
    activeInput_->SetValue(true);
    inputfieldSizer->Add(activeInput_);

    mainSizer->Add(inputfieldSizer, 1, wxEXPAND | wxALL, 20);

    wxBoxSizer* buttonSizer = new wxBoxSizer(wxHORIZONTAL);
    wxButton* btnSave = new wxButton(this, wxID_OK, "Save");
    wxButton* btnCancel = new wxButton(this, wxID_CANCEL, "Cancel");

    buttonSizer->Add(btnSave, 0, wxRIGHT, 10);
    buttonSizer->Add(btnCancel, 0, 0, 0, 0);
    mainSizer->Add(buttonSizer, 0, wxALIGN_RIGHT | wxBOTTOM | wxRIGHT | wxLEFT,
                   20);

    // intitializing categories using default "expense"
    UpdateCategories();

    // option Edit:
    if (standingOrderToEdit != nullptr) {
        SetTitle("Edit Standing order");

        descInput_->SetValue(standingOrderToEdit->description);
        billingDayInput_->SetValue(standingOrderToEdit->billing_day);
        activeInput_->SetValue(standingOrderToEdit->active);

        UpdateCategories();

        // Category String anhand der ID finden und setzen
        for (const auto& cat : db_.getData().categories) {
            if (cat._id == standingOrderToEdit->categoryId) {
                categoryInput_->SetStringSelection(cat.name);
                break;
            }
        }

        amountInput_->SetValue(
            wxString::FromDouble(standingOrderToEdit->amount));

        for (const auto& acc : db_.getData().accounts) {
            if (acc._id == standingOrderToEdit->accountId) {
                fromInput_->SetStringSelection(acc.name);
            }
        }
    }

    SetMinSize(wxSize(400, 350));
    SetSizerAndFit(mainSizer);
}

// dynamic display of categories
void SmartfiDialogStandingOrder::UpdateCategories() {
    categoryInput_->Clear();

    for (const auto& cat : db_.getData().categories) {
        if (cat.type == "Expense") {
            categoryInput_->Append(cat.name);
        }
    }

    if (categoryInput_->GetCount() > 0) {
        categoryInput_->SetSelection(0);
    }
}

// convert string to int id
int SmartfiDialogStandingOrder::GetCategoryId() const {
    std::string selectedCat =
        categoryInput_->GetStringSelection().ToStdString();

    for (const auto& cat : db_.getData().categories) {
        if (cat.name == selectedCat && cat.type == "Expense") {
            return cat._id;
        }
    }
    return -1;  // fallback
}

double SmartfiDialogStandingOrder::GetAmount() const {
    double value{0};
    amountInput_->GetValue().ToDouble(&value);
    return value;
}

wxString SmartfiDialogStandingOrder::GetDesc() const {
    return descInput_->GetValue();
}

// account string to int id
int SmartfiDialogStandingOrder::GetAcc() const {
    std::string selectedAcc = fromInput_->GetStringSelection().ToStdString();
    for (const auto& acc : db_.getData().accounts) {
        if (acc.name == selectedAcc) {
            return acc._id;
        }
    }
    return -1;
}

bool SmartfiDialogStandingOrder::GetActive() const {
    return activeInput_->GetValue();
}

int SmartfiDialogStandingOrder::GetBillingDay() const {
    return billingDayInput_->GetValue();
}
