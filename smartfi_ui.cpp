#include <wx/wxprec.h>

#ifndef WX_PRECOMP
#include <wx/wx.h>
#include <wx/statline.h>
#endif

#include "smartfi_menubar.hpp"
#include "smartfi_ui.hpp"
#include "smartfi_toolbar.hpp"
#include "smartfi_sidebar.hpp"

SmartfiUI::SmartfiUI(const wxString& title)
    : wxFrame(nullptr, wxID_ANY, title) {

    SetMenuBar(new SmartfiMenuBar());
    SetToolBar(new SmartfiToolBar(this));

    wxPanel* panel = new wxPanel(this);

    wxBoxSizer* verticalSizer = new wxBoxSizer(wxVERTICAL);
    wxStaticLine* seperationLineTop = new wxStaticLine(panel, wxID_ANY,
                                      wxDefaultPosition, wxDefaultSize,
                                      wxLI_HORIZONTAL);
    wxStaticLine* seperationLineBottom = new wxStaticLine(panel, wxID_ANY,
                                      wxDefaultPosition, wxDefaultSize,
                                      wxLI_HORIZONTAL);
    verticalSizer->Add(seperationLineTop, 0, wxEXPAND);

    wxBoxSizer* contentSizer = new wxBoxSizer(wxHORIZONTAL);

    SmartfiSidebar* sidebar = new SmartfiSidebar(panel);
    wxPanel* content = new wxPanel(panel); // diese hier wird dann mit smartfi_content ausgetauscht wo wir das JS Dashboard und rest machen werden!
    wxStaticLine* seperationLineV = new wxStaticLine(panel, wxID_ANY,
                                      wxDefaultPosition, wxDefaultSize,
                                      wxLI_VERTICAL);
    contentSizer->Add(sidebar, 0, wxEXPAND | wxRIGHT, 1);
    contentSizer->  Add(seperationLineV, 0, wxEXPAND);
    contentSizer->Add(content, 1, wxEXPAND);
    verticalSizer->Add(contentSizer, 1, wxEXPAND);
    verticalSizer->Add(seperationLineBottom, 0, wxEXPAND);

    panel->SetSizer(verticalSizer);

    CreateStatusBar();
    SetStatusText("Welcome to SMARTFI!");
}
