/// @file calendar_model.cpp
/// @brief Gregorian date arithmetic, TSV event persistence, and CalendarCubit implementation.

#include "calendar_model.hpp"
#include "core/i18n.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace cal {

namespace fs = std::filesystem;

Date getToday() {
    std::time_t now = std::time(nullptr);
    std::tm tm_now{};
#if defined(_WIN32)
    localtime_s(&tm_now, &now);
#else
    localtime_r(&now, &tm_now);
#endif
    return Date{tm_now.tm_year + 1900, tm_now.tm_mon + 1, tm_now.tm_mday};
}

bool isLeapYear(int year) noexcept {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int daysInMonth(int year, int month) noexcept {
    static constexpr int kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) return 30;
    if (month == 2 && isLeapYear(year)) return 29;
    return kDays[month - 1];
}

// Sakamoto's algorithm: 0 = Sunday .. 6 = Saturday
int dayOfWeek(Date d) noexcept {
    static constexpr int t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    int y = d.year;
    if (d.month < 3) --y;
    return (y + y / 4 - y / 100 + y / 400 + t[d.month - 1] + d.day) % 7;
}

Date addDays(Date d, int delta) noexcept {
    int y = d.year;
    int m = d.month;
    int day = d.day + delta;
    while (day > daysInMonth(y, m)) {
        day -= daysInMonth(y, m);
        ++m;
        if (m > 12) { m = 1; ++y; }
    }
    while (day < 1) {
        --m;
        if (m < 1) { m = 12; --y; }
        day += daysInMonth(y, m);
    }
    return Date{y, m, day};
}

Date addMonths(Date d, int delta) noexcept {
    int total = (d.year * 12 + (d.month - 1)) + delta;
    int y = total / 12;
    int m = total % 12;
    if (m < 0) { m += 12; --y; }
    ++m;
    int day = std::min(d.day, daysInMonth(y, m));
    return Date{y, m, day};
}

Date startOfWeek(Date d) noexcept {
    return addDays(d, -dayOfWeek(d));
}

std::string monthName(int month) {
    static constexpr const char* kNames[12] = {
        "January", "February", "March", "April", "May", "June",
        "July", "August", "September", "October", "November", "December"
    };
    if (month < 1 || month > 12) return {};
    return i18n::tr(kNames[month - 1]);
}

std::string shortMonthName(int month) {
    static constexpr const char* kNames[12] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    if (month < 1 || month > 12) return {};
    return i18n::tr(kNames[month - 1]);
}

std::string weekdayName(int dow) {
    static constexpr const char* kNames[7] = {
        "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
    };
    if (dow < 0 || dow > 6) return {};
    return i18n::tr(kNames[dow]);
}

std::string shortWeekdayName(int dow) {
    static constexpr const char* kNames[7] = {
        "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
    };
    if (dow < 0 || dow > 6) return {};
    return i18n::tr(kNames[dow]);
}

std::string shortWeekdayInitial(int dow) {
    static constexpr const char* kCtx[7] = {
        "dow_sun", "dow_mon", "dow_tue", "dow_wed", "dow_thu", "dow_fri", "dow_sat"
    };
    static constexpr const char* kLetters[7] = {
        "S", "M", "T", "W", "T", "F", "S"
    };
    if (dow < 0 || dow > 6) return {};
    return i18n::tr_context(kCtx[dow], kLetters[dow]);
}

std::string categoryName(Category cat) {
    switch (cat) {
        case Category::Personal: return i18n::tr("Personal");
        case Category::Work:     return i18n::tr("Work");
        case Category::Family:   return i18n::tr("Family");
        case Category::Health:   return i18n::tr("Health");
        default:                 return i18n::tr("Other");
    }
}

enki::Color categoryColor(Category cat) noexcept {
    switch (cat) {
        case Category::Personal: return 0xFF3B82F6; // Cobalt Blue
        case Category::Work:     return 0xFFF59E0B; // Warm Amber
        case Category::Family:   return 0xFF10B981; // Emerald Green
        case Category::Health:   return 0xFFEF4444; // Coral Red
        default:                 return 0xFF8B5CF6;
    }
}

std::string formatTime(int hour, int minute) {
    char buf[16];
    int h12 = hour % 12;
    if (h12 == 0) h12 = 12;
    std::string ampm = (hour < 12) ? i18n::tr("AM") : i18n::tr("PM");
    std::snprintf(buf, sizeof(buf), "%d:%02d", h12, minute);
    return std::string(buf) + " " + ampm;
}

// ════════════════════════════════════════════════════════════════
// CalendarCubit
// ════════════════════════════════════════════════════════════════

CalendarCubit::CalendarCubit() : Cubit(CalendarState{}) {
    Date t = getToday();
    CalendarState init;
    init.today         = t;
    init.selected_date = t;
    init.display_year  = t.year;
    init.display_month = t.month;
    emit(init);
    loadFromDisk();
}

std::string CalendarCubit::storageFilePath() {
    const char* xdg = std::getenv("XDG_DATA_HOME");
    std::string base;
    if (xdg && *xdg) {
        base = std::string(xdg);
    } else {
        const char* home = std::getenv("HOME");
        base = (home && *home) ? (std::string(home) + "/.local/share") : "/tmp";
    }
    return base + "/calendar/events.tsv";
}

namespace {

std::string escapeField(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '\\')      out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') continue;
        else if (c == '\t') out += "\\t";
        else                out.push_back(c);
    }
    return out;
}

std::string unescapeField(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            char n = s[++i];
            if (n == 'n')       out.push_back('\n');
            else if (n == 't')  out.push_back('\t');
            else if (n == '\\') out.push_back('\\');
            else { out.push_back('\\'); out.push_back(n); }
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

} // namespace

void CalendarCubit::loadFromDisk() {
    std::ifstream ifs(storageFilePath());
    CalendarState st = state();

    if (!ifs.is_open()) {
        // Start with a clean empty calendar on first launch
        st.events.clear();
        emit(st);
        return;
    }

    std::string line;
    st.events.clear();
    while (std::getline(ifs, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        CalendarEvent ev;
        int cat_i = 0;
        int all_day_i = 0;
        if (!(iss >> ev.id >> ev.date.year >> ev.date.month >> ev.date.day
                  >> ev.start_hour >> ev.start_min >> ev.duration_min >> cat_i >> all_day_i)) {
            continue;
        }
        std::string rest;
        std::getline(iss, rest);
        if (!rest.empty() && rest.front() == '\t') rest.erase(rest.begin());
        else if (!rest.empty() && rest.front() == ' ') rest.erase(rest.begin());

        auto tab = rest.find('\t');
        if (tab != std::string::npos) {
            ev.title = unescapeField(std::string_view(rest).substr(0, tab));
            ev.notes = unescapeField(std::string_view(rest).substr(tab + 1));
        } else {
            ev.title = unescapeField(rest);
        }
        ev.category = static_cast<Category>(std::clamp(cat_i, 0, 3));
        ev.all_day = (all_day_i != 0);
        if (ev.id >= next_id_) next_id_ = ev.id + 1;
        st.events.push_back(std::move(ev));
    }
    emit(st);
}

void CalendarCubit::saveToDisk() const {
    const std::string path = storageFilePath();
    std::error_code ec;
    fs::create_directories(fs::path(path).parent_path(), ec);
    std::ofstream ofs(path, std::ios::trunc);
    if (!ofs.is_open()) return;

    for (const auto& ev : state().events) {
        ofs << ev.id << ' '
            << ev.date.year << ' ' << ev.date.month << ' ' << ev.date.day << ' '
            << ev.start_hour << ' ' << ev.start_min << ' ' << ev.duration_min << ' '
            << static_cast<int>(ev.category) << ' ' << (ev.all_day ? 1 : 0) << '\t'
            << escapeField(ev.title) << '\t'
            << escapeField(ev.notes) << '\n';
    }
}

void CalendarCubit::setViewMode(ViewMode mode) {
    CalendarState st = state();
    st.view_mode = mode;
    emit(st);
}

void CalendarCubit::selectDate(Date d) {
    CalendarState st = state();
    st.selected_date = d;
    st.display_year  = d.year;
    st.display_month = d.month;
    emit(st);
}

void CalendarCubit::goToday() {
    CalendarState st = state();
    st.today         = getToday();
    st.selected_date = st.today;
    st.display_year  = st.today.year;
    st.display_month = st.today.month;
    emit(st);
}

void CalendarCubit::goPrev() {
    CalendarState st = state();
    switch (st.view_mode) {
        case ViewMode::Day:
            st.selected_date = addDays(st.selected_date, -1);
            st.display_year  = st.selected_date.year;
            st.display_month = st.selected_date.month;
            break;
        case ViewMode::Week:
            st.selected_date = addDays(st.selected_date, -7);
            st.display_year  = st.selected_date.year;
            st.display_month = st.selected_date.month;
            break;
        case ViewMode::Month: {
            Date next = addMonths(Date{st.display_year, st.display_month, 1}, -1);
            st.display_year  = next.year;
            st.display_month = next.month;
            break;
        }
        case ViewMode::Year:
            --st.display_year;
            break;
    }
    emit(st);
}

void CalendarCubit::goNext() {
    CalendarState st = state();
    switch (st.view_mode) {
        case ViewMode::Day:
            st.selected_date = addDays(st.selected_date, 1);
            st.display_year  = st.selected_date.year;
            st.display_month = st.selected_date.month;
            break;
        case ViewMode::Week:
            st.selected_date = addDays(st.selected_date, 7);
            st.display_year  = st.selected_date.year;
            st.display_month = st.selected_date.month;
            break;
        case ViewMode::Month: {
            Date next = addMonths(Date{st.display_year, st.display_month, 1}, 1);
            st.display_year  = next.year;
            st.display_month = next.month;
            break;
        }
        case ViewMode::Year:
            ++st.display_year;
            break;
    }
    emit(st);
}

void CalendarCubit::toggleSidebar() {
    CalendarState st = state();
    st.show_sidebar = !st.show_sidebar;
    emit(st);
}

void CalendarCubit::setSidebarVisible(bool visible) {
    CalendarState st = state();
    if (st.show_sidebar == visible) return;
    st.show_sidebar = visible;
    emit(st);
}

void CalendarCubit::toggleCategory(Category cat) {
    size_t idx = static_cast<size_t>(cat);
    if (idx >= 4) return;
    CalendarState st = state();
    st.category_visible[idx] = !st.category_visible[idx];
    emit(st);
}

void CalendarCubit::openNewEvent() {
    CalendarState st = state();
    st.show_event_detail = false;
    st.editing_event_id  = 0;
    st.show_new_event    = true;
    emit(st);
}

void CalendarCubit::openEditEvent(uint64_t id) {
    if (!findEvent(id)) return;
    CalendarState st = state();
    st.show_event_detail = false;
    st.selected_event_id = id;
    st.editing_event_id  = id;
    st.show_new_event    = true;
    emit(st);
}

void CalendarCubit::closeNewEvent() {
    CalendarState st = state();
    st.show_new_event   = false;
    st.editing_event_id = 0;
    emit(st);
}

void CalendarCubit::openEventDetail(uint64_t id) {
    if (!findEvent(id)) return;
    CalendarState st = state();
    st.show_new_event    = false;
    st.editing_event_id  = 0;
    st.selected_event_id = id;
    st.show_event_detail = true;
    emit(st);
}

void CalendarCubit::closeEventDetail() {
    CalendarState st = state();
    st.show_event_detail = false;
    emit(st);
}

void CalendarCubit::addEvent(const std::string& title, const std::string& notes, Date d,
                             int hour, int minute, Category cat, bool all_day) {
    if (title.empty()) return;
    CalendarState st = state();
    CalendarEvent ev;
    ev.id           = next_id_++;
    ev.date         = d;
    ev.start_hour   = std::clamp(hour, 0, 23);
    ev.start_min    = std::clamp(minute, 0, 59);
    ev.duration_min = 60;
    ev.title        = title;
    ev.notes        = notes;
    ev.category     = cat;
    ev.all_day      = all_day;
    st.events.push_back(std::move(ev));
    st.show_new_event   = false;
    st.editing_event_id = 0;
    emit(st);
    saveToDisk();
}

void CalendarCubit::updateEvent(uint64_t id, const std::string& title, const std::string& notes, Date d,
                                int hour, int minute, Category cat, bool all_day) {
    if (title.empty()) return;
    CalendarState st = state();
    for (auto& ev : st.events) {
        if (ev.id == id) {
            ev.title      = title;
            ev.notes      = notes;
            ev.date       = d;
            ev.start_hour = std::clamp(hour, 0, 23);
            ev.start_min  = std::clamp(minute, 0, 59);
            ev.category   = cat;
            ev.all_day    = all_day;
            break;
        }
    }
    st.show_new_event    = false;
    st.editing_event_id  = 0;
    st.selected_event_id = id;
    st.show_event_detail = true;
    emit(st);
    saveToDisk();
}

void CalendarCubit::deleteEvent(uint64_t id) {
    CalendarState st = state();
    auto it = std::remove_if(st.events.begin(), st.events.end(),
                             [id](const CalendarEvent& e) { return e.id == id; });
    if (it == st.events.end()) return;
    st.events.erase(it, st.events.end());
    if (st.selected_event_id == id) {
        st.selected_event_id = 0;
        st.show_event_detail = false;
    }
    if (st.editing_event_id == id) {
        st.editing_event_id = 0;
        st.show_new_event   = false;
    }
    emit(st);
    saveToDisk();
}

void CalendarCubit::selectEvent(uint64_t id) {
    CalendarState st = state();
    st.selected_event_id = id;
    emit(st);
}

const CalendarEvent* CalendarCubit::findEvent(uint64_t id) const {
    for (const auto& ev : state().events) {
        if (ev.id == id) return &ev;
    }
    return nullptr;
}

std::vector<CalendarEvent> CalendarCubit::eventsForDate(Date d) const {
    const auto& st = state();
    std::vector<CalendarEvent> out;
    for (const auto& ev : st.events) {
        size_t cidx = static_cast<size_t>(ev.category);
        if (cidx < 4 && !st.category_visible[cidx]) continue;
        if (ev.date == d) out.push_back(ev);
    }
    std::sort(out.begin(), out.end(), [](const CalendarEvent& a, const CalendarEvent& b) {
        if (a.all_day != b.all_day) return a.all_day > b.all_day;
        if (a.start_hour != b.start_hour) return a.start_hour < b.start_hour;
        return a.start_min < b.start_min;
    });
    return out;
}

std::vector<CalendarEvent> CalendarCubit::upcomingEvents(size_t max_count) const {
    const auto& st = state();
    std::vector<CalendarEvent> out;
    for (const auto& ev : st.events) {
        size_t cidx = static_cast<size_t>(ev.category);
        if (cidx < 4 && !st.category_visible[cidx]) continue;
        if (ev.date >= st.today) out.push_back(ev);
    }
    std::sort(out.begin(), out.end(), [](const CalendarEvent& a, const CalendarEvent& b) {
        if (a.date != b.date) return a.date < b.date;
        if (a.start_hour != b.start_hour) return a.start_hour < b.start_hour;
        return a.start_min < b.start_min;
    });
    if (out.size() > max_count) out.resize(max_count);
    return out;
}

} // namespace cal

