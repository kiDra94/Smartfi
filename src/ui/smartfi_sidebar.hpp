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

class SmartfiSidebar : public wxPanel {
  public:
    SmartfiSidebar(wxWindow* parent);

  private:
    void OnDashboard(wxCommandEvent& event);
    void OnTransactions(wxCommandEvent& event);
    void OnCategories(wxCommandEvent& event);
};

#endif
