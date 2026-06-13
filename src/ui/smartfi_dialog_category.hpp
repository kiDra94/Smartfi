/**
 * @file    smartfi_dialog_category.cpp
 * @brief   Dialogs for SmartFi - Interface
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */
#ifndef SMARTFI_DIALOG_CATEGORY_HPP
#define SMARTFI_DIALOG_CATEGORY_HPP

#include <wx/wx.h>
#include "models.hpp"

class SmartfiDialogCategory : public wxDialog {
  public:
    SmartfiDialogCategory(wxWindow* parent, const Category* accountToEdit = nullptr);
    wxString GetName() const;
    wxString GetDesc() const;
    wxString GetType() const;
    bool GetFav() const;

  private:
    wxTextCtrl* descInput_;
    wxTextCtrl* nameInput_;
    wxChoice* typeInput_;
    wxCheckBox* favInput_;
};

#endif
