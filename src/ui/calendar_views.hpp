#pragma once
/// @file calendar_views.hpp
/// @brief Sidebar, Mini-Month, Month, Week, Day, and Year view builders.

#include "enki/enki.hpp"
#include "core/calendar_model.hpp"

#include <memory>

namespace cal::ui {

[[nodiscard]] enki::WidgetPtr buildMiniMonth(const std::shared_ptr<cal::CalendarCubit>& cubit,
                                             int year, int month,
                                             const cal::CalendarState& st,
                                             const enki::ThemeData& theme,
                                             float cell_sz, bool interactive_days);

[[nodiscard]] enki::WidgetPtr buildSidebar(const std::shared_ptr<cal::CalendarCubit>& cubit,
                                           const cal::CalendarState& st,
                                           const enki::ThemeData& theme,
                                           float width);

[[nodiscard]] enki::WidgetPtr buildMonthView(const std::shared_ptr<cal::CalendarCubit>& cubit,
                                             const cal::CalendarState& st,
                                             const enki::ThemeData& theme,
                                             float avail_w, float avail_h);

[[nodiscard]] enki::WidgetPtr buildWeekView(const std::shared_ptr<cal::CalendarCubit>& cubit,
                                            const cal::CalendarState& st,
                                            const enki::ThemeData& theme,
                                            float avail_w, float avail_h);

[[nodiscard]] enki::WidgetPtr buildDayView(const std::shared_ptr<cal::CalendarCubit>& cubit,
                                           const cal::CalendarState& st,
                                           const enki::ThemeData& theme);

[[nodiscard]] enki::WidgetPtr buildYearView(const std::shared_ptr<cal::CalendarCubit>& cubit,
                                            const cal::CalendarState& st,
                                            const enki::ThemeData& theme,
                                            float avail_w);

} // namespace cal::ui

