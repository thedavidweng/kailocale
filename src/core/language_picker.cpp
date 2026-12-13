#include "kailocale/language_picker.hpp"

namespace kailocale {

namespace {

bool is_supported_target(const LanguageEntry& entry) {
    return entry.system_supported && is_valid_packed_code(entry.code);
}

} // namespace

LanguagePicker::LanguagePicker(LanguageService& service,
                               std::uint32_t viewport_width,
                               std::uint32_t viewport_height)
    : service_(service) {
    view_.theme = service.read_system_theme();
    view_.palette = theme_for_system(view_.theme);

    const CatalogBuildResult catalog = build_language_catalog(service);
    view_.applied_code = catalog.active_entry.code;
    view_.active_entry = catalog.active_entry;
    view_.active_missing_from_supported = !catalog.has_error && !catalog.active_in_supported_list;

    const UiLanguage ui_lang = ui_language_from_code(view_.applied_code);
    view_.strings = localized_strings(ui_lang);

    view_.layout.viewport_width = viewport_width > 0 ? viewport_width : 1920u;
    view_.layout.viewport_height = viewport_height > 0 ? viewport_height : 1080u;

    if (catalog.has_error) {
        view_.screen = PickerScreen::Error;
        view_.error_stage = catalog.error_stage;
        view_.error_code = catalog.error_code;
        refresh_layout();
        return;
    }

    view_.screen = PickerScreen::List;
    view_.entries = catalog.entries;
    view_.focused_index = 0;
    for (std::size_t i = 0; i < view_.entries.size(); ++i) {
        if (view_.entries[i].is_active) {
            view_.focused_index = i;
            break;
        }
    }

    sync_banner_for_active_state();
    ensure_focused_visible();
}

void LanguagePicker::refresh_layout() {
    const std::uint32_t w = view_.layout.viewport_width;
    const std::uint32_t h = view_.layout.viewport_height;
    view_.layout = compute_picker_layout(w, h, view_.entries.size(), view_.scroll_offset);
    view_.scroll_offset = view_.layout.scroll_offset;
}

void LanguagePicker::ensure_focused_visible() {
    if (view_.layout.visible_rows == 0) {
        refresh_layout();
    }
    if (view_.entries.empty() || view_.layout.visible_rows == 0) {
        return;
    }

    std::size_t target_scroll = view_.scroll_offset;
    if (view_.focused_index < target_scroll) {
        target_scroll = view_.focused_index;
    } else if (view_.focused_index >= target_scroll + view_.layout.visible_rows) {
        target_scroll = view_.focused_index - view_.layout.visible_rows + 1;
    }
    if (target_scroll != view_.scroll_offset) {
        view_.scroll_offset = target_scroll;
        refresh_layout();
    }
}

void LanguagePicker::sync_banner_for_active_state() {
    if (view_.active_missing_from_supported) {
        view_.banner_kind = BannerKind::Warning;
        view_.banner_text = view_.strings.unsupported_active_warning;
    } else {
        view_.banner_kind = BannerKind::None;
        view_.banner_text.clear();
    }
}

void LanguagePicker::clear_transient_banner() {
    if (view_.banner_kind == BannerKind::Info) {
        sync_banner_for_active_state();
    }
}

void LanguagePicker::move_focus(int delta) {
    if (view_.entries.empty() || delta == 0) {
        return;
    }
    const std::size_t count = view_.entries.size();
    if (delta < 0) {
        view_.focused_index = (view_.focused_index == 0) ? (count - 1) : (view_.focused_index - 1);
    } else {
        view_.focused_index = (view_.focused_index + 1 >= count) ? 0 : (view_.focused_index + 1);
    }
    clear_transient_banner();
    ensure_focused_visible();
}

bool LanguagePicker::open_dialog_for_focused() {
    if (view_.entries.empty() || view_.focused_index >= view_.entries.size()) {
        return false;
    }
    const LanguageEntry& focused = view_.entries[view_.focused_index];
    if (!is_supported_target(focused)) {
        return false;
    }
    if (focused.code == view_.applied_code) {
        const bool changed =
            (view_.banner_kind != BannerKind::Info || view_.banner_text != view_.strings.already_active_notice);
        view_.banner_kind = BannerKind::Info;
        view_.banner_text = view_.strings.already_active_notice;
        return changed;
    }
    view_.dialog_target_index = view_.focused_index;
    view_.screen = PickerScreen::ConfirmDialog;
    return true;
}

bool LanguagePicker::begin_apply_for_dialog_target() {
    if (view_.dialog_target_index >= view_.entries.size()) {
        cancel_dialog();
        return false;
    }
    const LanguageEntry& target = view_.entries[view_.dialog_target_index];
    if (!is_supported_target(target) || target.code == view_.applied_code) {
        cancel_dialog();
        return false;
    }
    view_.apply_report = ApplyReport{};
    view_.apply_report.target_entry = target;
    view_.screen = PickerScreen::Applying;
    return true;
}

void LanguagePicker::apply_active_language_state(LanguageCode code) {
    view_.applied_code = code;
    bool in_supported = false;
    for (auto& entry : view_.entries) {
        entry.is_active = (entry.code == code);
        if (entry.is_active) {
            in_supported = true;
        }
    }
    view_.active_missing_from_supported = !in_supported;

    view_.active_entry = make_language_entry(code, in_supported, true);

    const UiLanguage ui_lang = ui_language_from_code(code);
    view_.strings = localized_strings(ui_lang);
    sync_banner_for_active_state();
}

void LanguagePicker::execute_pending_apply() {
    const LanguageEntry target = view_.apply_report.target_entry;
    if (!is_supported_target(target) || target.code == view_.applied_code) {
        cancel_dialog();
        return;
    }

    const ServiceResult write_res = service_.apply_language(target.code);
    if (!write_res.ok) {
        view_.apply_report.outcome = ApplyOutcome::Rejected;
        view_.apply_report.error_code = write_res.code;
        view_.apply_report.actual_entry = view_.active_entry;
        view_.screen = PickerScreen::Result;
        return;
    }

    const LanguageReadResult readback = service_.read_current_language();
    if (!readback.status.ok) {
        view_.apply_report.outcome = ApplyOutcome::ReadbackFailed;
        view_.apply_report.error_code = readback.status.code;
        view_.apply_report.actual_entry = LanguageEntry{};
        view_.screen = PickerScreen::Result;
        return;
    }

    if (readback.code == target.code) {
        apply_active_language_state(readback.code);
        view_.apply_report.outcome = ApplyOutcome::Verified;
        view_.apply_report.actual_entry = view_.active_entry;
        view_.apply_report.error_code = 0;
        view_.screen = PickerScreen::Result;
        refresh_layout();
        return;
    }

    view_.apply_report.outcome = ApplyOutcome::ReadbackMismatch;
    if (readback.code != 0) {
        apply_active_language_state(readback.code);
        view_.apply_report.actual_entry = view_.active_entry;
    } else {
        view_.apply_report.actual_entry = make_language_entry(0ULL, false, false);
    }
    view_.apply_report.error_code = 0;
    view_.screen = PickerScreen::Result;
    refresh_layout();
}

void LanguagePicker::dismiss_result(const PickerInput& input) {
    if (!view_.entries.empty() && view_.dialog_target_index < view_.entries.size()) {
        view_.focused_index = view_.dialog_target_index;
    }
    view_.screen = PickerScreen::List;
    ensure_focused_visible();
    reset_inputs_on_transition(input);
}

void LanguagePicker::cancel_dialog() {
    view_.focused_index = view_.dialog_target_index;
    view_.screen = PickerScreen::List;
    ensure_focused_visible();
}

void LanguagePicker::reset_inputs_on_transition(const PickerInput& input) {
    controller_input_.reset_on_transition(
        input.a_held, input.b_held, input.plus_held, input.nav_up_held, input.nav_down_held);
    touch_input_.reset_on_transition(input.touch.active);
}

bool LanguagePicker::handle_controller_action(const PickerInput& input,
                                              const ControllerEdges& edges,
                                              PickerStepResult& out) {
    if (edges.plus) {
        out.exit_requested = true;
        return true;
    }

    if (view_.screen == PickerScreen::Result && (edges.a || edges.b)) {
        dismiss_result(input);
        out.dirty = true;
        return true;
    }

    const bool nav_moved = controller_input_.step_nav_repeat(
        view_.screen == PickerScreen::List,
        input.nav_up_held,
        input.nav_down_held,
        [this](int direction) {
            const std::size_t before = view_.focused_index;
            move_focus(direction);
            return view_.focused_index != before;
        });
    if (nav_moved) {
        out.dirty = true;
    }

    if (view_.screen == PickerScreen::ConfirmDialog) {
        if (edges.a) {
            begin_apply_for_dialog_target();
            reset_inputs_on_transition(input);
            out.dirty = true;
            return true;
        }
        if (edges.b) {
            cancel_dialog();
            reset_inputs_on_transition(input);
            out.dirty = true;
            return true;
        }
    } else if (view_.screen == PickerScreen::List && edges.a) {
        if (open_dialog_for_focused()) {
            out.dirty = true;
        }
        reset_inputs_on_transition(input);
        return true;
    }

    return false;
}

void LanguagePicker::handle_touch_tap(const PickerInput& input,
                                      int tap_x,
                                      int tap_y,
                                      PickerStepResult& out) {
    if (view_.layout.exit_button.contains(tap_x, tap_y) &&
        (view_.screen == PickerScreen::List ||
         view_.screen == PickerScreen::Result ||
         view_.screen == PickerScreen::Error)) {
        out.exit_requested = true;
        return;
    }

    if (view_.screen == PickerScreen::Result) {
        if (view_.layout.result_continue_button.contains(tap_x, tap_y)) {
            dismiss_result(input);
            out.dirty = true;
        }
        return;
    }

    if (view_.screen == PickerScreen::ConfirmDialog) {
        if (view_.layout.dialog_confirm_button.contains(tap_x, tap_y)) {
            begin_apply_for_dialog_target();
            reset_inputs_on_transition(input);
            out.dirty = true;
        } else if (view_.layout.dialog_cancel_button.contains(tap_x, tap_y) ||
                   !view_.layout.dialog_box.contains(tap_x, tap_y)) {
            cancel_dialog();
            out.dirty = true;
        }
        return;
    }

    if (view_.screen != PickerScreen::List) {
        return;
    }

    const auto hit_row = hit_test_row(view_.layout, tap_x, tap_y);
    if (hit_row.has_value() && *hit_row < view_.entries.size()) {
        if (*hit_row != view_.focused_index) {
            view_.focused_index = *hit_row;
            clear_transient_banner();
            ensure_focused_visible();
            out.dirty = true;
        } else if (open_dialog_for_focused()) {
            out.dirty = true;
        }
    } else if (view_.layout.select_button.contains(tap_x, tap_y) && open_dialog_for_focused()) {
        out.dirty = true;
    }
}

PickerStepResult LanguagePicker::step(const PickerInput& input) {
    PickerStepResult out;

    if (!input.applet_running) {
        out.exit_requested = true;
        return out;
    }

    const std::uint32_t target_w = input.viewport_width > 0 ? input.viewport_width : 1920u;
    const std::uint32_t target_h = input.viewport_height > 0 ? input.viewport_height : 1080u;
    if (target_w != view_.layout.viewport_width || target_h != view_.layout.viewport_height) {
        view_.layout.viewport_width = target_w;
        view_.layout.viewport_height = target_h;
        refresh_layout();
        out.dirty = true;
    }

    controller_input_.clear_released_latches(
        input.a_held, input.b_held, input.plus_held, input.nav_up_held, input.nav_down_held);
    const ControllerEdges edges = controller_input_.edges(input.a_held, input.b_held, input.plus_held);
    controller_input_.capture(input.a_held, input.b_held, input.plus_held);

    if (view_.screen == PickerScreen::Applying) {
        reset_inputs_on_transition(input);
        execute_pending_apply();
        out.dirty = true;
        return out;
    }

    if (input.boundary_reset) {
        reset_inputs_on_transition(input);
        return out;
    }

    if (handle_controller_action(input, edges, out)) {
        return out;
    }

    const TouchEvent touch_event = touch_input_.process(
        input.touch, view_.layout, view_.entries.size(), view_.screen == PickerScreen::List);
    if (touch_event.kind == TouchEventKind::Tap) {
        handle_touch_tap(input, touch_event.x, touch_event.y, out);
    } else if (touch_event.kind == TouchEventKind::Scroll &&
               touch_event.scroll_offset != view_.scroll_offset) {
        view_.scroll_offset = touch_event.scroll_offset;
        refresh_layout();
        out.dirty = true;
    }

    return out;
}

} // namespace kailocale
