/**
 * @file    smartfi_sidebar.hpp
 * @brief   Navigation sidebar for SmartFi - Interface
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */
#ifndef SMARTFI_SIDEBAR_HPP
#define SMARTFI_SIDEBAR_HPP

#include <wx/wx.h>

class SmartFIContent;

class SmartfiSidebar : public wxPanel {
  public:
    SmartfiSidebar(wxWindow* parent);

    void SetContentPanel(SmartFIContent* contentPanel) {contentPanel_ = contentPanel;}

  private:
    void OnDashboard(wxCommandEvent& event);
    void OnTransactions(wxCommandEvent& event);
    void OnCategories(wxCommandEvent& event);

    SmartFIContent* contentPanel_ = nullptr;
};

#endif
