/**
 * @file    smartfi_dialog_transaction.cpp
 * @brief   Dialogs for SmartFi - Implementation
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */

#include "smartfi_dialog_transaction.hpp"
#include <wx/valnum.h>

SmartfiDialogTransaction::SmartfiDialogTransaction(wxWindow* parent, Database& db, const Transaction* transactionToEdit)
    : wxDialog(parent, wxID_ANY, "New Transaction", wxDefaultPosition,
               wxDefaultSize, wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER), db_(db) {

    wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);
    wxFlexGridSizer* inputfieldSizer = new wxFlexGridSizer(0, 2, 10, 10);
    // Inputtextfields grows with window, column 2 = index 1
    inputfieldSizer->AddGrowableCol(1, 1);

    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Date: "), 0, wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    datePicker_ = new wxDatePickerCtrl(this, wxID_ANY, wxDateTime::Now(), wxDefaultPosition, wxDefaultSize, wxDP_DROPDOWN | wxDP_SHOWCENTURY);
    inputfieldSizer->Add(datePicker_, 1, wxEXPAND);

    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Type: "), 0, wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    wxArrayString typeChoices;
    typeChoices.Add("Expense");
    typeChoices.Add("Income");
    typeInput_ = new wxChoice(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, typeChoices);
    typeInput_->SetSelection(0); // Default: expense
    inputfieldSizer->Add(typeInput_, 1, wxEXPAND);

    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Category: "), 0, wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    categoryInput_ = new wxChoice(this, wxID_ANY);
    inputfieldSizer->Add(categoryInput_, 1, wxEXPAND);

    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Amount: "), 0, wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    wxFloatingPointValidator<double> amountValidator(2,nullptr, wxNUM_VAL_DEFAULT);
    amountValidator.SetRange(0.0, 99999999.0);
    amountValidator.SetStyle(wxNUM_VAL_DEFAULT | wxNUM_VAL_NO_TRAILING_ZEROES);
    amountInput_ = new wxTextCtrl(this, wxID_ANY);
    amountInput_->SetValidator(amountValidator);
    inputfieldSizer->Add(amountInput_, 1, wxEXPAND);

    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "Comment: "), 0, wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    commentInput_ = new wxTextCtrl(this, wxID_ANY);
    inputfieldSizer->Add(commentInput_, 1, wxEXPAND);

    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "From Account: "), 0, wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    fromInput_ = new wxChoice(this, wxID_ANY);
    inputfieldSizer->Add(fromInput_, 1, wxEXPAND);

    inputfieldSizer->Add(new wxStaticText(this, wxID_ANY, "To Account: "), 0, wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    toInput_ = new wxChoice(this, wxID_ANY);
    inputfieldSizer->Add(toInput_, 1, wxEXPAND);

    // add account choices
    toInput_->Append("None");
    for (const auto& acc : db_.getData().accounts) {
        fromInput_->Append(acc.name);
        toInput_->Append(acc.name);
    }
    if (fromInput_->GetCount() > 0) fromInput_->SetSelection(0);
    toInput_->SetSelection(0);

    mainSizer->Add(inputfieldSizer, 1, wxEXPAND | wxALL, 20);

    wxBoxSizer* buttonSizer = new wxBoxSizer(wxHORIZONTAL);
    wxButton* btnSave = new wxButton(this, wxID_OK, "Save");
    wxButton* btnCancel = new wxButton(this, wxID_CANCEL, "Cancel");

    buttonSizer->Add(btnSave, 0, wxRIGHT, 10);
    buttonSizer->Add(btnCancel, 0, 0, 0, 0);
    mainSizer->Add(buttonSizer, 0, wxALIGN_RIGHT | wxBOTTOM | wxRIGHT | wxLEFT, 20);

    // dynamic change of categories, depending on input of type
    typeInput_->Bind(wxEVT_CHOICE, &SmartfiDialogTransaction::OnTypeChanged, this);

    // intitializing categories using default "expense"
    UpdateCategories();

    // option Edit:
    if (transactionToEdit != nullptr) {
        SetTitle("Edit Transaction");

        wxDateTime dt;
        if (dt.ParseISODate(transactionToEdit->date)) {
            datePicker_->SetValue(dt);
        }

        typeInput_->SetStringSelection(transactionToEdit->type);
        UpdateCategories();

        // Category String anhand der ID finden und setzen
        for (const auto& cat : db_.getData().categories) {
            if (cat._id == transactionToEdit->categoryId) {
                categoryInput_->SetStringSelection(cat.name);
                break;
            }
        }

        amountInput_->SetValue(wxString::FromDouble(transactionToEdit->amount));
        commentInput_->SetValue(transactionToEdit->comment);

        for (const auto& acc : db_.getData().accounts) {
            if (acc._id == transactionToEdit->from_account) {
                fromInput_->SetStringSelection(acc.name);
            }
            if (acc._id == transactionToEdit->to_account) {
                toInput_->SetStringSelection(acc.name);
            }
        }
    }

    SetMinSize(wxSize(400, 350));
    SetSizerAndFit(mainSizer);
}

// trigger for type change
void SmartfiDialogTransaction::OnTypeChanged(wxCommandEvent& event) {
    UpdateCategories();
}

// dynamic display of categories
void SmartfiDialogTransaction::UpdateCategories() {
    categoryInput_->Clear();
    std::string selectedType = typeInput_->GetStringSelection().ToStdString();

    for (const auto& cat : db_.getData().categories) {
        if (cat.type == selectedType) {
            categoryInput_->Append(cat.name);
        }
    }

    if (categoryInput_->GetCount() > 0) {
        categoryInput_->SetSelection(0);
    }
}

wxString SmartfiDialogTransaction::GetDate() const {
    return datePicker_->GetValue().FormatISODate();
}

wxString SmartfiDialogTransaction::GetType() const {
    return typeInput_->GetStringSelection();
}

// convert string to int id
int SmartfiDialogTransaction::GetCategoryId() const {
    std::string selectedCat = categoryInput_->GetStringSelection().ToStdString();
    std::string selectedType = typeInput_->GetStringSelection().ToStdString();

    for (const auto& cat : db_.getData().categories) {
        if (cat.name == selectedCat && cat.type == selectedType) {
            return cat._id;
        }
    }
    return -1; // fallback
}

double SmartfiDialogTransaction::GetAmount() const {
    double value{0};
    amountInput_->GetValue().ToDouble(&value);
    return value;
}

wxString SmartfiDialogTransaction::GetComment() const {
    return commentInput_->GetValue();
}

// account string to int id
int SmartfiDialogTransaction::GetFromAcc() const {
    std::string selectedAcc = fromInput_->GetStringSelection().ToStdString();
    for (const auto& acc : db_.getData().accounts) {
        if (acc.name == selectedAcc) {
            return acc._id;
        }
    }
    return -1;
}

int SmartfiDialogTransaction::GetToAcc() const {
    std::string selectedAcc = toInput_->GetStringSelection().ToStdString();
    if (selectedAcc == "None" || selectedAcc.empty()) {
        return 0;
    }

    for (const auto& acc : db_.getData().accounts) {
        if (acc.name == selectedAcc) {
            return acc._id;
        }
    }
    return -1;
}


