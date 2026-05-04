#include "smartfi_ui.hpp"

SmartfiUI::SmartfiUI(const wxString& title)
    : wxFrame(nullptr, wxID_ANY, title)
{
    wxPanel* panel = new wxPanel(this);

    CreateStatusBar();
}