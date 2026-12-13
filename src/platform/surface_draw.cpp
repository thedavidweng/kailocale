#include "surface_draw.hpp"

#include <algorithm>
#include <cmath>

namespace kailocale::surface_draw {

namespace {

constexpr std::uint32_t div255_exact(std::uint32_t v) {
    return ((v + 1u) * 257u) >> 16u;
}

inline void blend_channel(std::uint8_t& dst, std::uint8_t src, std::uint32_t src_alpha, std::uint32_t inv_alpha) {
    dst = static_cast<std::uint8_t>(div255_exact(dst * inv_alpha + src * src_alpha));
}

} // namespace

void fill_rect(const RenderSurface& surface, int x, int y, int w, int h, RgbaColor color) {
    const int x0 = std::max(0, x);
    const int y0 = std::max(0, y);
    const int x1 = std::min(static_cast<int>(surface.width), x + w);
    const int y1 = std::min(static_cast<int>(surface.height), y + h);
    if (x0 >= x1 || y0 >= y1) {
        return;
    }

    if (color.a == 255) {
        const std::uint32_t px_val = color.packed();
        for (int py = y0; py < y1; ++py) {
            auto* row = reinterpret_cast<std::uint32_t*>(
                surface.buffer + static_cast<std::size_t>(py) * surface.stride);
            for (int px = x0; px < x1; ++px) {
                row[px] = px_val;
            }
        }
        return;
    }

    const std::uint32_t a = color.a;
    const std::uint32_t inv = 255u - a;
    for (int py = y0; py < y1; ++py) {
        auto* row = surface.buffer + static_cast<std::size_t>(py) * surface.stride;
        for (int px = x0; px < x1; ++px) {
            auto* dst = row + static_cast<std::size_t>(px) * 4;
            dst[0] = static_cast<std::uint8_t>(div255_exact(dst[0] * inv + color.r * a));
            dst[1] = static_cast<std::uint8_t>(div255_exact(dst[1] * inv + color.g * a));
            dst[2] = static_cast<std::uint8_t>(div255_exact(dst[2] * inv + color.b * a));
            dst[3] = 255;
        }
    }
}

void fill_rect(const RenderSurface& surface, const Rect& r, RgbaColor color) {
    fill_rect(surface, r.x, r.y, r.w, r.h, color);
}

void blend_pixel(const RenderSurface& surface, int x, int y, RgbaColor color, std::uint8_t coverage) {
    if (x < 0 || y < 0 || x >= static_cast<int>(surface.width) || y >= static_cast<int>(surface.height)) {
        return;
    }
    const std::uint32_t a = div255_exact(static_cast<std::uint32_t>(coverage) * color.a + 127u);
    if (a == 0) {
        return;
    }
    auto* dst = surface.buffer + static_cast<std::size_t>(y) * surface.stride + static_cast<std::size_t>(x) * 4;
    if (a == 255) {
        dst[0] = color.r;
        dst[1] = color.g;
        dst[2] = color.b;
        dst[3] = 255;
        return;
    }
    const std::uint32_t inv = 255u - a;
    dst[0] = static_cast<std::uint8_t>(div255_exact(dst[0] * inv + color.r * a));
    dst[1] = static_cast<std::uint8_t>(div255_exact(dst[1] * inv + color.g * a));
    dst[2] = static_cast<std::uint8_t>(div255_exact(dst[2] * inv + color.b * a));
    dst[3] = 255;
}

static float clamp01(float v) {
    return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
}

static std::uint8_t to_coverage(float v) {
    return static_cast<std::uint8_t>(clamp01(v) * 255.f + 0.5f);
}

RgbaColor with_alpha(RgbaColor c, std::uint8_t a) {
    c.a = a;
    return c;
}

static float rounded_rect_sdf(float px, float py, const Rect& r, float radius) {
    const float hx = r.w * 0.5f;
    const float hy = r.h * 0.5f;
    const float qx = std::fabs(px - (r.x + hx)) - (hx - radius);
    const float qy = std::fabs(py - (r.y + hy)) - (hy - radius);
    const float ox = std::max(qx, 0.f);
    const float oy = std::max(qy, 0.f);
    return std::sqrt(ox * ox + oy * oy) + std::min(std::max(qx, qy), 0.f) - radius;
}

void fill_rounded_rect(const RenderSurface& surface, const Rect& r, int radius, RgbaColor color) {
    radius = std::min(radius, std::min(r.w, r.h) / 2);
    if (radius <= 0) {
        fill_rect(surface, r, color);
        return;
    }
    fill_rect(surface, r.x, r.y + radius, r.w, r.h - 2 * radius, color);
    for (int i = 0; i < radius; ++i) {
        const int top_y = r.y + i;
        const int bottom_y = r.y + r.h - 1 - i;
        fill_rect(surface, r.x + radius, top_y, r.w - 2 * radius, 1, color);
        fill_rect(surface, r.x + radius, bottom_y, r.w - 2 * radius, 1, color);
        for (int j = 0; j < radius; ++j) {
            const float d = rounded_rect_sdf(r.x + j + 0.5f, top_y + 0.5f, r, static_cast<float>(radius));
            const std::uint8_t coverage = to_coverage(0.5f - d);
            for (const int px : {r.x + j, r.x + r.w - 1 - j}) {
                blend_pixel(surface, px, top_y, color, coverage);
                blend_pixel(surface, px, bottom_y, color, coverage);
            }
        }
    }
}

void stroke_rounded_rect(const RenderSurface& surface, const Rect& r, int radius, int thickness, RgbaColor color) {
    radius = std::min(radius, std::min(r.w, r.h) / 2);
    const int t = std::max(1, std::min(thickness, std::min(r.w, r.h) / 2));
    const int band = std::max(radius, t);
    fill_rect(surface, r.x + band, r.y, r.w - 2 * band, t, color);
    fill_rect(surface, r.x + band, r.y + r.h - t, r.w - 2 * band, t, color);
    fill_rect(surface, r.x, r.y + band, t, r.h - 2 * band, color);
    fill_rect(surface, r.x + r.w - t, r.y + band, t, r.h - 2 * band, color);

    const Rect inner{r.x + t, r.y + t, r.w - 2 * t, r.h - 2 * t};
    const float inner_radius = static_cast<float>(std::max(0, radius - t));
    for (int i = 0; i < band; ++i) {
        const int top_y = r.y + i;
        const int bottom_y = r.y + r.h - 1 - i;
        for (int j = 0; j < band; ++j) {
            const float fx = r.x + j + 0.5f;
            const float fy = top_y + 0.5f;
            float cov = clamp01(0.5f - rounded_rect_sdf(fx, fy, r, static_cast<float>(radius)));
            if (inner.w > 0 && inner.h > 0) {
                cov -= clamp01(0.5f - rounded_rect_sdf(fx, fy, inner, inner_radius));
            }
            const std::uint8_t coverage = to_coverage(cov);
            for (const int px : {r.x + j, r.x + r.w - 1 - j}) {
                blend_pixel(surface, px, top_y, color, coverage);
                blend_pixel(surface, px, bottom_y, color, coverage);
            }
        }
    }
}

void fill_circle(const RenderSurface& surface, int cx, int cy, int diameter, RgbaColor color) {
    fill_rounded_rect(surface, Rect{cx - diameter / 2, cy - diameter / 2, diameter, diameter}, diameter / 2, color);
}

void draw_segment(const RenderSurface& surface,
                  float x0,
                  float y0,
                  float x1,
                  float y1,
                  float thickness,
                  RgbaColor color) {
    const float half = thickness * 0.5f;
    const int bx0 = static_cast<int>(std::floor(std::min(x0, x1) - half - 1.f));
    const int by0 = static_cast<int>(std::floor(std::min(y0, y1) - half - 1.f));
    const int bx1 = static_cast<int>(std::ceil(std::max(x0, x1) + half + 1.f));
    const int by1 = static_cast<int>(std::ceil(std::max(y0, y1) + half + 1.f));
    const float dx = x1 - x0;
    const float dy = y1 - y0;
    const float len2 = dx * dx + dy * dy;
    for (int py = by0; py < by1; ++py) {
        for (int px = bx0; px < bx1; ++px) {
            const float fx = px + 0.5f;
            const float fy = py + 0.5f;
            const float t = len2 > 0.f ? clamp01(((fx - x0) * dx + (fy - y0) * dy) / len2) : 0.f;
            const float ex = fx - (x0 + t * dx);
            const float ey = fy - (y0 + t * dy);
            blend_pixel(surface, px, py, color, to_coverage(half - std::sqrt(ex * ex + ey * ey) + 0.5f));
        }
    }
}

void draw_ellipse_ring(const RenderSurface& surface,
                       float cx,
                       float cy,
                       float a,
                       float b,
                       float thickness,
                       RgbaColor color) {
    const float half = thickness * 0.5f;
    const int bx0 = static_cast<int>(std::floor(cx - a - half - 1.f));
    const int by0 = static_cast<int>(std::floor(cy - b - half - 1.f));
    const int bx1 = static_cast<int>(std::ceil(cx + a + half + 1.f));
    const int by1 = static_cast<int>(std::ceil(cy + b + half + 1.f));
    for (int py = by0; py < by1; ++py) {
        for (int px = bx0; px < bx1; ++px) {
            const float nx = (px + 0.5f - cx) / a;
            const float ny = (py + 0.5f - cy) / b;
            const float k = std::sqrt(nx * nx + ny * ny);
            if (k < 1e-4f) {
                continue;
            }
            const float gx = nx / (a * k);
            const float gy = ny / (b * k);
            const float d = (k - 1.f) / std::sqrt(gx * gx + gy * gy);
            blend_pixel(surface, px, py, color, to_coverage(half - std::fabs(d) + 0.5f));
        }
    }
}

void draw_check_mark(const RenderSurface& surface, int x, int y, int size, RgbaColor color) {
    const float s = static_cast<float>(size);
    const float t = std::max(2.f, s * 0.15f);
    draw_segment(surface, x + s * 0.08f, y + s * 0.52f, x + s * 0.38f, y + s * 0.82f, t, color);
    draw_segment(surface, x + s * 0.38f, y + s * 0.82f, x + s * 0.94f, y + s * 0.2f, t, color);
}

void draw_globe_icon(const RenderSurface& surface, int cx, int cy, int radius, int thickness, RgbaColor color) {
    const float r = static_cast<float>(radius);
    const float t = static_cast<float>(thickness);
    const float fx = static_cast<float>(cx);
    const float fy = static_cast<float>(cy);
    draw_ellipse_ring(surface, fx, fy, r, r, t, color);
    draw_ellipse_ring(surface, fx, fy, r * 0.42f, r, t, color);
    draw_segment(surface, fx - r, fy, fx + r, fy, t, color);
    draw_segment(surface, fx - r * 0.86f, fy - r * 0.5f, fx + r * 0.86f, fy - r * 0.5f, t, color);
    draw_segment(surface, fx - r * 0.86f, fy + r * 0.5f, fx + r * 0.86f, fy + r * 0.5f, t, color);
}

int centered_baseline(int y, int h, int pixel_size) {
    return y + (h + pixel_size * 7 / 10) / 2;
}
// Compact 5x7 uppercase/symbol fallback bitmap font used strictly when FreeType itself failed to init.
static const std::uint8_t* fallback_glyph_5x7(char ch) {
    if (ch >= 'a' && ch <= 'z') {
        ch = static_cast<char>(ch - 'a' + 'A');
    }
    struct Entry {
        char ch;
        std::uint8_t cols[5];
    };
    static constexpr Entry kTable[] = {
        {' ', {0x00, 0x00, 0x00, 0x00, 0x00}},
        {'+', {0x08, 0x08, 0x3E, 0x08, 0x08}},
        {'-', {0x08, 0x08, 0x08, 0x08, 0x08}},
        {'.', {0x00, 0x60, 0x60, 0x00, 0x00}},
        {'/', {0x20, 0x10, 0x08, 0x04, 0x02}},
        {':', {0x00, 0x36, 0x36, 0x00, 0x00}},
        {'_', {0x40, 0x40, 0x40, 0x40, 0x40}},
        {'(', {0x00, 0x1C, 0x22, 0x41, 0x00}},
        {')', {0x00, 0x41, 0x22, 0x1C, 0x00}},
        {'0', {0x3E, 0x51, 0x49, 0x45, 0x3E}},
        {'1', {0x00, 0x42, 0x7F, 0x40, 0x00}},
        {'2', {0x42, 0x61, 0x51, 0x49, 0x46}},
        {'3', {0x21, 0x41, 0x45, 0x4B, 0x31}},
        {'4', {0x18, 0x14, 0x12, 0x7F, 0x10}},
        {'5', {0x27, 0x45, 0x45, 0x45, 0x39}},
        {'6', {0x3C, 0x4A, 0x49, 0x49, 0x30}},
        {'7', {0x01, 0x71, 0x09, 0x05, 0x03}},
        {'8', {0x36, 0x49, 0x49, 0x49, 0x36}},
        {'9', {0x06, 0x49, 0x49, 0x29, 0x1E}},
        {'A', {0x7E, 0x11, 0x11, 0x11, 0x7E}},
        {'B', {0x7F, 0x49, 0x49, 0x49, 0x36}},
        {'C', {0x3E, 0x41, 0x41, 0x41, 0x22}},
        {'D', {0x7F, 0x41, 0x41, 0x22, 0x1C}},
        {'E', {0x7F, 0x49, 0x49, 0x49, 0x41}},
        {'F', {0x7F, 0x09, 0x09, 0x09, 0x01}},
        {'G', {0x3E, 0x41, 0x49, 0x49, 0x7A}},
        {'H', {0x7F, 0x08, 0x08, 0x08, 0x7F}},
        {'I', {0x00, 0x41, 0x7F, 0x41, 0x00}},
        {'J', {0x20, 0x40, 0x41, 0x3F, 0x01}},
        {'K', {0x7F, 0x08, 0x14, 0x22, 0x41}},
        {'L', {0x7F, 0x40, 0x40, 0x40, 0x40}},
        {'M', {0x7F, 0x02, 0x0C, 0x02, 0x7F}},
        {'N', {0x7F, 0x04, 0x08, 0x10, 0x7F}},
        {'O', {0x3E, 0x41, 0x41, 0x41, 0x3E}},
        {'P', {0x7F, 0x09, 0x09, 0x09, 0x06}},
        {'Q', {0x3E, 0x41, 0x51, 0x21, 0x5E}},
        {'R', {0x7F, 0x09, 0x19, 0x29, 0x46}},
        {'S', {0x46, 0x49, 0x49, 0x49, 0x31}},
        {'T', {0x01, 0x01, 0x7F, 0x01, 0x01}},
        {'U', {0x3F, 0x40, 0x40, 0x40, 0x3F}},
        {'V', {0x1F, 0x20, 0x40, 0x20, 0x1F}},
        {'W', {0x3F, 0x40, 0x38, 0x40, 0x3F}},
        {'X', {0x63, 0x14, 0x08, 0x14, 0x63}},
        {'Y', {0x07, 0x08, 0x70, 0x08, 0x07}},
        {'Z', {0x61, 0x51, 0x49, 0x45, 0x43}},
    };
    static constexpr std::uint8_t kFallbackBox[5] = {0x7F, 0x41, 0x41, 0x41, 0x7F};
    for (const auto& entry : kTable) {
        if (entry.ch == ch) {
            return entry.cols;
        }
    }
    return kFallbackBox;
}


void draw_drop_shadow(const RenderSurface& surface,
                      const Rect& rect,
                      int radius,
                      int spread,
                      int y_offset,
                      float peak_alpha,
                      RgbaColor color) {
    for (int i = 1; i <= spread; ++i) {
        const float k = 1.f - static_cast<float>(i) / static_cast<float>(spread + 1);
        const Rect ring{rect.x - i, rect.y - i + y_offset, rect.w + 2 * i, rect.h + 2 * i};
        stroke_rounded_rect(surface, ring, radius + i, 1, with_alpha(color, static_cast<std::uint8_t>(peak_alpha * k * k)));
    }
}

void blit_gray_bitmap(const RenderSurface& surface,
                      int x,
                      int y,
                      int width,
                      int height,
                      const std::uint8_t* pixels,
                      int pitch,
                      RgbaColor color) {
    if (pixels == nullptr || width <= 0 || height <= 0) {
        return;
    }
    const int x0 = std::max(0, x);
    const int y0 = std::max(0, y);
    const int x1 = std::min(static_cast<int>(surface.width), x + width);
    const int y1 = std::min(static_cast<int>(surface.height), y + height);
    if (x0 >= x1 || y0 >= y1) {
        return;
    }
    const int src_x = x0 - x;
    const int src_y = y0 - y;
    const int span = x1 - x0;
    const int abs_pitch = std::abs(pitch);
    for (int row = 0; row < y1 - y0; ++row) {
        const std::uint8_t* src = pixels + static_cast<std::size_t>(src_y + row) * static_cast<std::size_t>(abs_pitch) + src_x;
        std::uint8_t* dst = surface.buffer + static_cast<std::size_t>(y0 + row) * surface.stride + static_cast<std::size_t>(x0) * 4;
        for (int col = 0; col < span; ++col) {
            const std::uint32_t a = div255_exact(static_cast<std::uint32_t>(src[col]) * color.a + 127u);
            if (a == 0) {
                dst += 4;
                continue;
            }
            if (a == 255) {
                dst[0] = color.r;
                dst[1] = color.g;
                dst[2] = color.b;
                dst[3] = 255;
            } else {
                const std::uint32_t inv = 255u - a;
                blend_channel(dst[0], color.r, a, inv);
                blend_channel(dst[1], color.g, a, inv);
                blend_channel(dst[2], color.b, a, inv);
                dst[3] = 255;
            }
            dst += 4;
        }
    }
}

void draw_text_fallback(const RenderSurface& surface,
                        int x,
                        int y,
                        int scale,
                        std::string_view text,
                        RgbaColor color) {
    int pen_x = x;
    const int px_scale = std::max(2, scale);
    for (char ch : text) {
        const std::uint8_t* cols = fallback_glyph_5x7(ch);
        for (int col = 0; col < 5; ++col) {
            for (int row = 0; row < 7; ++row) {
                if ((cols[col] & (1u << row)) != 0) {
                    fill_rect(surface,
                              pen_x + col * px_scale,
                              y + row * px_scale,
                              px_scale,
                              px_scale,
                              color);
                }
            }
        }
        pen_x += 6 * px_scale;
    }
}

} // namespace kailocale::surface_draw
