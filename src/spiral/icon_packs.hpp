// SPDX-License-Identifier: GPL-3.0-or-later
//
// Icon packs: the wheel's glyphs from files. Which pack's glyph counts for an item is the common
// format's to say (icon glyphs, github.com/Promises/icon-glyphs) and its own reader's to decide
// (icon_glyphs/): the packs of the mods that are on in the player's list's order, then the player's
// own. That reader takes the wheel's first format too (ICONS.md, below), so there is one row of packs
// and one rule. Under them all are the wheel's own drawings (assets/glyphs/rac1/), which only it reads
// (read_pack): an item no pack draws. Game-agnostic: the layer names the places.
//
// The wheel's first format, which its own drawings are kept in: a folder with an icons.json
//
//   {"format": 1, "name": "...", "author": "...", "license": "...",
//    "icons": [{"game": "rac1", "item": "0x0A", "glyph": "bomb-glove.svg", "category": "weapon"}]}
//
// each icon: its game, its item (a number, or hexadecimal as a string: "0x0A", "0a"; or, for a thing
// the game keeps as a flag of its own rather than an item, "special": its name, kept with the pack
// but never on the wheel), its glyph (a
// file in the pack's folder: SVG, one shape in fill="currentColor" on a 256 view box, or PNG, white
// on transparent), its category (look.hpp: weapon, gold, gadget, pack, head, feet, item; optional:
// the item's own otherwise), and optional colours over the category's: "wash", "glyph_color",
// "selected_glyph_color" ("#RRGGBB"), and "wrap": where the item's name may break onto two lines in
// the wheel's middle ("Hydro-|displacer": the text before each "|" ends a line), used only when the
// game's name is that text without the "|" (and without a hyphen written before it). Or, without an
// icons.json, plain files: <game>/<item>.svg or
// .png (<item> in hexadecimal), each taking its item's category and colours.
//
// The packs are read at a level's load: one added, changed or removed counts from that level on. A glyph's picture is read (an SVG drawn at kGlyphRaster pixels) when first asked for, and kept
// while its file is unchanged.
#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "../icon_glyphs/icon_glyphs.h"
#include "glyph.hpp"
#include "look.hpp"
#include "wheel.hpp"

namespace spiral {

// The wheel's first format (read_pack; the common reader has its own).
constexpr int kPackFormat = 1;
// An SVG glyph is drawn this many pixels square (the largest a slot shows it is about 170 on a 1080
// line screen at the largest size: the overlay's smooth sampling scales it down from here).
constexpr int kGlyphRaster = 256;

struct PackIcon {
    std::string game;
    int item = 0;
    std::string file;  // the glyph's path
    bool has_category = false;
    look::Category category = look::Category::Weapon;
    Item::Colours colours;
    std::string pack;  // its pack's name (or folder)
    std::string special;  // "special": a thing that is not an item (never looked up by item)
    std::string wrap;     // "wrap": where its name may break ("Hydro-|displacer"), "" none
    bool whole = false;   // the drawing keeps its whole view box ("crop": false of the common format)
};

struct IconPack {
    std::string folder, name, author, license;
    int format = 0;
    bool manifest = false;  // an icons.json (else plain files)
    std::vector<PackIcon> icons;
};

// An item as icons.json or a file name writes it: a number, or hexadecimal ("0x0A", "0a", "A").
bool parse_item(const std::string& text, int& item);
// A colour as "#RRGGBB".
bool parse_colour(const std::string& text, look::Rgb& out);
// A category's name (look.hpp's kCategoryColours names).
bool parse_category(const std::string& text, look::Category& out);

// Reads the pack in `folder`. False when there is none there (`problems` empty) or its icons.json
// cannot be read; an icon that is not right is left out, and `problems` says why.
bool read_pack(const std::string& folder, IconPack& out, std::vector<std::string>& problems);

// A glyph's picture from its file: white, its shape in the alpha, cropped to the shape with a
// pixel of room. False (and `why`) when it cannot be read or has no shape.
bool load_glyph(const std::string& path, Picture& out, std::string& why);

// The common format's picture that keeps its whole view box: kGlyphRaster square.
bool load_whole_glyph(const std::string& path, Picture& out, std::string& why);

// Where the packs are (icon_glyphs.h's icon_glyphs_where), and the wheel's own drawings.
struct PackPlaces {
    std::string game;     // "rac1"
    std::string plugins;  // the plugins folder; "" none
    std::string data;     // the game's data folder; "": the one `plugins` is in
    std::string own;      // the wheel's own drawings for the game (the first format); "" none
};

class IconPacks {
public:
    // Reads the packs, at a level's load. Lines for the log: each pack read, and the problems.
    void refresh(const PackPlaces& places, std::vector<std::string>* log = nullptr);

    // The glyph that counts for `item` at `level` (1 the first) under the name the game shows for it
    // ("" not known), as the common reader says. False when no pack has one. `problems`: colours that
    // are none, a category the wheel has not.
    bool find(int item, int level, const std::string& name, PackIcon& out, std::vector<std::string>* problems = nullptr) const;
    // Whose it is and whose it stands over, for the log; "" none.
    std::string who(int item, int level, const std::string& name) const;
    // The wheel's own drawing for `item`; nullptr for none.
    const PackIcon* own(int item) const;
    // An icon's picture; nullptr (and `why`) for a file that cannot be drawn: as if there were none.
    const Picture* picture(const PackIcon& icon, std::string& why);

private:
    struct Cached {
        std::uintmax_t size = 0;
        long long time = 0;
        bool ok = false;
        std::string why;
        Picture picture;
    };
    struct Close {
        void operator()(icon_glyphs* packs) const { icon_glyphs_close(packs); }
    };
    std::unique_ptr<icon_glyphs, Close> m_packs;
    std::map<int, PackIcon> m_own;
    std::map<std::pair<std::string, bool>, Cached> m_pictures;  // by path, and whether whole
};

}  // namespace spiral
