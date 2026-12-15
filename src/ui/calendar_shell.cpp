/// @file calendar_shell.cpp
/// @brief CalendarShellState implementation — binds CalendarCubit, GlobalMenu, and Sovereign CSD.

#include "ui/calendar_shell.hpp"
#include "ui/calendar_views.hpp"
#include "ui/controls.hpp"
#include "ui/event_dialogs.hpp"
#include "core/calendar_model.hpp"
#include "core/global_menu_exporter.hpp"
#include "core/i18n.hpp"

#include <algorithm>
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

class CalendarShellState : public State {
public:
    std::shared_ptr<cal::CalendarCubit> cubit_;
    cal::GlobalMenuExporter global_menu_;
    int win_w_ = 1080;
    int win_h_ = 700;
    SlotId resize_slot_ = 0;
    SlotId locale_slot_ = 0;
    size_t menu_poll_cb_ = 0;

    cal::GlobalMenuState buildMenuState(const cal::CalendarState& st) const {
        int tmode = 0;
        switch (ThemeManager::mode()) {
            case ThemeMode::System: tmode = 0; break;
            case ThemeMode::Light:  tmode = 1; break;
            case ThemeMode::Dark:   tmode = 2; break;
            case ThemeMode::Live:   tmode = 3; break;
        }
        return cal::GlobalMenuState{
            .view_mode    = static_cast<int>(st.view_mode),
            .show_sidebar = st.show_sidebar,
            .theme_mode   = tmode,
            .locale_tag   = cal::i18n::current_tag(),
        };
    }

    void handleMenuAction(cal::GlobalMenuAction a) {
        using A = cal::GlobalMenuAction;
        if (!cubit_) return;
        switch (a) {
            case A::NewEvent:      cubit_->openNewEvent(); break;
            case A::GoToToday:     cubit_->goToday(); break;
            case A::QuitApp:       if (App::instance()) App::instance()->quit(); break;
            case A::ViewDay:       cubit_->setViewMode(cal::ViewMode::Day); break;
            case A::ViewWeek:      cubit_->setViewMode(cal::ViewMode::Week); break;
            case A::ViewMonth:     cubit_->setViewMode(cal::ViewMode::Month); break;
            case A::ViewYear:      cubit_->setViewMode(cal::ViewMode::Year); break;
            case A::GoPrev:        cubit_->goPrev(); break;
            case A::GoNext:        cubit_->goNext(); break;
            case A::ToggleSidebar: cubit_->toggleSidebar(); break;
            case A::ThemeSystem:   ThemeManager::setMode(ThemeMode::System); break;
            case A::ThemeLight:    ThemeManager::setMode(ThemeMode::Light); break;
            case A::ThemeDark:     ThemeManager::setMode(ThemeMode::Dark); break;
            case A::ThemeLive:     ThemeManager::setMode(ThemeMode::Live); break;
            case A::None:          break;
        }
        global_menu_.sync_state(buildMenuState(cubit_->state()));
    }

    void initState() override {
        State::initState();
        cubit_ = std::make_shared<cal::CalendarCubit>();
        if (App::instance()) {
            auto& win = App::instance()->window();
            Size sz = win.getSize();
            if (sz.width > 0 && sz.height > 0) {
                win_w_ = static_cast<int>(sz.width);
                win_h_ = static_cast<int>(sz.height);
            }
            resize_slot_ = win.onResize().connect([this](int w, int h) {
                if (!mounted()) return;
                if (w > 0 && h > 0 && (w != win_w_ || h != win_h_)) {
                    setState([this, w, h]() { win_w_ = w; win_h_ = h; });
                }
            });
        }
        locale_slot_ = I18n::onLocaleChanged().connect([this](const Locale&) {
            if (mounted()) {
                setState([] {});
            }
        });

        global_menu_.start(buildMenuState(cubit_->state()));
        menu_poll_cb_ = SchedulerBinding::instance().addFrameCallback([this]() {
            if (!mounted()) return;
            for (auto act : global_menu_.take_pending_actions()) {
                handleMenuAction(act);
            }
        });
    }

    void dispose() override {
        if (menu_poll_cb_ != 0) {
            SchedulerBinding::instance().removeFrameCallback(menu_poll_cb_);
            menu_poll_cb_ = 0;
        }
        global_menu_.stop();
        if (locale_slot_ != 0) {
            I18n::onLocaleChanged().disconnect(locale_slot_);
            locale_slot_ = 0;
        }
        if (App::instance() && resize_slot_ != 0) {
            App::instance()->window().onResize().disconnect(resize_slot_);
            resize_slot_ = 0;
        }
        State::dispose();
    }

    WidgetPtr buildPeriodLabel(const cal::CalendarState& st, const ThemeData& theme) const {
        const bool rtl = cal::i18n::is_rtl();
        const TextDirection dir = cal::i18n::text_direction();
        switch (st.view_mode) {
            case cal::ViewMode::Month:
                return row(RowProps{
                    .align_items = Align::Baseline,
                    .gap = 5.0f,
                    .margin = StyleInsets::only(0.0f, 0.0f, 0.0f, 6.0f),
                    .children = maybeMirror({
                        makeDirText(cal::monthName(st.display_month), TextStyle{
                            .color = theme.text, .font_size = 15.0f, .font_weight = FontWeight::Bold,
                        }, dir),
                        text(std::to_string(st.display_year), TextStyle{
                            .color = theme.disabled_text, .font_size = 14.5f, .font_weight = FontWeight::Light,
                        }),
                    }, rtl)
                });
            case cal::ViewMode::Week: {
                cal::Date ws = cal::startOfWeek(st.selected_date);
                cal::Date we = cal::addDays(ws, 6);
                std::string lbl = cal::i18n::tr("{start_month} {start_day} – {end_month} {end_day}, {year}", {
                    {"start_month", cal::shortMonthName(ws.month)},
                    {"start_day",   std::to_string(ws.day)},
                    {"end_month",   cal::shortMonthName(we.month)},
                    {"end_day",     std::to_string(we.day)},
                    {"year",        std::to_string(we.year)},
                });
                return container(ContainerProps{
                    .margin = StyleInsets::only(0.0f, 0.0f, 0.0f, 6.0f),
                    .child = makeDirText(lbl, TextStyle{
                        .color = theme.text, .font_size = 14.5f, .font_weight = FontWeight::SemiBold,
                    }, dir),
                });
            }
            case cal::ViewMode::Day: {
                const cal::Date d = st.selected_date;
                std::string lbl = cal::i18n::tr("{weekday}, {month} {day}, {year}", {
                    {"weekday", cal::shortWeekdayName(cal::dayOfWeek(d))},
                    {"month",   cal::shortMonthName(d.month)},
                    {"day",     std::to_string(d.day)},
                    {"year",    std::to_string(d.year)},
                });
                return container(ContainerProps{
                    .margin = StyleInsets::only(0.0f, 0.0f, 0.0f, 6.0f),
                    .child = makeDirText(lbl, TextStyle{
                        .color = theme.text, .font_size = 14.5f, .font_weight = FontWeight::SemiBold,
                    }, dir),
                });
            }
            case cal::ViewMode::Year:
                return container(ContainerProps{
                    .margin = StyleInsets::only(0.0f, 0.0f, 0.0f, 6.0f),
                    .child = text(std::to_string(st.display_year), TextStyle{
                        .color = theme.text, .font_size = 15.5f, .font_weight = FontWeight::Bold,
                    }),
                });
        }
        return container();
    }

    WidgetPtr build(BuildContext&) override {
        return bloc_provider<cal::CalendarCubit>(
            [this]() { return cubit_; },
            themeBuilder([this](BuildContext&, const ThemeData& theme) -> WidgetPtr {
                return bloc_builder<cal::CalendarCubit>(
                    [this, theme](BuildContext&, const cal::CalendarState& st) -> WidgetPtr {
                        global_menu_.sync_state(buildMenuState(st));

                        float cur_w = static_cast<float>(win_w_);
                        float cur_h = static_cast<float>(win_h_);
                        if (App::instance()) {
                            Size live = App::instance()->window().getSize();
                            if (live.width > 0.0f && live.height > 0.0f) {
                                cur_w = live.width;
                                cur_h = live.height;
                            }
                        }

                        const bool rtl = cal::i18n::is_rtl();

                        // ── Sovereign CSD Interactive Header ──
                        auto header_nav_group = row(RowProps{
                            .align_items = Align::Center,
                            .gap = 6.0f,
                            .children = maybeMirror({
                                container(ContainerProps{
                                    .color = theme.muted_plate,
                                    .border_radius = BorderRadius::circular(11.0f),
                                    .border = Border(theme.separator, 1.0f),
                                    .padding = StyleInsets::all(2.0f),
                                    .child = makeHeaderPill("☰", st.show_sidebar, theme, [this]() { cubit_->toggleSidebar(); }, 8.0f),
                                }),
                                container(ContainerProps{
                                    .color = theme.muted_plate,
                                    .border_radius = BorderRadius::circular(11.0f),
                                    .border = Border(theme.separator, 1.0f),
                                    .padding = StyleInsets::all(2.0f),
                                    .child = row(RowProps{
                                        .align_items = Align::Center,
                                        .gap = 2.0f,
                                        .children = {
                                            makeHeaderPill("<", false, theme, [this, rtl]() { rtl ? cubit_->goNext() : cubit_->goPrev(); }, 7.0f),
                                            makeHeaderPill(cal::i18n::tr("Today"), false, theme, [this]() { cubit_->goToday(); }, 9.0f),
                                            makeHeaderPill(">", false, theme, [this, rtl]() { rtl ? cubit_->goPrev() : cubit_->goNext(); }, 7.0f),
                                        }
                                    })
                                }),
                                buildPeriodLabel(st, theme),
                            }, rtl)
                        });

                        auto header_event_btn = container(ContainerProps{
                            .color = theme.muted_plate,
                            .border_radius = BorderRadius::circular(11.0f),
                            .border = Border(theme.separator, 1.0f),
                            .padding = StyleInsets::all(2.0f),
                            .child = makeHeaderPill(cal::i18n::tr("+ Event"), st.show_new_event, theme, [this]() { cubit_->openNewEvent(); }, 10.0f),
                        });

                        WidgetPtr header_leading  = rtl ? WidgetPtr(header_event_btn) : WidgetPtr(header_nav_group);
                        WidgetPtr header_trailing = rtl ? WidgetPtr(header_nav_group) : WidgetPtr(header_event_btn);

                        constexpr float kSwitcherW = 72.0f * 4.0f + 4.0f;
                        const float est_leading_w = rtl
                            ? 112.0f
                            : ((st.view_mode == cal::ViewMode::Year) ? 235.0f : 310.0f);
                        const float center_left_pad = std::max(8.0f, (cur_w * 0.5f) - (kSwitcherW * 0.5f) - est_leading_w);

                        auto view_switcher = container(ContainerProps{
                            .margin = StyleInsets::only(0.0f, 0.0f, 0.0f, center_left_pad),
                            .child = std::make_shared<SovereignSegmentedControl>(
                                std::vector<std::string>{
                                    cal::i18n::tr("Day"),
                                    cal::i18n::tr("Week"),
                                    cal::i18n::tr("Month"),
                                    cal::i18n::tr("Year"),
                                },
                                static_cast<int>(st.view_mode),
                                72.0f, 34.0f, theme,
                                [this](int idx) {
                                    cubit_->setViewMode(static_cast<cal::ViewMode>(std::clamp(idx, 0, 3)));
                                }
                            ),
                        });

                        // ── Responsive Body Split ──
                        constexpr float kHeaderH = 48.0f;
                        const float pad = 16.0f;
                        const float body_w = std::max(360.0f, cur_w - pad * 2.0f);
                        const float body_h = std::max(340.0f, cur_h - kHeaderH - pad);

                        const bool sidebar_vis = st.show_sidebar && (body_w >= 720.0f);
                        const float sidebar_w  = sidebar_vis ? std::clamp(body_w * 0.24f, 224.0f, 260.0f) : 0.0f;
                        const float split_gap  = sidebar_vis ? 16.0f : 0.0f;
                        const float main_w     = std::max(320.0f, body_w - sidebar_w - split_gap);

                        WidgetPtr active_view;
                        switch (st.view_mode) {
                            case cal::ViewMode::Day:   active_view = buildDayView(cubit_, st, theme); break;
                            case cal::ViewMode::Week:  active_view = buildWeekView(cubit_, st, theme, main_w, body_h); break;
                            case cal::ViewMode::Month: active_view = buildMonthView(cubit_, st, theme, main_w, body_h); break;
                            case cal::ViewMode::Year:  active_view = buildYearView(cubit_, st, theme, main_w); break;
                        }

                        std::vector<WidgetPtr> split_children = maybeMirror({
                            sidebar_vis
                                ? buildSidebar(cubit_, st, theme, sidebar_w)
                                : container(ContainerProps{
                                      .width = StyleValue::point(0.0f),
                                      .height = StyleValue::percent(100.0f),
                                  }),
                            expanded(active_view),
                        }, rtl);

                        auto main_body = container(ContainerProps{
                            .color = Colors::Transparent,
                            .width = StyleValue::percent(100.0f),
                            .height = StyleValue::percent(100.0f),
                            .padding = StyleInsets::only(0.0f, pad, pad, pad),
                            .child = row(RowProps{
                                .align_items = Align::Stretch,
                                .gap = split_gap,
                                .width = StyleValue::percent(100.0f),
                                .height = StyleValue::percent(100.0f),
                                .children = std::move(split_children),
                            })
                        });

                        // ── Modal Overlays (Event Editor / Event Detail Reader) ──
                        WidgetPtr overlay_modal = nullptr;
                        if (st.show_new_event) {
                            const cal::CalendarEvent* existing = (st.editing_event_id != 0)
                                ? cubit_->findEvent(st.editing_event_id)
                                : nullptr;
                            const bool editing = (existing != nullptr);
                            const cal::Date ev_date = editing ? existing->date : st.selected_date;
                            const uint64_t edit_id = editing ? existing->id : 0;

                            overlay_modal = std::make_shared<EventEditorDialog>(
                                editing, ev_date,
                                editing ? existing->title : "",
                                editing ? existing->notes : "",
                                editing ? existing->start_hour : 10,
                                editing ? existing->all_day : false,
                                editing ? existing->category : cal::Category::Personal,
                                theme,
                                [this, editing, edit_id, ev_date](const std::string& title, const std::string& notes,
                                                                  int hr, int mn, cal::Category cat, bool all_day) {
                                    if (editing) {
                                        cubit_->updateEvent(edit_id, title, notes, ev_date, hr, mn, cat, all_day);
                                    } else {
                                        cubit_->addEvent(title, notes, ev_date, hr, mn, cat, all_day);
                                    }
                                },
                                [this]() { cubit_->closeNewEvent(); }
                            );
                        } else if (st.show_event_detail && st.selected_event_id != 0) {
                            if (const cal::CalendarEvent* ev = cubit_->findEvent(st.selected_event_id)) {
                                uint64_t ev_id = ev->id;
                                overlay_modal = buildEventDetailDialog(
                                    *ev, theme,
                                    [this, ev_id]() { cubit_->openEditEvent(ev_id); },
                                    [this, ev_id]() { cubit_->deleteEvent(ev_id); },
                                    [this]() { cubit_->closeEventDetail(); }
                                );
                            }
                        }

                        WidgetPtr content_root = main_body;
                        if (overlay_modal) {
                            content_root = stack(StackProps{
                                .children = {
                                    positioned(0.0f, 0.0f, 0.0f, 0.0f, main_body),
                                    positioned(0.0f, 0.0f, 0.0f, 0.0f, overlay_modal),
                                },
                                .width = StyleValue::percent(100.0f),
                                .height = StyleValue::percent(100.0f),
                            });
                        }

                        return windowFrame(WindowFrameProps{
                            .content = content_root,
                            .titlebar_leading = header_leading,
                            .titlebar_title_widget = view_switcher,
                            .titlebar_trailing = header_trailing,
                            .title = cal::i18n::tr("Calendar"),
                            .border_radius = theme.window_radius,
                            .background_color = theme.background,
                            .titlebar_style = TitleBarStyle::Sovereign,
                            .enable_resize = true,
                        });
                    }
                );
            })
        );
    }
};

} // namespace

std::unique_ptr<State> CalendarApp::createState() {
    return std::make_unique<CalendarShellState>();
}

} // namespace cal::ui

