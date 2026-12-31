// SPDX-License-Identifier: GPL-3.0-or-later
//
// Ratchet & Clank: Going Commando's layer (2.0.0): the spiral in place of the game's own paused
// quick select, in the Going Commando look (spiral/gc_look.hpp). The game keeps its own quick select
// around it: the hold of Triangle, the pause (modal state 7), the opening and the closing, the HUD
// record. Three hook points (rac2.hud.quick_select.*):
//
//   init     the game's (menu_init_panel_layout); the wheel opens with the items: the quick
//            select's eight first, in their places, then every other owned item the hand holds
//   update   the game's (weapon_wheel_update_select) with the stick and the d-pad hidden from it,
//            so it picks nothing and only opens, times and closes the record; the spiral picks.
//            As the game's: the hovered item's class is loaded into the cache, the pick waits for
//            it, and the pick is equipped as the record closes (the hero's pending item, the use
//            count)
//   draw     in place of the game's (weapon_wheel_draw): the items' icons (the game's own HUD
//            icons) and the middle's name and ammo (the game's small font); the panels are the
//            mod's overlay's, under the HUD (gc_paint.hpp)
//
// The addresses are each disc's (rac2's NTSC-U v1.01, NTSC-U v2.00 and PAL builds of OpenRAC),
// from the port's release names (OpenRAC port/game/rac2-*/release/release_names.json).
#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <tuple>
#include <vector>

#include "openrac/mod.hpp"

#include "spiral/gc_paint.hpp"
#include "spiral/icon_packs.hpp"
#include "spiral/wheel.hpp"

// Hidden as the SDK's own layer is (it holds the SDK's Mod).
namespace gc_weapon_wheel {
namespace rac2 OPENRAC_MOD_HIDDEN {

// A disc's game functions (the port's names) and globals (game addresses).
struct Disc {
    struct Fn {
        const char* get_icon_frame;       // GetIconFrame(key, frame)
        const char* draw_sprite;          // hud_draw_sprite(texture, x, y, w, h, alpha)
        const char* draw_sprite_tinted;   // hud_draw_sprite_gradient(texture, x, y, w, h, colours[4])
        const char* item_colors;          // shop_choose_item_colors(id, &bar, &bar2, &version colour)
        const char* text_centered_small;  // text_draw_centered_small(x, y, colour, text, length)
        // text_draw_centered_small_scaled(x, y, colour, text, length, scale): v2.00's and PAL's own
        // (nullptr: v1.01 has none, the text is drawn at its size)
        const char* text_centered_small_scaled;
        const char* localized_string;     // GetLocalizedString(id)
        const char* text_width_small;     // text_measure_width_small(text, length): the small font's width
        const char* play_global_sound;    // snd_play_from_global_bank(index, value, object)
        const char* class_cached;         // load_is_class_cached(class)
        const char* load_class;           // LoadClassIntoFreeCacheSlot(class)
        const char* screen_position;      // hud_screen_position(record, &x, &y)
    } fn;
    struct At {
        std::uint32_t quick_select;     // g_weapon_menu_slots: 8 item ids
        std::uint32_t owned;            // g_item_owned_flags: a byte an item
        std::uint32_t item_table;       // g_weapon_table: 0xE0 a record
        std::uint32_t slot_to_record;   // g_item_slot_to_record: a byte an item
        std::uint32_t ammo;             // g_item_ammo_counts: an int an item
        std::uint32_t experience;       // g_help_entry_state: an int an item (>> 5: the XP)
        std::uint32_t pad;              // g_pad_state
        std::uint32_t hero;             // g_hero_state
        std::uint32_t statistics;       // g_progress_statistics
        std::uint32_t frame_counter;    // g_frame_counter
        std::uint32_t map_index;        // g_current_map_index
        std::uint32_t sequence_active;  // g_sequence_active_flag (a short)
        std::uint32_t pal_video;        // g_is_pal_video
        std::uint32_t resident_base;    // g_resident_data_base
        std::uint32_t notice_owner;     // g_notice_owner
        std::uint32_t screen_mode;      // g_screen_mode_flag
        // g_letterbox_level (hud_update_letterbox_bars): the black tint over the whole screen the
        // quick select's pause grows to 10 (alpha level x 4.8 of 128)
        std::uint32_t tint_level;
    } at;
    // The HUD screen's (resident data + 0x376C8) word of the frames its ring stays up for, which
    // menu_set_screen_value_restart_six_fades sets; the word after it is -1 while the ring is down
    // (the call then restarts its six fades). v1.01 0x1574, v2.00 and PAL 0x1594.
    std::uint32_t ring_frames;
    // The HUD's health band (the fade widget the pause keeps up: level_forward_value_b's object,
    // resident data + this; v1.01 0x37EB0, v2.00 and PAL 0x37ED0); its word +12 is whether it is
    // shown (menu_set_flag_restart_fades sets it 1).
    std::uint32_t health_band;
};
// The disc's, for mod.version() ("ntsc", "ntsc2", "pal"); nullptr for another.
const Disc* disc_for(std::string_view version);

class QuickSelect {
public:
    // Connects to the disc's game; throws openrac::Error when its build lacks a function.
    void connect(openrac::Mod& mod, const Disc& disc);
    void set_look(const spiral::Look& look) { m_look = look; }
    void set_click(bool on) { m_click = on; }

    // The core mod's service (icon_packs.hpp). An item a mod's or the player's pack has a glyph for is
    // drawn with it, in its version's colour, over the game's icon; every other with the game's. A
    // base pack's glyph (the core mod's own) is only for an item without an icon.
    void set_glyphs(const icon_glyphs_service* service) { m_packs.connect(service); }
    // Once a tick: one glyph's picture asked for after the packs were read (3 to 10 ms each), so that
    // the wheel's opening does not wait for them.
    void tick();

    void init(std::uint32_t record);
    // `original`: the game's update for the record.
    void update(std::uint32_t record, const std::function<void()>& original);
    std::int32_t draw(std::uint32_t record);

    // What the overlay draws now: the frame and the middle; `shown` false: nothing.
    struct Picture {
        bool shown = false;
        spiral::Frame frame;
        spiral::GcMiddle middle;
        // The game's black tint the spiral draws in its place, under its panels (0 to 1).
        float tint = 0.0f;
    };
    Picture picture() const;

private:
    openrac::Mod* m_mod = nullptr;
    const Disc* m_disc = nullptr;
    spiral::Look m_look;
    bool m_click = true;

    // The game's functions.
    int (*m_get_icon_frame)(int, int) = nullptr;
    void (*m_draw_sprite)(int, int, int, int, int, int) = nullptr;
    void (*m_draw_sprite_tinted)(int, int, int, int, int, int) = nullptr;
    void (*m_item_colors)(int, int, int, int) = nullptr;
    // The items' version colours (the game's: shop_choose_item_colors), 0x00BBGGRR, by item index.
    std::vector<std::uint32_t> m_tints;
    int (*m_text_small)(int, int, unsigned long long, int, int) = nullptr;
    void (*m_text_scaled)(int, int, unsigned long long, int, int, float) = nullptr;
    int (*m_localized_string)(int) = nullptr;
    int (*m_text_width)(int, int) = nullptr;
    int (*m_play_sound)(int, int, int) = nullptr;
    int (*m_class_cached)(int) = nullptr;
    void (*m_load_class)(int) = nullptr;

    spiral::Wheel m_wheel;
    std::uint32_t m_record = 0;
    bool m_armed = false;      // the stick has rested (or the d-pad pressed) since the opening
    bool m_touched = false;    // the pointer moved: a pick is made (else the item in hand stands)
    bool m_done = false;       // the record closed this opening
    std::uint32_t m_held_before = 0;
    int m_selected_before = -1;
    int m_pick_fade = 0;       // the middle's fade in, 0 to 8, after each change of the selection
    int m_open_fade = 0;       // the record's own fade (its fade[0]), 0 to 8
    std::uint32_t m_seed = 1;
    std::chrono::steady_clock::time_point m_last_draw{};
    spiral::IconPacks m_packs;
    std::uint32_t m_generation = 0;  // the packs' (icon_packs.hpp), as last seen; 0 none yet
    int m_ahead = 0;          // the next item whose picture tick makes
    struct ItemPicture {
        int image = 0, width = 0, height = 0;  // 0: none
        spiral::Item::Colours colours;
        std::vector<spiral::Item::Behind> behind;
    };
    std::map<std::tuple<int, int, std::string>, ItemPicture> m_pictures;  // by item, version and name
    int m_name_lines = 1;  // the middle's name as last drawn: on one line or two (the overlay's bar follows)

    // The item tables.
    Disc::At here() const;
    std::uint32_t record_of(int id) const;
    std::vector<spiral::Item> collect_items() const;
    // An icon pack's glyph for the item at its version, and the item's picture from it (made once a
    // level for each version and name). False: none.
    int version_of(int id) const;
    bool packed(int id, spiral::PackIcon& icon) const;
    void attach_glyph(spiral::Item& item, std::uint32_t tint);
    // The game's colours for the item (shop_choose_item_colors): its bar's two and its version's.
    struct Colours {
        std::uint32_t bar_from = 0, bar_to = 0, version = 0;
    };
    Colours item_colours(int id) const;
    std::string name_of(int id) const;
    void equip(int id) const;
    void log(const std::string& line) const;
    bool pal() const;
};

}  // namespace rac2
}  // namespace gc_weapon_wheel
