#include <wx/wxprec.h>

#ifndef WX_PRECOMP
    #include <wx/wx.h>
#endif

#include "smartfi_ui.hpp"

enum ID
{
    Hello = 1
};

SmartfiUI::SmartfiUI(const wxString& title)
    : wxFrame(nullptr, wxID_ANY, title)
{
    wxMenu *menuFile = new wxMenu;
    menuFile->Append(static_cast<int>(ID::Hello), "&Hello...\tCtrl-H",
                 "Help string shown in status bar for this menu item");
    menuFile->AppendSeparator();
    menuFile->Append(wxID_EXIT);

    wxMenu *menuHelp = new wxMenu;
    menuHelp->Append(wxID_ABOUT);

    wxMenuBar *menuBar = new wxMenuBar;
    menuBar->Append(menuFile, "&File");
    menuBar->Append(menuHelp, "&Help");

    SetMenuBar( menuBar );
    wxPanel* panel = new wxPanel(this);

    CreateStatusBar();
    SetStatusText("Welcome to SMARTFI!");

    Bind(wxEVT_MENU, &SmartfiUI::OnHello, this, static_cast<int>(ID::Hello));
    Bind(wxEVT_MENU, &SmartfiUI::OnAbout, this, wxID_ABOUT);
    Bind(wxEVT_MENU, &SmartfiUI::OnExit, this, wxID_EXIT);
}


void SmartfiUI::OnExit(wxCommandEvent& event)
{
    Close(true);
}

void SmartfiUI::OnAbout(wxCommandEvent& event)
{
    wxMessageBox("This is a wxWidgets Hello World example",
                 "About Hello World", wxOK | wxICON_INFORMATION);
}

void SmartfiUI::OnHello(wxCommandEvent& event)
{
    wxLogMessage("Hello world from wxWidgets!");
}
