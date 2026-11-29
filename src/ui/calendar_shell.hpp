#pragma once
/// @file calendar_shell.hpp
/// @brief Root CalendarApp widget assembling Sovereign CSD, ThemeManager, GlobalMenu, and Views.

#include "enki/enki.hpp"
#include <memory>

namespace cal::ui {

class CalendarApp : public enki::StatefulWidget {
public:
    [[nodiscard]] std::unique_ptr<enki::State> createState() override;
    [[nodiscard]] std::string_view typeName() const override { return "CalendarApp"; }
};

} // namespace cal::ui

