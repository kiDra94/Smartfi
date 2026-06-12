/**
 * @file    smartfi_dialog.cpp
 * @brief   Dialogs for SmartFi - Interface
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */
#ifndef SMARTFI_DIALOG_HPP
#define SMARTFI_DIALOG_HPP

#include <wx/wx.h>
#include <wx/datectrl.h>
#include <wx/dateevt.h>
#include <wx/datetime.h>

#include "models.hpp"

class SmartfiDialog : public wxDialog {
  public:
    SmartfiDialog(wxWindow* parent, const Account* accountToEdit = nullptr);

    wxString GetDesc() const;
    double GetAmount() const;
    // wxString GetOpeningDate() const;
    // wxString GetCurrency() const;
    wxString GetCategory() const;
    // bool GetReal() const;

  private:
    wxTextCtrl* descInput_;
    wxTextCtrl* amountInput_;
    wxChoice* categoryInput_;
    // wxChoice* currencyInput_;
    // wxCheckBox* realInput_;
    // wxDatePickerCtrl* datePicker_;
};

#endif
