/**
 * @file    smartfi_content.cpp
 * @brief   WebView content panel for SmartFi - Implementation
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */

#include "smartfi_content.hpp"
#include "logic/db.hpp"
#include <wx/filename.h>
#include <wx/stdpaths.h>
#include <nlohmann/json.hpp>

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
	if(event.GetURL().Contains("index.html")) {
		showDashboard();
		updateData();
	}
	event.Skip();
}

void SmartFIContent::showDashboard() {
	if(webView_) {
		webView_->RunScript("showPage('dashboard')");
	}
}

void SmartFIContent::showTransaction() {
	if(webView_) {
		webView_->RunScript("showPage('transactions')");
	}
}

void SmartFIContent::updateData() {
	if(!webView_ || !db_) return;
	const DB_Data& data = db_->getData();
	nlohmann::json payload = data;

	wxString jsonStr = wxString::FromUTF8(payload.dump().c_str());
	wxString script = "window.loadData(" + jsonStr + ");";
	webView_->RunScript(script);
}

void SmartFIContent::pushNewItem(const std::string& type, const nlohmann::json& itemJson) {
    if(!webView_) return;
    wxString jsonStr = wxString::FromUTF8(itemJson.dump().c_str());
    wxString script = "window.addNewItem('" + type + "'," + jsonStr + ");";
    webView_->RunScript(script);
}

