/// @file event_dialogs.cpp
/// @brief Event Detail reader and Create/Edit Event modal dialog implementations.

#include "ui/event_dialogs.hpp"
#include "ui/controls.hpp"

#include <vector>

namespace cal::ui {

using namespace enki;

WidgetPtr buildEventDetailDialog(const cal::CalendarEvent& ev, const ThemeData& t,
                                 std::function<void()> on_edit,
                                 std::function<void()> on_delete,
                                 std::function<void()> on_close) {
    const Color cc = cal::categoryColor(ev.category);
    const std::string date_str = std::string(cal::weekdayName(cal::dayOfWeek(ev.date))) + ", " +
                                 std::string(cal::monthName(ev.date.month)) + " " +
                                 std::to_string(ev.date.day) + ", " +
                                 std::to_string(ev.date.year);
    const std::string time_str = ev.all_day ? "All Day" : cal::formatTime(ev.start_hour, ev.start_min);

    auto cat_badge = container(ContainerProps{
        .color = theme_colors::withAlpha(cc, t.is_dark ? 0.26f : 0.16f),
        .border_radius = BorderRadius::circular(10.0f),
        .border = Border(theme_colors::withAlpha(cc, 0.55f), 1.0f),
        .padding = StyleInsets::symmetric(4.0f, 10.0f),
        .child = row(RowProps{
            .align_items = Align::Center,
            .gap = 6.0f,
            .children = {
                container(ContainerProps{
                    .color = cc,
                    .border_radius = BorderRadius::circular(4.0f),
                    .width = 8.0f,
                    .height = 8.0f,
                }),
                text(std::string(cal::categoryName(ev.category)), TextStyle{
                    .color = cc, .font_size = 12.0f, .font_weight = FontWeight::SemiBold,
                }),
            }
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
            .align_items = Align::Start,
            .width = StyleValue::percent(100.0f),
            .children = {
                text(has_notes ? ev.notes : "No notes added for this event.", TextStyle{
                    .color = has_notes ? t.text : t.disabled_text,
                    .font_size = 13.5f,
                    .font_weight = FontWeight::Regular,
                }),
            }
        })),
    });

    auto del_btn = std::make_shared<PillButton>(
        "Delete", t.dialog_destructive_bg, theme_colors::withAlpha(t.destructive, 0.36f),
        t.destructive, theme_colors::withAlpha(t.destructive, 0.45f),
        13.0f, 10.0f, 8.0f, 14.0f, FontWeight::SemiBold, std::move(on_delete));

    auto close_btn = std::make_shared<PillButton>(
        "Close", t.muted_plate, theme_colors::withAlpha(t.text, 0.12f),
        t.text, t.separator, 13.0f, 10.0f, 8.0f, 16.0f, FontWeight::Medium, std::move(on_close));

    auto edit_btn = std::make_shared<PillButton>(
        "Edit", t.accent, theme_colors::tintColor(t.accent, 0x26FFFFFF),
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
                    .children = {
                        cat_badge,
                        text(time_str, TextStyle{.color = t.disabled_text, .font_size = 12.5f, .font_weight = FontWeight::SemiBold}),
                    }
                }),
                column(ColumnProps{
                    .align_items = Align::Start,
                    .gap = 4.0f,
                    .children = {
                        text(ev.title, TextStyle{.color = t.text, .font_size = 20.0f, .font_weight = FontWeight::Bold}),
                        text(date_str, TextStyle{.color = t.disabled_text, .font_size = 13.0f}),
                    }
                }),
                column(ColumnProps{
                    .align_items = Align::Start,
                    .gap = 6.0f,
                    .children = {
                        text("Notes", TextStyle{.color = t.disabled_text, .font_size = 12.0f, .font_weight = FontWeight::SemiBold}),
                        notes_box,
                    }
                }),
                row(RowProps{
                    .justify_content = Justify::SpaceBetween,
                    .align_items = Align::Center,
                    .width = StyleValue::percent(100.0f),
                    .margin = StyleInsets::only(4.0f, 0.0f, 0.0f, 0.0f),
                    .children = {
                        del_btn,
                        row(RowProps{.gap = 10.0f, .children = { close_btn, edit_btn }}),
                    }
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

        std::string date_str = std::string(cal::weekdayName(cal::dayOfWeek(w->target_date))) + ", " +
                               std::string(cal::monthName(w->target_date.month)) + " " +
                               std::to_string(w->target_date.day) + ", " +
                               std::to_string(w->target_date.year);

        auto title_input = container(ContainerProps{
            .color = theme_colors::withAlpha(t.background, t.is_dark ? 0.72f : 0.92f),
            .border_radius = BorderRadius::circular(10.0f),
            .border = Border(t.separator, 1.0f),
            .width = StyleValue::percent(100.0f),
            .padding = StyleInsets::symmetric(10.0f, 12.0f),
            .child = std::make_shared<TextFieldWidget>(TextFieldProps{
                .controller = title_ctrl_,
                .style = TextStyle{.color = t.text, .font_size = 14.0f, .font_weight = FontWeight::Medium},
                .hint_text = "Event title (e.g. Team Standup)",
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
                .hint_text = "Notes, agenda, or details...",
                .max_lines = 4,
                .cursor_color = t.accent,
                .selection_color = theme_colors::withAlpha(t.accent, 0.30f),
            }),
        });

        struct TimePreset { const char* label; int hour; bool all_day; };
        static constexpr TimePreset kPresets[] = {
            {"All Day", 0, true}, {"9:00 AM", 9, false}, {"11:00 AM", 11, false},
            {"2:00 PM", 14, false}, {"5:00 PM", 17, false}, {"8:00 PM", 20, false},
        };
        std::vector<WidgetPtr> time_pills;
        for (const auto& pr : kPresets) {
            bool active = (all_day_ && pr.all_day) || (!all_day_ && !pr.all_day && selected_hour_ == pr.hour);
            time_pills.push_back(makeHeaderPill(pr.label, active, t, [this, pr]() {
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
                    .children = {
                        container(ContainerProps{
                            .color = cc,
                            .border_radius = BorderRadius::circular(4.0f),
                            .width = 8.0f,
                            .height = 8.0f,
                        }),
                        text(std::string(cal::categoryName(cat)), TextStyle{
                            .color = active ? t.text : t.disabled_text,
                            .font_size = 12.0f,
                            .font_weight = active ? FontWeight::SemiBold : FontWeight::Medium,
                        }),
                    }
                })
            });
            cat_pills.push_back(makeClickBox(chip, [this, cat]() {
                setState([this, cat]() { selected_cat_ = cat; });
            }));
        }

        auto cancel_btn = std::make_shared<PillButton>(
            "Cancel", t.muted_plate, theme_colors::withAlpha(t.text, 0.12f),
            t.text, t.separator, 13.0f, 10.0f, 8.0f, 16.0f, FontWeight::Medium,
            w->on_cancel);

        auto save_btn = std::make_shared<PillButton>(
            w->is_editing ? "Save Changes" : "Add Event",
            t.accent, theme_colors::tintColor(t.accent, 0x26FFFFFF),
            t.on_accent, 0, 13.0f, 10.0f, 8.0f, 18.0f, FontWeight::SemiBold,
            [this, w]() {
                std::string txt = title_ctrl_->text;
                if (txt.empty()) txt = "New Event";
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
                        .align_items = Align::Start,
                        .gap = 2.0f,
                        .children = {
                            text(w->is_editing ? "Edit Event" : "New Event",
                                 TextStyle{.color = t.text, .font_size = 18.0f, .font_weight = FontWeight::Bold}),
                            text(date_str, TextStyle{.color = t.disabled_text, .font_size = 12.5f}),
                        }
                    }),
                    title_input,
                    notes_input,
                    column(ColumnProps{
                        .align_items = Align::Start,
                        .gap = 6.0f,
                        .children = {
                            text("Time", TextStyle{.color = t.disabled_text, .font_size = 12.0f, .font_weight = FontWeight::SemiBold}),
                            row(RowProps{.gap = 4.0f, .children = std::move(time_pills)}),
                        }
                    }),
                    column(ColumnProps{
                        .align_items = Align::Start,
                        .gap = 6.0f,
                        .children = {
                            text("Calendar", TextStyle{.color = t.disabled_text, .font_size = 12.0f, .font_weight = FontWeight::SemiBold}),
                            row(RowProps{.gap = 8.0f, .children = std::move(cat_pills)}),
                        }
                    }),
                    row(RowProps{
                        .justify_content = Justify::End,
                        .gap = 10.0f,
                        .margin = StyleInsets::only(6.0f, 0.0f, 0.0f, 0.0f),
                        .children = { cancel_btn, save_btn },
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

