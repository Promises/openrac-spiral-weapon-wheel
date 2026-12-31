// SPDX-License-Identifier: GPL-3.0-or-later
//
// The icons' sources: the WAD decompressor, a level's HUD set read from a synthetic data file, and what the wheel
// takes from the core mod's answers (icon_packs.hpp) by a stand-in for its service. Synthetic pictures only:
// nothing of the game's.
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "glyph_service_stub.hpp"
#include "icons_test_data.hpp"
#include "rac1/hud_set.hpp"
#include "rac1/wad.hpp"
#include "spiral/icon_packs.hpp"

namespace fs = std::filesystem;
namespace hud = gc_weapon_wheel::hud;

namespace {

int g_checks = 0, g_failures = 0;
#define CHECK(c)                                                                  \
    do {                                                                          \
        ++g_checks;                                                               \
        if (!(c)) {                                                               \
            ++g_failures;                                                         \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #c); \
        }                                                                         \
    } while (0)

void test_wad() {
    // Literal runs between dummy packets, and little matches (one overlapping its own output).
    const std::vector<std::uint8_t> plain = {'a', 'b', 'c', 'd', 'a', 'b', 'c', 'd', 'x', 'y', 'z', 'z', 'z', 'z'};
    std::vector<std::uint8_t> packets = {0x01, 'a', 'b', 'c', 'd'};  // a literal of 4
    packets.insert(packets.end(), {0x4C, 0x00});                     // 3 from 4 back: "abc"
    packets.insert(packets.end(), {0x11, 0x01, 0x00, 'd'});          // a dummy with 1 little literal
    packets.insert(packets.end(), {0x01, 'x', 'y', 'z', 'z'});       // a literal of 4
    packets.insert(packets.end(), {0x40, 0x00});                     // 3 from 1 back: "zzz"
    std::vector<std::uint8_t> out;
    std::vector<std::uint8_t> wad = test_data::wad(packets);
    CHECK(hud::is_wad(wad.data(), wad.size()));
    CHECK(hud::wad_decompress(wad.data(), wad.size(), out));
    std::vector<std::uint8_t> want = plain;
    want.push_back('z');
    CHECK(out == want);
    // A long literal (18 + n), and test_data::compress's packing of any bytes.
    std::vector<std::uint8_t> bytes(5000);
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        bytes[i] = static_cast<std::uint8_t>((i * 7) ^ (i >> 3));
    }
    wad = test_data::compress(bytes);
    CHECK(hud::wad_decompress(wad.data(), wad.size(), out) && out == bytes);
    // Damaged: a match before the start, two literals in a row, cut short, not a WAD.
    for (const std::vector<std::uint8_t>& bad : {std::vector<std::uint8_t>{0x40, 0x05}, std::vector<std::uint8_t>{0x01, 'a', 'b', 'c', 'd', 0x01, 'e', 'f', 'g', 'h'},
                                                std::vector<std::uint8_t>{0x05, 'a'}}) {
        const std::vector<std::uint8_t> w = test_data::wad(bad);
        CHECK(!hud::wad_decompress(w.data(), w.size(), out));
    }
    const std::uint8_t text[20] = "not a wad stream..";
    CHECK(!hud::is_wad(text, sizeof text) && !hud::wad_decompress(text, sizeof text, out));
}

void test_hud_set() {
    const test_data::LevelData level = test_data::level_data();
    std::vector<std::uint8_t> file = level.bytes;
    hud::Reader read = [&file](std::uint64_t offset, std::size_t size, std::vector<std::uint8_t>& out) {
        if (offset + size > file.size()) {
            return false;
        }
        out.assign(file.begin() + static_cast<std::ptrdiff_t>(offset), file.begin() + static_cast<std::ptrdiff_t>(offset + size));
        return true;
    };
    hud::HudSet set;
    std::string why;
    CHECK(set.load(read, why) && set.loaded());
    if (!set.loaded()) {
        std::fprintf(stderr, "the HUD set: %s\n", why.c_str());
    }
    // GetIconFrame: an icon's first frame + k; 0 for a missing icon or k past its frames.
    CHECK(set.has_icon(test_data::kIconRing) && !set.has_icon(0x1234));
    CHECK(set.icon_frame(test_data::kIconRing, 0) == 1 && set.icon_frame(test_data::kIconRing, 4) == 5);
    CHECK(set.icon_frame(test_data::kIconRing, 5) == 0 && set.icon_frame(0x1234, 0) == 0);
    CHECK(set.icon_frame(test_data::kIconThick, 0) == 6);
    // A frame's picture: the texture from bank 0 (WAD), the palette from bank 1 (stored), in index
    // order (CSM1 undone).
    hud::Indexed pic;
    CHECK(set.frame_picture(1, pic) && pic.width == 32 && pic.height == 32 && pic.indices.size() == 1024u);
    CHECK(pic.indices == level.ring_indices);
    CHECK(std::memcmp(pic.palette.data(), level.palette.data(), 1024) == 0);
    CHECK(set.frame_picture(6, pic) && pic.indices == level.thick_indices);
    CHECK(!set.frame_picture(0, pic));   // frame 0: no texture
    CHECK(!set.frame_picture(99, pic));  // past the frames
    // A data file without its banks: the header reads, the pictures do not.
    file = test_data::level_data(true).bytes;
    CHECK(set.load(read, why) && !set.frame_picture(1, pic));
    // Not a level's data: refused, with a reason.
    file.assign(16, 0);
    CHECK(!set.load(read, why) && !why.empty() && !set.loaded());
    // The path under a game's data folder.
    CHECK(hud::level_data_path("/data", "rac1", 3) == "/data/iso_data/rac1/lumps/levels/03/data.bin");
}

void test_names() {
    spiral::look::Rgb c{};
    CHECK(spiral::parse_colour("#C49257", c) && c.r == 0xC4 && c.g == 0x92 && c.b == 0x57);
    CHECK(!spiral::parse_colour("C49257", c) && !spiral::parse_colour("#C4925", c) && !spiral::parse_colour("#GG0000", c));
    spiral::look::Category k{};
    for (int i = 0; i < spiral::look::kCategories; ++i) {
        CHECK(spiral::parse_category(spiral::look::kCategoryColours[i].name, k) && static_cast<int>(k) == i);
    }
    CHECK(spiral::parse_category("Gold", k) && k == spiral::look::Category::Gold && !spiral::parse_category("shoes", k));
}

void test_answers() {
    using C = spiral::look::Category;
    glyph_stub::glyphs() = {
        {9, 1, "P", "mod:p", "a.svg", "weapon", "", 60, true, {{"/wrap", "A-|B"}, {"/colour", "#010203"}}, {}},
        {9, 2, "P", "mod:p", "g.svg", "weapon", "", 70, false, {{"spiral-weapon-wheel/category", "gold"}, {"/colour", "#010203"},
            {"spiral-weapon-wheel/glyph_color", "#040506"}, {"spiral-weapon-wheel/wash", "red"}, {"/wrap", "none"}}, {"#0A0B0C", ""}},
        {10, 1, "P", "mod:p", "h.svg", "hands", "", 50, false, {}, {}}};
    spiral::IconPacks packs;
    spiral::PackIcon icon;
    CHECK(!packs.find(9, 1, "", icon) && packs.who(9, 1, "").empty() && packs.generation() == 0);  // no service
    packs.connect(glyph_stub::service());
    CHECK(packs.find(9, 1, "", icon) && glyph_stub::last_caller() == "spiral-weapon-wheel" && packs.generation() == 1);
    CHECK(icon.base && icon.glyph.width == 60 && icon.glyph.rgba != nullptr && icon.wrap == "A-|B" && icon.category == C::Weapon);
    CHECK(icon.colours.has_glyph && icon.colours.glyph.b == 3 && !icon.colours.has_wash && icon.behind.empty());
    std::vector<std::string> problems;
    CHECK(packs.find(9, 2, "", icon, &problems) && !icon.base && icon.category == C::Gold && icon.colours.glyph.b == 6 && icon.wrap.empty());
    CHECK(problems.size() == 1u && problems[0].find("wash \"red\"") != std::string::npos);
    CHECK(icon.behind.size() == 2u && icon.behind[0].has_colour && icon.behind[0].colour.b == 0x0C && !icon.behind[1].has_colour);
    CHECK(packs.find(10, 1, "", icon) && !icon.has_category && !packs.find(11, 1, "", icon) && !packs.find(-1, 1, "", icon));
}

}  // namespace

int main() {
    test_wad();
    test_hud_set();
    test_names();
    test_answers();
    std::printf("%d checks, %d failed\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
