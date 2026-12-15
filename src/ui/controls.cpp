/// @file controls.cpp
/// @brief Reusable interactive UI controls implementation.

#include "ui/controls.hpp"
#include "core/i18n.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <numbers>

namespace cal::ui {

using namespace enki;

namespace {

class PillButtonState : public State {
public:
    bool hovered_ = false;

    WidgetPtr build(BuildContext&) override {
        const auto* w = static_cast<const PillButton*>(widget());
        auto lbl = text(w->label, TextStyle{
            .color = w->fg,
            .font_size = w->font_size,
            .font_weight = w->weight,
        });
        lbl->text_direction = i18n::text_direction();

        auto body = container(ContainerProps{
            .color = hovered_ ? w->bg_hover : w->bg_normal,
            .border_radius = BorderRadius::circular(w->radius),
            .border = (w->border_col != 0) ? std::optional<Border>(Border(w->border_col, 1.0f)) : std::nullopt,
            .align = Alignment::Center,
            .padding = StyleInsets::symmetric(w->pad_v, w->pad_h),
            .child = lbl,
        });

        auto cb = w->on_tap;
        GestureDetectorProps gp;
        gp.hit_test_behavior = HitTestBehavior::Opaque;
        gp.cursor_type = SystemCursor::Pointer;
        gp.child = body;
        gp.on_hover_enter = [this](const PointerEvent&) {
            if (mounted()) setState([this]() { hovered_ = true; });
        };
        gp.on_hover_exit = [this](const PointerEvent&) {
            if (mounted()) setState([this]() { hovered_ = false; });
        };
        gp.on_tap = [cb]() { if (cb) cb(); };
        return std::make_shared<GestureDetector>(gp);
    }
};

class SovereignSegmentedControlState : public State {
public:
    float plate_pos_ = 0.0f;
    float plate_vel_ = 0.0f;
    float plate_stretch_ = 0.0f;
    int pressed_idx_ = -1;
    bool initialized_ = false;

    size_t frame_cb_ = 0;
    std::chrono::steady_clock::time_point last_tick_{};

    void ensureTickerRunning() {
        if (frame_cb_ != 0) return;
        last_tick_ = std::chrono::steady_clock::now();
        frame_cb_ = SchedulerBinding::instance().addFrameCallback([this]() {
            if (!mounted()) {
                stopTicker();
                return;
            }
            const auto* w = static_cast<const SovereignSegmentedControl*>(widget());
            const auto now = std::chrono::steady_clock::now();
            float dt = std::chrono::duration<float>(now - last_tick_).count();
            last_tick_ = now;
            dt = std::clamp(dt, 0.001f, 0.05f);

            const float target = static_cast<float>(w->selected_index);
            const float offset = plate_pos_ - target;

            if (std::abs(offset) > 1e-4f || std::abs(plate_vel_) > 1e-3f) {
                constexpr float kGlideResponse = 0.30f;
                constexpr float kStretch       = 0.08f;
                const float omega = 2.0f * std::numbers::pi_v<float> / kGlideResponse;
                const float coeff = plate_vel_ + omega * offset;
                const float decay = std::exp(-omega * dt);
                const float next  = (offset + coeff * dt) * decay;
                plate_vel_ = (coeff - omega * (offset + coeff * dt)) * decay;

                if (std::abs(next) < 1e-3f && std::abs(plate_vel_) < 1e-2f) {
                    setState([this, target]() {
                        plate_pos_ = target;
                        plate_vel_ = 0.0f;
                        plate_stretch_ = 0.0f;
                    });
                    stopTicker();
                } else {
                    const float top_speed = omega / std::numbers::e_v<float>;
                    const float next_pos = target + next;
                    const float next_stretch = kStretch * std::min(1.0f, std::abs(plate_vel_) / top_speed);
                    setState([this, next_pos, next_stretch]() {
                        plate_pos_ = next_pos;
                        plate_stretch_ = next_stretch;
                    });
                }
            } else {
                plate_pos_ = target;
                plate_vel_ = 0.0f;
                plate_stretch_ = 0.0f;
                stopTicker();
            }
        });
    }

    void stopTicker() {
        if (frame_cb_ != 0) {
            SchedulerBinding::instance().removeFrameCallback(frame_cb_);
            frame_cb_ = 0;
        }
    }

    void initState() override {
        State::initState();
        const auto* w = static_cast<const SovereignSegmentedControl*>(widget());
        plate_pos_ = static_cast<float>(w->selected_index);
        initialized_ = true;
    }

    void dispose() override {
        stopTicker();
        State::dispose();
    }

    WidgetPtr build(BuildContext&) override {
        const auto* w = static_cast<const SovereignSegmentedControl*>(widget());
        const auto& t = w->theme;
        const int count = static_cast<int>(w->items.size());
        if (count <= 0) return container();

        if (!initialized_) {
            plate_pos_ = static_cast<float>(w->selected_index);
            initialized_ = true;
        } else if (std::abs(plate_pos_ - static_cast<float>(w->selected_index)) > 1e-4f) {
            ensureTickerRunning();
        }

        constexpr float kTrackPad   = 2.0f;
        constexpr float kPlateInset = 2.0f;
        const bool rtl = i18n::is_rtl();
        const float inner_w = w->item_width * static_cast<float>(count);
        const float inner_h = w->height - 2.0f * kTrackPad;
        const float total_w = inner_w + 2.0f * kTrackPad;

        const float visual_pos = rtl ? (static_cast<float>(count - 1) - plate_pos_) : plate_pos_;
        const float grown_w    = w->item_width * (1.0f + plate_stretch_);
        const float raw_x      = kTrackPad + w->item_width * visual_pos - (grown_w - w->item_width) * 0.5f;
        const float clamped_x = std::clamp(raw_x, kTrackPad, kTrackPad + inner_w - grown_w);
        const float plate_x   = clamped_x + kPlateInset;
        const float plate_y   = kTrackPad + kPlateInset;
        const float plate_w   = std::max(12.0f, grown_w - 2.0f * kPlateInset);
        const float plate_h   = std::max(12.0f, inner_h - 2.0f * kPlateInset);
        const float plate_r   = plate_h * 0.5f;

        PositionedProps plate_pos_props;
        plate_pos_props.top    = StyleValue::point(plate_y);
        plate_pos_props.left   = StyleValue::point(plate_x);
        plate_pos_props.width  = StyleValue::point(plate_w);
        plate_pos_props.height = StyleValue::point(plate_h);
        plate_pos_props.child  = container(ContainerProps{
            .color = t.control_plate,
            .border_radius = BorderRadius::circular(plate_r),
            .box_shadow = {BoxShadow::standard(t.control_plate_shadow, 2.4f, 1.0f)},
            .width = StyleValue::point(plate_w),
            .height = StyleValue::point(plate_h),
        });
        auto sliding_plate = positioned(plate_pos_props);

        std::vector<WidgetPtr> seg_labels;
        for (int i = 0; i < count; ++i) {
            const bool is_pressed = (pressed_idx_ == i);
            const Color lbl_col = is_pressed ? t.control_text_pressed : t.text;
            auto lbl_txt = text(w->items[static_cast<size_t>(i)], TextStyle{
                .color = lbl_col,
                .font_size = 12.0f,
                .font_weight = FontWeight::Medium,
            });
            lbl_txt->text_direction = i18n::text_direction();
            auto lbl_box = container(ContainerProps{
                .align = Alignment::Center,
                .width = StyleValue::point(w->item_width),
                .height = StyleValue::point(inner_h),
                .child = lbl_txt,
            });

            auto cb = w->on_selected;
            GestureDetectorProps gp;
            gp.hit_test_behavior = HitTestBehavior::Opaque;
            gp.cursor_type = SystemCursor::Pointer;
            gp.child = lbl_box;
            gp.on_tap_down = [this, i](const TapDownDetails&) {
                if (mounted()) setState([this, i]() { pressed_idx_ = i; });
            };
            gp.on_tap_up = [this](const TapUpDetails&) {
                if (mounted()) setState([this]() { pressed_idx_ = -1; });
            };
            gp.on_tap_cancel = [this]() {
                if (mounted()) setState([this]() { pressed_idx_ = -1; });
            };
            gp.on_tap = [this, cb, i]() {
                if (mounted()) setState([this]() { pressed_idx_ = -1; });
                if (cb) cb(i);
            };
            seg_labels.push_back(std::make_shared<GestureDetector>(gp));
        }
        if (rtl) {
            std::reverse(seg_labels.begin(), seg_labels.end());
        }

        PositionedProps labels_pos_props;
        labels_pos_props.top    = StyleValue::point(kTrackPad);
        labels_pos_props.left   = StyleValue::point(kTrackPad);
        labels_pos_props.width  = StyleValue::point(inner_w);
        labels_pos_props.height = StyleValue::point(inner_h);
        labels_pos_props.child  = row(RowProps{
            .align_items = Align::Center,
            .width = StyleValue::point(inner_w),
            .height = StyleValue::point(inner_h),
            .children = std::move(seg_labels),
        });
        auto labels_layer = positioned(labels_pos_props);

        return container(ContainerProps{
            .color = t.muted_plate,
            .border_radius = BorderRadius::circular(w->height * 0.5f),
            .width = StyleValue::point(total_w),
            .height = StyleValue::point(w->height),
            .child = stack(StackProps{
                .children = { sliding_plate, labels_layer },
                .width = StyleValue::point(total_w),
                .height = StyleValue::point(w->height),
            }),
        });
    }
};

} // namespace

std::unique_ptr<State> PillButton::createState() {
    return std::make_unique<PillButtonState>();
}

WidgetPtr makeHeaderPill(const std::string& label, bool active, const ThemeData& theme,
                         std::function<void()> on_tap, float pad_h) {
    const Color bg = active
        ? theme_colors::withAlpha(theme.accent, theme.is_dark ? 0.24f : 0.16f)
        : Colors::Transparent;
    const Color hv = active
        ? theme_colors::withAlpha(theme.accent, theme.is_dark ? 0.34f : 0.24f)
        : theme_colors::withAlpha(theme.text, theme.is_dark ? 0.10f : 0.06f);
    const Color fg = active ? theme.accent : theme.disabled_text;
    return std::make_shared<PillButton>(
        label, bg, hv, fg, 0, 12.0f, 10.0f, 4.0f, pad_h,
        active ? FontWeight::SemiBold : FontWeight::Medium, std::move(on_tap));
}

WidgetPtr makeClickBox(WidgetPtr child, std::function<void()> on_tap,
                       std::function<void()> on_double_tap) {
    GestureDetectorProps gp;
    gp.hit_test_behavior = HitTestBehavior::Opaque;
    gp.cursor_type = SystemCursor::Pointer;
    gp.child = std::move(child);
    gp.on_tap = std::move(on_tap);
    if (on_double_tap) gp.on_double_tap = std::move(on_double_tap);
    return std::make_shared<GestureDetector>(gp);
}

std::unique_ptr<State> SovereignSegmentedControl::createState() {
    return std::make_unique<SovereignSegmentedControlState>();
}

} // namespace cal::ui

