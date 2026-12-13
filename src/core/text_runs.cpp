#include "kailocale/text_runs.hpp"

#include <array>

namespace kailocale {

namespace {

constexpr std::uint32_t kReplacementChar = 0xFFFDu;

using PriorityOrder = std::array<FontSlot, 8>;

static constexpr std::array<PriorityOrder, 6> kPriorityOrders{{
    PriorityOrder{FontSlot::Standard, FontSlot::FallbackSans, FontSlot::FallbackThai, FontSlot::ChineseSimplified, FontSlot::ExtChineseSimplified, FontSlot::ChineseTraditional, FontSlot::Korean, FontSlot::NintendoExt},
    PriorityOrder{FontSlot::Standard, FontSlot::ChineseSimplified, FontSlot::ExtChineseSimplified, FontSlot::ChineseTraditional, FontSlot::Korean, FontSlot::FallbackThai, FontSlot::FallbackSans, FontSlot::NintendoExt},
    PriorityOrder{FontSlot::ChineseSimplified, FontSlot::ExtChineseSimplified, FontSlot::Standard, FontSlot::ChineseTraditional, FontSlot::Korean, FontSlot::FallbackThai, FontSlot::FallbackSans, FontSlot::NintendoExt},
    PriorityOrder{FontSlot::ChineseTraditional, FontSlot::Standard, FontSlot::ChineseSimplified, FontSlot::ExtChineseSimplified, FontSlot::Korean, FontSlot::FallbackThai, FontSlot::FallbackSans, FontSlot::NintendoExt},
    PriorityOrder{FontSlot::Korean, FontSlot::Standard, FontSlot::ChineseSimplified, FontSlot::ExtChineseSimplified, FontSlot::ChineseTraditional, FontSlot::FallbackThai, FontSlot::FallbackSans, FontSlot::NintendoExt},
    PriorityOrder{FontSlot::Standard, FontSlot::FallbackThai, FontSlot::FallbackSans, FontSlot::ChineseSimplified, FontSlot::ExtChineseSimplified, FontSlot::ChineseTraditional, FontSlot::Korean, FontSlot::NintendoExt},
}};

bool is_continuation(unsigned char b) {
    return (b & 0xC0u) == 0x80u;
}

bool is_combining_mark(std::uint32_t cp) {
    return (cp >= 0x0300u && cp <= 0x036Fu) ||
           (cp >= 0x0E31u && cp <= 0x0E3Au) ||
           (cp >= 0x0E47u && cp <= 0x0E4Eu);
}

std::uint32_t decode_next_utf8(std::string_view utf8, std::size_t& pos) {
    const auto b0 = static_cast<unsigned char>(utf8[pos]);
    if (b0 < 0x80u) {
        ++pos;
        return b0;
    }
    if ((b0 & 0xE0u) == 0xC0u) {
        if (pos + 1 < utf8.size()) {
            const auto b1 = static_cast<unsigned char>(utf8[pos + 1]);
            const std::uint32_t cp = ((b0 & 0x1Fu) << 6u) | (b1 & 0x3Fu);
            if (is_continuation(b1) && cp >= 0x80u) {
                pos += 2;
                return cp;
            }
        }
        ++pos;
        return kReplacementChar;
    }
    if ((b0 & 0xF0u) == 0xE0u) {
        if (pos + 2 < utf8.size()) {
            const auto b1 = static_cast<unsigned char>(utf8[pos + 1]);
            const auto b2 = static_cast<unsigned char>(utf8[pos + 2]);
            const std::uint32_t cp =
                ((b0 & 0x0Fu) << 12u) | ((b1 & 0x3Fu) << 6u) | (b2 & 0x3Fu);
            if (is_continuation(b1) && is_continuation(b2) &&
                cp >= 0x800u && !(cp >= 0xD800u && cp <= 0xDFFFu)) {
                pos += 3;
                return cp;
            }
        }
        ++pos;
        return kReplacementChar;
    }
    if ((b0 & 0xF8u) == 0xF0u) {
        if (pos + 3 < utf8.size()) {
            const auto b1 = static_cast<unsigned char>(utf8[pos + 1]);
            const auto b2 = static_cast<unsigned char>(utf8[pos + 2]);
            const auto b3 = static_cast<unsigned char>(utf8[pos + 3]);
            const std::uint32_t cp = ((b0 & 0x07u) << 18u) |
                                     ((b1 & 0x3Fu) << 12u) |
                                     ((b2 & 0x3Fu) << 6u) |
                                     (b3 & 0x3Fu);
            if (is_continuation(b1) && is_continuation(b2) && is_continuation(b3) &&
                cp >= 0x10000u && cp <= 0x10FFFFu) {
                pos += 4;
                return cp;
            }
        }
        ++pos;
        return kReplacementChar;
    }
    ++pos;
    return kReplacementChar;
}

FontSlot pick_slot(std::uint32_t cp,
                   const std::array<FontSlot, 8>& order,
                   const TextRun* active_run,
                   GlyphCheckFn has_glyph,
                   void* ctx) {
    if (active_run != nullptr && is_combining_mark(cp) && has_glyph(ctx, active_run->slot, cp)) {
        return active_run->slot;
    }
    for (const FontSlot slot : order) {
        if (has_glyph(ctx, slot, cp)) {
            return slot;
        }
    }
    return order.front();
}

} // namespace

std::vector<std::uint32_t> decode_utf8(std::string_view utf8) {
    std::vector<std::uint32_t> out;
    out.reserve(utf8.size());

    std::size_t pos = 0;
    while (pos < utf8.size()) {
        out.push_back(decode_next_utf8(utf8, pos));
    }

    return out;
}

ScriptPreference script_preference_for_tag(std::string_view tag) {
    if (tag == "zh-Hans" || tag == "zh-CN") {
        return ScriptPreference::SimplifiedChinese;
    }
    if (tag == "zh-Hant" || tag == "zh-TW") {
        return ScriptPreference::TraditionalChinese;
    }
    if (tag == "ja") {
        return ScriptPreference::Japanese;
    }
    if (tag == "ko") {
        return ScriptPreference::Korean;
    }
    if (tag == "th") {
        return ScriptPreference::Thai;
    }
    return ScriptPreference::Default;
}

std::vector<TextRun> segment_text_runs(std::string_view utf8,
                                       ScriptPreference pref,
                                       GlyphCheckFn has_glyph,
                                       void* ctx) {
    std::vector<TextRun> runs;
    runs.reserve(2);
    if (utf8.empty() || has_glyph == nullptr) {
        return runs;
    }

    const auto pref_index = static_cast<std::size_t>(pref);
    const auto& order = kPriorityOrders[pref_index < kPriorityOrders.size() ? pref_index : 0];
    std::array<std::int8_t, 128> ascii_cache{};
    ascii_cache.fill(-1);
    std::size_t pos = 0;

    while (pos < utf8.size()) {
        const std::uint32_t cp = decode_next_utf8(utf8, pos);
        FontSlot slot;
        if (cp < 128u) {
            const auto cache_index = static_cast<std::size_t>(cp);
            if (ascii_cache[cache_index] >= 0) {
                slot = static_cast<FontSlot>(ascii_cache[cache_index]);
            } else {
                slot = pick_slot(cp, order, runs.empty() ? nullptr : &runs.back(), has_glyph, ctx);
                ascii_cache[cache_index] = static_cast<std::int8_t>(slot);
            }
        } else {
            slot = pick_slot(cp, order, runs.empty() ? nullptr : &runs.back(), has_glyph, ctx);
        }

        if (runs.empty()) {
            runs.push_back(TextRun{slot, {}});
            runs.back().codepoints.reserve(utf8.size());
            runs.back().codepoints.push_back(cp);
        } else if (runs.back().slot != slot) {
            runs.push_back(TextRun{slot, {cp}});
        } else {
            runs.back().codepoints.push_back(cp);
        }
    }

    return runs;
}

} // namespace kailocale
