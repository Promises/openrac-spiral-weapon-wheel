// SPDX-License-Identifier: GPL-3.0-or-later
//
// Icon packs (icon_packs.hpp).
#include "icon_packs.hpp"
#include "../icon_glyphs/icon_glyphs_picture.h"
#include "json.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>
#include <tuple>

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
#endif
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "../third_party/stb_image.h"
#define NANOSVG_IMPLEMENTATION
#include "../third_party/nanosvg.h"
#define NANOSVGRAST_IMPLEMENTATION
#include "../third_party/nanosvgrast.h"
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

namespace fs = std::filesystem;

namespace spiral {

namespace {

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// A path from its UTF-8 text (the common reader's paths).
fs::path utf8_path(const std::string& text) {
#if defined(__cpp_char8_t)
    return fs::path(std::u8string(text.begin(), text.end()));
#else
    return fs::u8path(text);
#endif
}

bool read_file(const std::string& path, std::vector<unsigned char>& out) {
    std::ifstream file(utf8_path(path), std::ios::binary);
    if (!file) {
        return false;
    }
    out.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return true;
}

long long write_time(const fs::path& p) {
    std::error_code e;
    const auto t = fs::last_write_time(p, e);
    return e ? 0 : static_cast<long long>(t.time_since_epoch().count());
}

// A path inside the pack's folder: relative, no "..".
bool inside(const std::string& relative) {
    const fs::path p(relative);
    if (relative.empty() || p.is_absolute() || p.has_root_name() || p.has_root_directory()) {
        return false;
    }
    for (const fs::path& part : p) {
        if (part == "..") {
            return false;
        }
    }
    return true;
}

bool glyph_file(const std::string& name) {
    const std::string l = lower(name);
    return l.size() > 4 && (l.compare(l.size() - 4, 4, ".svg") == 0 || l.compare(l.size() - 4, 4, ".png") == 0);
}

// The picture cropped to where its alpha is, a pixel of room around; white.
bool crop(const unsigned char* rgba, int w, int h, Picture& out) {
    int x0 = w, y0 = h, x1 = -1, y1 = -1;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            if (rgba[(static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)) * 4 + 3] > 0) {
                x0 = std::min(x0, x);
                y0 = std::min(y0, y);
                x1 = std::max(x1, x);
                y1 = std::max(y1, y);
            }
        }
    }
    if (x1 < x0) {
        return false;
    }
    x0 = std::max(0, x0 - 1);
    y0 = std::max(0, y0 - 1);
    x1 = std::min(w - 1, x1 + 1);
    y1 = std::min(h - 1, y1 + 1);
    out.width = x1 - x0 + 1;
    out.height = y1 - y0 + 1;
    out.rgba.assign(static_cast<std::size_t>(out.width) * static_cast<std::size_t>(out.height) * 4, 255);
    for (int y = 0; y < out.height; ++y) {
        for (int x = 0; x < out.width; ++x) {
            out.rgba[(static_cast<std::size_t>(y) * static_cast<std::size_t>(out.width) + static_cast<std::size_t>(x)) * 4 + 3] =
                rgba[(static_cast<std::size_t>(y + y0) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x + x0)) * 4 + 3];
        }
    }
    return true;
}

}  // namespace

bool parse_item(const std::string& text, int& item) {
    std::string t = lower(text);
    if (t.rfind("0x", 0) == 0) {
        t = t.substr(2);
    }
    if (t.empty() || t.size() > 7) {
        return false;  // up to 0xFFFFFFF: any item a game or a port could number
    }
    int v = 0;
    for (const char c : t) {
        if (!std::isxdigit(static_cast<unsigned char>(c))) {
            return false;
        }
        v = v * 16 + (std::isdigit(static_cast<unsigned char>(c)) ? c - '0' : c - 'a' + 10);
    }
    item = v;
    return true;
}

bool parse_colour(const std::string& text, look::Rgb& out) {
    if (text.size() != 7 || text[0] != '#') {
        return false;
    }
    int v[3];
    for (int k = 0; k < 3; ++k) {
        int item = 0;
        if (!parse_item(text.substr(1 + 2 * static_cast<std::size_t>(k), 2), item)) {
            return false;
        }
        v[k] = item;
    }
    out = {static_cast<std::uint8_t>(v[0]), static_cast<std::uint8_t>(v[1]), static_cast<std::uint8_t>(v[2])};
    return true;
}

bool parse_category(const std::string& text, look::Category& out) {
    for (int i = 0; i < look::kCategories; ++i) {
        if (lower(text) == look::kCategoryColours[i].name) {
            out = static_cast<look::Category>(i);
            return true;
        }
    }
    return false;
}

bool read_pack(const std::string& folder, IconPack& out, std::vector<std::string>& problems) {
    out = IconPack{};
    out.folder = folder;
    std::error_code e;
    if (folder.empty() || !fs::is_directory(folder, e)) {
        return false;
    }
    const fs::path manifest = fs::path(folder) / "icons.json";
    if (fs::is_regular_file(manifest, e)) {
        out.manifest = true;
        std::vector<unsigned char> bytes;
        json::Value root;
        std::string why;
        if (!read_file(manifest.string(), bytes) || !json::parse(std::string(bytes.begin(), bytes.end()), root, why) ||
            root.kind != json::Value::Kind::Object) {
            problems.push_back(manifest.string() + ": not read (" + (why.empty() ? std::string("not an object") : why) + ")");
            return false;
        }
        auto text = [&root](const char* key) {
            const json::Value* v = root.find(key);
            return v != nullptr && v->is_string() ? v->string : std::string();
        };
        out.name = text("name");
        out.author = text("author");
        out.license = text("license");
        const json::Value* format = root.find("format");
        out.format = format != nullptr && format->is_number() ? static_cast<int>(format->number) : 0;
        if (out.format < 1 || out.format > kPackFormat) {
            problems.push_back(manifest.string() + ": format " + std::to_string(out.format) + " is not one this wheel reads (" +
                               std::to_string(kPackFormat) + ")");
            return false;
        }
        const json::Value* icons = root.find("icons");
        if (icons == nullptr || icons->kind != json::Value::Kind::Array) {
            problems.push_back(manifest.string() + ": no \"icons\" list");
            return false;
        }
        int n = 0;
        for (const json::Value& entry : icons->array) {
            ++n;
            const std::string where = manifest.string() + " icon " + std::to_string(n);
            auto field = [&entry](const char* key) {
                const json::Value* v = entry.find(key);
                return v != nullptr && v->is_string() ? v->string : std::string();
            };
            PackIcon icon;
            icon.pack = out.name.empty() ? folder : out.name;
            icon.game = field("game");
            const json::Value* item = entry.find("item");
            icon.special = field("special");
            const bool item_ok = item != nullptr
                                     ? (item->is_number() ? (icon.item = static_cast<int>(item->number), item->number >= 0 && item->number < 268435456.0)
                                                          : item->is_string() && parse_item(item->string, icon.item))
                                     : !icon.special.empty();
            const std::string glyph = field("glyph");
            if (icon.game.empty() || !item_ok || !inside(glyph) || !glyph_file(glyph)) {
                problems.push_back(where + ": left out (it needs \"game\", \"item\" (or \"special\") and a \"glyph\" .svg or .png in the pack)");
                continue;
            }
            icon.file = (fs::path(folder) / glyph).string();
            icon.wrap = field("wrap");
            if (!icon.wrap.empty() && icon.wrap.find('|') == std::string::npos) {
                problems.push_back(where + ": wrap \"" + icon.wrap + "\" has no \"|\" (left out)");
                icon.wrap.clear();
            }
            const std::string category = field("category");
            if (!category.empty()) {
                icon.has_category = parse_category(category, icon.category);
                if (!icon.has_category) {
                    problems.push_back(where + ": category \"" + category + "\" is not one (its item's is used)");
                }
            }
            for (const auto& [key, has, colour] :
                 {std::tuple<const char*, bool*, look::Rgb*>{"wash", &icon.colours.has_wash, &icon.colours.wash},
                  {"glyph_color", &icon.colours.has_glyph, &icon.colours.glyph},
                  {"selected_glyph_color", &icon.colours.has_selected, &icon.colours.selected}}) {
                const std::string value = field(key);
                if (!value.empty()) {
                    *has = parse_colour(value, *colour);
                    if (!*has) {
                        problems.push_back(where + ": " + key + " \"" + value + "\" is not #RRGGBB (left as the category's)");
                    }
                }
            }
            out.icons.push_back(icon);
        }
        return true;
    }
    // Plain files: <game>/<item>.svg|png.
    std::vector<fs::path> games;
    for (const auto& entry : fs::directory_iterator(folder, e)) {
        if (entry.is_directory(e)) {
            games.push_back(entry.path());
        }
    }
    std::sort(games.begin(), games.end());
    for (const fs::path& game : games) {
        std::vector<fs::path> files;
        for (const auto& entry : fs::directory_iterator(game, e)) {
            if (entry.is_regular_file(e) && glyph_file(entry.path().filename().string())) {
                files.push_back(entry.path());
            }
        }
        std::sort(files.begin(), files.end());
        for (const fs::path& file : files) {
            PackIcon icon;
            if (!parse_item(file.stem().string(), icon.item)) {
                problems.push_back(file.string() + ": left out (its name is not an item in hexadecimal)");
                continue;
            }
            icon.game = game.filename().string();
            icon.file = file.string();
            icon.pack = folder;
            out.icons.push_back(icon);
        }
    }
    return !out.icons.empty() || !problems.empty();
}

bool load_glyph(const std::string& path, Picture& out, std::string& why) {
    std::vector<unsigned char> bytes;
    if (!read_file(path, bytes) || bytes.empty()) {
        why = "cannot be read";
        return false;
    }
    if (lower(path).compare(path.size() - 4, 4, ".png") == 0) {
        int w = 0, h = 0, channels = 0;
        unsigned char* rgba = stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &w, &h, &channels, 4);
        if (rgba == nullptr) {
            why = "not a PNG";
            return false;
        }
        const bool ok = w <= 4096 && h <= 4096 && crop(rgba, w, h, out);
        stbi_image_free(rgba);
        why = ok ? "" : "no shape (all transparent) or too large";
        return ok;
    }
    bytes.push_back(0);
    NSVGimage* image = nsvgParse(reinterpret_cast<char*>(bytes.data()), "px", 96.0f);
    if (image == nullptr || image->shapes == nullptr || image->width <= 0.0f || image->height <= 0.0f) {
        if (image != nullptr) {
            nsvgDelete(image);
        }
        why = "not an SVG with a shape";
        return false;
    }
    // The view box drawn into kGlyphRaster square, kept in shape.
    const float scale = static_cast<float>(kGlyphRaster) / std::max(image->width, image->height);
    std::vector<unsigned char> rgba(static_cast<std::size_t>(kGlyphRaster) * kGlyphRaster * 4, 0);
    NSVGrasterizer* raster = nsvgCreateRasterizer();
    nsvgRasterize(raster, image, 0.0f, 0.0f, scale, rgba.data(), kGlyphRaster, kGlyphRaster, kGlyphRaster * 4);
    nsvgDeleteRasterizer(raster);
    nsvgDelete(image);
    if (!crop(rgba.data(), kGlyphRaster, kGlyphRaster, out)) {
        why = "no shape (nothing drawn)";
        return false;
    }
    return true;
}

bool load_whole_glyph(const std::string& path, Picture& out, std::string& why) {
    out.width = out.height = kGlyphRaster;
    out.rgba.assign(static_cast<std::size_t>(kGlyphRaster) * kGlyphRaster * 4, 0);
    if (icon_glyphs_picture_crop(path.c_str(), kGlyphRaster, 0, out.rgba.data()) == 0) {
        why = "cannot be read, or nothing is drawn in its view box";
        return false;
    }
    return true;
}

void IconPacks::refresh(const PackPlaces& places, std::vector<std::string>* log) {
    std::vector<std::string> lines;
    icon_glyphs_where where = {};
    where.size = sizeof where;
    where.game = places.game.c_str();
    where.plugins = places.plugins.c_str();
    where.data = places.data.empty() ? nullptr : places.data.c_str();
    m_packs.reset(icon_glyphs_open(
        &where, [](void* user, const char* line) { static_cast<std::vector<std::string>*>(user)->push_back(line); }, &lines));
    // The wheel's own drawings, under every pack.
    m_own.clear();
    IconPack own;
    if (!places.own.empty() && read_pack(places.own, own, lines)) {
        int specials = 0;
        for (const PackIcon& icon : own.icons) {
            if (icon.game == places.game && icon.special.empty()) {
                m_own[icon.item] = icon;
            }
            specials += !icon.special.empty();
        }
        lines.push_back("the wheel's own glyphs, for items no pack has: \"" + own.name + "\" by " + own.author + ", licence: " + own.license +
                        ": " + std::to_string(own.icons.size()) + " (" + std::to_string(specials) + " of things that are not items)");
    }
    if (log != nullptr) {
        log->insert(log->end(), lines.begin(), lines.end());
    }
    // A picture already read is kept while its file is unchanged.
    for (auto it = m_pictures.begin(); it != m_pictures.end();) {
        std::error_code e;
        const fs::path file = utf8_path(it->first.first);
        const bool same = it->second.size == fs::file_size(file, e) && it->second.time == write_time(file);
        it = same ? std::next(it) : m_pictures.erase(it);
    }
}

namespace {

icon_glyphs_ask ask_for(int item, int level, const std::string& name) {
    icon_glyphs_ask ask = {};
    ask.size = sizeof ask;
    ask.item = item;
    ask.level = level;
    ask.name = name.empty() ? nullptr : name.c_str();
    return ask;
}

}  // namespace

bool IconPacks::find(int item, int level, const std::string& name, PackIcon& out, std::vector<std::string>* problems) const {
    static const char kReader[] = "spiral-weapon-wheel";
    icon_glyph glyph = {};
    glyph.size = sizeof glyph;
    const icon_glyphs_ask ask = ask_for(item, level, name);
    if (item < 0 || !m_packs || icon_glyphs_find(m_packs.get(), &ask, &glyph) == 0) {
        return false;
    }
    out = PackIcon{};
    out.item = item;
    out.file = glyph.file;
    out.pack = glyph.pack;
    out.whole = glyph.crop == 0;
    const auto problem = [&](const std::string& what) {
        if (problems != nullptr) {
            problems->push_back(std::string(glyph.pack) + " (" + glyph.from + "): " + what);
        }
    };
    // The wheel's "gold" of the first format is a hint of its own; a category it has not is none.
    const char* const own_category = icon_glyphs_hint(&glyph, kReader, "category");
    const std::string category = own_category != nullptr ? own_category : glyph.category;
    out.has_category = parse_category(category, out.category);
    if (const char* wrap = icon_glyphs_hint(&glyph, nullptr, "wrap")) {
        out.wrap = std::strchr(wrap, '|') != nullptr ? wrap : "";
    }
    const auto colour = [&](const char* reader, const char* key, bool& has, look::Rgb& rgb) {
        const char* const value = icon_glyphs_hint(&glyph, reader, key);
        if (value == nullptr || has) {
            return;
        }
        has = parse_colour(value, rgb);
        if (!has) {
            problem(std::string(key) + " \"" + value + "\" is not #RRGGBB");
        }
    };
    colour(kReader, "wash", out.colours.has_wash, out.colours.wash);
    colour(kReader, "glyph_color", out.colours.has_glyph, out.colours.glyph);
    colour(nullptr, "colour", out.colours.has_glyph, out.colours.glyph);
    colour(kReader, "selected_glyph_color", out.colours.has_selected, out.colours.selected);
    return true;
}

std::string IconPacks::who(int item, int level, const std::string& name) const {
    char line[1024] = {};
    const icon_glyphs_ask ask = ask_for(item, level, name);
    if (m_packs && item >= 0) {
        icon_glyphs_who(m_packs.get(), &ask, line, sizeof line);
    }
    return line;
}

const PackIcon* IconPacks::own(int item) const {
    const auto it = m_own.find(item);
    return it == m_own.end() ? nullptr : &it->second;
}

const Picture* IconPacks::picture(const PackIcon& icon, std::string& why) {
    const std::pair<std::string, bool> key{icon.file, icon.whole};
    auto it = m_pictures.find(key);
    if (it == m_pictures.end()) {
        Cached c;
        std::error_code e;
        const fs::path file = utf8_path(icon.file);
        c.size = fs::file_size(file, e);
        c.time = write_time(file);
        c.ok = icon.whole ? load_whole_glyph(icon.file, c.picture, c.why) : load_glyph(icon.file, c.picture, c.why);
        it = m_pictures.emplace(key, std::move(c)).first;
    }
    why = it->second.why;
    return it->second.ok ? &it->second.picture : nullptr;
}

}  // namespace spiral
