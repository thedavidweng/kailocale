#pragma once

#include <array>
#include <cstdint>
#include <deque>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include <ft2build.h>
#include FT_FREETYPE_H
#include <hb.h>
#include <hb-ft.h>

#include "kailocale/text_runs.hpp"
#include "kailocale/theme.hpp"
#include "surface_draw.hpp"

namespace kailocale {

struct ShapedGlyph {
    FT_Face face = nullptr;
    FontSlot slot = FontSlot::Standard;
    std::uint32_t glyph_index = 0;
    std::size_t cluster_byte = 0;
    int x_advance = 0;
    int x_offset = 0;
    int y_offset = 0;
    int pixel_size = 0;
};

struct ShapedLine {
    std::vector<ShapedGlyph> glyphs;
    int width = 0;
};

class TextEngine {
public:
    TextEngine();
    ~TextEngine();

    void set_font_face(FontSlot slot, FT_Face face);
    void clear_fonts();
    void clear_glyph_cache();
    bool has_any_face() const;

    ShapedLine shape_text(std::string_view text, int pixel_size, ScriptPreference pref) const;
    int measure_text_width(std::string_view text, int pixel_size, ScriptPreference pref) const;
    void draw_shaped_text(const RenderSurface& surface,
                          int x,
                          int baseline_y,
                          const ShapedLine& line,
                          RgbaColor color,
                          int max_width = 0) const;
    void draw_text(const RenderSurface& surface,
                   int x,
                   int baseline_y,
                   int pixel_size,
                   std::string_view text,
                   ScriptPreference pref,
                   RgbaColor color,
                   int max_width = 0) const;
    void draw_text_centered(const RenderSurface& surface,
                            int center_x,
                            int baseline_y,
                            int pixel_size,
                            std::string_view text,
                            ScriptPreference pref,
                            RgbaColor color,
                            int max_width) const;
    std::vector<std::string> wrap_text(std::string_view text,
                                       int pixel_size,
                                       ScriptPreference pref,
                                       int max_width) const;

private:
    struct GlyphKey {
        const void* face = nullptr;
        std::uint32_t glyph_index = 0;
        int pixel_size = 0;

        bool operator<(const GlyphKey& other) const {
            if (face != other.face) {
                return face < other.face;
            }
            if (glyph_index != other.glyph_index) {
                return glyph_index < other.glyph_index;
            }
            return pixel_size < other.pixel_size;
        }
    };

    struct CachedGlyphBitmap {
        int width = 0;
        int rows = 0;
        int left = 0;
        int top = 0;
        int pitch = 0;
        std::vector<std::uint8_t> pixels;
    };

    static bool has_glyph_cb(void* ctx, FontSlot slot, std::uint32_t codepoint);
    const CachedGlyphBitmap* glyph_bitmap(const ShapedGlyph& glyph) const;
    bool configure_face_size(std::size_t idx, int pixel_size) const;

    std::array<FT_Face, 8> faces_{};
    std::array<hb_font_t*, 8> hb_fonts_{};
    mutable std::array<int, 8> face_pixel_sizes_{};
    mutable hb_buffer_t* hb_buffer_ = nullptr;
    mutable std::map<GlyphKey, CachedGlyphBitmap> glyph_cache_;
    mutable std::deque<GlyphKey> glyph_cache_order_;
};

} // namespace kailocale
