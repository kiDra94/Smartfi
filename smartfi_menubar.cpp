#include "smartfi_menubar.hpp"
#include <wx/wx.h>

enum ID { Hello = 1 };

SmartfiMenuBar::SmartfiMenuBar() : wxMenuBar() {
    wxMenu* menuFile = new wxMenu;
    menuFile->Append(static_cast<int>(ID::Hello), "&Hello...\tCtrl-H",
                     "Help string shown in status bar for this menu item");
    menuFile->AppendSeparator();
    menuFile->Append(wxID_EXIT);

    wxMenu* menuHelp = new wxMenu;
    menuHelp->Append(wxID_ABOUT);

    Append(menuFile, "&File");
    Append(menuHelp, "&Help");

    Bind(wxEVT_MENU, &SmartfiMenuBar::OnHello, this,
         static_cast<int>(ID::Hello));
    Bind(wxEVT_MENU, &SmartfiMenuBar::OnAbout, this, wxID_ABOUT);
    Bind(wxEVT_MENU, &SmartfiMenuBar::OnExit, this, wxID_EXIT);
}

void SmartfiMenuBar::OnExit(wxCommandEvent& event) {
    GetFrame()->Close(true);
}

void SmartfiMenuBar::OnAbout(wxCommandEvent& event) {
    wxMessageBox("This is a wxWidgets Hello World example", "About Hello World",
                 wxOK | wxICON_INFORMATION);
}

void SmartfiMenuBar::OnHello(wxCommandEvent& event) {
    wxLogMessage("Hello world from wxWidgets!");
}
