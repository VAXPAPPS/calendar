#pragma once
/// @file event_dialogs.hpp
/// @brief Event Detail reader modal and Create/Edit Event modal dialog.

#include "enki/enki.hpp"
#include "core/calendar_model.hpp"

#include <functional>
#include <memory>
#include <string>

namespace cal::ui {

[[nodiscard]] enki::WidgetPtr buildEventDetailDialog(const cal::CalendarEvent& ev,
                                                     const enki::ThemeData& theme,
                                                     std::function<void()> on_edit,
                                                     std::function<void()> on_delete,
                                                     std::function<void()> on_close);

class EventEditorDialog : public enki::StatefulWidget {
public:
    bool is_editing = false;
    cal::Date target_date;
    std::string initial_title;
    std::string initial_notes;
    int initial_hour = 10;
    bool initial_all_day = false;
    cal::Category initial_cat = cal::Category::Personal;
    enki::ThemeData theme;
    std::function<void(const std::string&, const std::string&, int, int, cal::Category, bool)> on_save;
    std::function<void()> on_cancel;

    EventEditorDialog(bool editing, cal::Date d, std::string title, std::string notes,
                      int hour, bool all_day, cal::Category cat, enki::ThemeData t,
                      std::function<void(const std::string&, const std::string&, int, int, cal::Category, bool)> save_cb,
                      std::function<void()> cancel_cb)
        : enki::StatefulWidget(enki::Key::value(editing ? 2002 : 2001)),
          is_editing(editing), target_date(d),
          initial_title(std::move(title)), initial_notes(std::move(notes)),
          initial_hour(hour), initial_all_day(all_day), initial_cat(cat),
          theme(std::move(t)), on_save(std::move(save_cb)), on_cancel(std::move(cancel_cb)) {}

    [[nodiscard]] std::unique_ptr<enki::State> createState() override;
    [[nodiscard]] std::string_view typeName() const override { return "EventEditorDialog"; }
};

} // namespace cal::ui

