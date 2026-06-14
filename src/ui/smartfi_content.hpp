/**
 * @file    smartfi_content.hpp
 * @brief   WebView content panel for SmartFi - Interface
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */

#ifndef SMARTFI_CONTENT_HPP_INCLUDED
#define SMARTFI_CONTENT_HPP_INCLUDED

#include <wx/webview.h>
#include <wx/wx.h>

class Database;

class SmartFIContent : public wxPanel {
  public:
    SmartFIContent(wxWindow* parent);
    ~SmartFIContent() = default;

    void SetDatabase(Database* db) { db_ = db; }

    void showDashboard();
    void showTransaction();
    void updateData();

  private:
    wxWebView* webView_;
    Database* db_ = nullptr;

    void loadIndex();
    void onWebViewLoaded(wxWebViewEvent& event);
};

#endif  // SMARTFI_CONTENT_HPP_INCLUDED
