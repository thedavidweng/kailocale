#include "framebuffer_renderer.hpp"

#include <algorithm>
#include <cstdio>
#include <string>

#include "kailocale/picker_layout.hpp"

namespace kailocale {

namespace {

using surface_draw::centered_baseline;
using surface_draw::draw_check_mark;
using surface_draw::draw_drop_shadow;
using surface_draw::draw_globe_icon;
using surface_draw::draw_segment;
using surface_draw::fill_circle;
using surface_draw::fill_rect;
using surface_draw::fill_rounded_rect;
using surface_draw::stroke_rounded_rect;
using surface_draw::with_alpha;

ScriptPreference script_pref_for_ui(UiLanguage ui) {
    switch (ui) {
    case UiLanguage::Ja:
        return ScriptPreference::Japanese;
    case UiLanguage::ZhHans:
        return ScriptPreference::SimplifiedChinese;
    case UiLanguage::ZhHant:
        return ScriptPreference::TraditionalChinese;
    case UiLanguage::Ko:
        return ScriptPreference::Korean;
    case UiLanguage::Th:
        return ScriptPreference::Thai;
    case UiLanguage::En:
    case UiLanguage::Fr:
    case UiLanguage::De:
    case UiLanguage::It:
    case UiLanguage::Es:
    case UiLanguage::Nl:
    case UiLanguage::Pt:
    case UiLanguage::Ru:
    case UiLanguage::Pl:
    default:
        return ScriptPreference::Default;
    }
}

} // namespace

FramebufferRenderer::~FramebufferRenderer() = default;

void FramebufferRenderer::set_dimensions(std::uint32_t width, std::uint32_t height) {
    width_ = width > 0 ? width : 1920u;
    height_ = height > 0 ? height : 1080u;
    text_engine_.clear_glyph_cache();
}

void FramebufferRenderer::set_font_face(FontSlot slot, FT_Face face) {
    text_engine_.set_font_face(slot, face);
}

void FramebufferRenderer::clear_fonts() {
    text_engine_.clear_fonts();
}

void FramebufferRenderer::draw_status_icon(const RenderSurface& surface,
                                           int cx,
                                           int cy,
                                           int diameter,
                                           char symbol,
                                           RgbaColor color,
                                           RgbaColor symbol_color) const {
    const float d = static_cast<float>(diameter);
    const float fx = static_cast<float>(cx);
    const float fy = static_cast<float>(cy);
    fill_circle(surface, cx, cy, diameter, color);
    if (symbol == 'v') {
        const int size = static_cast<int>(d * 0.56f);
        draw_check_mark(surface, cx - size / 2, cy - size / 2, size, symbol_color);
    } else if (symbol == '!') {
        draw_segment(surface, fx, fy - d * 0.25f, fx, fy + d * 0.05f, d * 0.12f, symbol_color);
        fill_circle(surface, cx, cy + static_cast<int>(d * 0.24f), std::max(2, static_cast<int>(d * 0.14f)), symbol_color);
    } else if (symbol == 'i') {
        fill_circle(surface, cx, cy - static_cast<int>(d * 0.24f), std::max(2, static_cast<int>(d * 0.14f)), symbol_color);
        draw_segment(surface, fx, fy - d * 0.05f, fx, fy + d * 0.25f, d * 0.12f, symbol_color);
    }
}

void FramebufferRenderer::draw_key_glyph(const RenderSurface& surface,
                                         int cx,
                                         int cy,
                                         int diameter,
                                         char key,
                                         const ThemePalette& pal) const {
    fill_circle(surface, cx, cy, diameter, pal.glyph_bg);
    const float d = static_cast<float>(diameter);
    if (key == '+') {
        const float fx = static_cast<float>(cx);
        const float fy = static_cast<float>(cy);
        draw_segment(surface, fx - d * 0.26f, fy, fx + d * 0.26f, fy, d * 0.12f, pal.glyph_fg);
        draw_segment(surface, fx, fy - d * 0.26f, fx, fy + d * 0.26f, d * 0.12f, pal.glyph_fg);
        return;
    }
    const char label[2] = {key, '\0'};
    const int px = static_cast<int>(d * 0.66f);
    if (text_engine_.has_any_face()) {
        const ShapedLine line = text_engine_.shape_text(label, px, ScriptPreference::Default);
        text_engine_.draw_shaped_text(surface, cx - line.width / 2, cy + px * 36 / 100, line, pal.glyph_fg);
    } else {
        const int w = text_engine_.measure_text_width(label, px, ScriptPreference::Default);
        text_engine_.draw_text(surface, cx - w / 2, cy + px * 36 / 100, px, label, ScriptPreference::Default, pal.glyph_fg);
    }
}

void FramebufferRenderer::draw_hint(const RenderSurface& surface,
                                    const Rect& rect,
                                    char key,
                                    std::string_view label,
                                    ScriptPreference pref,
                                    const ThemePalette& pal) const {
    const auto sc = [&surface](int v) { return scale_px(v, surface.height); };
    const int d = sc(36);
    const int gap = sc(10);
    const int px = sc(28);
    const bool shaped = text_engine_.has_any_face();
    const ShapedLine label_line = shaped ? text_engine_.shape_text(label, px, pref) : ShapedLine{};
    const int measured_w = shaped ? label_line.width : text_engine_.measure_text_width(label, px, pref);
    const int label_w = std::min(measured_w, rect.w - d - gap);
    const int x0 = rect.x + std::max(0, (rect.w - d - gap - label_w) / 2);
    draw_key_glyph(surface, x0 + d / 2, rect.y + rect.h / 2, d, key, pal);
    if (shaped) {
        text_engine_.draw_shaped_text(surface, x0 + d + gap, centered_baseline(rect.y, rect.h, px), label_line, pal.text_primary, label_w);
    } else {
        text_engine_.draw_text(surface, x0 + d + gap, centered_baseline(rect.y, rect.h, px), px, label, pref, pal.text_primary, label_w);
    }
}

void FramebufferRenderer::draw_language_line(const RenderSurface& surface,
                                             int center_x,
                                             int baseline_y,
                                             int max_width,
                                             ScriptPreference ui_pref,
                                             const std::string& label,
                                             const LanguageEntry& entry,
                                             const ThemePalette& pal) const {
    const auto sc = [&surface](int v) { return scale_px(v, surface.height); };
    const int label_px = sc(26);
    const int name_px = sc(30);
    const int tag_px = sc(24);
    const int space = sc(18);
    const ScriptPreference name_pref = script_preference_for_tag(entry.tag);
    const bool show_tag = entry.native_name != entry.tag;

    const bool shaped = text_engine_.has_any_face();
    const ShapedLine label_line = shaped ? text_engine_.shape_text(label, label_px, ui_pref) : ShapedLine{};
    const ShapedLine tag_line = shaped && show_tag ? text_engine_.shape_text(entry.tag, tag_px, ScriptPreference::Default) : ShapedLine{};
    const ShapedLine name_line = shaped ? text_engine_.shape_text(entry.native_name, name_px, name_pref) : ShapedLine{};
    const int label_w = shaped ? label_line.width : text_engine_.measure_text_width(label, label_px, ui_pref);
    const int tag_w = show_tag ? (shaped ? tag_line.width : text_engine_.measure_text_width(entry.tag, tag_px, ScriptPreference::Default)) : 0;
    const int fixed_w = label_w + space + (show_tag ? space + tag_w : 0);
    const int measured_name_w = shaped ? name_line.width : text_engine_.measure_text_width(entry.native_name, name_px, name_pref);
    const int name_w = std::min(measured_name_w, std::max(0, max_width - fixed_w));

    int x = center_x - (fixed_w + name_w) / 2;
    if (shaped) {
        text_engine_.draw_shaped_text(surface, x, baseline_y, label_line, pal.text_secondary);
    } else {
        text_engine_.draw_text(surface, x, baseline_y, label_px, label, ui_pref, pal.text_secondary);
    }
    x += label_w + space;
    if (shaped) {
        text_engine_.draw_shaped_text(surface, x, baseline_y, name_line, pal.text_primary, name_w);
    } else {
        text_engine_.draw_text(surface, x, baseline_y, name_px, entry.native_name, name_pref, pal.text_primary, name_w);
    }
    if (show_tag) {
        x += name_w + space;
        if (shaped) {
            text_engine_.draw_shaped_text(surface, x, baseline_y, tag_line, pal.text_faint);
        } else {
            text_engine_.draw_text(surface, x, baseline_y, tag_px, entry.tag, ScriptPreference::Default, pal.text_faint);
        }
    }
}

void FramebufferRenderer::draw_dialog_content(const RenderSurface& surface,
                                              const Rect& area,
                                              const std::vector<DialogItem>& items,
                                              ScriptPreference ui_pref,
                                              const ThemePalette& pal,
                                              RgbaColor surface_color) const {
    const auto sc = [&surface](int v) { return scale_px(v, surface.height); };
    const int icon_d = sc(72);
    const int title_px = sc(36);
    const int title_lh = sc(52);
    const int lang_lh = sc(48);
    const int note_px = sc(24);
    const int note_lh = sc(36);
    const int max_w = area.w - 2 * sc(56);
    const int cx = area.x + area.w / 2;

    std::vector<std::vector<std::string>> wrapped(items.size());
    int total_h = 0;
    for (std::size_t i = 0; i < items.size(); ++i) {
        const DialogItem& item = items[i];
        switch (item.kind) {
        case DialogItem::Kind::Icon:
            total_h += icon_d + sc(24);
            break;
        case DialogItem::Kind::Title:
            wrapped[i] = text_engine_.wrap_text(item.text, title_px, ui_pref, max_w);
            total_h += static_cast<int>(wrapped[i].size()) * title_lh;
            break;
        case DialogItem::Kind::Language:
            total_h += lang_lh;
            break;
        case DialogItem::Kind::Note:
            wrapped[i] = text_engine_.wrap_text(item.text, note_px, ui_pref, max_w);
            total_h += static_cast<int>(wrapped[i].size()) * note_lh;
            break;
        case DialogItem::Kind::Gap:
            total_h += item.gap;
            break;
        }
    }

    int y = area.y + std::max(sc(24), (area.h - total_h) / 2);
    for (std::size_t i = 0; i < items.size(); ++i) {
        const DialogItem& item = items[i];
        switch (item.kind) {
        case DialogItem::Kind::Icon:
            draw_status_icon(surface, cx, y + icon_d / 2, icon_d, item.symbol, item.color, surface_color);
            y += icon_d + sc(24);
            break;
        case DialogItem::Kind::Title:
            for (const std::string& line : wrapped[i]) {
                text_engine_.draw_text_centered(surface, cx, centered_baseline(y, title_lh, title_px), title_px, line, ui_pref, pal.text_primary, max_w);
                y += title_lh;
            }
            break;
        case DialogItem::Kind::Language:
            draw_language_line(surface, cx, centered_baseline(y, lang_lh, sc(30)), max_w, ui_pref, item.text, *item.entry, pal);
            y += lang_lh;
            break;
        case DialogItem::Kind::Note:
            for (const std::string& line : wrapped[i]) {
                text_engine_.draw_text_centered(surface, cx, centered_baseline(y, note_lh, note_px), note_px, line, ui_pref, item.color, max_w);
                y += note_lh;
            }
            break;
        case DialogItem::Kind::Gap:
            y += item.gap;
            break;
        }
    }
}

void FramebufferRenderer::draw_dialog_frame(const RenderSurface& surface, const Rect& box, const ThemePalette& pal) const {
    const auto sc = [&surface](int v) { return scale_px(v, surface.height); };
    fill_rect(surface, 0, 0, static_cast<int>(surface.width), static_cast<int>(surface.height), pal.modal_scrim);
    const int radius = sc(10);
    draw_drop_shadow(surface, box, radius, sc(18), sc(4), 60.f, pal.highlight_shadow);
    fill_rounded_rect(surface, box, radius, pal.dialog_bg);
}

void FramebufferRenderer::draw_dialog_button(const RenderSurface& surface,
                                             const Rect& rect,
                                             std::string_view label,
                                             bool focused,
                                             ScriptPreference pref,
                                             const ThemePalette& pal) const {
    const auto sc = [&surface](int v) { return scale_px(v, surface.height); };
    if (focused) {
        const int inset = sc(8);
        const Rect frame{rect.x + inset, rect.y + inset, rect.w - 2 * inset, rect.h - 2 * inset};
        fill_rounded_rect(surface, frame, sc(6), pal.highlight_bg);
        stroke_rounded_rect(surface, frame, sc(6), sc(5), pal.highlight);
    }
    const int px = sc(30);
    text_engine_.draw_text_centered(surface, rect.x + rect.w / 2, centered_baseline(rect.y, rect.h, px), px, label, pref, pal.accent, rect.w - sc(48));
}

void FramebufferRenderer::render_app_header(const RenderSurface& surface,
                                             std::string_view app_name,
                                             std::string_view app_version,
                                             const ThemePalette& pal,
                                             int rule_y) const {
    const auto sc = [&surface](int v) { return scale_px(v, surface.height); };
    const int w = static_cast<int>(surface.width);
    const int rule_t = std::max(1, sc(1));

    draw_globe_icon(surface, sc(92), sc(72), sc(25), std::max(2, sc(3)), pal.text_primary);
    text_engine_.draw_text(surface, sc(140), sc(88), sc(42), app_name, ScriptPreference::Default, pal.text_primary);

    const std::string version = std::string("v") + std::string(app_version);
    const int version_px = sc(24);
    if (text_engine_.has_any_face()) {
        const ShapedLine version_line = text_engine_.shape_text(version, version_px, ScriptPreference::Default);
        text_engine_.draw_shaped_text(surface, w - sc(66) - version_line.width, sc(88), version_line, pal.text_faint);
    } else {
        const int version_w = text_engine_.measure_text_width(version, version_px, ScriptPreference::Default);
        text_engine_.draw_text(surface, w - sc(66) - version_w, sc(88), version_px, version, ScriptPreference::Default, pal.text_faint);
    }
    fill_rect(surface, sc(45), rule_y - rule_t, w - sc(90), rule_t, pal.header_rule);
}

void FramebufferRenderer::render_shell_view(std::uint8_t* buffer,
                                            std::uint32_t stride,
                                            const ShellView& view) const {
    if (buffer == nullptr) {
        return;
    }

    const RenderSurface surface{buffer, stride, width_, height_};
    const ThemePalette& pal = theme_for_system(SystemTheme::Dark);
    const auto sc = [&surface](int v) { return scale_px(v, surface.height); };
    const int w = static_cast<int>(surface.width);
    const int h = static_cast<int>(surface.height);
    const int rule_t = std::max(1, sc(1));

    fill_rect(surface, 0, 0, w, h, pal.background);

    render_app_header(surface, view.app_name, view.app_version, pal, sc(132));

    char detail_line[160] = {};
    std::snprintf(detail_line, sizeof(detail_line), "Stage: %s   Result: 0x%08X", view.stage.c_str(), view.error_code);

    const int cx = w / 2;
    const int cy = h / 2;
    draw_status_icon(surface, cx, cy - sc(110), sc(72), '!', pal.error, pal.background);
    const int title_px = sc(36);
    const int body_px = sc(26);
    text_engine_.draw_text_centered(surface, cx, cy + sc(12), title_px, "Service initialization failed", ScriptPreference::Default, pal.text_primary, w);
    text_engine_.draw_text_centered(surface, cx, cy + sc(70), body_px, detail_line, ScriptPreference::Default, pal.text_secondary, w);

    const int footer_y = h - sc(108);
    fill_rect(surface, sc(45), footer_y, w - sc(90), rule_t, pal.header_rule);
    draw_hint(surface, Rect{w - sc(66) - sc(190), footer_y + sc(18), sc(190), sc(72)}, '+', "Exit", ScriptPreference::Default, pal);
}

void FramebufferRenderer::render_header(const RenderSurface& surface, const PickerView& view) const {
    render_app_header(surface, view.app_name, view.app_version, view.palette, view.layout.header.y + view.layout.header.h);
}

void FramebufferRenderer::render_sidebar(const RenderSurface& surface,
                                         const PickerView& view,
                                         ScriptPreference ui_pref) const {
    const ThemePalette& pal = view.palette;
    const PickerLayout& lay = view.layout;
    const LocalizedStrings& str = view.strings;
    const auto sc = [&surface](int v) { return scale_px(v, surface.height); };
    const int rule_t = std::max(1, sc(1));
    const Rect& tab = lay.sidebar_tab;

    fill_rect(surface, lay.sidebar, pal.sidebar);

    fill_rounded_rect(surface, Rect{tab.x, tab.y + sc(16), sc(6), tab.h - sc(32)}, sc(3), pal.accent);
    const int tab_px = sc(30);
    text_engine_.draw_text(surface, tab.x + sc(26), centered_baseline(tab.y, tab.h, tab_px), tab_px, str.subtitle, ui_pref, pal.accent, tab.w - sc(30));

    const int rule_y = tab.y + tab.h + sc(24);
    fill_rect(surface, tab.x, rule_y, tab.w, rule_t, pal.list_rule);

    int y = rule_y + sc(64);
    if (!view.active_entry.tag.empty()) {
        text_engine_.draw_text(surface, tab.x, y, sc(24), str.current_label, ui_pref, pal.text_secondary, tab.w);
        y += sc(54);
        text_engine_.draw_text(surface,
                  tab.x,
                  y,
                  sc(34),
                  view.active_entry.native_name,
                  script_preference_for_tag(view.active_entry.tag),
                  pal.text_primary,
                  tab.w);
        if (view.active_entry.native_name != view.active_entry.tag) {
            y += sc(42);
            text_engine_.draw_text(surface, tab.x, y, sc(24), view.active_entry.tag, ScriptPreference::Default, pal.text_faint, tab.w);
        }
        y += sc(60);
    }
    for (const std::string& line : text_engine_.wrap_text(str.apply_note, sc(24), ui_pref, tab.w)) {
        text_engine_.draw_text(surface, tab.x, y, sc(24), line, ui_pref, pal.text_secondary, tab.w);
        y += sc(34);
    }

    if (view.banner_kind != BannerKind::None && !view.banner_text.empty()) {
        const Rect& banner = lay.banner;
        const bool warn = view.banner_kind == BannerKind::Warning;
        fill_rect(surface, banner.x, banner.y, banner.w, rule_t, pal.list_rule);
        const int icon_d = sc(32);
        const int text_x = banner.x + icon_d + sc(16);
        const int line_h = sc(34);
        const int text_px = sc(24);
        const int top = banner.y + sc(28);
        draw_status_icon(surface, banner.x + icon_d / 2, top + line_h / 2, icon_d, warn ? '!' : 'i', warn ? pal.warning : pal.accent, pal.sidebar);
        int line_top = top;
        for (const std::string& line : text_engine_.wrap_text(view.banner_text, text_px, ui_pref, banner.x + banner.w - text_x)) {
            text_engine_.draw_text(surface, text_x, centered_baseline(line_top, line_h, text_px), text_px, line, ui_pref, pal.text_primary);
            line_top += line_h;
        }
    }
}

void FramebufferRenderer::render_error_screen(const RenderSurface& surface,
                                              const PickerView& view,
                                              ScriptPreference ui_pref) const {
    const ThemePalette& pal = view.palette;
    const PickerLayout& lay = view.layout;
    const LocalizedStrings& str = view.strings;
    const auto sc = [&surface](int v) { return scale_px(v, surface.height); };

    char code_buf[64] = {};
    std::snprintf(code_buf, sizeof(code_buf), "0x%08X", view.error_code);

    std::vector<DialogItem> items;
    items.push_back({DialogItem::Kind::Icon, {}, nullptr, pal.error, '!', 0});
    items.push_back({DialogItem::Kind::Title, str.service_error_title, nullptr, {}, 0, 0});
    items.push_back({DialogItem::Kind::Gap, {}, nullptr, {}, 0, sc(8)});
    items.push_back({DialogItem::Kind::Note, str.service_error_detail, nullptr, pal.text_secondary, 0, 0});
    items.push_back({DialogItem::Kind::Gap, {}, nullptr, {}, 0, sc(8)});
    items.push_back({DialogItem::Kind::Note,
                     str.stage_label + ": " + view.error_stage + "    " + str.result_label + ": " + code_buf,
                     nullptr,
                     pal.text_faint,
                     0,
                     0});

    const Rect area{lay.list_area.x, lay.section_header.y, lay.list_area.w, lay.list_area.y + lay.list_area.h - lay.section_header.y};
    draw_dialog_content(surface, area, items, ui_pref, pal, pal.background);
}

void FramebufferRenderer::render_list_view(const RenderSurface& surface,
                                           const PickerView& view,
                                           ScriptPreference ui_pref) const {
    const ThemePalette& pal = view.palette;
    const PickerLayout& lay = view.layout;
    const LocalizedStrings& str = view.strings;
    const auto sc = [&surface](int v) { return scale_px(v, surface.height); };

    const int rule_t = std::max(1, sc(1));
    const int text_inset = sc(30);
    const int small_px = sc(24);
    const int name_px = sc(30);
    const int tag_px = sc(26);

    const int header_baseline = lay.section_header.y + sc(34);
    text_engine_.draw_text(surface, lay.list_area.x + text_inset, header_baseline, small_px, str.supported_header, ui_pref, pal.text_secondary);
    if (!view.entries.empty()) {
        char count_buf[48] = {};
        std::snprintf(count_buf, sizeof(count_buf), "%zu / %zu", view.focused_index + 1, view.entries.size());
        if (text_engine_.has_any_face()) {
            const ShapedLine count_line = text_engine_.shape_text(count_buf, small_px, ScriptPreference::Default);
            text_engine_.draw_shaped_text(surface,
                                          lay.list_area.x + lay.list_area.w - text_inset - count_line.width,
                                          header_baseline,
                                          count_line,
                                          pal.text_faint);
        } else {
            const int cw = text_engine_.measure_text_width(count_buf, small_px, ScriptPreference::Default);
            text_engine_.draw_text(surface,
                                   lay.list_area.x + lay.list_area.w - text_inset - cw,
                                   header_baseline,
                                   small_px,
                                   count_buf,
                                   ScriptPreference::Default,
                                   pal.text_faint);
        }
    }

    for (const Rect& row : lay.row_rects) {
        fill_rect(surface, row.x, row.y, row.w, rule_t, pal.list_rule);
    }
    if (!lay.row_rects.empty()) {
        const Rect& last = lay.row_rects.back();
        fill_rect(surface, last.x, last.y + last.h, last.w, rule_t, pal.list_rule);
    }

    for (std::size_t i = 0; i < lay.row_rects.size(); ++i) {
        const std::size_t idx = lay.scroll_offset + i;
        if (idx >= view.entries.size()) {
            break;
        }
        const LanguageEntry& entry = view.entries[idx];
        const Rect& row = lay.row_rects[i];
        const bool applied = entry.code == view.applied_code;

        if (idx == view.focused_index) {
            const Rect frame{row.x - sc(4), row.y - sc(2), row.w + sc(8), row.h + sc(4)};
            const int radius = sc(4);
            const float peak = view.theme == SystemTheme::Light ? 34.f : 80.f;
            draw_drop_shadow(surface, frame, radius, sc(12), sc(2), peak, pal.highlight_shadow);
            fill_rounded_rect(surface, frame, radius, pal.highlight_bg);
            stroke_rounded_rect(surface, frame, radius, sc(5), pal.highlight);
        }

        int right_edge = row.x + row.w - text_inset;
        if (applied) {
            const int check = sc(30);
            draw_check_mark(surface, right_edge - check, row.y + (row.h - check) / 2, check, pal.accent);
            right_edge -= check + sc(22);
        }

        const bool shaped = text_engine_.has_any_face();
        const ShapedLine tag_line = shaped ? text_engine_.shape_text(entry.tag, tag_px, ScriptPreference::Default) : ShapedLine{};
        const int tag_w = shaped ? tag_line.width : text_engine_.measure_text_width(entry.tag, tag_px, ScriptPreference::Default);
        if (entry.native_name != entry.tag) {
            if (shaped) {
                text_engine_.draw_shaped_text(surface, right_edge - tag_w, centered_baseline(row.y, row.h, tag_px), tag_line, pal.text_faint);
            } else {
                text_engine_.draw_text(surface, right_edge - tag_w, centered_baseline(row.y, row.h, tag_px), tag_px, entry.tag, ScriptPreference::Default, pal.text_faint);
            }
        }

        const int label_x = row.x + text_inset;
        const int max_name_w = std::max(sc(120), right_edge - tag_w - sc(24) - label_x);
        const ScriptPreference name_pref = script_preference_for_tag(entry.tag);
        const RgbaColor name_color = applied ? pal.accent : pal.text_primary;
        if (shaped) {
            const ShapedLine name_line = text_engine_.shape_text(entry.native_name, name_px, name_pref);
            text_engine_.draw_shaped_text(surface,
                                          label_x,
                                          centered_baseline(row.y, row.h, name_px),
                                          name_line,
                                          name_color,
                                          max_name_w);
        } else {
            text_engine_.draw_text(surface,
                                   label_x,
                                   centered_baseline(row.y, row.h, name_px),
                                   name_px,
                                   entry.native_name,
                                   name_pref,
                                   name_color,
                                   max_name_w);
        }
    }

    if (view.entries.size() > lay.visible_rows && lay.visible_rows > 0) {
        const Rect& track = lay.scrollbar_track;
        const std::size_t total = view.entries.size();
        const int thumb_h = std::max(
            sc(48),
            static_cast<int>((static_cast<long long>(track.h) * lay.visible_rows) / total));
        const std::size_t max_scroll = total - lay.visible_rows;
        const int travel = track.h - thumb_h;
        const int thumb_y =
            track.y + (max_scroll > 0 ? static_cast<int>((static_cast<long long>(travel) * lay.scroll_offset) / max_scroll) : 0);
        fill_rounded_rect(surface, Rect{track.x, thumb_y, track.w, thumb_h}, track.w / 2, pal.text_faint);
    }
}

void FramebufferRenderer::render_footer(const RenderSurface& surface,
                                        const PickerView& view,
                                        ScriptPreference ui_pref) const {
    const ThemePalette& pal = view.palette;
    const PickerLayout& lay = view.layout;
    const LocalizedStrings& str = view.strings;
    const auto sc = [&surface](int v) { return scale_px(v, surface.height); };
    const int rule_t = std::max(1, sc(1));

    fill_rect(surface, sc(45), lay.footer.y, lay.footer.w - sc(90), rule_t, pal.header_rule);

    switch (view.screen) {
    case PickerScreen::List:
        draw_hint(surface, lay.select_button, 'A', str.hint_select, ui_pref, pal);
        draw_hint(surface, lay.exit_button, '+', str.hint_exit, ui_pref, pal);
        break;
    case PickerScreen::ConfirmDialog:
        draw_hint(surface, lay.select_button, 'A', str.confirm_button, ui_pref, pal);
        draw_hint(surface, lay.exit_button, 'B', str.cancel_button, ui_pref, pal);
        break;
    case PickerScreen::Result:
        draw_hint(surface, lay.select_button, 'A', str.result_continue_button, ui_pref, pal);
        draw_hint(surface, lay.exit_button, '+', str.hint_exit, ui_pref, pal);
        break;
    case PickerScreen::Error:
        draw_hint(surface, lay.exit_button, '+', str.hint_exit, ui_pref, pal);
        break;
    case PickerScreen::Applying:
        break;
    }
}

void FramebufferRenderer::render_confirm_dialog(const RenderSurface& surface,
                                                const PickerView& view,
                                                ScriptPreference ui_pref) const {
    const ThemePalette& pal = view.palette;
    const PickerLayout& lay = view.layout;
    const LocalizedStrings& str = view.strings;
    const auto sc = [&surface](int v) { return scale_px(v, surface.height); };
    const Rect& box = lay.dialog_box;
    const Rect& confirm = lay.dialog_confirm_button;
    const int rule_t = std::max(1, sc(1));
    const RgbaColor rule = with_alpha(pal.text_faint, 110);

    draw_dialog_frame(surface, box, pal);

    const LanguageEntry& target = view.entries[view.dialog_target_index];
    const std::vector<DialogItem> items{
        {DialogItem::Kind::Title, str.confirm_title, nullptr, {}, 0, 0},
        {DialogItem::Kind::Gap, {}, nullptr, {}, 0, sc(16)},
        {DialogItem::Kind::Language, str.confirm_current_label, &view.active_entry, {}, 0, 0},
        {DialogItem::Kind::Language, str.confirm_target_label, &target, {}, 0, 0},
        {DialogItem::Kind::Gap, {}, nullptr, {}, 0, sc(12)},
        {DialogItem::Kind::Note, str.confirm_notice, nullptr, pal.text_secondary, 0, 0},
    };
    draw_dialog_content(surface, Rect{box.x, box.y, box.w, confirm.y - box.y}, items, ui_pref, pal, pal.dialog_bg);

    fill_rect(surface, box.x, confirm.y, box.w, rule_t, rule);
    fill_rect(surface, confirm.x, confirm.y + sc(22), rule_t, confirm.h - sc(44), rule);
    draw_dialog_button(surface, lay.dialog_cancel_button, str.cancel_button, false, ui_pref, pal);
    draw_dialog_button(surface, confirm, str.confirm_button, true, ui_pref, pal);
}

void FramebufferRenderer::render_applying_dialog(const RenderSurface& surface,
                                                 const PickerView& view,
                                                 ScriptPreference ui_pref) const {
    const ThemePalette& pal = view.palette;
    const LocalizedStrings& str = view.strings;
    const auto sc = [&surface](int v) { return scale_px(v, surface.height); };
    const Rect& box = view.layout.result_box;

    draw_dialog_frame(surface, box, pal);
    const std::vector<DialogItem> items{
        {DialogItem::Kind::Title, str.applying_title, nullptr, {}, 0, 0},
        {DialogItem::Kind::Gap, {}, nullptr, {}, 0, sc(16)},
        {DialogItem::Kind::Language, str.confirm_target_label, &view.apply_report.target_entry, {}, 0, 0},
        {DialogItem::Kind::Gap, {}, nullptr, {}, 0, sc(12)},
        {DialogItem::Kind::Note, str.applying_detail, nullptr, pal.text_secondary, 0, 0},
    };
    draw_dialog_content(surface, box, items, ui_pref, pal, pal.dialog_bg);
}

void FramebufferRenderer::render_result_dialog(const RenderSurface& surface,
                                               const PickerView& view,
                                               ScriptPreference ui_pref) const {
    const ThemePalette& pal = view.palette;
    const PickerLayout& lay = view.layout;
    const LocalizedStrings& str = view.strings;
    const ApplyReport& rep = view.apply_report;
    const auto sc = [&surface](int v) { return scale_px(v, surface.height); };
    const Rect& box = lay.result_box;
    const Rect& button = lay.result_continue_button;
    const int rule_t = std::max(1, sc(1));

    draw_dialog_frame(surface, box, pal);

    const DialogItem gap{DialogItem::Kind::Gap, {}, nullptr, {}, 0, sc(14)};
    std::vector<DialogItem> items;
    if (rep.outcome == ApplyOutcome::Verified) {
        items = {
            {DialogItem::Kind::Icon, {}, nullptr, pal.accent, 'v', 0},
            {DialogItem::Kind::Title, str.result_verified_title, nullptr, {}, 0, 0},
            gap,
            {DialogItem::Kind::Language, str.confirm_target_label, &rep.target_entry, {}, 0, 0},
            gap,
            {DialogItem::Kind::Note, str.result_reopen_apps_note, nullptr, pal.text_secondary, 0, 0},
            {DialogItem::Kind::Note, str.result_reboot_note, nullptr, pal.text_secondary, 0, 0},
        };
    } else if (rep.outcome == ApplyOutcome::ReadbackMismatch) {
        items = {
            {DialogItem::Kind::Icon, {}, nullptr, pal.warning, '!', 0},
            {DialogItem::Kind::Title, str.result_mismatch_title, nullptr, {}, 0, 0},
            gap,
            {DialogItem::Kind::Language, str.result_expected_label, &rep.target_entry, {}, 0, 0},
            {DialogItem::Kind::Language, str.result_actual_label, &rep.actual_entry, {}, 0, 0},
            gap,
            {DialogItem::Kind::Note, str.result_mismatch_detail, nullptr, pal.text_secondary, 0, 0},
        };
    } else {
        char code_buf[64] = {};
        std::snprintf(code_buf, sizeof(code_buf), "0x%08X", rep.error_code);
        const bool readback_failed = rep.outcome == ApplyOutcome::ReadbackFailed;
        items = {
            {DialogItem::Kind::Icon, {}, nullptr, pal.error, '!', 0},
            {DialogItem::Kind::Title, readback_failed ? str.result_readback_failed_title : str.result_rejected_title, nullptr, {}, 0, 0},
            gap,
            {DialogItem::Kind::Language, str.confirm_target_label, &rep.target_entry, {}, 0, 0},
            gap,
            {DialogItem::Kind::Note,
             readback_failed ? str.result_readback_failed_detail : str.result_rejected_detail,
             nullptr,
             pal.text_secondary,
             0,
             0},
            {DialogItem::Kind::Note, str.result_label + ": " + code_buf, nullptr, pal.text_faint, 0, 0},
        };
    }
    draw_dialog_content(surface, Rect{box.x, box.y, box.w, button.y - box.y}, items, ui_pref, pal, pal.dialog_bg);

    fill_rect(surface, box.x, button.y, box.w, rule_t, with_alpha(pal.text_faint, 110));
    draw_dialog_button(surface, button, str.result_continue_button, true, ui_pref, pal);
}

void FramebufferRenderer::render_picker_view(std::uint8_t* buffer,
                                             std::uint32_t stride,
                                             const PickerView& view) const {
    if (buffer == nullptr) {
        return;
    }

    const RenderSurface surface{buffer, stride, width_, height_};
    const ScriptPreference ui_pref = script_pref_for_ui(view.strings.ui_language);

    fill_rect(surface, 0, 0, static_cast<int>(surface.width), static_cast<int>(surface.height), view.palette.background);

    render_header(surface, view);
    render_sidebar(surface, view, ui_pref);
    if (view.screen == PickerScreen::Error) {
        render_error_screen(surface, view, ui_pref);
    } else {
        render_list_view(surface, view, ui_pref);
    }
    render_footer(surface, view, ui_pref);

    if (view.screen == PickerScreen::ConfirmDialog && view.dialog_target_index < view.entries.size()) {
        render_confirm_dialog(surface, view, ui_pref);
    } else if (view.screen == PickerScreen::Applying) {
        render_applying_dialog(surface, view, ui_pref);
    } else if (view.screen == PickerScreen::Result) {
        render_result_dialog(surface, view, ui_pref);
    }
}

} // namespace kailocale
