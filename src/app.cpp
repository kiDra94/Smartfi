/**
 * @file    app.cpp
 * @brief   Application entry point for SmartFi - Implementation
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */
#include "app.hpp"

#include <wx/wx.h>

#include "smartfi_ui.hpp"

bool App::OnInit() {
    SmartfiUI* smartfi = new SmartfiUI("Smartfi");
    smartfi->SetClientSize(1000, 800);
    smartfi->Center();
    smartfi->Show();
    return true;
}

wxIMPLEMENT_APP(App);
