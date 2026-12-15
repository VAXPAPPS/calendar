/// @file calendar_views.cpp
/// @brief Sidebar, Mini-Month, Month, Week, Day, and Year view implementations.

#include "ui/calendar_views.hpp"
#include "ui/controls.hpp"
#include "core/i18n.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace cal::ui {

using namespace enki;

namespace {

WidgetPtr makeDirText(std::string s, TextStyle st, TextDirection dir) {
    auto w = text(std::move(s), std::move(st));
    w->text_direction = dir;
    return w;
}

std::vector<WidgetPtr> maybeMirror(std::vector<WidgetPtr> items, bool rtl) {
    if (rtl) std::reverse(items.begin(), items.end());
    return items;
}

} // namespace

WidgetPtr buildMiniMonth(const std::shared_ptr<cal::CalendarCubit>& cubit,
                         int year, int month,
                         const cal::CalendarState& st,
                         const ThemeData& theme,
                         float cell_sz, bool interactive_days) {
    const Color today_badge = (theme.mode == ThemeMode::Live) ? theme.accent : 0xFFFF3B30;
    const Color today_fg    = (theme.mode == ThemeMode::Live) ? theme.on_accent : 0xFFFFFFFF;
    const bool rtl          = cal::i18n::is_rtl();
    const TextDirection dir = cal::i18n::text_direction();

    std::vector<WidgetPtr> dow_cells;
    for (int i = 0; i < 7; ++i) {
        dow_cells.push_back(container(ContainerProps{
            .align = Alignment::Center,
            .width = cell_sz,
            .height = cell_sz * 0.75f,
            .child = makeDirText(cal::shortWeekdayInitial(i), TextStyle{
                .color = theme.disabled_text,
                .font_size = std::max(9.5f, cell_sz * 0.36f),
                .font_weight = FontWeight::SemiBold,
            }, dir),
        }));
    }

    std::vector<WidgetPtr> rows_col;
    rows_col.push_back(row(RowProps{.justify_content = Justify::SpaceBetween, .children = maybeMirror(std::move(dow_cells), rtl)}));

    const int first_dow = cal::dayOfWeek(cal::Date{year, month, 1});
    const int dim       = cal::daysInMonth(year, month);

    int day_num = 1 - first_dow;
    for (int r = 0; r < 6; ++r) {
        std::vector<WidgetPtr> cells;
        for (int c = 0; c < 7; ++c, ++day_num) {
            if (day_num < 1 || day_num > dim) {
                cells.push_back(container(ContainerProps{.width = cell_sz, .height = cell_sz}));
            } else {
                cal::Date d{year, month, day_num};
                bool is_today = (d == st.today);
                bool is_sel   = (d == st.selected_date);

                Color bg = Colors::Transparent;
                Color fg = theme.text;
                std::optional<Border> bdr = std::nullopt;
                if (is_today) {
                    bg = today_badge;
                    fg = today_fg;
                } else if (is_sel) {
                    bg = theme_colors::withAlpha(theme.accent, theme.is_dark ? 0.25f : 0.18f);
                    fg = theme.accent;
                    bdr = Border(theme.accent, 1.0f);
                }

                auto cell = container(ContainerProps{
                    .color = bg,
                    .border_radius = BorderRadius::circular(cell_sz * 0.5f),
                    .border = bdr,
                    .align = Alignment::Center,
                    .width = cell_sz,
                    .height = cell_sz,
                    .child = text(std::to_string(day_num), TextStyle{
                        .color = fg,
                        .font_size = std::max(10.0f, cell_sz * 0.42f),
                        .font_weight = (is_today || is_sel) ? FontWeight::SemiBold : FontWeight::Regular,
                    }),
                });

                if (interactive_days) {
                    cells.push_back(makeClickBox(cell, [cubit, d]() { cubit->selectDate(d); }));
                } else {
                    cells.push_back(cell);
                }
            }
        }
        rows_col.push_back(row(RowProps{.justify_content = Justify::SpaceBetween, .children = maybeMirror(std::move(cells), rtl)}));
    }

    return column(ColumnProps{
        .align_items = Align::Stretch,
        .gap = 2.0f,
        .children = std::move(rows_col),
    });
}

WidgetPtr buildSidebar(const std::shared_ptr<cal::CalendarCubit>& cubit,
                       const cal::CalendarState& st,
                       const ThemeData& theme, float width) {
    const bool rtl          = cal::i18n::is_rtl();
    const TextDirection dir = cal::i18n::text_direction();

    auto mini_header = row(RowProps{
        .justify_content = Justify::SpaceBetween,
        .align_items = Align::Center,
        .width = StyleValue::percent(100.0f),
        .children = maybeMirror({
            makeDirText(cal::i18n::tr("{month} {year}", {
                {"month", cal::shortMonthName(st.display_month)},
                {"year",  std::to_string(st.display_year)},
            }), TextStyle{.color = theme.text, .font_size = 13.5f, .font_weight = FontWeight::SemiBold}, dir),
            row(RowProps{
                .gap = 2.0f,
                .children = {
                    makeHeaderPill("<", false, theme, [cubit, rtl]() { rtl ? cubit->goNext() : cubit->goPrev(); }, 6.0f),
                    makeHeaderPill(">", false, theme, [cubit, rtl]() { rtl ? cubit->goPrev() : cubit->goNext(); }, 6.0f),
                }
            }),
        }, rtl)
    });

    const float mini_cell = std::floor((width - 28.0f) / 7.0f);
    auto mini_month = buildMiniMonth(cubit, st.display_year, st.display_month, st, theme, mini_cell, true);

    std::vector<WidgetPtr> cat_rows;
    cat_rows.push_back(makeDirText(cal::i18n::tr("Calendars"), TextStyle{
        .color = theme.disabled_text,
        .font_size = 11.5f,
        .font_weight = FontWeight::SemiBold,
    }, dir));
    for (int i = 0; i < 4; ++i) {
        auto cat = static_cast<cal::Category>(i);
        bool vis = st.category_visible[static_cast<size_t>(i)];
        Color cc = cal::categoryColor(cat);

        auto item = container(ContainerProps{
            .color = Colors::Transparent,
            .width = StyleValue::percent(100.0f),
            .padding = StyleInsets::symmetric(4.0f, 4.0f),
            .child = row(RowProps{
                .justify_content = rtl ? Justify::End : Justify::Start,
                .align_items = Align::Center,
                .gap = 8.0f,
                .width = StyleValue::percent(100.0f),
                .children = maybeMirror({
                    container(ContainerProps{
                        .color = vis ? cc : Colors::Transparent,
                        .border_radius = BorderRadius::circular(5.0f),
                        .border = Border(cc, 1.5f),
                        .width = 12.0f,
                        .height = 12.0f,
                    }),
                    makeDirText(cal::categoryName(cat), TextStyle{
                        .color = vis ? theme.text : theme.disabled_text,
                        .font_size = 13.0f,
                        .font_weight = FontWeight::Medium,
                    }, dir),
                }, rtl)
            })
        });
        cat_rows.push_back(makeClickBox(item, [cubit, cat]() { cubit->toggleCategory(cat); }));
    }

    std::vector<WidgetPtr> up_rows;
    up_rows.push_back(makeDirText(cal::i18n::tr("Upcoming"), TextStyle{
        .color = theme.disabled_text,
        .font_size = 11.5f,
        .font_weight = FontWeight::SemiBold,
    }, dir));
    auto upcoming = cubit->upcomingEvents(5);
    if (upcoming.empty()) {
        up_rows.push_back(makeDirText(cal::i18n::tr("No upcoming events"), TextStyle{
            .color = theme.disabled_text,
            .font_size = 12.0f,
        }, dir));
    } else {
        for (const auto& ev : upcoming) {
            Color cc = cal::categoryColor(ev.category);
            std::string meta = cal::i18n::tr("{month} {day} · {time}", {
                {"month", cal::shortMonthName(ev.date.month)},
                {"day",   std::to_string(ev.date.day)},
                {"time",  ev.all_day ? cal::i18n::tr("All Day") : cal::formatTime(ev.start_hour, ev.start_min)},
            });
            auto card = container(ContainerProps{
                .color = theme_colors::withAlpha(theme.second_background, theme.is_dark ? 0.45f : 0.72f),
                .border_radius = BorderRadius::circular(9.0f),
                .border = Border(theme.separator, 1.0f),
                .width = StyleValue::percent(100.0f),
                .padding = StyleInsets::symmetric(7.0f, 9.0f),
                .child = row(RowProps{
                    .justify_content = rtl ? Justify::End : Justify::Start,
                    .align_items = Align::Center,
                    .gap = 8.0f,
                    .width = StyleValue::percent(100.0f),
                    .children = maybeMirror({
                        container(ContainerProps{
                            .color = cc,
                            .border_radius = BorderRadius::circular(2.0f),
                            .width = 3.5f,
                            .height = 28.0f,
                        }),
                        column(ColumnProps{
                            .align_items = rtl ? Align::End : Align::Start,
                            .gap = 1.0f,
                            .children = {
                                makeDirText(ev.title, TextStyle{.color = theme.text, .font_size = 12.5f, .font_weight = FontWeight::SemiBold}, dir),
                                makeDirText(meta, TextStyle{.color = theme.disabled_text, .font_size = 11.0f}, dir),
                            }
                        }),
                    }, rtl)
                })
            });
            cal::Date ev_d = ev.date;
            uint64_t ev_id = ev.id;
            up_rows.push_back(makeClickBox(card, [cubit, ev_d, ev_id]() {
                cubit->selectDate(ev_d);
                cubit->openEventDetail(ev_id);
            }));
        }
    }

    return container(ContainerProps{
        .color = theme_colors::withAlpha(theme.second_background, theme.is_dark ? 0.34f : 0.48f),
        .border_radius = BorderRadius::circular(14.0f),
        .border = Border(theme.separator, 1.0f),
        .width = StyleValue::point(width),
        .height = StyleValue::percent(100.0f),
        .padding = StyleInsets::all(14.0f),
        .child = scrollView(column(ColumnProps{
            .align_items = Align::Stretch,
            .gap = 16.0f,
            .width = StyleValue::percent(100.0f),
            .children = {
                column(ColumnProps{.align_items = Align::Stretch, .gap = 8.0f, .children = {mini_header, mini_month}}),
                divider(DividerProps{.thickness = 1.0f, .color = theme.separator}),
                column(ColumnProps{.align_items = Align::Stretch, .gap = 4.0f, .children = std::move(cat_rows)}),
                divider(DividerProps{.thickness = 1.0f, .color = theme.separator}),
                column(ColumnProps{.align_items = Align::Stretch, .gap = 6.0f, .children = std::move(up_rows)}),
            }
        })),
    });
}

WidgetPtr buildMonthView(const std::shared_ptr<cal::CalendarCubit>& cubit,
                         const cal::CalendarState& st,
                         const ThemeData& theme, float avail_w, float avail_h) {
    const Color today_badge = (theme.mode == ThemeMode::Live) ? theme.accent : 0xFFFF3B30;
    const Color today_fg    = (theme.mode == ThemeMode::Live) ? theme.on_accent : 0xFFFFFFFF;
    const bool rtl          = cal::i18n::is_rtl();
    const TextDirection dir = cal::i18n::text_direction();

    const float cell_w = std::max(60.0f, std::floor(avail_w / 7.0f));
    const float grid_h = std::max(280.0f, avail_h - 30.0f);
    const float cell_h = std::max(54.0f, std::floor(grid_h / 6.0f));

    std::vector<WidgetPtr> dow_headers;
    for (int i = 0; i < 7; ++i) {
        bool weekend = (i == 0 || i == 6);
        dow_headers.push_back(container(ContainerProps{
            .align = rtl ? Alignment::CenterLeft : Alignment::CenterRight,
            .width = cell_w,
            .height = 24.0f,
            .padding = rtl ? StyleInsets::only(0.0f, 0.0f, 0.0f, 8.0f) : StyleInsets::only(0.0f, 8.0f, 0.0f, 0.0f),
            .child = makeDirText(cal::shortWeekdayName(i), TextStyle{
                .color = weekend ? theme_colors::withAlpha(theme.disabled_text, 0.72f) : theme.disabled_text,
                .font_size = 12.0f,
                .font_weight = FontWeight::SemiBold,
            }, dir),
        }));
    }

    const int first_dow = cal::dayOfWeek(cal::Date{st.display_year, st.display_month, 1});
    cal::Date cursor = cal::addDays(cal::Date{st.display_year, st.display_month, 1}, -first_dow);

    std::vector<WidgetPtr> grid_rows;
    grid_rows.push_back(row(RowProps{.children = maybeMirror(std::move(dow_headers), rtl)}));

    for (int r = 0; r < 6; ++r) {
        std::vector<WidgetPtr> row_cells;
        for (int c = 0; c < 7; ++c) {
            cal::Date d = cursor;
            cursor = cal::addDays(cursor, 1);

            const bool in_month = (d.month == st.display_month);
            const bool is_today = (d == st.today);
            const bool is_sel   = (d == st.selected_date);
            const bool weekend  = (c == 0 || c == 6);

            Color cell_bg = Colors::Transparent;
            if (is_sel) {
                cell_bg = theme_colors::withAlpha(theme.accent, theme.is_dark ? 0.14f : 0.09f);
            } else if (weekend) {
                cell_bg = theme_colors::withAlpha(theme.second_background, theme.is_dark ? 0.22f : 0.30f);
            }

            auto day_badge = container(ContainerProps{
                .color = is_today ? today_badge : Colors::Transparent,
                .border_radius = BorderRadius::circular(12.0f),
                .align = Alignment::Center,
                .width = 24.0f,
                .height = 24.0f,
                .child = text(std::to_string(d.day), TextStyle{
                    .color = is_today ? today_fg : (in_month ? theme.text : theme_colors::withAlpha(theme.disabled_text, 0.50f)),
                    .font_size = 12.5f,
                    .font_weight = is_today ? FontWeight::Bold : FontWeight::Medium,
                }),
            });

            std::vector<WidgetPtr> cell_items;
            cell_items.push_back(row(RowProps{
                .justify_content = rtl ? Justify::Start : Justify::End,
                .width = StyleValue::percent(100.0f),
                .children = { day_badge },
            }));

            auto day_events = cubit->eventsForDate(d);
            const size_t max_pills = (cell_h >= 96.0f) ? 3 : ((cell_h >= 72.0f) ? 2 : 1);
            for (size_t i = 0; i < std::min(day_events.size(), max_pills); ++i) {
                const auto& ev = day_events[i];
                Color cc = cal::categoryColor(ev.category);
                uint64_t ev_id = ev.id;
                auto ev_pill = container(ContainerProps{
                    .color = theme_colors::withAlpha(cc, theme.is_dark ? 0.28f : 0.18f),
                    .border_radius = BorderRadius::circular(5.0f),
                    .width = StyleValue::percent(100.0f),
                    .padding = StyleInsets::symmetric(2.0f, 5.0f),
                    .child = row(RowProps{
                        .justify_content = rtl ? Justify::End : Justify::Start,
                        .align_items = Align::Center,
                        .gap = 4.0f,
                        .width = StyleValue::percent(100.0f),
                        .children = maybeMirror({
                            container(ContainerProps{
                                .color = cc,
                                .border_radius = BorderRadius::circular(2.5f),
                                .width = 5.0f,
                                .height = 5.0f,
                            }),
                            makeDirText(ev.title, TextStyle{
                                .color = theme.text,
                                .font_size = 11.0f,
                                .font_weight = FontWeight::Medium,
                            }, dir),
                        }, rtl)
                    })
                });
                cell_items.push_back(makeClickBox(ev_pill, [cubit, d, ev_id]() {
                    cubit->selectDate(d);
                    cubit->openEventDetail(ev_id);
                }));
            }
            if (day_events.size() > max_pills) {
                cell_items.push_back(makeDirText(cal::i18n::tr("+{count} more", {
                    {"count", std::to_string(day_events.size() - max_pills)},
                }), TextStyle{
                    .color = theme.disabled_text,
                    .font_size = 10.5f,
                }, dir));
            }

            auto cell = container(ContainerProps{
                .color = cell_bg,
                .border = Border(is_sel ? theme_colors::withAlpha(theme.accent, 0.55f) : theme.separator,
                                 is_sel ? 1.5f : 0.75f),
                .clip_content = true,
                .width = cell_w,
                .height = cell_h,
                .padding = StyleInsets::all(5.0f),
                .child = column(ColumnProps{
                    .align_items = Align::Stretch,
                    .gap = 3.0f,
                    .width = StyleValue::percent(100.0f),
                    .children = std::move(cell_items),
                }),
            });

            row_cells.push_back(makeClickBox(
                cell,
                [cubit, d]() { cubit->selectDate(d); },
                [cubit, d]() { cubit->selectDate(d); cubit->openNewEvent(); }
            ));
        }
        grid_rows.push_back(row(RowProps{.children = maybeMirror(std::move(row_cells), rtl)}));
    }

    return container(ContainerProps{
        .color = theme_colors::withAlpha(theme.second_background, theme.is_dark ? 0.24f : 0.45f),
        .border_radius = BorderRadius::circular(14.0f),
        .border = Border(theme.separator, 1.0f),
        .clip_content = true,
        .width = StyleValue::percent(100.0f),
        .height = StyleValue::percent(100.0f),
        .child = column(ColumnProps{.children = std::move(grid_rows)}),
    });
}

WidgetPtr buildWeekView(const std::shared_ptr<cal::CalendarCubit>& cubit,
                        const cal::CalendarState& st,
                        const ThemeData& theme, float avail_w, float avail_h) {
    const Color today_badge = (theme.mode == ThemeMode::Live) ? theme.accent : 0xFFFF3B30;
    const Color today_fg    = (theme.mode == ThemeMode::Live) ? theme.on_accent : 0xFFFFFFFF;
    const bool rtl          = cal::i18n::is_rtl();
    const TextDirection dir = cal::i18n::text_direction();

    cal::Date week_start = cal::startOfWeek(st.selected_date);

    const float col_w = std::max(72.0f, std::floor((avail_w - 4.0f) / 7.0f));
    const float col_h = std::max(300.0f, avail_h - 4.0f);

    std::vector<WidgetPtr> cols;
    for (int i = 0; i < 7; ++i) {
        cal::Date d = cal::addDays(week_start, i);
        bool is_today = (d == st.today);
        bool is_sel   = (d == st.selected_date);

        auto day_hdr = column(ColumnProps{
            .align_items = Align::Center,
            .gap = 4.0f,
            .padding = StyleInsets::symmetric(8.0f, 0.0f),
            .children = {
                makeDirText(cal::shortWeekdayName(i), TextStyle{
                    .color = is_today ? today_badge : theme.disabled_text,
                    .font_size = 11.5f,
                    .font_weight = FontWeight::SemiBold,
                }, dir),
                container(ContainerProps{
                    .color = is_today ? today_badge : (is_sel ? theme_colors::withAlpha(theme.accent, 0.20f) : Colors::Transparent),
                    .border_radius = BorderRadius::circular(15.0f),
                    .align = Alignment::Center,
                    .width = 30.0f,
                    .height = 30.0f,
                    .child = text(std::to_string(d.day), TextStyle{
                        .color = is_today ? today_fg : theme.text,
                        .font_size = 14.0f,
                        .font_weight = FontWeight::SemiBold,
                    }),
                }),
            }
        });

        std::vector<WidgetPtr> ev_cards;
        auto evs = cubit->eventsForDate(d);
        for (const auto& ev : evs) {
            Color cc = cal::categoryColor(ev.category);
            uint64_t ev_id = ev.id;
            auto ev_card = container(ContainerProps{
                .color = theme_colors::withAlpha(cc, theme.is_dark ? 0.28f : 0.18f),
                .border_radius = BorderRadius::circular(8.0f),
                .border = Border(theme_colors::withAlpha(cc, 0.55f), 1.0f),
                .width = StyleValue::percent(100.0f),
                .padding = StyleInsets::all(7.0f),
                .child = column(ColumnProps{
                    .align_items = rtl ? Align::End : Align::Start,
                    .gap = 2.0f,
                    .children = {
                        makeDirText(ev.all_day ? cal::i18n::tr("All Day") : cal::formatTime(ev.start_hour, ev.start_min), TextStyle{
                            .color = cc, .font_size = 10.5f, .font_weight = FontWeight::SemiBold,
                        }, dir),
                        makeDirText(ev.title, TextStyle{
                            .color = theme.text, .font_size = 12.0f, .font_weight = FontWeight::Medium,
                        }, dir),
                    }
                })
            });
            ev_cards.push_back(makeClickBox(ev_card, [cubit, d, ev_id]() {
                cubit->selectDate(d);
                cubit->openEventDetail(ev_id);
            }));
        }

        auto col_box = container(ContainerProps{
            .color = is_sel
                ? theme_colors::withAlpha(theme.accent, theme.is_dark ? 0.10f : 0.06f)
                : theme_colors::withAlpha(theme.second_background, theme.is_dark ? 0.22f : 0.40f),
            .border = Border(theme.separator, 0.75f),
            .width = col_w,
            .height = col_h,
            .padding = StyleInsets::all(6.0f),
            .child = column(ColumnProps{
                .align_items = Align::Stretch,
                .gap = 6.0f,
                .width = StyleValue::percent(100.0f),
                .height = StyleValue::percent(100.0f),
                .children = {
                    makeClickBox(day_hdr, [cubit, d]() { cubit->selectDate(d); }),
                    divider(DividerProps{.thickness = 1.0f, .color = theme.separator}),
                    expanded(scrollView(column(ColumnProps{
                        .align_items = Align::Stretch,
                        .gap = 6.0f,
                        .width = StyleValue::percent(100.0f),
                        .children = std::move(ev_cards),
                    }))),
                }
            })
        });
        cols.push_back(col_box);
    }

    return container(ContainerProps{
        .border_radius = BorderRadius::circular(14.0f),
        .border = Border(theme.separator, 1.0f),
        .clip_content = true,
        .width = StyleValue::percent(100.0f),
        .height = StyleValue::percent(100.0f),
        .child = row(RowProps{.children = maybeMirror(std::move(cols), rtl)}),
    });
}

WidgetPtr buildDayView(const std::shared_ptr<cal::CalendarCubit>& cubit,
                       const cal::CalendarState& st,
                       const ThemeData& theme) {
    const bool rtl          = cal::i18n::is_rtl();
    const TextDirection dir = cal::i18n::text_direction();
    const cal::Date d = st.selected_date;
    auto evs = cubit->eventsForDate(d);

    std::vector<WidgetPtr> cards;
    if (evs.empty()) {
        cards.push_back(container(ContainerProps{
            .color = theme_colors::withAlpha(theme.second_background, theme.is_dark ? 0.30f : 0.50f),
            .border_radius = BorderRadius::circular(14.0f),
            .border = Border(theme.separator, 1.0f),
            .align = Alignment::Center,
            .width = StyleValue::percent(100.0f),
            .height = 180.0f,
            .child = column(ColumnProps{
                .align_items = Align::Center,
                .gap = 6.0f,
                .children = {
                    makeDirText(cal::i18n::tr("No events scheduled"), TextStyle{.color = theme.text, .font_size = 16.0f, .font_weight = FontWeight::SemiBold}, dir),
                    makeDirText(cal::i18n::tr("Click \"+ Event\" in the header to schedule something for this day."), TextStyle{.color = theme.disabled_text, .font_size = 13.0f}, dir),
                }
            })
        }));
    } else {
        for (const auto& ev : evs) {
            Color cc = cal::categoryColor(ev.category);
            uint64_t ev_id = ev.id;
            std::string subtitle = cal::i18n::tr("{time} · {category}", {
                {"time",     ev.all_day ? cal::i18n::tr("All Day") : cal::formatTime(ev.start_hour, ev.start_min)},
                {"category", cal::categoryName(ev.category)},
            });
            if (!ev.notes.empty()) {
                subtitle += " · " + ev.notes.substr(0, 60) + (ev.notes.size() > 60 ? "..." : "");
            }

            auto card = container(ContainerProps{
                .color = theme_colors::withAlpha(theme.second_background, theme.is_dark ? 0.45f : 0.78f),
                .border_radius = BorderRadius::circular(12.0f),
                .border = Border(theme.separator, 1.0f),
                .width = StyleValue::percent(100.0f),
                .padding = StyleInsets::symmetric(12.0f, 16.0f),
                .child = row(RowProps{
                    .justify_content = Justify::SpaceBetween,
                    .align_items = Align::Center,
                    .width = StyleValue::percent(100.0f),
                    .children = maybeMirror({
                        makeClickBox(row(RowProps{
                            .align_items = Align::Center,
                            .gap = 12.0f,
                            .children = maybeMirror({
                                container(ContainerProps{
                                    .color = cc,
                                    .border_radius = BorderRadius::circular(3.0f),
                                    .width = 5.0f,
                                    .height = 38.0f,
                                }),
                                column(ColumnProps{
                                    .align_items = rtl ? Align::End : Align::Start,
                                    .gap = 2.0f,
                                    .children = {
                                        makeDirText(ev.title, TextStyle{.color = theme.text, .font_size = 15.0f, .font_weight = FontWeight::SemiBold}, dir),
                                        makeDirText(subtitle, TextStyle{.color = theme.disabled_text, .font_size = 12.5f}, dir),
                                    }
                                }),
                            }, rtl)
                        }), [cubit, ev_id]() { cubit->openEventDetail(ev_id); }),
                        row(RowProps{
                            .align_items = Align::Center,
                            .gap = 6.0f,
                            .children = maybeMirror({
                                makeHeaderPill(cal::i18n::tr("Edit"), false, theme, [cubit, ev_id]() {
                                    cubit->openEditEvent(ev_id);
                                }, 10.0f),
                                makeHeaderPill(cal::i18n::tr("Delete"), false, theme, [cubit, ev_id]() {
                                    cubit->deleteEvent(ev_id);
                                }, 10.0f),
                            }, rtl)
                        }),
                    }, rtl)
                })
            });
            cards.push_back(card);
        }
    }

    return scrollView(column(ColumnProps{
        .align_items = Align::Stretch,
        .gap = 10.0f,
        .width = StyleValue::percent(100.0f),
        .children = std::move(cards),
    }));
}

WidgetPtr buildYearView(const std::shared_ptr<cal::CalendarCubit>& cubit,
                        const cal::CalendarState& st,
                        const ThemeData& theme, float avail_w) {
    const bool rtl          = cal::i18n::is_rtl();
    const TextDirection dir = cal::i18n::text_direction();
    const int cols = (avail_w >= 860.0f) ? 4 : ((avail_w >= 600.0f) ? 3 : 2);
    const float gap = 14.0f;
    const float card_w = std::max(160.0f, std::floor((avail_w - gap * (cols - 1) - 8.0f) / cols));
    const float mini_cell = std::max(18.0f, std::floor((card_w - 24.0f) / 7.0f));

    std::vector<WidgetPtr> rows_vec;
    for (int m = 1; m <= 12; m += cols) {
        std::vector<WidgetPtr> row_cards;
        for (int c = 0; c < cols && (m + c) <= 12; ++c) {
            int month_i = m + c;
            bool is_cur_m = (st.display_year == st.today.year && month_i == st.today.month);
            auto card = container(ContainerProps{
                .color = theme_colors::withAlpha(theme.second_background, theme.is_dark ? 0.32f : 0.55f),
                .border_radius = BorderRadius::circular(12.0f),
                .border = Border(is_cur_m ? theme.accent : theme.separator, 1.0f),
                .width = card_w,
                .padding = StyleInsets::all(11.0f),
                .child = column(ColumnProps{
                    .align_items = Align::Stretch,
                    .gap = 6.0f,
                    .children = {
                        makeDirText(cal::monthName(month_i), TextStyle{
                            .color = is_cur_m ? theme.accent : theme.text,
                            .font_size = 13.5f,
                            .font_weight = FontWeight::SemiBold,
                        }, dir),
                        buildMiniMonth(cubit, st.display_year, month_i, st, theme, mini_cell, false),
                    }
                })
            });
            row_cards.push_back(makeClickBox(card, [cubit, y = st.display_year, month_i]() {
                cubit->selectDate(cal::Date{y, month_i, 1});
                cubit->setViewMode(cal::ViewMode::Month);
            }));
        }
        rows_vec.push_back(row(RowProps{.gap = gap, .children = maybeMirror(std::move(row_cards), rtl)}));
    }

    return scrollView(column(ColumnProps{
        .align_items = Align::Stretch,
        .gap = gap,
        .width = StyleValue::percent(100.0f),
        .children = std::move(rows_vec),
    }));
}

} // namespace cal::ui

