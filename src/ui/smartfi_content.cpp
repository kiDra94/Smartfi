/**
 * @file    smartfi_content.cpp
 * @brief   WebView content panel for SmartFi - Implementation
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */

#include "smartfi_content.hpp"
#include <wx/filename.h>
#include <wx/stdpaths.h>

SmartFIContent::SmartFIContent(wxWindow* parent) : wxPanel(parent) {
	webView_ = wxWebView::New(this, wxID_ANY);

	wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(webView_, 1, wxEXPAND);
    SetSizer(sizer);

	Bind(wxEVT_WEBVIEW_LOADED, &SmartFIContent::onWebViewLoaded, this);
	loadIndex();
}

void SmartFIContent::loadIndex() {
	wxFileName file(wxStandardPaths::Get().GetExecutablePath());
	file.SetFullName("index.html");
	file.AppendDir("web");

	wxString url = wxFileName::FileNameToURL(file);
	webView_->LoadURL(url);
}

void SmartFIContent::onWebViewLoaded(wxWebViewEvent& event) {
	event.Skip();
}
