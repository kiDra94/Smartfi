#ifndef SMARTFI_UI_HPP_INCLUDED
#define SMARTFI_UI_HPP_INCLUDED

#include <wx/wx.h>
#include <wx/dcbuffer.h>

class SmartfiUI : public wxFrame {
    public:
        SmartfiUI ( const wxString& title );
    private:
        void OnHello(wxCommandEvent& event);
        void OnExit(wxCommandEvent& event);
        void OnAbout(wxCommandEvent& event);
};
#endif // SMARTFI_UI_HPP_INCLUDED
