// SPDX-License-Identifier: GPL-3.0-or-later
//
// The tests' stand-in for the core mod's service (icon_glyphs_service.h): glyphs of the test's own, each a white
// square. The real one is tested in its own repository, and with this wheel in the game.
#pragma once

#include <algorithm>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "icon_glyphs/icon_glyphs_service.h"

namespace glyph_stub {

struct Glyph {
    int item = 0;
    int level = 1;  // from it on
    std::string pack, from, file, category, only_if_name;
    int size = 0;
    bool base = false;
    std::map<std::string, std::string> hints;  // "reader/key", or "/key" for everyone's
    std::vector<std::string> behind;            // the layers' colours
};

inline std::vector<Glyph>& glyphs() {
    static std::vector<Glyph> all;  // the last that fits counts
    return all;
}
inline std::string& last_caller() {
    static std::string caller;
    return caller;
}
inline std::vector<std::uint8_t>& white() {
    static std::vector<std::uint8_t> rgba(256 * 256 * 4, 255);
    return rgba;
}

inline const Glyph* fits(const icon_glyphs_ask* ask) {
    const Glyph* best = nullptr;
    last_caller() = ask->caller != nullptr ? ask->caller : "";
    for (const Glyph& g : glyphs()) {
        const bool named = g.only_if_name.empty() || ask->name == nullptr || g.only_if_name == ask->name;
        best = g.item == ask->item && std::max(ask->level, 1) >= g.level && named ? &g : best;
    }
    return best;
}
inline int find(const icon_glyphs_ask* ask, icon_glyph* out) {
    const Glyph* const g = fits(ask);
    if (g == nullptr) {
        return 0;
    }
    out->file = g->file.c_str();
    out->name = "";
    out->category = g->category.c_str();
    out->pack = g->pack.c_str();
    out->from = g->from.c_str();
    out->author = out->license = "";
    out->level = g->level;
    out->base = g->base;
    out->layers = static_cast<int>(g->behind.size());
    out->crop = g->behind.empty();
    out->entry = g;
    return 1;
}
inline int picture(const icon_glyphs_ask* ask, int, int layer, icon_glyph* glyph, icon_glyphs_pixels* out) {
    icon_glyph g = {};
    g.size = sizeof g;
    if (find(ask, &g) == 0 || layer >= g.layers) {
        return 0;
    }
    if (glyph != nullptr) {
        *glyph = g;
    }
    out->width = out->height = static_cast<const Glyph*>(g.entry)->size;
    out->rgba = white().data();
    return 1;
}
inline int behind(const icon_glyph* glyph, int index, icon_glyph_layer* out) {
    out->file = "";
    out->colour = static_cast<const Glyph*>(glyph->entry)->behind[static_cast<std::size_t>(index)].c_str();
    return 1;
}
inline const char* hint(const icon_glyph* glyph, const char* reader, const char* key) {
    const auto& hints = static_cast<const Glyph*>(glyph->entry)->hints;
    const auto it = hints.find(std::string(reader != nullptr ? reader : "") + "/" + key);
    return it == hints.end() ? nullptr : it->second.c_str();
}
inline int who(const icon_glyphs_ask* ask, char* out, uint32_t size) {
    const Glyph* const g = fits(ask);
    const std::string line = g != nullptr ? "\"" + g->pack + "\" (" + g->from + ")" : "";
    std::strncpy(out, line.c_str(), size - 1);
    return static_cast<int>(line.size());
}
inline const icon_glyphs_service* service() {
    static const icon_glyphs_service table = {
        sizeof table, [] { return 1u; }, find, picture, behind, hint, who, [](const char*, const char*) { return 0; },
    };
    return &table;
}

}  // namespace glyph_stub
