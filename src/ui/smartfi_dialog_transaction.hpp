/**
 * @file    smartfi_dialog_transaction.cpp
 * @brief   Dialogs for SmartFi - Interface
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */
#ifndef SMARTFI_DIALOG_TRANSACTION_HPP
#define SMARTFI_DIALOG_TRANSACTION_HPP

#include <wx/datectrl.h>
#include <wx/dateevt.h>
#include <wx/datetime.h>
#include <wx/wx.h>

#include "db.hpp"
#include "models.hpp"

class SmartfiDialogTransaction : public wxDialog {
  public:
    SmartfiDialogTransaction(wxWindow* parent, Database& db,
                             const Transaction* transactionToEdit = nullptr);

    wxString GetDate() const;
    wxString GetType() const;
    int GetCategoryId() const;
    double GetAmount() const;
    wxString GetComment() const;
    int GetFromAcc() const;
    int GetToAcc() const;

  private:
    void OnTypeChanged(wxCommandEvent& event);
    void UpdateCategories();
    Database& db_;

    wxDatePickerCtrl* datePicker_;
    wxChoice* typeInput_;
    wxChoice* categoryInput_;
    wxTextCtrl* amountInput_;
    wxTextCtrl* commentInput_;
    wxChoice* fromInput_;
    wxChoice* toInput_;
};

#endif
