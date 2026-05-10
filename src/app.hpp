/**
 * @file    app.hpp
 * @brief   Application entry point for SmartFi - Interface
 * @author  Drazen Plavsic
 * @author  Martin Orthacker
 * @date    2026-05-10
 */
#ifndef APP_HPP
#define APP_HPP

#include <wx/wx.h>

class App : public wxApp {
  public:
    bool OnInit();
};

#endif
