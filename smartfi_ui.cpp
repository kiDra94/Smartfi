#include <wx/wxprec.h>

#ifndef WX_PRECOMP
#include <wx/wx.h>
#endif

#include "smartfi_menubar.hpp"
#include "smartfi_ui.hpp"

SmartfiUI::SmartfiUI(const wxString& title)
    : wxFrame(nullptr, wxID_ANY, title) {

    SetMenuBar(new SmartfiMenuBar());
    wxPanel* panel = new wxPanel(this);

    CreateStatusBar();
    SetStatusText("Welcome to SMARTFI!");
}
