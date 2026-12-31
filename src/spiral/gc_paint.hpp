// SPDX-License-Identifier: GPL-3.0-or-later
//
// The Going Commando look's painter (2.0.0; gc_look.hpp, the user's design "Going Commando · quick
// select"): the wheel's frame (wheel.hpp) as quads for a game's overlay, as paint.hpp does for the
// RaC1 look. Each slot an upright cut-corner panel (its fill, its category's wash, its frame, the
// cursor's and the equipped slot's brackets, the XP bar or the tab under it), the band along the
// spiral behind them, the quick select numbers on their pills, the middle panel with its XP bar,
// the pointer; an icon pack's glyph where an item has one. The other icons and the text are the game's
// own: gc_icons and gc_text say where.
// Game-agnostic.
#pragma once

#include <vector>

#include "paint.hpp"
#include "wheel.hpp"

namespace spiral {

// What the middle shows of the pointed-at item: whether it has an ammo line, and its XP (0 to 1;
// below 0 none: no bar). `shown` false: the middle panel alone.
struct GcMiddle {
    bool shown = false;
    bool ammo = false;
    float xp = -1.0f;
    int name_lines = 1;  // the name on one line or wrapped onto two (gc_text)
    float alpha = 1.0f;  // the text's and the bar's (the selection's fade)
};

// The quads of a frame in the Going Commando look, in the order drawn.
std::vector<Quad> paint_gc(const Frame& frame, const GcMiddle& middle);

// Where the game's own icons go: each item slot's icon square (its middle and size in screen
// heights, its opacity), in the order drawn.
std::vector<Icon> gc_icons(const Frame& frame);

// The middle's lines: the name's middle (and its second line's, a name wrapped onto two), the
// ammo's (screen heights, y down), for a block of the name's `name_lines` (1 or 2), the ammo line
// when `ammo`, and the XP bar when `xp`.
struct GcText {
    float name_y = 0;
    float name2_y = 0;
    float ammo_y = 0;
    float bar_y = 0;  // the bar's middle
};
GcText gc_text(const Frame& frame, bool ammo, bool xp, int name_lines = 1);
// How wide a line of the middle may be (design pixels): inside its inner line, with room either side.
constexpr float kGcTextRoom = 150.0f;

// A slot's panel: its middle (screen heights from the screen's middle, y down) and its height
// (screen heights); its width is gc_look::kAspect of it.
struct GcPanel {
    float x = 0, y = 0, height = 0;
};
GcPanel gc_panel(const Frame& frame, const Slot& slot);

}  // namespace spiral
