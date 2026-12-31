// SPDX-License-Identifier: GPL-3.0-or-later
//
// Ratchet & Clank: Going Commando's layer (quick_select.hpp).
#include "rac2/quick_select.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>

#include "spiral/gc_look.hpp"

namespace gc_weapon_wheel::rac2 {

namespace {

// The discs (OpenRAC's rac2-ntsc, rac2-ntsc2 and rac2-pal builds): the functions by the port's
// names, the globals at the disc's addresses (the release names' renames of NTSC-U v1.01's).
constexpr Disc kNtsc = {
    {"func_0028E588", "func_0028E868", "func_0028EA58", "func_00336F20", "func_0027FAA8", nullptr, "func_00288FB8", "func_0027F178", "func_002E5E58", "func_00294630", "func_00294420",
     "func_0028B740"},
    {0x001A73B8u, 0x001A7AF8u, 0x00239BA0u, 0x00139568u, 0x00139688u, 0x00139868u, 0x00138180u, 0x00189E20u, 0x0018C750u,
     0x001A7390u, 0x001A79F0u, 0x001A63ACu, 0x001A7B90u, 0x001A8CFCu, 0x001A8C64u, 0x0018C0D4u, 0x001A9014u},
    0x1574u,
    0x37EB0u,
};
constexpr Disc kNtsc2 = {
    {"func_0028EDF0", "func_0028F0D0", "func_0028F2C0", "func_00337DC8", "func_002801B8", "func_00280380", "func_002899F8", "func_0027F7F8", "func_002E6C90", "func_00294EE0", "func_00294CD0",
     "func_0028C180"},
    {0x001A73B8u, 0x001A7B00u, 0x00239B20u, 0x00139568u, 0x00139688u, 0x00139868u, 0x00138180u, 0x00189E20u, 0x0018C750u,
     0x001A7390u, 0x001A79F8u, 0x001A63ACu, 0x001A7B98u, 0x001A8D04u, 0x001A8C64u, 0x0018C0D4u, 0x001A9014u},
    0x1594u,
    0x37ED0u,
};
constexpr Disc kPal = {
    {"func_0028EE08", "func_0028F0E8", "func_0028F2D8", "func_00338C78", "func_00280050", "func_00280218", "func_002898E8", "func_0027F660", "func_002E6C28", "func_00294F40", "func_00294D30",
     "func_0028C108"},
    {0x001A7438u, 0x001A7B80u, 0x00239BA0u, 0x001395E8u, 0x00139708u, 0x001398E8u, 0x00138200u, 0x00189EA0u, 0x0018C7D0u,
     0x001A7410u, 0x001A7A78u, 0x001A642Cu, 0x001A7C18u, 0x001A8DACu, 0x001A8D14u, 0x0018C154u, 0x001A90C4u},
    0x1594u,
    0x37ED0u,
};

// The game's tables: 56 items; a record 0xE0 bytes.
constexpr int kItems = 56;
constexpr std::uint32_t kRecordSize = 0xE0;
constexpr std::uint32_t kRecordWeapon = 0x00;     // int: a weapon (0: a gadget or another item)
constexpr std::uint32_t kRecordVersion = 0x04;    // u8: its version, 0 (V1) to 3 (V4)
constexpr std::uint32_t kRecordSlot = 0x0C;       // int: where it is worn: 0 the hand (DrawMenuItemGrid's slot)
constexpr std::uint32_t kRecordClass = 0x14;      // int: its moby class (the cache's); 0 none
constexpr std::uint32_t kRecordIcon = 0x3C;       // u16: its HUD icon (GetIconFrame's key)
constexpr std::uint32_t kRecordName = 0x48;       // s16: its name's text
constexpr std::uint32_t kRecordMaxXp = 0x6C;      // int: the XP of its next level; 0 none
constexpr std::uint32_t kRecordSellsAmmo = 0x88;  // u16: it has ammo
constexpr std::uint32_t kRecordAmmoMax = 0x8E;    // u16: its ammo's most

// g_pad_state: the stick, the held and pressed buttons.
constexpr std::uint32_t kPadStickX = 0x148, kPadStickY = 0x14C, kPadHeld = 0x1C0, kPadPressed = 0x1C4;
constexpr std::uint32_t kTriangle = 0x10;
constexpr std::uint32_t kDpadUp = 0x1000, kDpadRight = 0x2000, kDpadDown = 0x4000, kDpadLeft = 0x8000;
constexpr std::uint32_t kDpad = 0xF000;
constexpr float kStickDeadzone = 0.5f;

// The HUD record (weapon_wheel_update_select's Selector): its place, width, fades, selection.
constexpr std::uint32_t kRecordX = 0x50, kRecordWidth = 0x58, kRecordFade = 0x70, kRecordSelected = 0x74;

// g_hero_state: the item in hand, the one to change to; g_progress_statistics: the quick select's
// uses, its last frame, the levels it was used on.
constexpr std::uint32_t kHeroItem = 0x1248, kHeroPending = 0x22C8;
constexpr std::uint32_t kStatUses = 0xF0, kStatFrame = 0xF4, kStatLevels = 0xF8;

// The HUD's screen object (resident data + 0x376C8), which draws the game's own ring (its frames
// word: Disc::ring_frames; the word after it its down flag); and the disc's alpha, which the game's
// draw sets each frame (resident data + 0x3F9DC).
constexpr std::uint32_t kHudScreen = 0x376C8;
constexpr std::uint32_t kRingAlpha = 0x38000 + 0x79DC;
// The health band widget's "shown" word.
constexpr std::uint32_t kBandShown = 12;
// The PS2's main memory: 32 MB (a pointer the mod follows stays inside it).
constexpr std::uint32_t kMainMemory = 0x02000000u;

// The game's 2D: 512 across the 4:3 picture (384 a screen height), 416 lines down (PAL 448).
constexpr float kAcross = 512.0f, kAcrossPerHeight = 384.0f;
constexpr float kLinesNtsc = 416.0f, kLinesPal = 448.0f;
// The small font's line, in the game's lines (its y is the line's top).
constexpr float kSmallLine = 14.0f;
// The design's name and ammo against the small font's size (its capitals about 10 lines: the
// design's 21 and 19 pixel text about 8.5 and 7.5).
constexpr float kNameScale = 0.85f, kAmmoScale = 0.75f;
// The smallest the name is drawn on one line before it wraps onto two.
constexpr float kMinNameScale = 0.65f;
constexpr int kFullAlpha = 0x80;
// The game's quick select tint at its full level: 48 of 128.
constexpr float kTintAlpha = 48.0f / 128.0f;


std::uint32_t abgr(const spiral::look::Rgb& c, float alpha) {
    const auto a = static_cast<std::uint32_t>(std::lround(std::clamp(alpha, 0.0f, 1.0f) * kFullAlpha));
    return (a << 24) | (static_cast<std::uint32_t>(c.b) << 16) | (static_cast<std::uint32_t>(c.g) << 8) | c.r;
}

}  // namespace

const Disc* disc_for(std::string_view version) {
    if (version == "ntsc") {
        return &kNtsc;
    }
    if (version == "ntsc2") {
        return &kNtsc2;
    }
    if (version == "pal") {
        return &kPal;
    }
    return nullptr;
}

void QuickSelect::connect(openrac::Mod& mod, const Disc& disc) {
    m_mod = &mod;
    m_disc = &disc;
    m_get_icon_frame = mod.required_function<int (*)(int, int)>(disc.fn.get_icon_frame);
    m_draw_sprite = mod.required_function<void (*)(int, int, int, int, int, int)>(disc.fn.draw_sprite);
    m_draw_sprite_tinted = mod.required_function<void (*)(int, int, int, int, int, int)>(disc.fn.draw_sprite_tinted);
    m_item_colors = mod.required_function<void (*)(int, int, int, int)>(disc.fn.item_colors);
    m_text_small = mod.required_function<int (*)(int, int, unsigned long long, int, int)>(disc.fn.text_centered_small);
    m_text_scaled = disc.fn.text_centered_small_scaled != nullptr
                        ? mod.function<void (*)(int, int, unsigned long long, int, int, float)>(disc.fn.text_centered_small_scaled)
                        : nullptr;
    m_localized_string = mod.required_function<int (*)(int)>(disc.fn.localized_string);
    m_text_width = mod.required_function<int (*)(int, int)>(disc.fn.text_width_small);
    m_play_sound = mod.required_function<int (*)(int, int, int)>(disc.fn.play_global_sound);
    m_class_cached = mod.required_function<int (*)(int)>(disc.fn.class_cached);
    m_load_class = mod.required_function<void (*)(int)>(disc.fn.load_class);
}

void QuickSelect::log(const std::string& line) const {
    if (m_mod != nullptr) {
        m_mod->info("Spiral Weapon Wheel: " + line);
    }
}

bool QuickSelect::pal() const { return m_mod->memory().read<std::int32_t>(m_mod->relocate(m_disc->at.pal_video)) != 0; }

// The disc's globals where the code loaded now has them (the port relocates them: OPENRAC_DATA).
Disc::At QuickSelect::here() const {
    Disc::At at = m_disc->at;
    for (std::uint32_t* a : {&at.quick_select, &at.owned, &at.item_table, &at.slot_to_record, &at.ammo, &at.experience, &at.pad,
                             &at.hero, &at.statistics, &at.frame_counter, &at.map_index, &at.sequence_active, &at.pal_video,
                             &at.resident_base, &at.notice_owner, &at.screen_mode, &at.tint_level}) {
        *a = m_mod->relocate(*a);
    }
    return at;
}

std::uint32_t QuickSelect::record_of(int id) const {
    const openrac::Memory m = m_mod->memory();
    const std::uint8_t slot = m.read<std::uint8_t>(m_mod->relocate(m_disc->at.slot_to_record) + static_cast<std::uint32_t>(id));
    return m_mod->relocate(m_disc->at.item_table) + static_cast<std::uint32_t>(slot) * kRecordSize;
}

std::string QuickSelect::name_of(int id) const {
    const openrac::Memory m = m_mod->memory();
    const int text = m_localized_string(m.read<std::int16_t>(record_of(id) + kRecordName));
    if (text == 0) {
        return std::string();
    }
    const char* p = static_cast<const char*>(m.pointer(static_cast<std::uint32_t>(text)));
    return std::string(p, strnlen(p, 64));
}

// The pause menu's pages the quick select is filled from, in their order: the Weapons page's grid
// (US v2.00's table at 0x259F38) and the Gadgets page's (at 0x259CC0; 0 an empty cell). The Items
// page's (the Glider, the boots, the helmets, and the gadgets used only at their terminals: the
// Electrolyzer 0x26, the Infiltrator 0x33) are not on it. The same ids on every disc.
constexpr int kWeaponsPage[] = {0x1E, 0x2A, 0x16, 0x18, 0x17, 0x29, 0x1A, 0x2D, 0x1F, 0x1D, 0x25, 0x1B,
                                0x1C, 0x19, 0x20, 0x10, 0x12, 0x0C, 0x35, 0x0E, 0x11, 0x2B, 0x2C, 0x09};
// The numbers the disc has no item for: a mod's new weapon can only be one of them.
constexpr int kFreeItems[] = {0x01, 0x0B, 0x0F, 0x21, 0x22, 0x23, 0x28};
constexpr int kGadgetsPage[] = {0x0D, 0x24, 0x27, 0x2E, 0x37};  // Swingshot, Dynamo, Thermanator, Tractor Beam, Hypnomatic

// The items: the quick select's eight in their places (an empty one between two of them a hole,
// so the numbers keep theirs), then every other item owned of the pause menu's Weapons and Gadgets
// pages, in their order, that the hand holds (its record's slot 0: not the Clank Zapper), as the
// RaC1 layer takes the pause menu's own pages; then a mod's own, in the disc's free numbers. An item
// needs a picture: the game's icon, or a pack's glyph.
std::vector<spiral::Item> QuickSelect::collect_items() const {
    const openrac::Memory m = m_mod->memory();
    const Disc::At at = here();
    const std::int32_t in_hand = m.read<std::int32_t>(at.hero + kHeroItem);
    auto owned = [&](int id) { return id > 0 && id < kItems && m.read<std::uint8_t>(at.owned + static_cast<std::uint32_t>(id)) != 0; };
    auto make = [&](int id, int hot) {
        spiral::Item item;
        const std::uint32_t r = record_of(id);
        item.id = id;
        item.icon = m.read<std::uint16_t>(r + kRecordIcon);
        item.hot = hot;
        item.equipped = id == in_hand;
        const std::int32_t max_xp = m.read<std::int32_t>(r + kRecordMaxXp);
        if (max_xp > 0) {
            const std::int32_t xp = m.read<std::int32_t>(at.experience + static_cast<std::uint32_t>(id) * 4) >> 5;
            item.xp = std::clamp(static_cast<float>(xp) / static_cast<float>(max_xp), 0.0f, 1.0f);
        } else {
            item.xp = 1.0f;  // a weapon at its last level (a gadget: none, below)
        }
        item.category = m.read<std::int32_t>(r + kRecordWeapon) != 0 ? spiral::look::Category::Weapon : spiral::look::Category::Gadget;
        // (2.0.0) A weapon that takes ammo, with none left: its panel red (the game's Weapons menu's
        // rule: no ammo, an ammo capacity).
        item.out = m.read<std::uint16_t>(r + kRecordAmmoMax) != 0 && m.read<std::int32_t>(at.ammo + static_cast<std::uint32_t>(id) * 4) <= 0;
        // (2.0.0) A weapon's bar in the game's colours.
        if (item.category == spiral::look::Category::Weapon) {
            const Colours c = item_colours(id);
            item.bar_from = c.bar_from;
            item.bar_to = c.bar_to;
        }
        if (item.category == spiral::look::Category::Gadget) {
            item.xp = -1.0f;  // a gadget: the plain tab
        }
        return item;
    };
    auto pictured = [&](int id) {
        spiral::PackIcon icon;
        return m.read<std::uint16_t>(record_of(id) + kRecordIcon) != 0 || packed(id, icon);
    };
    std::vector<spiral::Item> items;
    bool taken[kItems] = {};
    for (int i = 0; i < 8; ++i) {
        const std::int32_t id = m.read<std::int32_t>(at.quick_select + static_cast<std::uint32_t>(i) * 4);
        if (owned(id) && pictured(id)) {
            items.push_back(make(id, i + 1));
            taken[id] = true;
        } else {
            items.push_back(spiral::Item{});  // a hole
        }
    }
    // (2.0.0) The quick select's empty slots after its last item are not kept: the other
    // items follow it at once (a hole between two of its items keeps the later one's place).
    while (!items.empty() && items.back().id == 0) {
        items.pop_back();
    }
    std::vector<int> pages(std::begin(kWeaponsPage), std::end(kWeaponsPage));
    pages.insert(pages.end(), std::begin(kGadgetsPage), std::end(kGadgetsPage));
    pages.insert(pages.end(), std::begin(kFreeItems), std::end(kFreeItems));
    for (const int id : pages) {
        if (taken[id] || !owned(id)) {
            continue;
        }
        const std::uint32_t r = record_of(id);
        if (m.read<std::int32_t>(r + kRecordSlot) != 0 || m.read<std::int16_t>(r + kRecordName) == 0 ||
            m.read<std::int32_t>(r + kRecordClass) == 0 || !pictured(id)) {
            continue;
        }
        items.push_back(make(id, 0));
    }
    // No hole at the end: the spiral ends on its last item.
    while (!items.empty() && items.back().id == 0) {
        items.pop_back();
    }
    return items;
}

int QuickSelect::version_of(int id) const {
    return std::min<int>(m_mod->memory().read<std::uint8_t>(record_of(id) + kRecordVersion), 3) + 1;
}

bool QuickSelect::packed(int id, spiral::PackIcon& icon) const {
    return m_packs.find(id, version_of(id), name_of(id), icon) &&
           (!icon.base || m_mod->memory().read<std::uint16_t>(record_of(id) + kRecordIcon) == 0);
}

void QuickSelect::tick() {
    if (m_packs.generation() != m_generation) {
        m_generation = m_packs.generation();
        m_ahead = 0;
        for (const auto& [key, picture] : m_pictures) {
            if (picture.image != 0) {
                m_mod->overlay_image_destroy(picture.image);
                for (const spiral::Item::Behind& b : picture.behind) {
                    m_mod->overlay_image_destroy(b.image);
                }
            }
        }
        m_pictures.clear();
    }
    // The pictures ahead of the opening, by the item and its version alone (its name takes a call of
    // the game's, which a level still loading may not answer): the wheel asks again as it opens.
    const openrac::Memory m = m_mod->memory();
    while (m_ahead < kItems) {
        const int id = m_ahead++;
        spiral::PackIcon icon;
        if (m.read<std::uint8_t>(m_mod->relocate(m_disc->at.owned) + static_cast<std::uint32_t>(id)) != 0 &&
            m_packs.find(id, version_of(id), std::string(), icon)) {
            return;
        }
    }
}

void QuickSelect::attach_glyph(spiral::Item& item, std::uint32_t tint) {
    const std::string name = name_of(item.id);
    const int version = version_of(item.id);
    const std::tuple<int, int, std::string> key{item.id, version, name};
    auto found = m_pictures.find(key);
    if (found == m_pictures.end()) {
        ItemPicture made;
        spiral::PackIcon icon;
        std::vector<std::string> problems;
        if (packed(item.id, icon)) {
            m_packs.find(item.id, version, name, icon, &problems);
            const auto create = [this](const spiral::GlyphPixels& p) { return m_mod->overlay_image_create(p.width, p.height, p.rgba, true); };
            made.image = create(icon.glyph);
            made.width = icon.glyph.width;
            made.height = icon.glyph.height;
            made.colours = icon.colours;
            for (std::size_t i = 0; made.image != 0 && i < icon.behind.size(); ++i) {
                made.behind.push_back({create(icon.behind[i]), icon.behind[i].has_colour, icon.behind[i].colour});
            }
            log("icon packs: " + m_packs.who(item.id, version, name) + (made.image != 0 ? "" : ": the port refused the picture: the game's icon"));
            for (const std::string& problem : problems) {
                log("icon packs: " + problem);
            }
        }
        found = m_pictures.emplace(key, made).first;
    }
    const ItemPicture& picture = found->second;
    if (picture.image == 0) {
        return;
    }
    item.glyph = picture.image;
    item.glyph_width = picture.width;
    item.glyph_height = picture.height;
    item.behind = picture.behind;
    item.colours = picture.colours;
    // Its version's colour, which the game's white icon is shown in, unless the pack has its own.
    if (!item.colours.has_glyph) {
        item.colours.glyph = tint == 0 ? spiral::gc_look::kPackGlyphColour
                                       : spiral::look::Rgb{static_cast<std::uint8_t>(tint), static_cast<std::uint8_t>(tint >> 8),
                                                           static_cast<std::uint8_t>(tint >> 16)};
        item.colours.has_glyph = true;
    }
    if (!item.colours.has_selected) {
        item.colours.selected = item.colours.glyph;
        item.colours.has_selected = true;
    }
}

void QuickSelect::init(std::uint32_t record) {
    m_record = record;
    std::vector<spiral::Item> items = collect_items();
    m_tints.clear();
    for (spiral::Item& item : items) {
        m_tints.push_back(item.id != 0 ? item_colours(item.id).version : 0u);
        if (item.id != 0) {
            attach_glyph(item, m_tints.back());
        }
    }
    m_wheel.open(items, m_look);
    m_seed = m_seed * 2654435761u + 1u;
    m_wheel.seed(m_seed);
    m_armed = false;
    m_touched = false;
    m_done = false;
    m_pick_fade = 8;
    m_open_fade = 0;
    m_selected_before = m_wheel.selected();
    m_held_before = m_mod->memory().read<std::uint32_t>(here().pad + kPadHeld);
    std::string line = "the wheel opens with " + std::to_string(m_wheel.items().size()) + " items:";
    for (const spiral::Item& item : m_wheel.items()) {
        char id[16];
        std::snprintf(id, sizeof id, item.id != 0 ? " 0x%X" : " -", static_cast<unsigned>(item.id));
        line += id;
    }
    log(line);
}

// The game's colours for the item, as its quick select and Weapons menu take them
// (shop_choose_item_colors): its experience bar's two (by default 0x55F0C070, light blue; at the
// base version with experience to earn 0x6049C1FF to 0x60001EFF, orange to red) and its
// version's (the base version pale, the upgraded ones orange, yellow, blue). The game's are
// 0xAABBGGRR, alpha 0x80 full; the bar's are given as 0xAARRGGBB, alpha 255 full.
QuickSelect::Colours QuickSelect::item_colours(int id) const {
    const openrac::StackFrame frame(*m_mod, 12);
    const openrac::Memory m = m_mod->memory();
    for (std::uint32_t i = 0; i < 3; ++i) {
        m.write<std::uint32_t>(frame.address() + 4 * i, 0);
    }
    m_item_colors(id, static_cast<int>(frame.address()), static_cast<int>(frame.address() + 4), static_cast<int>(frame.address() + 8));
    auto argb = [](std::uint32_t abgr) {
        const std::uint32_t a = std::min<std::uint32_t>(255u, (abgr >> 24) * 2u);
        return (a << 24) | ((abgr & 0xFFu) << 16) | (abgr & 0xFF00u) | ((abgr >> 16) & 0xFFu);
    };
    Colours c;
    c.bar_from = argb(m.read<std::uint32_t>(frame.address()));
    c.bar_to = argb(m.read<std::uint32_t>(frame.address() + 4));
    c.version = m.read<std::uint32_t>(frame.address() + 8) & 0x00FFFFFFu;
    return c;
}

void QuickSelect::equip(int id) const {
    const openrac::Memory m = m_mod->memory();
    const Disc::At at = here();
    // weapon_wheel_update_select's, as the game makes its pick.
    if (m.read<std::int32_t>(at.hero + kHeroItem) != id && m.read<std::uint16_t>(at.statistics + kStatUses) < 0xFFFF) {
        m.write<std::uint16_t>(at.statistics + kStatUses, static_cast<std::uint16_t>(m.read<std::uint16_t>(at.statistics + kStatUses) + 1));
    }
    const std::uint32_t frame = m.read<std::uint32_t>(at.frame_counter);
    if (m.read<std::uint32_t>(at.statistics + kStatFrame) < frame) {
        m.write<std::uint32_t>(at.statistics + kStatFrame, frame);
    }
    const std::int32_t map = m.read<std::int32_t>(at.map_index);
    m.write<std::uint32_t>(at.statistics + kStatLevels,
                           m.read<std::uint32_t>(at.statistics + kStatLevels) | (1u << (map & 31)) | 0x80000000u);
    m.write<std::int32_t>(at.hero + kHeroPending, id);
    const std::uint32_t r = record_of(id);
    const std::uint16_t most = m.read<std::uint16_t>(r + kRecordAmmoMax);
    const std::uint32_t ammo = at.ammo + static_cast<std::uint32_t>(id) * 4;
    if (m.read<std::uint16_t>(r + kRecordSellsAmmo) != 0 && most < m.read<std::int32_t>(ammo)) {
        m.write<std::int32_t>(ammo, most);
    }
}

void QuickSelect::update(std::uint32_t record, const std::function<void()>& original) {
    const openrac::Memory m = m_mod->memory();
    const Disc::At at = here();
    if (!m_wheel.is_open() || record != m_record) {
        init(record);
    }
    const std::uint32_t held = m.read<std::uint32_t>(at.pad + kPadHeld);
    // The d-pad's presses from the held word's own edges too (as the RaC1 layer's: the pressed word
    // may not carry them in the pause).
    const std::uint32_t edges = held & ~m_held_before & kDpad;
    m_held_before = held;
    const std::uint32_t pressed = m.read<std::uint32_t>(at.pad + kPadPressed) | edges;
    const float x = m.read<float>(at.pad + kPadStickX), y = m.read<float>(at.pad + kPadStickY);
    const float magnitude = std::sqrt(x * x + y * y);
    const bool holding = (held & kTriangle) != 0;

    m_wheel.advance(1.0f / 60.0f);
    // The selection waits for the stick to rest (or a d-pad press), as the game's: a stick held as
    // the wheel opens does not pick at once.
    if (!m_armed && (magnitude < kStickDeadzone || (pressed & kDpad) != 0)) {
        m_armed = true;
    }
    if (m_armed && holding && !m_done) {
        // The stick turns the pointer, a screen vector (y down: the pad's y grows downward).
        if (magnitude >= kStickDeadzone) {
            m_touched = true;
            m_wheel.steer(x, y, kStickDeadzone);
        } else if ((pressed & (kDpadRight | kDpadDown)) != 0) {
            m_touched = true;
            m_wheel.step(1);
        } else if ((pressed & (kDpadLeft | kDpadUp)) != 0) {
            m_touched = true;
            m_wheel.step(-1);
        }
    }
    const int selected = m_wheel.selected();
    const bool pick = m_wheel.is_item(selected);
    const int id = pick ? m_wheel.items()[static_cast<std::size_t>(selected)].id : 0;
    if (selected != m_selected_before) {
        m_pick_fade = 0;
        if (pick && m_click) {
            m_play_sound(3, 0, 0);  // the game's click
        }
        m_selected_before = selected;
    } else if (m_pick_fade < 8) {
        ++m_pick_fade;
    }
    // The hovered item's class into the cache, as the game's; the pick waits for it (Triangle held
    // for the game's update while it loads, so it does not close yet).
    bool waiting = false;
    if (pick) {
        const int cls = m.read<std::int32_t>(record_of(id) + kRecordClass);
        if (cls != 0 && m_class_cached(cls) == 0) {
            m_load_class(cls);
            waiting = m_touched;
        }
    }

    // The game's update: the stick and the d-pad hidden from it (it picks nothing), Triangle held
    // while the pick's class loads.
    const std::uint32_t pressed_word = m.read<std::uint32_t>(at.pad + kPadPressed);
    m.write<float>(at.pad + kPadStickX, 0.0f);
    m.write<float>(at.pad + kPadStickY, 0.0f);
    m.write<std::uint32_t>(at.pad + kPadPressed, pressed_word & ~kDpad);
    if (waiting) {
        m.write<std::uint32_t>(at.pad + kPadHeld, held | kTriangle);
    }
    m.write<std::int32_t>(record + kRecordSelected, -1);
    const std::uint32_t resident = m.read<std::uint32_t>(at.resident_base);
    const bool screen = resident != 0 && resident < kMainMemory - kRingAlpha - 4;
    // The ring kept down: its fades never restarted (the down flag 0 before the game's update),
    // its frames 0 after it.
    if (screen) {
        m.write<std::int32_t>(resident + kHudScreen + m_disc->ring_frames + 4, 0);
    }
    original();
    if (screen) {
        m.write<std::int32_t>(resident + kHudScreen + m_disc->ring_frames, 0);
    }
    // The game's black tint over the whole screen (its "letterbox": the quick select's pause grows
    // it to 10, the picture x 0.625) kept at 0: the spiral draws it itself, under its panels
    // (picture().tint), which the game's tint would darken too. -1: the game's next step (one up
    // while the pause asks, one down else, held to 0 and 10) lands on 0.
    if (!m_done) {
        m.write<std::int32_t>(at.tint_level, -1);
    }
    // The HUD's health band hidden while the spiral is open (the pause keeps it up, over the
    // spiral's top), shown again as it closes.
    if (screen && resident < kMainMemory - m_disc->health_band - 16) {
        m.write<std::int32_t>(resident + m_disc->health_band + kBandShown, m_done ? 1 : 0);  // (restored on close below)
    }
    m.write<float>(at.pad + kPadStickX, x);
    m.write<float>(at.pad + kPadStickY, y);
    m.write<std::uint32_t>(at.pad + kPadPressed, pressed_word);
    m.write<std::uint32_t>(at.pad + kPadHeld, held);

    // The game counts its fade[0] down once let go and closes the record at 0: the pick then.
    m_open_fade = m.read<std::uint8_t>(record + kRecordFade);
    if (!m_done && !holding && m_open_fade == 0) {
        m_done = true;
        // The health band back, as the record closes (the game's own pause shows it so).
        if (screen && resident < kMainMemory - m_disc->health_band - 16) {
            m.write<std::int32_t>(resident + m_disc->health_band + kBandShown, 1);
        }
        if (m_touched && pick) {
            equip(id);
            char line[96];
            std::snprintf(line, sizeof line, "picked item 0x%X (%s)", static_cast<unsigned>(id), name_of(id).c_str());
            log(line);
        } else {
            log(m_touched ? "let go on a blank: nothing picked" : "let go before the pointer moved: nothing picked");
        }
        m_wheel.close();
    }
}

std::int32_t QuickSelect::draw(std::uint32_t record) {
    const openrac::Memory m = m_mod->memory();
    const Disc::At at = here();
    // The game's own ring's disc: hidden (the game's draw sets its alpha each frame).
    const std::uint32_t resident = m.read<std::uint32_t>(at.resident_base);
    if (resident != 0 && resident < kMainMemory - kRingAlpha - 4) {
        m.write<std::int32_t>(resident + kRingAlpha, 0);
    }
    if (m_wheel.is_open() && !m_done) {
        m.write<std::int32_t>(at.tint_level, -1);
        if (resident != 0 && resident < kMainMemory - m_disc->health_band - 16) {
            m.write<std::int32_t>(resident + m_disc->health_band + kBandShown, 0);
        }
    }
    const std::int32_t width = m.read<std::int32_t>(record + kRecordWidth);
    if (!m_wheel.is_open() || record != m_record) {
        return width;
    }
    m_last_draw = std::chrono::steady_clock::now();
    const spiral::Frame f = m_wheel.frame();
    const float lines = pal() ? kLinesPal : kLinesNtsc;
    auto game_x = [](float v) { return kAcross * 0.5f + v * kAcrossPerHeight; };
    auto game_y = [lines](float v) { return lines * 0.5f + v * lines; };
    const float open = std::clamp(static_cast<float>(m_open_fade) / 8.0f, 0.0f, 1.0f);

    // The icons: the game's own HUD icons (their frame 0), in each panel; not where a pack's glyph is
    // (the overlay's: gc_paint.hpp).
    for (const spiral::Icon& icon : spiral::gc_icons(f)) {
        const spiral::Item& item = m_wheel.items()[static_cast<std::size_t>(icon.item)];
        if (item.glyph != 0) {
            continue;
        }
        const int w = std::max(1, static_cast<int>(std::lround(icon.size * kAcrossPerHeight)));
        const int h = std::max(1, static_cast<int>(std::lround(icon.size * lines)));
        const int alpha = static_cast<int>(std::lround(kFullAlpha * icon.alpha * open));
        const int texture = m_get_icon_frame(item.icon, 0);
        if (texture != 0 && alpha > 0) {
            // (2.0.0) Tinted with the item's version colour, as the game's own quick select draws
            // it (the base version pale, the upgraded ones coloured).
            const std::uint32_t tint = static_cast<std::size_t>(icon.item) < m_tints.size() ? m_tints[static_cast<std::size_t>(icon.item)] : 0u;
            const int x = static_cast<int>(std::lround(game_x(icon.x))) - w / 2, y = static_cast<int>(std::lround(game_y(icon.y))) - h / 2;
            if (tint != 0) {
                const openrac::StackFrame colours(*m_mod, 16);
                const std::uint32_t c = (static_cast<std::uint32_t>(alpha) << 24) | tint;
                for (std::uint32_t k = 0; k < 4; ++k) {
                    m.write<std::uint32_t>(colours.address() + 4 * k, c);
                }
                m_draw_sprite_tinted(texture, x, y, w, h, static_cast<int>(colours.address()));
            } else {
                m_draw_sprite(texture, x, y, w, h, alpha);
            }
        }
    }

    // The middle: the name and the ammo in the game's small font, each over its shadow, faded in
    // with the selection.
    const int selected = f.selected;
    if (m_wheel.is_item(selected) && m.read<std::int32_t>(at.notice_owner) == 0) {
        const int id = m_wheel.items()[static_cast<std::size_t>(selected)].id;
        const std::uint32_t r = record_of(id);
        const bool has_ammo = m.read<std::uint16_t>(r + kRecordSellsAmmo) != 0;
        const bool has_xp = m_wheel.items()[static_cast<std::size_t>(selected)].xp >= 0.0f;
        const float alpha = open * std::clamp(static_cast<float>(m_pick_fade) / 8.0f, 0.0f, 1.0f);
        // The design's sizes (its 21 and 19 pixel lines) where the disc has the scaled print.
        auto print = [&](float y, const spiral::look::Rgb& colour, int text, int length, float scale) {
            if (m_text_scaled == nullptr) {
                scale = 1.0f;
            }
            const int gx = static_cast<int>(std::lround(game_x(0.0f)));
            const int gy = static_cast<int>(std::lround(game_y(y) - kSmallLine * scale * 0.5f));
            auto one = [&](int px, int py, std::uint32_t c) {
                if (m_text_scaled != nullptr) {
                    m_text_scaled(px, py, c, text, length, scale);
                } else {
                    m_text_small(px, py, c, text, length);
                }
            };
            one(gx + 1, gy + 1, abgr(spiral::gc_look::kTextShadow, alpha));
            one(gx, gy, abgr(colour, alpha));
        };
        // The name fits inside the middle's inner line (kGcTextRoom): at the design's size, else
        // smaller (to kMinNameScale), else wrapped at a space onto two lines (as the game's own
        // quick select wraps a long name), each line at the size that fits both.
        const int name = m_localized_string(m.read<std::int16_t>(r + kRecordName));
        const float room = spiral::kGcTextRoom * f.unit * kAcrossPerHeight;
        const bool scalable = m_text_scaled != nullptr;
        int split = 0;  // the first line's length when wrapped (0: one line)
        float name_scale = scalable ? kNameScale : 1.0f;
        if (name != 0) {
            const char* text = static_cast<const char*>(m.pointer(static_cast<std::uint32_t>(name)));
            const int length = static_cast<int>(strnlen(text, 64));
            const float whole = static_cast<float>(m_text_width(name, -1));
            const float fits = whole > 0.0f ? room / whole : 1.0f;
            if (fits < (scalable ? kMinNameScale : 1.0f)) {
                // The space nearest the middle.
                int best = 0;
                for (int i = 1; i < length; ++i) {
                    if (text[i] == ' ' && (best == 0 || std::abs(i - length / 2) < std::abs(best - length / 2))) {
                        best = i;
                    }
                }
                split = best;
            }
            if (split > 0) {
                const float wider = static_cast<float>(std::max(m_text_width(name, split), m_text_width(name + split + 1, -1)));
                if (scalable) {
                    name_scale = std::max(kMinNameScale * 0.8f, std::min(kNameScale, wider > 0.0f ? room / wider : kNameScale));
                }
            } else if (scalable) {
                name_scale = std::max(kMinNameScale, std::min(kNameScale, fits));
            }
        }
        m_name_lines = split > 0 ? 2 : 1;
        const spiral::GcText t = spiral::gc_text(f, has_ammo, has_xp, m_name_lines);
        if (name != 0 && split > 0) {
            print(t.name_y, spiral::gc_look::kName, name, split, name_scale);
            print(t.name2_y, spiral::gc_look::kName, name + split + 1, -1, name_scale);
        } else if (name != 0) {
            print(t.name_y, spiral::gc_look::kName, name, -1, name_scale);
        }
        if (has_ammo) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer, "%d/%d", m.read<std::int32_t>(at.ammo + static_cast<std::uint32_t>(id) * 4),
                          static_cast<int>(m.read<std::uint16_t>(r + kRecordAmmoMax)));
            const std::size_t size = std::strlen(buffer) + 1;
            const openrac::StackFrame frame(*m_mod, static_cast<std::uint32_t>(size));
            std::memcpy(m.pointer(frame.address()), buffer, size);
            print(t.ammo_y, spiral::gc_look::kAmmo, static_cast<int>(frame.address()), -1, kAmmoScale);
        }
    }
    return width;
}

QuickSelect::Picture QuickSelect::picture() const {
    Picture p;
    using namespace std::chrono;
    if (!m_wheel.is_open() || steady_clock::now() - m_last_draw > milliseconds(200)) {
        return p;
    }
    p.shown = true;
    // The game's tint at its full level (10 x 4.8 of 128), faded with the quick select's opening.
    p.tint = kTintAlpha * std::clamp(static_cast<float>(m_open_fade) / 8.0f, 0.0f, 1.0f);
    p.frame = m_wheel.frame();
    p.frame.glyph_fade = std::clamp(static_cast<float>(m_open_fade) / 8.0f, 0.0f, 1.0f);
    p.frame.lines = pal() ? kLinesPal : kLinesNtsc;
    const int selected = p.frame.selected;
    if (m_wheel.is_item(selected)) {
        const spiral::Item& item = m_wheel.items()[static_cast<std::size_t>(selected)];
        const openrac::Memory m = m_mod->memory();
        p.middle.shown = true;
        p.middle.ammo = m.read<std::uint16_t>(record_of(item.id) + kRecordSellsAmmo) != 0;
        p.middle.xp = item.xp;
        p.middle.name_lines = m_name_lines;
        p.middle.alpha = std::clamp(static_cast<float>(m_pick_fade) / 8.0f, 0.0f, 1.0f);
    }
    return p;
}

}  // namespace gc_weapon_wheel::rac2
