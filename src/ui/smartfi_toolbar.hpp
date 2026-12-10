/**
 * @file    smartfi_toolbar.hpp
 * @brief   Tool bar for SmartFi - Interface
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */
#ifndef SMARTFI_TOOLBAR_HPP
#define SMARTFI_TOOLBAR_HPP

#include <wx/toolbar.h>
#include <wx/wx.h>

class SmartfiToolBar : public wxToolBar {
  public:
    SmartfiToolBar(wxFrame* parent);

    void openAccountDialog(int accountId);
    void openTransactionDialog(int transactionId);
    void openStandingOrderDialog(int standingOrderId);
    bool deleteAccount(int accountId);
    bool deleteTransaction(int transactionId);
    bool deleteStandingOrder(int standingOrderId);

  private:
    void onNewTransaction(wxCommandEvent& event);
    void onNewStandingOrder(wxCommandEvent& event);
    void onNewAccount(wxCommandEvent& event);
};

#endif
