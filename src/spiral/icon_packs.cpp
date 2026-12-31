// SPDX-License-Identifier: GPL-3.0-or-later
//
// The wheel's glyphs (icon_packs.hpp).
#include "icon_packs.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace spiral {

namespace {

icon_glyphs_ask ask_for(int item, int level, const std::string& name) {
    icon_glyphs_ask ask = {};
    ask.size = sizeof ask;
    ask.item = item;
    ask.level = level;
    ask.name = name.empty() ? nullptr : name.c_str();
    ask.caller = kReader;
    return ask;
}

}  // namespace

bool parse_colour(const std::string& text, look::Rgb& out) {
    if (text.size() != 7 || text[0] != '#') {
        return false;
    }
    int v[3] = {};
    for (std::size_t i = 0; i < 6; ++i) {
        const auto c = static_cast<unsigned char>(text[i + 1]);
        if (!std::isxdigit(c)) {
            return false;
        }
        v[i / 2] = v[i / 2] * 16 + (std::isdigit(c) ? c - '0' : std::tolower(c) - 'a' + 10);
    }
    out = {static_cast<std::uint8_t>(v[0]), static_cast<std::uint8_t>(v[1]), static_cast<std::uint8_t>(v[2])};
    return true;
}

bool parse_category(const std::string& text, look::Category& out) {
    std::string lower = text;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    for (int i = 0; i < look::kCategories; ++i) {
        if (lower == look::kCategoryColours[i].name) {
            out = static_cast<look::Category>(i);
            return true;
        }
    }
    return false;
}

bool IconPacks::find(int item, int level, const std::string& name, PackIcon& out, std::vector<std::string>* problems) const {
    icon_glyph glyph = {};
    glyph.size = sizeof glyph;
    icon_glyphs_pixels pixels = {};
    pixels.size = sizeof pixels;
    const icon_glyphs_ask ask = ask_for(item, level, name);
    if (item < 0 || m_service == nullptr || m_service->picture(&ask, kGlyphRaster, -1, &glyph, &pixels) == 0) {
        return false;
    }
    out = PackIcon{};
    out.file = glyph.file;
    out.pack = glyph.pack;
    out.base = glyph.base != 0;
    out.glyph.width = pixels.width;
    out.glyph.height = pixels.height;
    out.glyph.rgba = pixels.rgba;
    // The wheel's "gold" of the first format is a hint of its own; a category it has not is none.
    const char* const own_category = m_service->hint(&glyph, kReader, "category");
    out.has_category = parse_category(own_category != nullptr ? own_category : glyph.category, out.category);
    if (const char* wrap = m_service->hint(&glyph, nullptr, "wrap")) {
        out.wrap = std::strchr(wrap, '|') != nullptr ? wrap : "";
    }
    const auto colour = [&](const char* what, const char* value, bool& has, look::Rgb& rgb) {
        if (value == nullptr || value[0] == '\0' || has) {
            return;
        }
        has = parse_colour(value, rgb);
        if (!has && problems != nullptr) {
            problems->push_back(std::string(glyph.pack) + " (" + glyph.from + "): " + what + " \"" + value + "\" is not #RRGGBB");
        }
    };
    colour("wash", m_service->hint(&glyph, kReader, "wash"), out.colours.has_wash, out.colours.wash);
    colour("glyph_color", m_service->hint(&glyph, kReader, "glyph_color"), out.colours.has_glyph, out.colours.glyph);
    colour("colour", m_service->hint(&glyph, nullptr, "colour"), out.colours.has_glyph, out.colours.glyph);
    colour("selected_glyph_color", m_service->hint(&glyph, kReader, "selected_glyph_color"), out.colours.has_selected, out.colours.selected);
    for (int i = 0; i < glyph.layers; ++i) {
        icon_glyph_layer layer = {};
        layer.size = sizeof layer;
        if (m_service->picture(&ask, kGlyphRaster, i, nullptr, &pixels) != 0 && m_service->behind(&glyph, i, &layer) != 0) {
            GlyphPixels p;
            p.width = pixels.width;
            p.height = pixels.height;
            p.rgba = pixels.rgba;
            colour("colour", layer.colour, p.has_colour, p.colour);
            out.behind.push_back(p);
        }
    }
    return true;
}

std::string IconPacks::who(int item, int level, const std::string& name) const {
    char line[1024] = {};
    const icon_glyphs_ask ask = ask_for(item, level, name);
    if (m_service != nullptr && item >= 0) {
        m_service->who(&ask, line, sizeof line);
    }
    return line;
}

}  // namespace spiral
