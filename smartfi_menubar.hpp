#ifndef SMARTFI_MENUBAR_HPP
#define SMARTFI_MENUBAR_HPP

#include <wx/wx.h>

class SmartfiMenuBar : public wxMenuBar {
   public:
    SmartfiMenuBar();

   private:
    void OnHello(wxCommandEvent& event);
    void OnExit(wxCommandEvent& event);
    void OnAbout(wxCommandEvent& event);
};

#endif
