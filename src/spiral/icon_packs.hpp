// SPDX-License-Identifier: GPL-3.0-or-later
//
// The wheel's glyphs, asked of the core mod "icon-glyphs" (its service: icon_glyphs/icon_glyphs_service.h), which
// reads the packs of every mod and of the player and says which one counts. The wheel's own drawings
// (assets/glyphs/rac1/) are given to it as this mod's fallback: for the wheel alone, under every other mod's and the
// player's. What the wheel takes from a pack beside the drawing (ICONS.md): its category, the wheel's colours in
// "readers" -> "spiral-weapon-wheel", the hints "colour" and "wrap", and what lies behind it. Game-agnostic.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "../icon_glyphs/icon_glyphs_service.h"
#include "look.hpp"
#include "wheel.hpp"

namespace spiral {

// This mod's id, as the packs' "readers" and the service know it.
constexpr char kReader[] = "spiral-weapon-wheel";
// A drawing's view box is drawn this many pixels square (the largest a slot shows it is about 170 on a 1080 line
// screen at the largest size: the overlay's smooth sampling scales it down from here).
constexpr int kGlyphRaster = 256;

// A drawing's pixels: white, its shape in the alpha. The service's own, until its generation changes.
struct GlyphPixels {
    int width = 0, height = 0;
    const std::uint8_t* rgba = nullptr;
    bool has_colour = false;  // behind a glyph: the colour its pack gives it
    look::Rgb colour{};
};

struct PackIcon {
    std::string file;  // the glyph's path
    std::string pack;  // its pack's name
    bool base = false;  // it only fills a gap: the game's own icon goes before it
    bool has_category = false;
    look::Category category = look::Category::Weapon;
    Item::Colours colours;
    std::string wrap;  // where its name may break ("Hydro-|displacer"), "" none
    GlyphPixels glyph;
    std::vector<GlyphPixels> behind;  // the lowest first
};

// A colour as "#RRGGBB".
bool parse_colour(const std::string& text, look::Rgb& out);
// A category's name (look.hpp's kCategoryColours names).
bool parse_category(const std::string& text, look::Category& out);

class IconPacks {
public:
    // The service; nullptr: none (no item has a glyph).
    void connect(const icon_glyphs_service* service) { m_service = service; }
    // A number that changes when the packs were read again: every picture and answer before is gone then.
    std::uint32_t generation() const { return m_service != nullptr ? m_service->generation() : 0; }
    // The glyph for `item` at `level` (1 the first) under the name the game shows for it ("" not known), with its
    // picture. False when there is none that can be drawn. `problems`: colours that are none.
    bool find(int item, int level, const std::string& name, PackIcon& out, std::vector<std::string>* problems = nullptr) const;
    // Whose it is and whose it stands over, for the log; "" none.
    std::string who(int item, int level, const std::string& name) const;

private:
    const icon_glyphs_service* m_service = nullptr;
};

}  // namespace spiral
