/// @file main.cpp
/// @brief Clean entry point for Calendar.

#include "enki/enki.hpp"
#include "ui/calendar_shell.hpp"

#include <memory>

int main() {
    enki::AppConfig config;
    config.title       = "Calendar";
    config.width       = 1080;
    config.height      = 700;
    config.resizable   = true;
    config.enable_csd  = true;
    config.enable_blur = true;
    config.vsync       = true;
    config.clear_color = 0x00000000;
    config.app_id      = "calendar";

    return enki::runApp(std::make_shared<cal::ui::CalendarApp>(), config);
}
