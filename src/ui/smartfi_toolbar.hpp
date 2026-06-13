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

  private:
    void onNew(wxCommandEvent& event);
    void onSave(wxCommandEvent& event);
    void openAccountDialog(int accountId);
    bool deleteAccount(int accountId);
};

#endif
