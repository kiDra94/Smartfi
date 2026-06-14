/**
 * @file    smartfi_dialog_standing_orders.cpp
 * @brief   Dialogs for SmartFi - Interface
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */
#ifndef SMARTFI_DIALOG_STANDING_ORDERS_HPP
#define SMARTFI_DIALOG_STANDING_ORDERS_HPP

#include <wx/wx.h>
#include <wx/spinctrl.h>

#include "db.hpp"
#include "models.hpp"

class SmartfiDialogStandingOrder : public wxDialog {
  public:
    SmartfiDialogStandingOrder(wxWindow* parent, Database& db,
                             const StandingOrder* standingOrderToEdit = nullptr);

    int GetCategoryId() const;
    double GetAmount() const;
    wxString GetDesc() const;
    int GetAcc() const;
    bool GetActive() const;
    int GetBillingDay() const;

  private:
    void OnTypeChanged(wxCommandEvent& event);
    void UpdateCategories();
    Database& db_;

    wxChoice* categoryInput_;
    wxTextCtrl* amountInput_;
    wxSpinCtrl* billingDayInput_;
    wxTextCtrl* descInput_;
    wxChoice* fromInput_;
    wxCheckBox* activeInput_;
};

#endif
