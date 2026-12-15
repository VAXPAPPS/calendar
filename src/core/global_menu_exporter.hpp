#pragma once
/// @file global_menu_exporter.hpp
/// @brief Sovereign D-Bus Global Menu exporter (com.canonical.dbusmenu + com.canonical.AppMenu.Registrar)
///        for Calendar.

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace cal {

enum class GlobalMenuAction : uint16_t {
    None = 0,

    // Calendar
    NewEvent,
    GoToToday,
    QuitApp,

    // View
    ViewDay,
    ViewWeek,
    ViewMonth,
    ViewYear,
    GoPrev,
    GoNext,
    ToggleSidebar,
    ThemeSystem,
    ThemeLight,
    ThemeDark,
    ThemeLive,
};

struct GlobalMenuState {
    int         view_mode    = 2; // 0: Day, 1: Week, 2: Month, 3: Year
    bool        show_sidebar = true;
    int         theme_mode   = 0; // 0: System, 1: Light, 2: Dark, 3: Live
    std::string locale_tag;

    [[nodiscard]] bool operator==(const GlobalMenuState& o) const noexcept = default;
};

class GlobalMenuExporter {
public:
    GlobalMenuExporter() = default;
    ~GlobalMenuExporter();

    GlobalMenuExporter(const GlobalMenuExporter&) = delete;
    GlobalMenuExporter& operator=(const GlobalMenuExporter&) = delete;

    void start(const GlobalMenuState& initial_state);
    void stop();
    void sync_state(const GlobalMenuState& state);
    [[nodiscard]] std::vector<GlobalMenuAction> take_pending_actions();

private:
    void worker_loop();

    std::atomic<bool> running_{false};
    std::atomic<bool> layout_dirty_{false};
    std::thread worker_;

    std::mutex state_mu_;
    GlobalMenuState state_{};
    uint32_t revision_{1};
    std::vector<GlobalMenuAction> pending_actions_;
};

} // namespace cal

