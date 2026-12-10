/**
 * @file    smartfi_ui.hpp
 * @brief   Main window and layout of SmartFi - Interface
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */
#ifndef SMARTFI_UI_HPP_INCLUDED
#define SMARTFI_UI_HPP_INCLUDED
class SmartFIContent;

#include <wx/dcbuffer.h>
#include <wx/wx.h>

#include "db.hpp"

class SmartfiUI : public wxFrame {
  public:
    SmartfiUI(const wxString& title, Database* db);
    ~SmartfiUI();
    Database& getData() {return *data_;};
    SmartFIContent* getContentPanel() const { return contentPanel_; }
  private:
    Database* data_;
    SmartFIContent* contentPanel_ = nullptr;
};

#endif  // SMARTFI_UI_HPP_INCLUDED
