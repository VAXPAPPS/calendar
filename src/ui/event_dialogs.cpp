/// @file event_dialogs.cpp
/// @brief Event Detail reader and Create/Edit Event modal dialog implementations.

#include "ui/event_dialogs.hpp"
#include "ui/controls.hpp"
#include "core/i18n.hpp"

#include <algorithm>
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

WidgetPtr buildEventDetailDialog(const cal::CalendarEvent& ev, const ThemeData& t,
                                 std::function<void()> on_edit,
                                 std::function<void()> on_delete,
                                 std::function<void()> on_close) {
    const bool rtl          = cal::i18n::is_rtl();
    const TextDirection dir = cal::i18n::text_direction();
    const Color cc = cal::categoryColor(ev.category);
    const std::string date_str = cal::i18n::tr("{weekday}, {month} {day}, {year}", {
        {"weekday", cal::weekdayName(cal::dayOfWeek(ev.date))},
        {"month",   cal::monthName(ev.date.month)},
        {"day",     std::to_string(ev.date.day)},
        {"year",    std::to_string(ev.date.year)},
    });
    const std::string time_str = ev.all_day ? cal::i18n::tr("All Day") : cal::formatTime(ev.start_hour, ev.start_min);

    auto cat_badge = container(ContainerProps{
        .color = theme_colors::withAlpha(cc, t.is_dark ? 0.26f : 0.16f),
        .border_radius = BorderRadius::circular(10.0f),
        .border = Border(theme_colors::withAlpha(cc, 0.55f), 1.0f),
        .padding = StyleInsets::symmetric(4.0f, 10.0f),
        .child = row(RowProps{
            .align_items = Align::Center,
            .gap = 6.0f,
            .children = maybeMirror({
                container(ContainerProps{
                    .color = cc,
                    .border_radius = BorderRadius::circular(4.0f),
                    .width = 8.0f,
                    .height = 8.0f,
                }),
                makeDirText(cal::categoryName(ev.category), TextStyle{
                    .color = cc, .font_size = 12.0f, .font_weight = FontWeight::SemiBold,
                }, dir),
            }, rtl)
        })
    });

    const bool has_notes = !ev.notes.empty();
    auto notes_box = container(ContainerProps{
        .color = theme_colors::withAlpha(t.background, t.is_dark ? 0.55f : 0.72f),
        .border_radius = BorderRadius::circular(10.0f),
        .border = Border(t.separator, 1.0f),
        .width = StyleValue::percent(100.0f),
        .height = StyleValue::point(140.0f),
        .padding = StyleInsets::all(12.0f),
        .child = scrollView(column(ColumnProps{
            .align_items = rtl ? Align::End : Align::Start,
            .width = StyleValue::percent(100.0f),
            .children = {
                makeDirText(has_notes ? ev.notes : cal::i18n::tr("No notes added for this event."), TextStyle{
                    .color = has_notes ? t.text : t.disabled_text,
                    .font_size = 13.5f,
                    .font_weight = FontWeight::Regular,
                }, dir),
            }
        })),
    });

    auto del_btn = std::make_shared<PillButton>(
        cal::i18n::tr("Delete"), t.dialog_destructive_bg, theme_colors::withAlpha(t.destructive, 0.36f),
        t.destructive, theme_colors::withAlpha(t.destructive, 0.45f),
        13.0f, 10.0f, 8.0f, 14.0f, FontWeight::SemiBold, std::move(on_delete));

    auto close_btn = std::make_shared<PillButton>(
        cal::i18n::tr("Close"), t.muted_plate, theme_colors::withAlpha(t.text, 0.12f),
        t.text, t.separator, 13.0f, 10.0f, 8.0f, 16.0f, FontWeight::Medium, std::move(on_close));

    auto edit_btn = std::make_shared<PillButton>(
        cal::i18n::tr("Edit"), t.accent, theme_colors::tintColor(t.accent, 0x26FFFFFF),
        t.on_accent, 0, 13.0f, 10.0f, 8.0f, 18.0f, FontWeight::SemiBold, std::move(on_edit));

    auto card = container(ContainerProps{
        .color = t.is_dark ? 0xF51E2026 : 0xFAFFFFFF,
        .border_radius = BorderRadius::circular(16.0f),
        .border = Border(t.separator, 1.0f),
        .box_shadow = {BoxShadow::standard(0x55000000, 24.0f, 10.0f)},
        .width = StyleValue::point(460.0f),
        .padding = StyleInsets::all(22.0f),
        .child = column(ColumnProps{
            .align_items = Align::Stretch,
            .gap = 14.0f,
            .children = {
                row(RowProps{
                    .justify_content = Justify::SpaceBetween,
                    .align_items = Align::Center,
                    .width = StyleValue::percent(100.0f),
                    .children = maybeMirror({
                        cat_badge,
                        makeDirText(time_str, TextStyle{.color = t.disabled_text, .font_size = 12.5f, .font_weight = FontWeight::SemiBold}, dir),
                    }, rtl)
                }),
                column(ColumnProps{
                    .align_items = rtl ? Align::End : Align::Start,
                    .gap = 4.0f,
                    .children = {
                        makeDirText(ev.title, TextStyle{.color = t.text, .font_size = 20.0f, .font_weight = FontWeight::Bold}, dir),
                        makeDirText(date_str, TextStyle{.color = t.disabled_text, .font_size = 13.0f}, dir),
                    }
                }),
                column(ColumnProps{
                    .align_items = rtl ? Align::End : Align::Start,
                    .gap = 6.0f,
                    .children = {
                        makeDirText(cal::i18n::tr("Notes"), TextStyle{.color = t.disabled_text, .font_size = 12.0f, .font_weight = FontWeight::SemiBold}, dir),
                        notes_box,
                    }
                }),
                row(RowProps{
                    .justify_content = Justify::SpaceBetween,
                    .align_items = Align::Center,
                    .width = StyleValue::percent(100.0f),
                    .margin = StyleInsets::only(4.0f, 0.0f, 0.0f, 0.0f),
                    .children = maybeMirror({
                        del_btn,
                        row(RowProps{.gap = 10.0f, .children = maybeMirror({ close_btn, edit_btn }, rtl)}),
                    }, rtl)
                }),
            }
        })
    });

    return container(ContainerProps{
        .color = 0x70000000,
        .align = Alignment::Center,
        .width = StyleValue::percent(100.0f),
        .height = StyleValue::percent(100.0f),
        .child = card,
    });
}

namespace {

class EventEditorDialogState : public State {
public:
    std::shared_ptr<TextFieldController> title_ctrl_ = std::make_shared<TextFieldController>();
    std::shared_ptr<TextFieldController> notes_ctrl_ = std::make_shared<TextFieldController>();
    int selected_hour_ = 10;
    bool all_day_ = false;
    cal::Category selected_cat_ = cal::Category::Personal;

    void initState() override {
        State::initState();
        const auto* w = static_cast<const EventEditorDialog*>(widget());
        title_ctrl_->text = w->initial_title;
        notes_ctrl_->text = w->initial_notes;
        selected_hour_    = w->initial_hour;
        all_day_          = w->initial_all_day;
        selected_cat_     = w->initial_cat;
    }

    WidgetPtr build(BuildContext&) override {
        const auto* w = static_cast<const EventEditorDialog*>(widget());
        const auto& t = w->theme;
        const bool rtl          = cal::i18n::is_rtl();
        const TextDirection dir = cal::i18n::text_direction();

        std::string date_str = cal::i18n::tr("{weekday}, {month} {day}, {year}", {
            {"weekday", cal::weekdayName(cal::dayOfWeek(w->target_date))},
            {"month",   cal::monthName(w->target_date.month)},
            {"day",     std::to_string(w->target_date.day)},
            {"year",    std::to_string(w->target_date.year)},
        });

        auto title_input = container(ContainerProps{
            .color = theme_colors::withAlpha(t.background, t.is_dark ? 0.72f : 0.92f),
            .border_radius = BorderRadius::circular(10.0f),
            .border = Border(t.separator, 1.0f),
            .width = StyleValue::percent(100.0f),
            .padding = StyleInsets::symmetric(10.0f, 12.0f),
            .child = std::make_shared<TextFieldWidget>(TextFieldProps{
                .controller = title_ctrl_,
                .style = TextStyle{.color = t.text, .font_size = 14.0f, .font_weight = FontWeight::Medium},
                .hint_text = cal::i18n::tr("Event title (e.g. Team Standup)"),
                .auto_focus = true,
                .cursor_color = t.accent,
                .selection_color = theme_colors::withAlpha(t.accent, 0.30f),
            }),
        });

        auto notes_input = container(ContainerProps{
            .color = theme_colors::withAlpha(t.background, t.is_dark ? 0.72f : 0.92f),
            .border_radius = BorderRadius::circular(10.0f),
            .border = Border(t.separator, 1.0f),
            .width = StyleValue::percent(100.0f),
            .height = StyleValue::point(104.0f),
            .padding = StyleInsets::symmetric(10.0f, 12.0f),
            .child = std::make_shared<TextFieldWidget>(TextFieldProps{
                .controller = notes_ctrl_,
                .style = TextStyle{.color = t.text, .font_size = 13.0f, .font_weight = FontWeight::Regular},
                .hint_text = cal::i18n::tr("Notes, agenda, or details..."),
                .max_lines = 4,
                .cursor_color = t.accent,
                .selection_color = theme_colors::withAlpha(t.accent, 0.30f),
            }),
        });

        struct TimePreset { int hour; bool all_day; };
        static constexpr TimePreset kPresets[] = {
            {0, true}, {9, false}, {11, false}, {14, false}, {17, false}, {20, false},
        };
        std::vector<WidgetPtr> time_pills;
        for (const auto& pr : kPresets) {
            bool active = (all_day_ && pr.all_day) || (!all_day_ && !pr.all_day && selected_hour_ == pr.hour);
            std::string label = pr.all_day ? cal::i18n::tr("All Day") : cal::formatTime(pr.hour, 0);
            time_pills.push_back(makeHeaderPill(label, active, t, [this, pr]() {
                setState([this, pr]() {
                    all_day_ = pr.all_day;
                    if (!pr.all_day) selected_hour_ = pr.hour;
                });
            }, 8.0f));
        }

        std::vector<WidgetPtr> cat_pills;
        for (int i = 0; i < 4; ++i) {
            auto cat = static_cast<cal::Category>(i);
            bool active = (selected_cat_ == cat);
            Color cc = cal::categoryColor(cat);
            auto chip = container(ContainerProps{
                .color = active ? theme_colors::withAlpha(cc, t.is_dark ? 0.28f : 0.18f) : t.muted_plate,
                .border_radius = BorderRadius::circular(10.0f),
                .border = Border(active ? cc : t.separator, 1.0f),
                .padding = StyleInsets::symmetric(5.0f, 10.0f),
                .child = row(RowProps{
                    .align_items = Align::Center,
                    .gap = 6.0f,
                    .children = maybeMirror({
                        container(ContainerProps{
                            .color = cc,
                            .border_radius = BorderRadius::circular(4.0f),
                            .width = 8.0f,
                            .height = 8.0f,
                        }),
                        makeDirText(cal::categoryName(cat), TextStyle{
                            .color = active ? t.text : t.disabled_text,
                            .font_size = 12.0f,
                            .font_weight = active ? FontWeight::SemiBold : FontWeight::Medium,
                        }, dir),
                    }, rtl)
                })
            });
            cat_pills.push_back(makeClickBox(chip, [this, cat]() {
                setState([this, cat]() { selected_cat_ = cat; });
            }));
        }

        auto cancel_btn = std::make_shared<PillButton>(
            cal::i18n::tr("Cancel"), t.muted_plate, theme_colors::withAlpha(t.text, 0.12f),
            t.text, t.separator, 13.0f, 10.0f, 8.0f, 16.0f, FontWeight::Medium,
            w->on_cancel);

        auto save_btn = std::make_shared<PillButton>(
            w->is_editing ? cal::i18n::tr("Save Changes") : cal::i18n::tr("Add Event"),
            t.accent, theme_colors::tintColor(t.accent, 0x26FFFFFF),
            t.on_accent, 0, 13.0f, 10.0f, 8.0f, 18.0f, FontWeight::SemiBold,
            [this, w]() {
                std::string txt = title_ctrl_->text;
                if (txt.empty()) txt = cal::i18n::tr("New Event");
                if (w->on_save) w->on_save(txt, notes_ctrl_->text, selected_hour_, 0, selected_cat_, all_day_);
            });

        auto card = container(ContainerProps{
            .color = t.is_dark ? 0xF51E2026 : 0xFAFFFFFF,
            .border_radius = BorderRadius::circular(16.0f),
            .border = Border(t.separator, 1.0f),
            .box_shadow = {BoxShadow::standard(0x55000000, 24.0f, 10.0f)},
            .width = StyleValue::point(460.0f),
            .padding = StyleInsets::all(22.0f),
            .child = column(ColumnProps{
                .align_items = Align::Stretch,
                .gap = 12.0f,
                .children = {
                    column(ColumnProps{
                        .align_items = rtl ? Align::End : Align::Start,
                        .gap = 2.0f,
                        .children = {
                            makeDirText(w->is_editing ? cal::i18n::tr("Edit Event") : cal::i18n::tr("New Event"),
                                 TextStyle{.color = t.text, .font_size = 18.0f, .font_weight = FontWeight::Bold}, dir),
                            makeDirText(date_str, TextStyle{.color = t.disabled_text, .font_size = 12.5f}, dir),
                        }
                    }),
                    title_input,
                    notes_input,
                    column(ColumnProps{
                        .align_items = rtl ? Align::End : Align::Start,
                        .gap = 6.0f,
                        .children = {
                            makeDirText(cal::i18n::tr("Time"), TextStyle{.color = t.disabled_text, .font_size = 12.0f, .font_weight = FontWeight::SemiBold}, dir),
                            row(RowProps{.gap = 4.0f, .children = maybeMirror(std::move(time_pills), rtl)}),
                        }
                    }),
                    column(ColumnProps{
                        .align_items = rtl ? Align::End : Align::Start,
                        .gap = 6.0f,
                        .children = {
                            makeDirText(cal::i18n::tr("Calendar"), TextStyle{.color = t.disabled_text, .font_size = 12.0f, .font_weight = FontWeight::SemiBold}, dir),
                            row(RowProps{.gap = 8.0f, .children = maybeMirror(std::move(cat_pills), rtl)}),
                        }
                    }),
                    row(RowProps{
                        .justify_content = rtl ? Justify::Start : Justify::End,
                        .gap = 10.0f,
                        .margin = StyleInsets::only(6.0f, 0.0f, 0.0f, 0.0f),
                        .children = maybeMirror({ cancel_btn, save_btn }, rtl),
                    }),
                }
            })
        });

        return container(ContainerProps{
            .color = 0x70000000,
            .align = Alignment::Center,
            .width = StyleValue::percent(100.0f),
            .height = StyleValue::percent(100.0f),
            .child = card,
        });
    }
};

} // namespace

std::unique_ptr<State> EventEditorDialog::createState() {
    return std::make_unique<EventEditorDialogState>();
}

} // namespace cal::ui

