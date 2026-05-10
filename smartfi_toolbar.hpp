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
};

#endif
