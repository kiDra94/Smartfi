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
#include "smartfi_ui.hpp"
#include "smartfi_toolbar.hpp"

SmartFIContent::SmartFIContent(wxWindow* parent) : wxPanel(parent) {
	webView_ = wxWebView::New(this, wxID_ANY);

	wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(webView_, 1, wxEXPAND);
    SetSizer(sizer);

	Bind(wxEVT_WEBVIEW_LOADED, &SmartFIContent::onWebViewLoaded, this);
    webView_->Bind(wxEVT_WEBVIEW_NAVIGATING, &SmartFIContent::onNavigating, this);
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

void SmartFIContent::onNavigating(wxWebViewEvent& event) {
    wxString url = event.GetURL();

    // 1. Check if this is a custom bridge message
    if (url.StartsWith("smartfi://")) {

        // 2. VETO the event! This stops the browser from actually leaving the page.
        event.Veto();

        // 3. Parse the URL (e.g., "smartfi://edit_transaction/123")
        wxString payload = url.Mid(10); // Removes "smartfi://"
        int slashPos = payload.Find('/');

        if (slashPos != wxNOT_FOUND) {
            wxString action = payload.Left(slashPos);
            long id = 0;
            payload.Mid(slashPos + 1).ToLong(&id); // Convert the ID part to a number

            SmartfiUI* mainFrame = static_cast<SmartfiUI*>(wxGetTopLevelParent(this));
            if (mainFrame) {
                SmartfiToolBar* toolbar = static_cast<SmartfiToolBar*>(mainFrame->GetToolBar());
                if (toolbar) {
                    if (action == "edit_transaction") {
                        toolbar->openTransactionDialog(id);
                    } else if (action == "delete_transaction") {
                        toolbar->deleteTransaction(id);
                    }
                }
            }
        }
    } else {
        event.Skip();
    }
}

void SmartFIContent::pushUpdatedItem(const std::string& type, const nlohmann::json& itemJson) {
    if(!webView_) return;
    wxString jsonStr = wxString::FromUTF8(itemJson.dump().c_str());
    wxString script = "window.updateItem('" + type + "', " + jsonStr + ");";
    webView_->RunScript(script);
}

void SmartFIContent::pushDeletedItem(const std::string& type, int id) {
    if(!webView_) return;
    wxString script = wxString::Format("window.deleteItem('%s', %d);", type.c_str(), id);
    webView_->RunScript(script);
}
