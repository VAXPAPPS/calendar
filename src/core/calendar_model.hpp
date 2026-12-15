#pragma once
/// @file calendar_model.hpp
/// @brief Date math, persistent event store, and reactive CalendarCubit state management.

#include "enki/state.hpp"
#include "enki/rendering/color.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace cal {

enum class ViewMode : uint8_t {
    Day = 0,
    Week = 1,
    Month = 2,
    Year = 3,
};

enum class Category : uint8_t {
    Personal = 0,
    Work     = 1,
    Family   = 2,
    Health   = 3,
    Count    = 4,
};

struct Date {
    int year  = 2026;
    int month = 1; // 1..12
    int day   = 1; // 1..31

    bool operator==(const Date&) const = default;
    auto operator<=>(const Date&) const = default;
};

struct CalendarEvent {
    uint64_t id = 0;
    Date date{};
    int start_hour   = 9;   // 0..23
    int start_min    = 0;   // 0..59
    int duration_min = 60;
    std::string title;
    std::string notes;
    Category category = Category::Personal;
    bool all_day = false;

    bool operator==(const CalendarEvent&) const = default;
};

struct CalendarState {
    ViewMode view_mode = ViewMode::Month;
    Date today{};
    Date selected_date{};
    int display_year  = 2026;
    int display_month = 1;

    bool show_sidebar      = true;
    bool show_new_event    = false; // True when Event Editor is open (new or edit)
    bool show_event_detail = false; // True when Event Detail reader is open
    uint64_t selected_event_id = 0;
    uint64_t editing_event_id  = 0; // 0 = create new, >0 = edit existing event

    std::array<bool, 4> category_visible{true, true, true, true};
    std::vector<CalendarEvent> events;

    bool operator==(const CalendarState&) const = default;
};

// ── Date & Category Helpers ─────────────────────────────────────

[[nodiscard]] Date getToday();
[[nodiscard]] bool isLeapYear(int year) noexcept;
[[nodiscard]] int  daysInMonth(int year, int month) noexcept;
[[nodiscard]] int  dayOfWeek(Date d) noexcept; // 0 = Sun .. 6 = Sat
[[nodiscard]] Date addDays(Date d, int delta) noexcept;
[[nodiscard]] Date addMonths(Date d, int delta) noexcept;
[[nodiscard]] Date startOfWeek(Date d) noexcept; // Sunday

[[nodiscard]] std::string      monthName(int month);
[[nodiscard]] std::string      shortMonthName(int month);
[[nodiscard]] std::string      weekdayName(int dow);
[[nodiscard]] std::string      shortWeekdayName(int dow);
[[nodiscard]] std::string      shortWeekdayInitial(int dow);

[[nodiscard]] std::string      categoryName(Category cat);
[[nodiscard]] enki::Color      categoryColor(Category cat) noexcept;
[[nodiscard]] std::string      formatTime(int hour, int minute);

// ── Reactive CalendarCubit ──────────────────────────────────────

class CalendarCubit : public enki::Cubit<CalendarState> {
public:
    CalendarCubit();

    void setViewMode(ViewMode mode);
    void selectDate(Date d);
    void goToday();
    void goPrev();
    void goNext();

    void toggleSidebar();
    void setSidebarVisible(bool visible);
    void toggleCategory(Category cat);

    void openNewEvent();
    void openEditEvent(uint64_t id);
    void closeNewEvent();
    void openEventDetail(uint64_t id);
    void closeEventDetail();

    void addEvent(const std::string& title, const std::string& notes, Date d,
                  int hour, int minute, Category cat, bool all_day);
    void updateEvent(uint64_t id, const std::string& title, const std::string& notes, Date d,
                     int hour, int minute, Category cat, bool all_day);
    void deleteEvent(uint64_t id);
    void selectEvent(uint64_t id);

    [[nodiscard]] const CalendarEvent* findEvent(uint64_t id) const;
    [[nodiscard]] std::vector<CalendarEvent> eventsForDate(Date d) const;
    [[nodiscard]] std::vector<CalendarEvent> upcomingEvents(size_t max_count = 6) const;

private:
    void loadFromDisk();
    void saveToDisk() const;
    static std::string storageFilePath();

    uint64_t next_id_ = 1;
};

} // namespace cal

