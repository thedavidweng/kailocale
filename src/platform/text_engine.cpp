#include "text_engine.hpp"

#include <algorithm>
#include <cmath>

namespace kailocale {

namespace {

constexpr std::size_t kGlyphCacheLimit = 512;

bool utf8_continuation(unsigned char byte) {
    return (byte & 0xC0u) == 0x80u;
}

std::vector<std::size_t> utf8_byte_offsets(std::string_view text) {
    std::vector<std::size_t> offsets;
    offsets.reserve(text.size() + 1);
    std::size_t i = 0;
    while (i < text.size()) {
        const std::size_t start = i;
        const auto b0 = static_cast<unsigned char>(text[i]);
        std::size_t length = 1;
        if ((b0 & 0xE0u) == 0xC0u) {
            length = 2;
        } else if ((b0 & 0xF0u) == 0xE0u) {
            length = 3;
        } else if ((b0 & 0xF8u) == 0xF0u) {
            length = 4;
        }
        bool valid = length == 1 && b0 < 0x80u;
        if (length > 1 && i + length <= text.size()) {
            valid = true;
            std::uint32_t cp = b0 & (0x7Fu >> length);
            for (std::size_t j = 1; j < length; ++j) {
                const auto continuation = static_cast<unsigned char>(text[i + j]);
                valid = valid && utf8_continuation(continuation);
                cp = (cp << 6u) | (continuation & 0x3Fu);
            }
            valid = valid && cp >= (length == 2 ? 0x80u : length == 3 ? 0x800u : 0x10000u) &&
                    cp <= 0x10FFFFu && !(cp >= 0xD800u && cp <= 0xDFFFu);
        }
        offsets.push_back(start);
        i += valid ? length : 1;
    }
    offsets.push_back(text.size());
    return offsets;
}

} // namespace

TextEngine::TextEngine() = default;

TextEngine::~TextEngine() {
    clear_fonts();
    if (hb_buffer_ != nullptr) {
        hb_buffer_destroy(hb_buffer_);
        hb_buffer_ = nullptr;
    }
}

void TextEngine::set_font_face(FontSlot slot, FT_Face face) {
    const std::size_t idx = static_cast<std::size_t>(slot);
    if (idx >= faces_.size()) {
        return;
    }
    if (hb_fonts_[idx] != nullptr) {
        hb_font_destroy(hb_fonts_[idx]);
        hb_fonts_[idx] = nullptr;
    }
    faces_[idx] = face;
    face_pixel_sizes_[idx] = 0;
    clear_glyph_cache();
    if (face != nullptr) {
        hb_fonts_[idx] = hb_ft_font_create_referenced(face);
        if (hb_fonts_[idx] != nullptr) {
            hb_ft_font_set_load_flags(hb_fonts_[idx], FT_LOAD_DEFAULT);
        }
    }
}

void TextEngine::clear_fonts() {
    for (std::size_t i = 0; i < faces_.size(); ++i) {
        if (hb_fonts_[i] != nullptr) {
            hb_font_destroy(hb_fonts_[i]);
            hb_fonts_[i] = nullptr;
        }
        faces_[i] = nullptr;
        face_pixel_sizes_[i] = 0;
    }
    clear_glyph_cache();
}

void TextEngine::clear_glyph_cache() {
    glyph_cache_.clear();
    glyph_cache_order_.clear();
}

bool TextEngine::has_glyph_cb(void* ctx, FontSlot slot, std::uint32_t codepoint) {
    const auto* self = static_cast<const TextEngine*>(ctx);
    const std::size_t idx = static_cast<std::size_t>(slot);
    if (idx >= self->faces_.size() || self->faces_[idx] == nullptr) {
        return false;
    }
    return FT_Get_Char_Index(self->faces_[idx], codepoint) != 0;
}

bool TextEngine::has_any_face() const {
    for (FT_Face face : faces_) {
        if (face != nullptr) {
            return true;
        }
    }
    return false;
}

bool TextEngine::configure_face_size(std::size_t idx, int pixel_size) const {
    if (idx >= faces_.size() || faces_[idx] == nullptr || hb_fonts_[idx] == nullptr) {
        return false;
    }
    if (face_pixel_sizes_[idx] == pixel_size) {
        return true;
    }
    if (FT_Set_Pixel_Sizes(faces_[idx], 0, static_cast<FT_UInt>(pixel_size)) != 0) {
        return false;
    }
    face_pixel_sizes_[idx] = pixel_size;
    hb_ft_font_changed(hb_fonts_[idx]);
    return true;
}

ShapedLine TextEngine::shape_text(std::string_view text, int pixel_size, ScriptPreference pref) const {
    ShapedLine line;
    if (text.empty() || !has_any_face() || pixel_size <= 0) {
        return line;
    }
    if (hb_buffer_ == nullptr) {
        hb_buffer_ = hb_buffer_create();
        if (hb_buffer_ == nullptr) {
            return line;
        }
    }

    const std::vector<TextRun> runs = segment_text_runs(text, pref, &TextEngine::has_glyph_cb, const_cast<TextEngine*>(this));
    const std::vector<std::size_t> byte_offsets = utf8_byte_offsets(text);
    std::size_t cp_base = 0;

    for (const TextRun& run : runs) {
        const std::size_t idx = static_cast<std::size_t>(run.slot);
        if (!configure_face_size(idx, pixel_size)) {
            cp_base += run.codepoints.size();
            continue;
        }

        hb_buffer_reset(hb_buffer_);
        hb_buffer_add_utf32(hb_buffer_,
                            run.codepoints.data(),
                            static_cast<int>(run.codepoints.size()),
                            0,
                            static_cast<int>(run.codepoints.size()));
        hb_buffer_guess_segment_properties(hb_buffer_);
        hb_shape(hb_fonts_[idx], hb_buffer_, nullptr, 0);

        unsigned int glyph_count = 0;
        const hb_glyph_info_t* info = hb_buffer_get_glyph_infos(hb_buffer_, &glyph_count);
        const hb_glyph_position_t* pos = hb_buffer_get_glyph_positions(hb_buffer_, &glyph_count);
        if (info != nullptr && pos != nullptr) {
            line.glyphs.reserve(line.glyphs.size() + glyph_count);
            for (unsigned int i = 0; i < glyph_count; ++i) {
                if (info[i].codepoint == 0) {
                    continue;
                }
                const std::size_t cp_index = cp_base + info[i].cluster;
                const std::size_t cluster_byte = cp_index < byte_offsets.size() ? byte_offsets[cp_index] : text.size();
                const int advance = static_cast<int>(pos[i].x_advance >> 6);
                line.glyphs.push_back(ShapedGlyph{
                    faces_[idx],
                    run.slot,
                    info[i].codepoint,
                    cluster_byte,
                    advance,
                    static_cast<int>(pos[i].x_offset >> 6),
                    static_cast<int>(pos[i].y_offset >> 6),
                    pixel_size,
                });
                line.width += advance;
            }
        }
        cp_base += run.codepoints.size();
    }
    return line;
}

int TextEngine::measure_text_width(std::string_view text, int pixel_size, ScriptPreference pref) const {
    if (text.empty()) {
        return 0;
    }
    if (!has_any_face()) {
        const int px_scale = std::max(2, pixel_size / 8);
        return static_cast<int>(text.size()) * 6 * px_scale;
    }
    return shape_text(text, pixel_size, pref).width;
}

const TextEngine::CachedGlyphBitmap* TextEngine::glyph_bitmap(const ShapedGlyph& glyph) const {
    const GlyphKey key{glyph.face, glyph.glyph_index, glyph.pixel_size};
    const auto found = glyph_cache_.find(key);
    if (found != glyph_cache_.end()) {
        return &found->second;
    }
    if (!configure_face_size(static_cast<std::size_t>(glyph.slot), glyph.pixel_size) ||
        FT_Load_Glyph(glyph.face, glyph.glyph_index, FT_LOAD_RENDER | FT_LOAD_NO_BITMAP) != 0) {
        return nullptr;
    }
    const FT_GlyphSlot slot = glyph.face->glyph;
    const FT_Bitmap& bmp = slot->bitmap;
    if (bmp.buffer == nullptr || bmp.pixel_mode != FT_PIXEL_MODE_GRAY) {
        return nullptr;
    }

    CachedGlyphBitmap cached;
    cached.width = static_cast<int>(bmp.width);
    cached.rows = static_cast<int>(bmp.rows);
    cached.left = slot->bitmap_left;
    cached.top = slot->bitmap_top;
    cached.pitch = bmp.pitch;
    const int pitch = std::max(1, std::abs(bmp.pitch));
    cached.pixels.resize(static_cast<std::size_t>(cached.rows) * static_cast<std::size_t>(pitch));
    for (int row = 0; row < cached.rows; ++row) {
        const std::uint8_t* src = bmp.buffer + static_cast<std::size_t>(row) * static_cast<std::size_t>(pitch);
        std::copy_n(src, cached.width, cached.pixels.begin() + static_cast<std::ptrdiff_t>(row * pitch));
    }

    const auto inserted = glyph_cache_.emplace(key, std::move(cached));
    glyph_cache_order_.push_back(key);
    while (glyph_cache_order_.size() > kGlyphCacheLimit) {
        const GlyphKey oldest = glyph_cache_order_.front();
        glyph_cache_order_.pop_front();
        glyph_cache_.erase(oldest);
    }
    return &inserted.first->second;
}

void TextEngine::draw_shaped_text(const RenderSurface& surface,
                                  int x,
                                  int baseline_y,
                                  const ShapedLine& line,
                                  RgbaColor color,
                                  int max_width) const {
    int pen_x = x;
    const int x_limit = max_width > 0 ? x + max_width : static_cast<int>(surface.width);
    for (const ShapedGlyph& glyph : line.glyphs) {
        if (max_width > 0 && pen_x + glyph.x_advance > x_limit) {
            break;
        }
        const CachedGlyphBitmap* bitmap = glyph_bitmap(glyph);
        if (bitmap != nullptr) {
            surface_draw::blit_gray_bitmap(surface,
                                           pen_x + glyph.x_offset + bitmap->left,
                                           baseline_y - glyph.y_offset - bitmap->top,
                                           bitmap->width,
                                           bitmap->rows,
                                           bitmap->pixels.data(),
                                           bitmap->pitch,
                                           color);
        }
        pen_x += glyph.x_advance;
    }
}

void TextEngine::draw_text(const RenderSurface& surface,
                           int x,
                           int baseline_y,
                           int pixel_size,
                           std::string_view text,
                           ScriptPreference pref,
                           RgbaColor color,
                           int max_width) const {
    if (text.empty()) {
        return;
    }
    if (!has_any_face()) {
        const int px_scale = std::max(2, pixel_size / 8);
        surface_draw::draw_text_fallback(surface, x, baseline_y - 7 * px_scale, px_scale, text, color);
        return;
    }
    draw_shaped_text(surface, x, baseline_y, shape_text(text, pixel_size, pref), color, max_width);
}

void TextEngine::draw_text_centered(const RenderSurface& surface,
                                    int center_x,
                                    int baseline_y,
                                    int pixel_size,
                                    std::string_view text,
                                    ScriptPreference pref,
                                    RgbaColor color,
                                    int max_width) const {
    if (!has_any_face()) {
        const int width = std::min(measure_text_width(text, pixel_size, pref), max_width);
        draw_text(surface, center_x - width / 2, baseline_y, pixel_size, text, pref, color, max_width);
        return;
    }
    const ShapedLine line = shape_text(text, pixel_size, pref);
    const int width = std::min(line.width, max_width);
    draw_shaped_text(surface, center_x - width / 2, baseline_y, line, color, max_width);
}

std::vector<std::string> TextEngine::wrap_text(std::string_view text,
                                               int pixel_size,
                                               ScriptPreference pref,
                                               int max_width) const {
    std::vector<std::string> lines;
    if (text.empty() || max_width <= 0) {
        return lines;
    }
    if (!has_any_face()) {
        const int px_scale = std::max(2, pixel_size / 8);
        const int chars_per_line = std::max(1, max_width / (6 * px_scale));
        std::size_t start = 0;
        while (start < text.size()) {
            const std::size_t len = std::min(static_cast<std::size_t>(chars_per_line), text.size() - start);
            lines.emplace_back(text.substr(start, len));
            start += len;
        }
        return lines;
    }

    const ShapedLine shaped = shape_text(text, pixel_size, pref);
    const std::vector<std::size_t> offsets = utf8_byte_offsets(text);
    std::vector<int> advance_by_cp(offsets.size(), 0);
    std::vector<std::size_t> cp_at_byte(text.size() + 1, offsets.size());
    for (std::size_t i = 0; i < offsets.size(); ++i) {
        cp_at_byte[offsets[i]] = i;
    }
    for (const ShapedGlyph& glyph : shaped.glyphs) {
        const std::size_t cp = glyph.cluster_byte <= text.size() ? cp_at_byte[glyph.cluster_byte] : offsets.size();
        if (cp < advance_by_cp.size()) {
            advance_by_cp[cp] += glyph.x_advance;
        }
    }

    std::size_t start = 0;
    std::size_t last_space = std::string_view::npos;
    int width = 0;
    for (std::size_t cp = 0; cp + 1 < offsets.size(); ++cp) {
        const std::size_t byte = offsets[cp];
        const int advance = advance_by_cp[cp];
        if (text[byte] == ' ') {
            last_space = byte;
        }
        if (byte > start && width + advance > max_width) {
            const bool at_space = last_space != std::string_view::npos && last_space > start;
            const std::size_t brk = at_space ? last_space : byte;
            lines.emplace_back(text.substr(start, brk - start));
            start = at_space ? brk + 1 : brk;
            last_space = std::string_view::npos;
            width = 0;
            for (std::size_t prior = cp; prior > 0;) {
                --prior;
                if (offsets[prior] < start) {
                    break;
                }
                width += advance_by_cp[prior];
            }
        }
        width += advance;
    }
    if (start < text.size()) {
        lines.emplace_back(text.substr(start));
    }
    return lines;
}

} // namespace kailocale
