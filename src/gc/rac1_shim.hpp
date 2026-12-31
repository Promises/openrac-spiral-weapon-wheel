// SPDX-License-Identifier: GPL-3.0-or-later
//
// The translation layer: Going Commando's weapon quick select's pause (src/gc/*.c, copied from
// rac2-decomp) run on Ratchet & Clank's memory, functions and hook points, with the spiral wheel
// (src/spiral/, from "Prey Menu") in place of Going Commando's ring: its selection and its draw
// (rac1_spiral.cpp), the items it offers (Ratchet & Clank's owned hand items), and the slow-down
// into the pause.
//
// Ratchet & Clank's quick select is Going Commando's ancestor, record for record: the same 0x90-byte
// HUD record (its update and draw callbacks take it), the same pad, the same page of seven-word slot
// entries. The copied functions take the record as a host pointer (game memory's base plus its
// address) and read the pad and the quick select's words in game memory through pointers
// (gc/shim/common.h). What Ratchet & Clank keeps at other offsets is a copy (the hero, the usage
// statistics, the weapon table) that the layer fills before the copied code runs and writes back
// after. Going Commando's functions are polyfills (rac1_shim.cpp): each one is Ratchet & Clank's
// own function for the job, found by name, or a stand-in, or nothing; its comment says which.
//
// The pause is Going Commando's own: its game mode 4 with modal mode 7 (UpdateModalState's case 7,
// gfx_render_frame_extra_layers), run in Ratchet & Clank's game mode 4, the freeze mode
// (update_mode_freeze, draw_dialog_background_and_text), with a freeze kind of the mod's own (9:
// update_mode_freeze has cases 0 to 8 only, so 9 does nothing there but the sound and two
// countdowns). Going Commando's gate (level_update_game_frame_input) runs before the level's tick
// (rac1.level.update_play) and, when it opens the quick select, the tick is skipped, as Going
// Commando returns before its world update.
//
// Time: Going Commando counts 60 frames a second; Ratchet & Clank's tick is a 50th on PAL. The
// copied lines that count frames are marked and go through gc_shim_frames ((n * 5 + 2) / 6 on PAL,
// as Going Commando's PAL build scales its press window); the layer's own counts of Ratchet & Clank's
// go through ticks() (scale_ticks: n * frame_scale + 0.5).
//
// Nothing here includes the SDK: mod.cpp fills Game from it, and the tests from a fake.
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "../layout.hpp"
#include "../rac1/hud_set.hpp"
#include "../spiral/icon_packs.hpp"
#include "../spiral/wheel.hpp"

namespace gc_weapon_wheel::gc {

// Game memory: game address a is base + a.
struct Memory {
    std::uint8_t* base = nullptr;

    template <class T>
    T read(std::uint32_t address) const {
        T v;
        std::memcpy(&v, base + address, sizeof v);
        return v;
    }
    template <class T>
    void write(std::uint32_t address, const T& v) const {
        std::memcpy(base + address, &v, sizeof v);
    }
    std::uint8_t* at(std::uint32_t address) const { return base + address; }
    std::uint32_t address_of(const void* host) const {
        return static_cast<std::uint32_t>(static_cast<const std::uint8_t*>(host) - base);
    }
};

// The mod's freeze kind: one update_mode_freeze has no case for.
constexpr std::int32_t kFreezeKind = 9;
// Going Commando's modal mode of the paused quick select.
constexpr std::int32_t kModalQuickSelect = 7;
// Ratchet & Clank's game modes: play and the freeze mode.
constexpr std::int32_t kModePlay = 0;
constexpr std::int32_t kModeFreeze = 4;
// The quick select's HUD key (queue_animation_update's first argument: slot 3) and Going
// Commando's (hud_set_slot_contents' 0x23).
constexpr std::int32_t kSelectorKey = 3;
constexpr std::int32_t kGcSelectorKey = 0x23;
// The HUD-open request's countdown start in Going Commando's data (ref_L00_002FC058_01: 4 frames in
// every USA v2.00 level program, 0x001A9374 in level 0's), and the setting's longer choices.
constexpr int kGcOpenDelay = 4;
constexpr int kOpenDelayLittleLonger = 8;
constexpr int kOpenDelayLonger = 12;
// The slow-down before the pause (the mod's "Slow-down before pausing"), in 60ths of a second of
// the game's time at its own pace: off, short, and Prey's (its time scaler eases the game's time).
constexpr int kRampOff = 0;
constexpr int kRampShort = 9;
constexpr int kRampPrey = 18;
// The slowest the port's time_stretch goes: each tick 8 times as long (an eighth of the speed).
constexpr float kStretchMax = 8.0f;
// The stick's rest, below which it does not turn the pointer (Going Commando's quick select reads
// a stick under 0.5 as let go).
constexpr float kStickDeadzone = 0.5f;


// Sizes of the layer's copies (Going Commando's offsets).
constexpr std::size_t kHeroBytes = 0x2540;
constexpr std::size_t kStatsBytes = 0x100;
constexpr std::size_t kWeaponRecord = 0xE0;
constexpr std::size_t kWeapons = 64;
constexpr std::size_t kModalBytes = 0x100;
constexpr std::size_t kPages = 8;

// Going Commando's hero, at its offsets (the copy's fields).
constexpr std::uint32_t kGcHeroItem = 0x1248;
constexpr std::uint32_t kGcHeroState = 0x2294;
constexpr std::uint32_t kGcHeroMode = 0x22B4;
constexpr std::uint32_t kGcHeroUseLocked = 0x22BC;
constexpr std::uint32_t kGcHeroPending = 0x22C8;
constexpr std::uint32_t kGcHeroTapTimer = 0x24F8;
constexpr std::uint32_t kGcHeroTapWindow = 0x24FA;
constexpr std::uint32_t kGcHeroSwapRequest = 0x2538;
// Going Commando's usage statistics' quick select entry (count u16, frame u32, levels u32).
constexpr std::uint32_t kGcStatsQuickSelect = 0xF0;
// Going Commando's modal state (UpdateModalState's ModalState).
constexpr std::uint32_t kModalMode = 0x40;
constexpr std::uint32_t kModalPhase = 0x58;
constexpr std::uint32_t kModalCameraActive = 0x7E;
constexpr std::uint32_t kModalWorldDrawn = 0x88;

// What the layer calls in the game. mod.cpp fills it from the SDK (the game's functions by name,
// its stack for pointers to locals); the tests from a fake. The math entries are optional: without
// one the layer uses a faithful C stand-in.
// The game's three fonts (FontPrintCenterSmall, FontPrintCenter, FontPrintCenterLarge). All three
// are drawn 16 units a glyph (port/game/rac1/host/save_marks.c: "The game's three fonts are drawn at
// a fixed 16 pixels a glyph"): they differ in their letters' shapes and advances, not their height.
enum class TextSize { Small, Normal, Large };
// The pause menu's text colour (pause.c's FontPrintCenter calls: 0x80FFA888, the game's blue), and
// an ammo line that is out (Going Commando's red).
constexpr std::uint32_t kMenuBlue = 0x80FFA888u;
constexpr std::uint32_t kAmmoOut = 0x804040FFu;

struct Game {
    Memory memory;
    Disc disc{};
    // Level 0's data address in the level loaded (Mod::relocate_level(0, a)).
    std::function<std::uint32_t(std::uint32_t)> relocate;
    // The executable's data address for the program loaded (Mod::relocate(a)).
    std::function<std::uint32_t(std::uint32_t)> relocate_exe;
    // Whether the function at code address `address` of the level loaded is the one of that name
    // (Mod::function_at and Mod::function).
    std::function<bool(std::uint32_t address, const char* name)> code_matches;

    std::function<void(int, int, int)> mode_freeze_init;
    std::function<int(int)> update_hud_elements;
    std::function<void()> help_update;
    std::function<void()> music_unpause;
    std::function<void(int)> music_pause;
    std::function<void(int)> snd_pause_group;
    std::function<void(int)> snd_continue_group;
    std::function<void()> snd_flush;
    std::function<void(int, int, int, int, int, int)> draw_hud_sprite;
    std::function<int(int, int)> get_icon_frame;
    std::function<void(std::uint32_t, int, int, int, std::uint32_t, int)> hud_frame;
    // FontPrintCenter(x, y, colour, text, length): mod.cpp puts the text on the game's stack.
    std::function<void(int, int, std::uint32_t, const char*, int)> font_print_center;
    // FontPrintCenterSmall and FontPrintCenterLarge, the same way (unset: FontPrintCenter's).
    std::function<void(int, int, std::uint32_t, const char*, int)> font_print_center_small;
    std::function<void(int, int, std::uint32_t, const char*, int)> font_print_center_large;
    // A text's width in the game's 2D units in its font of that size (measure_text_width_regular,
    // _small, and since 1.6.2 _large: names_ntsc.tsv); unset: unknown.
    std::function<int(TextSize, const char*)> text_width;
    // (1.6.2) DrawTexturedQuad(x, y, w, h, u, v, uw, vh, rgba, tex): a w x h rectangle at (x, y)
    // (the game's 2D units), textured from (u, v), uw x vh texels of tex (a TEX0), in rgba; and
    // GetEffectTex(n): effect texture n's TEX0 (the fonts' 1, 2, 3). Both set: the middle's text
    // can be drawn at any size, glyph by glyph as FontPrint draws it; unset: the prints' sizes only.
    std::function<void(int, int, int, int, int, int, int, int, std::uint64_t, std::uint64_t)> draw_textured_quad;
    std::function<std::uint64_t(int)> effect_texture;
    // The text centred across at x, its top at y, in the game's font of that size.
    void font_print(TextSize size, int x, int y, std::uint32_t colour, const char* text) const {
        const auto& f = size == TextSize::Small && font_print_center_small   ? font_print_center_small
                        : size == TextSize::Large && font_print_center_large ? font_print_center_large
                                                                             : font_print_center;
        if (f) {
            f(x, y, colour, text, -1);
        }
    }
    std::function<std::uint32_t(int)> msg_string;
    std::function<std::uint32_t(std::uint32_t, std::uint32_t, float)> fast_tween_color;
    // hud_screen_position(record, &x, &y): mod.cpp passes x and y on the game's stack.
    std::function<void(std::uint32_t, int&, int&)> hud_screen_position;
    std::function<int()> show_health_hud;
    std::function<int(int, int)> hud_keep_visible;
    std::function<int(int, int, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, int)>
        queue_animation_update;
    std::function<int(int)> remove_hud_item;
    std::function<void()> append_gif_transfer_packet;
    std::function<void()> draw_debug_profiler;
    // The click: allocate_voice_for_bank_entry(0, 1, 0), the level bank's entry 0.
    std::function<void()> play_click;
    // The port's slow motion (openrac_api.time_stretch): each tick this many times as long, 1 to 8.
    std::function<void(float)> time_stretch;
    // The overlay's pictures (openrac_api.overlay_image_create, overlay_image_destroy): a
    // width x height RGBA picture kept, its id (0 refused); let go.
    std::function<int(int, int, const std::uint8_t*)> create_image;
    // The items the port gives weapons a mod registers (rac1_weapon_register's "item_id": today 1
    // and 36); any ids, any number.
    std::vector<std::int32_t> extension_items;
    // The same, sampled by the nearest texel (the scanlines, the noise); unset: create_image.
    std::function<int(int, int, const std::uint8_t*)> create_image_nearest;
    // The level's data file in the player's disc data (hud_set.hpp: level_data_path, by the port's
    // game_data_dir); "" when there is none.
    std::function<std::string(int level)> level_data_path;
    // The core mod's service (icon_packs.hpp); nullptr none.
    std::function<const icon_glyphs_service*()> icon_glyphs;
    std::function<void(int)> destroy_image;

    std::function<float(float)> square_root;
    std::function<float(float, float)> fast_arc_tan;
    std::function<float(float, float)> diff_rots;
    std::function<float(float, float)> sub_rots;
    std::function<float(float)> normalize_angle;
    std::function<float(float, float)> add_rots;
    std::function<float(float)> sin;
    std::function<float(float)> cos;
    std::function<float(int)> int_to_float;
    std::function<int(float)> float_to_int;

    // The session log: a warning, and a line of information.
    std::function<void(const char*)> log;
    std::function<void(const char*)> info;
};

// Level 0's data and code addresses in the level loaded.
struct LevelAddresses {
    Disc at{};
    std::uint32_t selector_init = 0, selector_update = 0, selector_draw = 0;
    std::uint32_t bolt_init = 0, bolt_update = 0, bolt_draw = 0;
};

// The wheel's settings (the mod's): the spiral's look, hold or toggle, the slow-down and its ease
// back.
struct WheelOptions {
    spiral::Look look;
    bool toggle = false;
    int ramp_frames = kRampShort;
    bool ease_back = false;
};

// What the overlay draws (the mod's under-HUD call, on the window thread): the wheel's frame of
// the last tick, while it shows.
struct WheelPicture {
    bool shown = false;
    spiral::Frame frame;
};

// Ratchet & Clank's double tap as the hero's update found it (Shim::explain_double_tap).
struct TapSnapshot {
    std::int16_t tap = 0, window = 0;
    std::int32_t item = 0, pending = 0, swap_item = 0, last_weapon = 0;
};

class Shim {
public:
    Game game;

    // The settings: Going Commando's option byte (pause while open), the click, and the HUD-open
    // request's countdown in Going Commando's frames (its own 4, or longer: "Hold before pausing").
    void set_options(bool pause, bool click, int open_delay_frames = kGcOpenDelay);
    void set_wheel_options(const WheelOptions& options) {
        m_wheel_options = options;
        m_wheel.set_continuous(options.look.continuous);
        m_wheel.set_glints(options.look.glints);
    }
    const WheelOptions& wheel_options() const { return m_wheel_options; }
    // The level whose program is loaded (-1: none): its addresses, again only when it changed.
    void connect(int level);

    // The hook points.
    void update_play(const std::function<void()>& original);
    void freeze_update(const std::function<void()>& original);
    void freeze_draw(const std::function<void()>& original);
    void selector_init(std::uint32_t record);
    void selector_update(std::uint32_t record);
    int selector_draw(std::uint32_t record);
    // rac1.menu.item_grid.draw, before the game's draw: the glyphs captured while the pause menu's
    // pages are certain (rac1_spiral.cpp).
    void menu_grid_draw();

    // Whether the freeze mode is the mod's (its kind, entered by the copied gate, mode 7 on).
    bool in_wheel_freeze() const;
    // Whether the freeze kind is the mod's (whatever the mode).
    bool freeze_kind_is_ours() const;
    // Why the paused open cannot happen now (nullptr: it can).
    const char* paused_open_refusal() const;
    // The paused open off for the session: the freeze's tick hook did not run.
    bool paused_disabled() const { return m_paused_disabled; }
    // Whether the paused quick select can open in this level (its callbacks' addresses known).
    bool paused_path_available() const { return m_level.selector_update != 0; }
    const LevelAddresses& level() const { return m_level; }
    bool pause() const;
    bool click() const { return m_click; }
    bool pal() const { return !game.disc.ntsc; }

    // Ratchet & Clank's scale_ticks: n * frame_scale + 0.5, truncated.
    int ticks(int n) const;
    // Going Commando's frames in the game's ticks (the marked lines' gc_shim_frames).
    int frames(int n) const;

    // The layer's state, cleared (a level load, the mod's load).
    void reset();

    // --- For the polyfills (rac1_shim.cpp) ---
    void load_copies();
    void flush_copies();
    void fill_weapon_table();
    void rebuild_pages();
    void begin_paused(int arg);
    void end_paused(const char* reason);
    void quick_swap();
    void trace_request(int before, bool held, bool swap_flag);
    void explain_double_tap(const TapSnapshot& before);
    void queue_selector();
    void show_counters_health(int frames);
    void show_counters_bolts(int frames);
    // The spiral in place of Going Commando's weapon_wheel_update_select and weapon_wheel_draw
    // (rac1_spiral.cpp).
    void spiral_update(std::uint8_t* record);
    int spiral_draw(std::uint8_t* record);
    // The items the wheel offers: what the pause menu's Quick Select page lets the player put on the
    // quick select (its weapons grid, then its hand gadgets grid, the owned items of their cells:
    // layout.hpp), in that order; each one's quick select place and whether it is in hand.
    std::vector<spiral::Item> collect_items();
    // Another source of items (a later SDK's list of them, the tests'): it adds the items it knows
    // to `out` (their id, icon and category; one listed already is skipped), after the game's own
    // providers (the Quick Select page's grids, the registered weapons).
    using ItemProvider = std::function<void(const Shim&, std::vector<spiral::Item>& out)>;
    void add_item_provider(ItemProvider provider) { m_item_providers.push_back(std::move(provider)); }
    // Whether the game's own tables say item `id` is owned (none past them: kItemTable).
    bool owned(std::int32_t id) const;
    // Whether the health meter is hidden now (the wheel's).
    bool health_hidden() const { return m_health_hidden; }
    // The glyph made for an icon frame (its overlay picture; 0 none), for the tests.
    int glyph_image(int frame) const;
    // Whether that glyph was captured in the pause menu (its pages certain), for the tests.
    bool glyph_from_menu(int frame) const;
    // An item's name (the gold name for a gold weapon) and its ammo line ("" for none).
    std::string item_name(std::int32_t id, bool gold) const;
    // The name the icon packs are asked with ("only_if_name"); "" not known: a registered weapon's own
    // (rac1_weapon_register's display_name) is the port's, shown in the game's menus alone, and the
    // item's record names the retail weapon that stands in for it.
    std::string pack_name(std::int32_t id, bool gold) const;
    // Whether the player owns item `id`'s gold version (gold_weapon_purchased).
    bool owns_gold(std::int32_t id) const;
    // The middle's text (rac1_spiral.cpp): the room for a line at `y` (game units across), and the
    // lines (label, name, ammo) as they are drawn.
    int centre_room(const spiral::Frame& f, float y, float scale = 1.0f) const;
    struct CentreLine {
        TextSize size;
        std::string text;
        std::uint32_t colour;
        float y;  // its middle, screen heights from the screen's
        // (1.6.2) Its size, 1 the font's own (kMinTextScale to 1): below 1 drawn glyph by glyph.
        float scale = 1.0f;
    };
    // (1.6.2) Whether the middle's text can be drawn at other sizes than the prints' (the game gives
    // DrawTexturedQuad and GetEffectTex).
    bool scalable_text() const { return game.draw_textured_quad && game.effect_texture; }
    // (1.6.2) `text` in the game's font of `size` at `scale`, centred across at x, its middle at y
    // (the game's 2D units), glyph by glyph as FontPrint draws it (its glyph table's cells).
    void print_scaled(TextSize size, float x, float y, std::uint32_t colour, const std::string& text, float scale) const;
    std::vector<CentreLine> centre_lines(const spiral::Frame& f, const std::string& label, const std::string& name,
                                         const std::string& ammo, std::uint32_t ammo_colour,
                                         const std::string& wrap = std::string()) const;
    std::string gold_label(std::int32_t id) const;
    std::string item_ammo(std::int32_t id, bool& empty) const;
    // The wheel's picture for the overlay (any thread).
    WheelPicture picture() const;
    const spiral::Wheel& wheel() const { return m_wheel; }
    // The slow-down before the pause: whether it runs, and the stretch it sets now.
    bool ramping() const { return m_ramp != Ramp::None; }
    bool ramping_down() const { return m_ramp == Ramp::Down; }
    float stretch() const { return m_stretch; }
    // A paused open asked for (request_begin_slot): the slow-down first, if there is one. True when
    // it began (the pause comes after it), false to pause at once.
    bool begin_ramp();
    bool selector_open_allowed() const;
    // The gate's conditions, their values and the first that fails, for the log.
    std::string describe_gate() const;
    void log_once(const std::string& key, const std::string& line, bool warning = false);
    void* resolve_handle(std::int32_t handle) const;

    float math_sqrt(float v) const;
    float math_atan(float x, float y) const;
    float math_diff_rots(float a, float b) const;
    float math_sub_rots(float a, float b) const;
    float math_normalize(float a) const;
    float math_add_rots(float a, float b) const;
    float math_sin(float a) const;
    float math_cos(float a) const;
    float math_int_to_float(int v) const;
    int math_float_to_int(float v) const;
    std::uint32_t tween_colour(std::uint32_t from, std::uint32_t to, float t) const;

private:
    struct Snapshot {
        std::int32_t pending = 0;
        std::int16_t tap_timer = 0, tap_window = 0;
        std::uint16_t count = 0;
        std::uint32_t best = 0, levels = 0;
    };
    bool m_pause = true;
    bool m_click = true;
    int m_open_delay = kGcOpenDelay;
    int m_level_number = -2;
    LevelAddresses m_level;
    int m_copy_depth = 0;
    Snapshot m_seen;
    // The freeze the gate entered and is not yet over (its draw included).
    bool m_entered = false;
    // The HUD-open request, for the log: the play ticks, the state last seen, the tick it was asked
    // at, whether a swap set its flag.
    int m_play_ticks = 0;
    int m_request_tick = 0;
    std::string m_request_trace;
    // Records of Ratchet & Clank's own opener refused with the pause on (Going Commando's decider
    // opens the HUD quick select only with the option off).
    std::vector<std::uint32_t> m_refused;
    // The freeze's watchdog: its update ticks, its pictures since the last update, whether the
    // wheel's record opened in it.
    int m_freeze_ticks = 0;
    int m_draws_since_update = 0;
    bool m_record_opened = false;
    bool m_paused_disabled = false;
    std::vector<std::string> m_logged;
    // The spiral.
    enum class Ramp { None, Down, Up };
    WheelOptions m_wheel_options;
    spiral::Wheel m_wheel;
    std::vector<std::string> m_names;
    bool m_armed = false;
    // Whether the stick or the d-pad moved the pointer in this opening.
    bool m_touched = false;
    // The stick's first turns of an opening, in the log.
    static constexpr int kStickLogTurns = 5;
    int m_stick_logged = 0;
    bool m_toggle_released = false;
    bool m_committing = false;
    bool m_cancelled = false;
    Ramp m_ramp = Ramp::None;
    float m_ramp_elapsed = 0.0f;
    float m_stretch = 1.0f;
    bool m_ramp_record = false;
    // The picture's lock: a fresh one for a copy (the tests set the layer anew).
    struct PictureLock {
        std::mutex lock;
        PictureLock() = default;
        PictureLock(const PictureLock&) {}
        PictureLock& operator=(const PictureLock&) { return *this; }
    };
    mutable PictureLock m_picture_lock;
    WheelPicture m_picture;
    void set_stretch(float stretch);
    void ramp_tick();
    void end_ramp(bool ease_back);
    void publish();
    void close_wheel();
    // The glyphs (rac1_spiral.cpp): each icon frame's, captured from its pixels in game memory once
    // they pass glyph.hpp's checks and then kept for the level (the pages go stale in play: the
    // level's HUD set loads once a level, so only a level change drops them).
    struct CachedGlyph {
        int frame = 0;
        int image = 0;  // 0: none yet (the game's own icon is drawn)
        int width = 0, height = 0;
        bool from_menu = false;  // captured in the pause menu, where the pages are certain
        int menu_tried = -1;     // the pause menu (m_menus) it was last tried in
    };
    enum class Capture { Menu, Opening };
    // The level's HUD set from the disc data, and the icon packs; each item's picture, by item
    // and frame, made once a level (attach_glyph).
    hud::HudSet m_hud;
    spiral::IconPacks m_icon_packs;
    struct ItemPicture {
        int image = 0;
        int width = 0, height = 0;
        bool has_pack = false;  // from a pack, or the mod's own glyph: its category and colours
        spiral::PackIcon pack;  // (its pixels are the service's, read as the picture is made and not after)
        std::vector<spiral::Item::Behind> behind;
    };
    std::map<std::pair<int, int>, ItemPicture> m_item_icons;
    void load_level_icons(int level);

    std::vector<ItemProvider> m_item_providers;
    void quick_select_items(std::vector<spiral::Item>& out) const;
    void registered_items(std::vector<spiral::Item>& out) const;
    // The game's menu panel's pictures (look.hpp), made once a level at the wheel's first opening:
    // the effect textures from game memory, the vignette from the disc's HUD set.
    spiral::PanelArt m_panel_art;
    bool m_panel_tried = false;
    int m_openings = 0;
    std::uint32_t m_held_before = 0;  // the pad's held word last tick (the d-pad's own edges)
    void load_panel_art();
    void forget_panel_art();
    std::uint16_t item_icon(std::int32_t id, std::uint16_t fallback) const;
    std::vector<CachedGlyph> m_glyphs;
    int m_menus = 0;             // the pause menus seen this level (a new one after each return to play)
    bool m_in_menu = false;      // the item grid drew since the last tick in play
    CachedGlyph& glyph_entry(int frame);
    int icon_frame(std::uint16_t icon, bool gold) const;
    void capture_glyph(CachedGlyph& entry, std::uint16_t icon, Capture when);
    void attach_glyph(spiral::Item& item);
    void forget_glyphs();
    // The health meter hidden while the wheel shows, and how long it showed for when it was.
    bool m_health_hidden = false;
    bool m_health_logged = false;
    void hide_health(std::uint32_t record);
    void restore_health();

    friend class CopyScope;
};

Shim& shim();

// The copies loaded around a call of copied code (nested calls share the outermost's).
class CopyScope {
public:
    explicit CopyScope(Shim& s) : m_shim(s) {
        if (m_shim.m_copy_depth++ == 0) {
            m_shim.load_copies();
        }
    }
    ~CopyScope() {
        if (--m_shim.m_copy_depth == 0) {
            m_shim.flush_copies();
        }
    }
    CopyScope(const CopyScope&) = delete;
    CopyScope& operator=(const CopyScope&) = delete;

private:
    Shim& m_shim;
};

}  // namespace gc_weapon_wheel::gc

// The copied functions (src/gc/*.c) the layer and the mod call.
extern "C" {
void menu_init_panel_layout(std::uint8_t* panel);
void hud_request_open(void);
int hud_is_open_done(void);
void menu_set_state_word_three(void);
void hud_clear_flag_a(void);
void hud_clear_flag_b(void);
void weapon_menu_init_slots(void);
void UpdateModalState(void);
void menu_set_mode(std::int32_t mode, std::int32_t arg);
void menu_end(void);
int menu_is_state_seven(void);
void menu_advance_state_in_mode_seven(void);
void hud_request_letterbox_bars(void);
int level_update_game_frame_input(void);
void hero_update_button_hold_timers(void);
std::int32_t PadPressedWithin(std::uint32_t mask, std::int32_t window, std::int32_t* out);
void hero_update_hit_streak_effect(void);
void gfx_render_frame_extra_layers(void);
void func_0029CE38(void);

// The layer's buffers and state the copied code reads (gc/shim/common.h names them).
extern unsigned char gc_shim_hero[];
extern unsigned char gc_shim_stats[];
extern unsigned char gc_shim_weapon_table[];
extern unsigned char gc_shim_modal_state[];
extern unsigned char gc_shim_options[];
extern int gc_shim_modal_timer;
extern int gc_shim_modal_counter;
extern int gc_shim_hud_flag_a;
extern int gc_shim_hud_flag_b;
extern int gc_shim_press_window;
extern int gc_shim_input_block;
extern int gc_shim_open_delay_start;
int gc_shim_gate_window(int frames);
// The polyfills the spiral's update calls (rac1_shim.cpp).
int gc_shim_FastDecTimer(void* timer);
int gc_shim_snd_play_from_global_bank(int sound, int, void*);
void gc_shim_item_0x18(void);
int gc_shim_hud_close_element_by_key(int handle);
extern std::uint32_t gc_shim_frame_counter;
}
