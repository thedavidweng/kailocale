#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>

#include "kailocale/language_service.hpp"
#include "kailocale/picker_layout.hpp"
#include "kailocale/platform_services.hpp"

namespace kailocale {

constexpr bool is_valid_packed_code(LanguageCode code) {
    if (code == 0) {
        return false;
    }
    bool seen_nul = false;
    for (unsigned i = 0; i < 8; ++i) {
        const auto byte = static_cast<unsigned char>((code >> (i * 8u)) & 0xFFu);
        if (byte == 0) {
            seen_nul = true;
            continue;
        }
        if (seen_nul || byte < 0x21 || byte > 0x7E) {
            return false;
        }
    }
    return true;
}

struct ControllerEdges {
    bool a = false;
    bool b = false;
    bool plus = false;
};

struct ControllerInputState {
    static constexpr int kRepeatDelayFrames = 20;
    static constexpr int kRepeatIntervalFrames = 8;

    bool prev_a_held = false;
    bool prev_b_held = false;
    bool prev_plus_held = false;
    bool latch_a = false;
    bool latch_b = false;
    bool latch_plus = false;
    bool latch_nav = false;
    int nav_dir = 0;
    int nav_timer = 0;

    ControllerEdges edges(bool a_held, bool b_held, bool plus_held) const {
        return ControllerEdges{
            a_held && !prev_a_held && !latch_a,
            b_held && !prev_b_held && !latch_b,
            plus_held && !prev_plus_held && !latch_plus,
        };
    }

    void capture(bool a_held, bool b_held, bool plus_held) {
        prev_a_held = a_held;
        prev_b_held = b_held;
        prev_plus_held = plus_held;
    }

    void clear_released_latches(bool a_held,
                                bool b_held,
                                bool plus_held,
                                bool nav_up_held,
                                bool nav_down_held) {
        if (!a_held) {
            latch_a = false;
        }
        if (!b_held) {
            latch_b = false;
        }
        if (!plus_held) {
            latch_plus = false;
        }
        if (!nav_up_held && !nav_down_held) {
            latch_nav = false;
        }
    }

    void reset_on_transition(bool a_held,
                             bool b_held,
                             bool plus_held,
                             bool nav_up_held,
                             bool nav_down_held) {
        capture(a_held, b_held, plus_held);
        latch_a = latch_a || a_held;
        latch_b = latch_b || b_held;
        latch_plus = latch_plus || plus_held;
        latch_nav = latch_nav || nav_up_held || nav_down_held;
        nav_dir = 0;
        nav_timer = 0;
    }

    template <typename MoveFocus>
    bool step_nav_repeat(bool list_active,
                         bool nav_up_held,
                         bool nav_down_held,
                         MoveFocus&& move_focus) {
        int desired_dir = 0;
        if (list_active && !latch_nav) {
            if (nav_up_held && !nav_down_held) {
                desired_dir = -1;
            } else if (nav_down_held && !nav_up_held) {
                desired_dir = 1;
            }
        }

        if (desired_dir == 0) {
            nav_dir = 0;
            nav_timer = 0;
            return false;
        }
        if (desired_dir != nav_dir) {
            nav_dir = desired_dir;
            nav_timer = -kRepeatDelayFrames;
            return move_focus(nav_dir);
        }

        ++nav_timer;
        if (nav_timer < 0) {
            return false;
        }
        nav_timer = -kRepeatIntervalFrames;
        return move_focus(nav_dir);
    }
};

enum class TouchEventKind {
    None,
    Tap,
    Scroll,
};

struct TouchEvent {
    TouchEventKind kind = TouchEventKind::None;
    int x = 0;
    int y = 0;
    std::size_t scroll_offset = 0;
};

struct TouchGestureState {
    bool in_progress = false;
    bool is_tap = false;
    bool suppressed = false;
    bool started_in_list = false;
    std::int32_t start_x = 0;
    std::int32_t start_y = 0;
    std::int32_t last_x = 0;
    std::int32_t last_y = 0;
    std::size_t drag_start_scroll = 0;

    TouchEvent process(const TouchSample& sample,
                       const PickerLayout& layout,
                       std::size_t row_count,
                       bool list_active) {
        if (!sample.active) {
            suppressed = false;
            if (in_progress) {
                in_progress = false;
                if (is_tap) {
                    return TouchEvent{TouchEventKind::Tap, start_x, start_y, 0};
                }
            }
            return TouchEvent{};
        }
        if (suppressed) {
            return TouchEvent{};
        }

        if (!in_progress) {
            in_progress = true;
            is_tap = true;
            started_in_list = list_active && layout.list_area.contains(sample.x, sample.y);
            start_x = sample.x;
            start_y = sample.y;
            last_x = sample.x;
            last_y = sample.y;
            drag_start_scroll = layout.scroll_offset;
            return TouchEvent{};
        }

        last_x = sample.x;
        last_y = sample.y;
        const int dx = last_x - start_x;
        const int dy_from_start = last_y - start_y;
        if (dx > layout.tap_slop || dx < -layout.tap_slop ||
            dy_from_start > layout.tap_slop || dy_from_start < -layout.tap_slop) {
            is_tap = false;
        }
        if (is_tap || !started_in_list || row_count <= layout.visible_rows || layout.row_pitch <= 0) {
            return TouchEvent{};
        }

        const int drag_rows = (start_y - last_y) / layout.row_pitch;
        const std::ptrdiff_t max_scroll = static_cast<std::ptrdiff_t>(row_count - layout.visible_rows);
        const std::ptrdiff_t raw_target = static_cast<std::ptrdiff_t>(drag_start_scroll) + drag_rows;
        const std::size_t clamped = static_cast<std::size_t>(std::clamp<std::ptrdiff_t>(raw_target, 0, max_scroll));
        if (clamped == layout.scroll_offset) {
            return TouchEvent{};
        }
        return TouchEvent{TouchEventKind::Scroll, last_x, last_y, clamped};
    }

    void reset_on_transition(bool touch_active) {
        in_progress = false;
        is_tap = false;
        suppressed = touch_active;
        started_in_list = false;
    }
};

} // namespace kailocale
