#pragma once
/// @file controls.hpp
/// @brief Reusable interactive UI controls for Calendar (PillButton, SovereignSegmentedControl).

#include "enki/enki.hpp"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace cal::ui {

class PillButton : public enki::StatefulWidget {
public:
    std::string label;
    enki::Color bg_normal;
    enki::Color bg_hover;
    enki::Color fg;
    enki::Color border_col;
    float font_size;
    float radius;
    float pad_v;
    float pad_h;
    enki::FontWeight weight;
    std::function<void()> on_tap;

    PillButton(std::string lbl, enki::Color bg, enki::Color hover, enki::Color text_col,
               enki::Color border, float fs, float rad, float pv, float ph,
               enki::FontWeight w, std::function<void()> cb)
        : enki::StatefulWidget(enki::Key::none()),
          label(std::move(lbl)), bg_normal(bg), bg_hover(hover), fg(text_col),
          border_col(border), font_size(fs), radius(rad), pad_v(pv), pad_h(ph),
          weight(w), on_tap(std::move(cb)) {}

    [[nodiscard]] std::unique_ptr<enki::State> createState() override;
    [[nodiscard]] std::string_view typeName() const override { return "PillButton"; }
};

[[nodiscard]] enki::WidgetPtr makeHeaderPill(const std::string& label, bool active,
                                             const enki::ThemeData& theme,
                                             std::function<void()> on_tap,
                                             float pad_h = 10.0f);

[[nodiscard]] enki::WidgetPtr makeClickBox(enki::WidgetPtr child,
                                           std::function<void()> on_tap,
                                           std::function<void()> on_double_tap = nullptr);

class SovereignSegmentedControl : public enki::StatefulWidget {
public:
    std::vector<std::string> items;
    int selected_index = 0;
    float item_width = 74.0f;
    float height = 34.0f;
    enki::ThemeData theme;
    std::function<void(int)> on_selected;

    SovereignSegmentedControl(std::vector<std::string> labels, int selected,
                              float item_w, float h, enki::ThemeData t,
                              std::function<void(int)> cb)
        : enki::StatefulWidget(enki::Key::value(1001)),
          items(std::move(labels)), selected_index(selected),
          item_width(item_w), height(h), theme(std::move(t)),
          on_selected(std::move(cb)) {}

    [[nodiscard]] std::unique_ptr<enki::State> createState() override;
    [[nodiscard]] std::string_view typeName() const override { return "SovereignSegmentedControl"; }
};

} // namespace cal::ui

