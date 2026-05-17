/**
 * @file    smartfi_menubar.hpp
 * @brief   Menu bar for SmartFi - Interface
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */
#ifndef SMARTFI_DIALOG_HPP
#define SMARTFI_DIALOG_HPP

#include <wx/wx.h>
#include <wx/datectrl.h>
#include <wx/dateevt.h>

class SmartfiDialog : public wxDialog {
  public:
    SmartfiDialog(wxWindow* parent);

    wxString GetDesc() const;
    double GetAmount() const;

  private:
    wxTextCtrl* descInput_;
    wxTextCtrl* amountInput_;
};

#endif
