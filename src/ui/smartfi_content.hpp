/**
 * @file    smartfi_content.hpp
 * @brief   WebView content panel for SmartFi - Interface
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */

#include <wx/webview.h>
#include <wx/wx.h>

class SmartFIContent : public wxPanel {
  public:
    SmartFIContent(wxWindow* parent);
    ~SmartFIContent() = default;

    void ShowDashboard();
    void ShowTransaction();
    void Refresh();

  private:
    wxWebView* webView_;
    void loadIndex();
    void onWebViewLoaded(wxWebViewEvent& event);
};
