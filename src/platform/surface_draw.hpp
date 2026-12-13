#pragma once

#include <cstdint>
#include <string_view>

#include "kailocale/picker_layout.hpp"
#include "kailocale/theme.hpp"

namespace kailocale {

struct RenderSurface {
    std::uint8_t* buffer = nullptr;
    std::uint32_t stride = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

namespace surface_draw {

void fill_rect(const RenderSurface& surface, int x, int y, int w, int h, RgbaColor color);
void fill_rect(const RenderSurface& surface, const Rect& r, RgbaColor color);
void blend_pixel(const RenderSurface& surface, int x, int y, RgbaColor color, std::uint8_t coverage);
void fill_rounded_rect(const RenderSurface& surface, const Rect& r, int radius, RgbaColor color);
void stroke_rounded_rect(const RenderSurface& surface, const Rect& r, int radius, int thickness, RgbaColor color);
void fill_circle(const RenderSurface& surface, int cx, int cy, int diameter, RgbaColor color);
void draw_segment(const RenderSurface& surface, float x0, float y0, float x1, float y1, float thickness, RgbaColor color);
void draw_ellipse_ring(const RenderSurface& surface, float cx, float cy, float a, float b, float thickness, RgbaColor color);
void draw_check_mark(const RenderSurface& surface, int x, int y, int size, RgbaColor color);
void draw_globe_icon(const RenderSurface& surface, int cx, int cy, int radius, int thickness, RgbaColor color);
void draw_drop_shadow(const RenderSurface& surface, const Rect& rect, int radius, int spread, int y_offset, float peak_alpha, RgbaColor color);
void blit_gray_bitmap(const RenderSurface& surface, int x, int y, int width, int height, const std::uint8_t* pixels, int pitch, RgbaColor color);
void draw_text_fallback(const RenderSurface& surface, int x, int y, int scale, std::string_view text, RgbaColor color);
int centered_baseline(int y, int h, int pixel_size);
RgbaColor with_alpha(RgbaColor c, std::uint8_t a);

} // namespace surface_draw
} // namespace kailocale
