# Spiral Weapon Wheel

A native mod for [OpenRAC](https://github.com/OpenRAC/OpenRAC)'s ports of Ratchet & Clank and, since
2.0.0, Ratchet & Clank: Going Commando: a weapon wheel in the style of Prey (2017)'s favourites
wheel. Its spiral comes from
[Prey Menu](https://www.nexusmods.com/newvegas/mods/94499) by KerosenileArsonist, a Fallout: New
Vegas mod. Its look is Ratchet & Clank's own menu panels, bent around the spiral. The pause and the
timing come from Going Commando's own quick select, whose decompiled code it runs.

**The mod ships no game-derived art.** Its panels, badges and pointer are drawn by its own code as
it loads. Its glyphs are original drawings by Henning Berge (`assets/glyphs/`, under their own
terms: see below). An item without a drawing gets a glyph made from your own game's disc data
while the mod runs.

**[Watch it in game on YouTube](https://youtu.be/TsFeHlWv1F8)**

![The wheel in game](docs/banner.png)

*The wheel in game on Veldin: the quick select's 1 to 8 on the inner ring, the other weapons and
gadgets spiralling outward, the Bomb Glove picked.*

## Add your own icons

The wheel draws every item as a flat glyph it colours itself, and **any mod can give it glyphs**:
an equipment mod for its new weapon, a texture or icon pack maker for any item, a player for
their own taste. No dependency on this mod is needed; without the wheel the folder is ignored.
[ICONS.md](ICONS.md) has the full spec.

- **Where:** a folder `spiral-wheel-icons/` in your mod's own folder
  (`<plugins>/<your mod>/spiral-wheel-icons/`). Players put theirs in
  `<plugins>/spiral-weapon-wheel/icons/`.
- **What:** an `icons.json` and the glyph files beside it. The smallest pack:

  ```json
  {
    "format": 1,
    "name": "Laser Pistol",
    "author": "A. Modder",
    "license": "CC BY 4.0",
    "icons": [
      {"game": "rac1", "item": "0x24", "glyph": "laser-pistol.svg", "category": "weapon"}
    ]
  }
  ```

  Without an `icons.json`, plain files named by item id also work:
  `<pack>/rac1/0a.svg` (hexadecimal) replaces the Bomb Glove.
- **The glyph:** an SVG with one `<path fill="currentColor" d="..."/>` on
  `viewBox="0 0 256 256"`, flat, with no shadow or outline (the wheel colours it and adds its own
  shadow). A PNG works too: white on transparent, 128 px or more.
- **The item:** `item` is the game's item id, a number or a hex string (`10`, `"0x0A"`). A weapon a
  mod registers takes one of the port's extension items (1 or 36 today); give your icon that id.
- **Colours:** `category` (`weapon`, `gold`, `gadget`, `pack`, `head`, `feet`, `item`) picks the
  slot's wash and the glyph's tint, as the game colours its icons; `wash`, `glyph_color` and
  `selected_glyph_color` (`"#RRGGBB"`) override them. A weapon whose gold version the player owns
  turns gold by itself.
- **Long names:** `"wrap": "Hydro-|displacer"` says where a long single-word name may break onto two
  lines in the wheel's small middle disc (used only when it matches the game's name exactly).
- **Precedence:** the built-in pack, then mods' packs (by folder name), then the player's own; a
  later pack's icon for an item replaces an earlier one, and the log says so. An item no pack
  draws gets a glyph made from your own disc data, else the game's icon.

## What it does

- **Hold Triangle.** The game slows down for a moment, then holds (Going Commando's pause, with no
  freeze dialog and no dimming).
- **The spiral.** Everything you can put on your quick select (the weapons and gadgets of the pause
  menu's Quick Select page) lies on a spiral, twelve to a loop. Your own quick select comes first:
  its items in their numbers' order, 1 on the start angle (12 o'clock), then 2, 3 ... 8 as the
  next slots (an empty quick select slot is skipped, not left as a gap); the others follow (the
  weapons, then the gadgets, then items mods add), on into the next loops. The first push of each
  opening lands on the item in the pushed direction on the first loop. By default the spiral turns
  counter-clockwise and grows outward: the first loop (your quick select's) is the innermost, each
  slot a little further out than the one before, and the later loops may run past the screen's
  edge. Turn the stick around and the pointer goes round and round through the loops. With "Spiral
  motion" *Continuous* (the default) the spiral follows the pointer, as Prey Menu's does: while
  the pointer is on the first loop that loop holds still and shows whole, and past it the ring the
  pointer is in is whole, the 6 slots either side of the pointer at full strength and the ones
  beyond fading out. With *Loop steps* the pointer's whole loop is shown, and the spiral turns to
  the next loop as the pointer crosses into it. Empty slots after the last item complete its loop
  and link it round to the first item, drawn faint, so the spiral reads as one path; there are
  never rings of them inside the first loop. The d-pad steps one item at a time. The settings
  *Clockwise* and *Spiral grows: Inward* (the design's drawing: the first loop outermost, the
  spiral winding in, kept inside the screen) change the direction and the growth.
- **What it shows.** Every slot is a menu panel bent into its sector: scanlines, a khaki frame and
  a white glint, washed in its item's category colour, as the game colours its icons: blue for a
  weapon, orange-tan for a weapon whose gold version you own, green for a gadget (and for mods'
  items, yellow packs, peach head gear, red foot gear, purple other items). Each item's glyph is
  drawn in the category's light tint with a dark drop shadow. The pointed-at slot has the yellow
  "Load Game" frame and a yellow glyph, and is pushed out. Items on
  your quick select carry their number on a small grey badge. The pointed-at item's name and ammo
  are in the round middle panel, in the pause menu's blue. The health meter is hidden while the
  wheel is open (the bolt and ammo counters stay), and comes back as it was.
- **Picking.** Let go of Triangle to equip the pointed-at item. Let go before you have moved the
  pointer and nothing changes (so a double tap's swap stands). Circle closes the wheel without
  picking anything. There is no "None" slot.
- **Double tap Triangle** for the quick swap to your previous weapon, as before.

## In Going Commando (2.0.0)

The same spiral replaces Going Commando's own quick select, in a look of its own after Going
Commando's menus (the user's design "Going Commando · quick select"):

- **Hold Triangle** as in the game: its own pause and timing are kept. The spiral picks; the
  stick and the d-pad turn it, as in Ratchet & Clank.
- **The items.** Your quick select's eight first, on their numbers (an empty slot between two of
  them stays as an empty panel), then every other weapon and gadget you own from the pause menu's
  Weapons and Gadgets pages, in their order. Items only used at their terminals (the
  Electrolyzer, the Infiltrator) and the Items page's (boots, helmets, the Glider) are not on it.
  Fewer than twelve items make one closed ring of twelve, as in Ratchet & Clank.
- **What it shows.** Upright cut-corner panels along the spiral, with a band joining them; the
  quick select's numbers on silver pills; the game's own icons, pale at a weapon's base version
  and coloured once it is upgraded, as the game's Weapons menu draws them; under each weapon its
  experience bar (orange to red while it gains experience, full when it has none left to earn),
  under a gadget a plain tab; a weapon out of ammo on a red panel; the pointed-at item larger,
  pushed out, in a pale frame with brackets; the one in hand in a bright frame. The name, ammo and
  experience are in the middle panel; a long name shrinks or wraps to fit.
- **The picture.** The game's own dimming is drawn under the panels, so they keep their colours;
  the HUD's health band hides while the wheel is open, the ammo panel with it (the bolt counter
  stays), and both come back as it closes.
- **Picking.** Let go of Triangle to equip, as the game does: the item is loaded while you point
  at it, and the pick waits for it.

Going Commando NTSC-U v1.01 and v2.00 and PAL. Tested in game on NTSC-U v2.00; v1.01 and PAL use
the same code at their own addresses (from OpenRAC's release tables) and have not been played.

## Settings

In Going Commando the pause, its slow-down, the hold before it, the toggle mode and the corner
marks are the game's own or not used: those settings show for Ratchet & Clank only.

| Setting | Default | What it does |
|---|---|---|
| Pause while open | on | On, the world holds while the wheel is open. Off, the wheel opens over the running game. |
| Slow-down before pausing | Short | As the wheel opens, the game's time eases down to an eighth of its speed, then the pause holds it, as Prey's wheel does. *Short* is about 0.15 s of game time, *Prey-like* about 0.3 s, *Off* pauses at once. |
| Ease back on close | off | On, the game's time eases back up as the wheel closes, the way it slowed down. |
| Open and close | Hold | *Hold*: let go of Triangle to pick. *Toggle*: the wheel stays up when you let go; press Triangle again to pick. |
| Hold before pausing | A little longer | How long Triangle is held before the wheel opens. *Going Commando* is its own 4 frames, *A little longer* 8 frames (so taps and double taps don't open it), *Longer* 12. On PAL: 3, 7, 10. |
| Size | 1 | 0.5 to 1.5. At 1 the first loop is the design's size as it fits any screen with a margin. With *Spiral grows* Outward the later loops grow past the screen's edge (they are meant to); Inward keeps the design's drawing inside the screen. |
| Start angle | 90 | Where the spiral starts, in degrees counter-clockwise from 3 o'clock (90 is 12 o'clock). |
| Clockwise | off | Which way the spiral turns: off, counter-clockwise (Prey Menu's default); on, clockwise (the design's drawing). |
| Spiral grows | Outward | *Outward* (as 1.0 and 1.1 had it): your quick select's ring is the innermost, the other items spiral further out. *Inward* (the design's drawing): the quick select's ring is outermost, the others spiral in. |
| Spiral motion | Continuous | *Continuous*: the spiral follows the pointer (Prey Menu's way). Outward, the first loop (the quick select's) holds still while the pointer is on it, so all of it shows whole; past it the pointer sits in the middle of the ring, the 6 slots either side whole and fading beyond. *Loop steps*: the pointer's loop is shown whole, and the spiral eases to the next loop as the pointer crosses into it. Changed live. |
| Spiral depth | 0.75 | How far in each slot is from the one before: the design's 11 pixels (of 720) at 0.75 and below, less above it, down to 5 at 1. |
| Panel corner marks | On | The little white L-shaped marks in two corners of each slot (the game's own panel glint). Off: the slots without them. |
| Click sound | off | A sound as the pointer moves to another item (Ratchet & Clank's quick select is silent; this is a stand-in). |

## Requirements

**An OpenRAC launcher with mod interface 1.41.** Until a stable launcher has it, that is the
launcher's dev channel, in a build made after #865 was merged (26 November 2026). The mod needs,
all merged into OpenRAC's develop but in no release yet:

- the overlay pictures and the layer under the HUD (interface 1.41):
  [OpenRAC#865](https://github.com/OpenRAC/OpenRAC/pull/865);
- the hook points `rac1.level.update_play`, `rac1.freeze.update` and `rac1.freeze.draw`:
  [OpenRAC#863](https://github.com/OpenRAC/OpenRAC/pull/863);
- and, so the Field of View stays as it is while the world holds,
  [OpenRAC#862](https://github.com/OpenRAC/OpenRAC/pull/862).

**In Going Commando** the mod needs the hook points `rac2.hud.quick_select.init`, `.update` and
`.draw`, merged into OpenRAC's develop in
[OpenRAC#1380](https://git.openrac.dev/OpenRAC/OpenRAC/pulls/1380) (19 December 2026), in no
release yet: the launcher's dev channel in a build made after that.

A game without them refuses the mod and says why. `sdk.lock` pins the SDK of OpenRAC's develop at
the commit that merged #1380 (`48d084073`, mod interface 1.43), until an SDK release has it.

Ratchet & Clank PAL and NTSC-U; Going Commando NTSC-U (v1.01, v2.00) and PAL.

## Compatibility

- **Weapon Wheel Pause** (`weapon-wheel-pause`, Going Commando's quick select) conflicts, because both
  replace the quick select; the manifest says so. Any other mod that replaces the quick select (such
  as the delisted `pause-weapon-wheel`) does too: use one of them at a time. The mod hub skips a
  version that names a mod it does not list, so the manifest only names listed ones.
- **Gadget Quick Use** has not been tested together with this mod. It reads Triangle at pads,
  faucets and the Swingshot.
- **Enhanced Movement**: while the world holds, the camera does not move.

## How it works

### Going Commando (`src/rac2/`, `src/spiral/gc_*`)

The game keeps its own quick select: its pause (modal state 7), the opening, its timing and the
closing of its HUD record. Three hook points take the record's functions:

- `rac2.hud.quick_select.init`: the game's init, then the spiral opens with the items.
- `rac2.hud.quick_select.update`: the game's update runs with the stick and the d-pad hidden from
  it, so it only opens, times and closes the record; the spiral reads the pad, loads the pointed-at
  item's class into the cache as the game does, and equips the pick as the record closes (the
  hero's pending item and the game's use counts). The game's own ring stays down.
- `rac2.hud.quick_select.draw`: in place of the game's: the items' icons (the game's HUD icons,
  tinted with the game's version colour) and the middle's text (the game's small font, scaled where
  the disc has the scaled print). The panels are the mod's overlay's, under the HUD
  (`src/spiral/gc_paint.*`, from `gc_look.hpp`'s values, read off the design).

The game's black tint over the whole screen (its "letterbox" level, which would darken the panels
too) is kept at 0 while the spiral is open and drawn by the mod under its panels instead; the HUD's
health band (a fade widget the pause keeps up) is hidden by its shown word and restored as the
record closes. Every address is per disc, from OpenRAC's release names, and goes through the port's
relocation.

### Ratchet & Clank

- **The pause** is Going Commando weapon wheel's, unchanged:
  - Going Commando's quick select gate and mode 7, copied from
    [rac2-decomp](https://github.com/OpenRAC/rac2-decomp) into `src/gc/`;
  - run on Ratchet & Clank by a translation layer (`src/gc/rac1_shim.*`) in its freeze mode, through
    the three hook points;
  - with its hold before the pause, its double tap (the double tap's timers also run in the pause),
    its 50/60 Hz scaling and its watchdogs.
  - [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) lists every file and line copied.
- **The wheel** replaces the quick select's update and draw (`src/gc/rac1_spiral.cpp`):
  - It keeps their frame: the fades, the pick as Triangle is let go, the usage statistics, item
    0x18's rule.
  - In place of the eight-slot ring, it uses the spiral (`src/spiral/`, game-agnostic). Its pointer
    is ported from Prey Menu's menu and scripts:
    - the pointer's angle grows by the stick's turn;
    - the spiral wraps through blank slots (Prey Menu's "None" slot, before the first item, is a
      blank here);
    - each slot's angle.
  - Its look is the design's (`src/spiral/look.hpp`): a continuous spiral, the pointer's loop's
    first slot 284 pixels out (of 720), each slot after it 11 further in; a panel 0.33 of its
    radius thick across 25.2 of its 30 degrees, its glyph 0.64 of the thickness (0.7 selected); the
    4 slots before the twelve shown whole and the 3 after them at 55, 42, 30, 22 % and 50, 32,
    18 %; an empty slot among the twelve at 60 %. *Continuous*: the twelve are the pointer's 6
    before it and 5 after it, so every slot's radius and opacity follow the pointer's distance
    from it. *Loop steps*: the twelve are the pointer's loop; when the pointer moves into another
    loop, the spiral eases there (0.06 s), turning the way the pointer went. That is *Inward*,
    the design's drawing, held inside the screen. *Outward* (the default) mirrors the radii (the
    shown ring's first slot 163 out, its last 284) and grows on past the screen's edge with no cap;
    nothing is drawn inside 130 (the middle disc). Its *Continuous* holds the first loop still while
    the pointer is on the first loop and then keeps the pointer 6 into the ring, so the ring shown
    and the 6 slots either side of the pointer are whole, fading over the 6 beyond. The blanks are
    drawn only where they link the last item, when it shows, on round to item 0: never a ring of
    them inside item 0.
  - The panel is Ratchet & Clank's own menu panel, as its pause menu draws one
    (`render_level_effects_and_screen_sprites`, `draw_menu_flashing_panel`): an opaque fill
    (#080810), the vignette (HUD icon 0xE99E frame 7, from the disc's HUD set), the category's
    wash, the scanlines (effect texture 0x1C: a period of 4/3 game lines, half lit, by the screen's
    rows, for NTSC's 416 lines or PAL's 448), a flash of static now and then (effect texture 0x1A,
    added: a 1 in 2000 chance a frame for each panel, 32 frames up, 64 held, 32 down, the noise at
    a random place each frame), and the glint (effect texture 0x19: the L-shaped corners). The
    frame keeps the design's four strokes, coloured from the game's frame bevel's grey ramp times
    its menu light. The effect textures are read from game memory where the level keeps them
    (`GetEffectTex`: `effect_texture_definitions`, `level_texture_payload_address`), checked, and
    made into overlay pictures once a level; nothing of them is kept or shipped. One that cannot be
    read leaves its layer to 1.3.0's stand-in. On a bent panel each picture's left is the panel's
    counter-clockwise side and its top the outer edge, as a panel at the top of the wheel shows
    them. The round middle is the same panel (the design fills it as it fills the slots), drawn in
    horizontal strips: the fill, the vignette over its square, its own flash, the scanlines, and
    the glint's L-shaped corners on the square inside the disc. (For texture packs later: these
    pictures' pack names, not checked, would be FX 0x1C `fa139b1915195658`, 0x19
    `8f4a889914807b06`, 0x1A `b009544753f22975`, HUD 0xE99E/7 `bcf76d4d5ee38a4f`.)
  - The painter (`src/spiral/paint.cpp`) draws it all as quads of four pictures it makes as the
    mod loads (the scanlines, white, the badge, the pointer) and the glyphs: the panels in strips
    of a few degrees, the frame's four strokes centred on each edge, widest first.
- **The order** (1.4.6): the game's quick select first, in its numbers' order: quick select 1 at
  index 0 (on the start angle), 2 at index 1, and so on. An empty quick select slot is skipped
  (the next number takes its place), so there are no gaps. Then the rest in the providers' order:
  the Quick Select page's weapons grid, its gadgets grid, the registered items, other providers'.
  1.0.3 to 1.4.5 put each quick select item at the first loop's slot nearest its direction on the
  game's ring instead; with the slots growing per slot, the late ones read as an outer ring, so
  that was dropped. The wheel opens on the item in hand; the first push of an opening points at the first
  loop's slot in the stick's direction (onto the nearest item if that slot has none); after it the
  stick turns the pointer as Prey Menu's does, and the d-pad steps through the items in index
  order.
- **The glyphs** come from icon packs ([ICONS.md](ICONS.md) is the guide for making one). The
  mod's own glyphs are a pack (`assets/glyphs/rac1/`: 38 original SVG drawings and their
  `icons.json`), read by the same loader as any other. Packs from other mods
  (`<plugins>/<mod>/spiral-wheel-icons/`) and the player's own (`<plugins>/spiral-weapon-wheel/icons/`)
  come after it, and a later pack's icon replaces an earlier one, with a line in the log. An SVG is
  drawn at 256 pixels (nanosvg) and cropped to its shape. A PNG's alpha is the shape. The wheel
  colours each glyph by its category, the game's own grouping: the Quick Select page's weapons and
  hand gadgets; the pause menu's pack, head and foot grids; other items. A pack may name its own
  category and colours. A weapon whose gold version the player owns is gold:
  `gold_weapon_purchased`, the flag the pause menu draws the gold icon by
  (`games/rac1/decomp src/game/ui/pause.c:2977`).
- **An item no pack draws** (a weapon a mod registered, without an icon of its own) gets a glyph
  made from the item's HUD icon. The mod reads that icon itself from the player's disc data: the
  level's `data.bin` under the port's `game_data_dir`, the HUD header and its banks 0 and 1,
  decompressed by the mod's own WAD reader (`src/rac1/`). It never reads the game's copy, which is
  only there while the pause menu is open. The glyph is keyed in the icon's palette: its ground is
  saturated colour and its glyph near-neutral grey, so each palette entry's coverage follows its
  chroma, and the icon's anti-aliased edge stays. Every decode is checked before use. Without the
  disc data, the glyph comes from game memory, as 1.1.2's did, with its checks; otherwise the
  game's own icon is drawn. The log says, once a level, where each item's icon came from.
- **The items** are those of the pause menu's Quick Select page: the owned items of its weapons
  grid (15 cells), then of its hand gadgets grid (6 cells), read from the game's own tables
  (`pause_item_candidate_entries`, `pause_hand_gadget_cells`), shown and assigned when owned as the
  page does (`draw_menu_item_grid`, `update_menu_item_slots`). Nothing of the Items page. After
  them comes a weapon an equipment mod registered: the port's extension items (today 1 and 36),
  when owned and with an icon in their definition (`item_defs` +0x38, which the port sets), as the
  port's own quick select lists them. Each item's HUD icon is its definition's. Both are item
  providers. Another one (a later SDK's list of items) is one more provider, with no change to the
  wheel. Nothing is capped: any number of items, any item ids, as many loops as it takes.
- **The pictures** (the panels and the glyphs) are drawn under the game's HUD by the mod's overlay
  (interface 1.41). The text, and any icon drawn as the game's sprite, are drawn on top, through
  the game's own HUD calls. The game draws all three of its fonts 16 units a glyph; the middle's
  lines (a gold weapon's label, the name, the ammo) are such lines 6 apart (the design's gap),
  centred in the disc as one block, each fitted to the disc's chord at it by the game's own measure
  (`measure_text_width_regular`, `_small`: units of the 512-wide 2D, 384 a screen height). The name
  takes the normal font, else the small one, else wraps at a word onto two lines (normal, else
  small), and is cut with "..." only as a last resort; the ammo the large font where it fits. A gold
  weapon's label is the game's own word for it (its gold name less its name: "Gold") in the gold
  tint. The log has, once an opening, each name's measure and the room it had. The name and ammo are drawn the name and ammo over a dark copy a unit down and right (as
  the game shadows its own text).
- **The health meter** (its HUD record: slot 1, id 0x7535) is closed on every tick the wheel shows,
  from its first: Ratchet & Clank's own Triangle shows it on each press (`hero_update_transitions`).
  When the wheel closes, whichever way, it is shown again as that press shows it, for
  `scale_ticks(0xB4)` (3 seconds). Going Commando's pause also shows it; the mod leaves that out.
- **The slow-down** uses the port's slow motion (`time_stretch`). The game's time scale goes down
  evenly from 1 to an eighth over the setting's length, then Going Commando's pause begins.

### Where each behaviour comes from

| Behaviour | From |
|---|---|
| The spiral: 12 a loop, the pointer turning with the stick, the wrap, the settings | Prey Menu's scripts and menu |
| The look: menu panels on a continuous spiral, the washes, frames, glints, badges, the pointer, the middle panel, the fades either side | the user's design, after Ratchet & Clank's menus |
| What the Quick Select page can assign, like Prey's favourites | the mod's own choice; the rule is the game's |
| The quick select first in its numbers' order, empty slots skipped; the first push on the first loop | the mod's own choice (the user's) |
| The glyphs: original drawings, in an icon pack any mod can add to | the user's drawings and choice |
| The categories' colours | the game's own icon grounds (sampled by the user); weapon and gadget the design's |
| Glyphs for items without a drawing, from the player's own disc data, keyed in the palette | the mod's own, from the HUD format (OpenRAC, after ReRAC) and the decompilation |
| The health meter hidden while open | Prey hides its HUD; the mod's own way |
| Nothing picked until the pointer moved | Going Commando (its quick select opens on nothing) |
| The quick select's items marked with their number, as Prey Menu marks hotkeys | the mod's own choice |
| The slow-down, then the pause | Prey's wheel as seen in its footage; the ramp is the mod's own (Prey's time scaler eases to a target over a duration) |
| The pause, the hold before it, the double tap, the fades, the pick on release | Going Commando, from its decompilation |
| The stick's rest (0.5) and the wait for it before the stick picks | Going Commando |
| The d-pad stepping one slot, Circle cancelling, the toggle mode's second press | the mod's own choice |
| No background blur | not done (no blur in the port's API) |

## The log

The game's log (`openrac-rac1-*.log`, lines `[mod spiral-weapon-wheel]`) shows:

- at load and in each level, whether the hook points, the quick select's functions and the
  pictures were found;
- one line per Triangle press, giving why the wheel did not open or the trace of the hold;
- in each level, where its HUD set came from (the disc data, or not), the icon packs read (their
  name, author, licence and icons), each icon a later pack takes over, a pack's problems, and,
  once, where each item's icon came from;
- at each opening, the items on the spiral in order; the stick's first turns (as read, its
  direction, the slot); and the pick ("picked item 0x.. (name), equipped 0x..") or "cancelled";
- one line per double-tap swap;
- a warning if the pause ever had to be ended by its watchdog.

## Behaviours and their tests

Every behaviour the wheel has had, from the Going Commando port to now. Each one is a named check
in `spiral_weapon_wheel_test --regressions` (ctest: `regressions`), so a refactor that drops one
fails by name.

| Behaviour | Since | Check |
|---|---|---|
| Hold before pausing (Going Commando's 4 frames, 8, 12; PAL scaled) | 1.0.6 | `test_open_delay_setting`, `test_hold_timing` |
| Double-tap quick swap, also in the pause | GC base | `test_taps`, `test_natural_double_tap`, `test_quick_swap`, `test_wheel_picks_then_double_tap` |
| The gate's 8-tick block (no open within 8 ticks of a game mode change) and its other conditions | GC base | `test_gate_conditions` |
| Stick selection, the first push pointing absolutely at the first loop | 1.1.0 | `test_stick_points_where_it_is_pushed` |
| The stick's arming (rest or countdown) | GC base | `test_arming` |
| A release before moving picks nothing; Circle cancels; the fades | 1.1.0 / GC base | `test_fades_and_commit` |
| The d-pad steps one slot, in both motions, paused, from the held word's edges too | 1.0.0 (fixed 1.4.3) | `regression_dpad` |
| The first push lands on an item, never an empty slot; the d-pad skips empty slots; ties go to items | 1.4.4 | `regression_first_push`, `regression_dpad_skips`, `regression_ties_to_items` |
| Hold vs Toggle | 1.0.0 | `test_toggle` |
| The items: the Quick Select page's only, plus registered and provided items | 1.0.2 / 1.4.0 | `test_items`, `test_many_items` |
| The quick select first, in its numbers' order from index 0, empty quick select slots skipped, the rest after (replaces 1.0.3's ring directions) | 1.4.6 | `regression_quick_select_order` |
| The defaults: counter-clockwise, Outward, Continuous; Size 0.5 to 1.5 | 1.4.5 | `regression_defaults` |
| The first loop whole: all 8 of the quick select at full when the wheel opens on any of them, 6 either side of the pointer whole, blanks only linking the last item round (Outward, Continuous) | 1.4.5 | `regression_ring_whole` |
| No "None" | 1.1.0 | `regression_no_none` |
| Fewer items than a loop: one closed ring of 12 at one radius, the blanks as empty panels (never selected, no icon, no number) | 1.6.0 | `regression_closed_ring` |
| Panel corner marks: on by default, switched live | 1.6.0 | `regression_corner_marks` |
| Exactly 12 items: the same closed ring (no blanks, the stick's path 12 places); the spiral from 13 | 1.6.1 | `regression_full_ring` |
| The middle's text inside the disc: a line too wide at its place is drawn smaller (down to 0.6), glyph by glyph from the game's font, else cut; the large font (the ammo) measured as itself | 1.6.2 | `test_centre_text_scaled` |
| The selection through the loops | 1.0.0 | `test_spiral_selection` |
| Health orbs hidden and restored on every path | 1.1.1 | `test_health_hidden` |
| The slow-down ramp and "Ease back on close" | 1.0.x | `test_slow_down` |
| The click sound, the draw, the game-sprite fallback, the badges, the fonts | 1.0.0 to 1.4.2 | `test_draw` |
| The watchdogs | GC port | `test_watchdog_update_bypassed`, `test_watchdog_record_never_opens` |
| The paused path and its refusals | GC port | `test_paused_path`, `test_unavailable_paused_open` |
| Pause while open off (unpaused) | 1.0.0 | `test_fades_and_commit` |
| The double-tap log | 1.0.x | `test_double_tap_logs` |
| Start angle, direction, size, depth, motion, growth | 1.0.0 to 1.4.3 | `regression_settings` |
| Gold detection, the icon packs, the disc's HUD set | 1.1.0 / 1.3.0 | `test_icon_sources` |
| Glyphs from memory without disc data, checked | 1.1.2 | `test_glyph_capture` |
| The gold label, the middle's text fit and wrap hints | 1.4.1 to 1.4.3 | `test_gold_label`, `test_text_fit` |
| The panel textures | 1.4.0 | `test_panel_art` |
| The logging | 1.0.0 | `regression_logging` |
| PAL and NTSC | 1.0.0 | `regression_pal_ntsc` |
| The relocated game mode; frames and ticks at 50/60 Hz; the pad history | GC port | `test_relocated_game_mode`, `test_frames_and_ticks`, `test_pad_history_and_press_window` |

The geometry and the painter have their own tests in `src/spiral_test.cpp`: the fit on the screen
(inward), the links, outward growth past the screen (`test_outward`), the ring whole and the
linking blanks for 14, 23, 30 and 35 items (`test_full_ring`), both motions, the panel. ctest's
`release_guard_trips` checks that the release guard fails on a manifest with a debug setting.

## Remove before release

Temporary things (a test setting, say) must not ship. A tag's build fails while one is still there:
its CI runs `tools/no_debug_settings.cmake` as a test, which fails on a manifest setting named
`debug_...` (`-DSPIRAL_RELEASE=ON` runs it locally), and `regression_defaults` checks the same on
every build. There are none now: 1.5.0 removed 1.4.5's "Debug: preview (temporary)".

## Build

```sh
python3 tools/fetch_sdk.py          # the SDK sdk.lock pins, into .sdk/
cmake -S . -B build -G Ninja
cmake --build build && ctest --test-dir build
python3 .sdk/openrac-mod-sdk-*/tools/package_mod.py build/package/spiral_weapon_wheel
```

The tests:

- `src/spiral_test.cpp` checks the spiral against Prey Menu's own formulas, written out as its XML
  evaluates them, over millions of pointer angles. It covers both directions, start angles, depths
  and item counts, plus the stick and the opening. It checks the look against the design's values:
  each slot's radius, opacity, push, glyph and badge places, the fades either side, both spiral
  motions (following the pointer with no snap at a loop's end; the turn to another loop both ways;
  switched while open), the depth's step; and the painter's quads (the washes, the
  yellow frame, the glyphs' colours, sizes and shadows, the badges, the pointer) and its pictures.
- `src/spiral_weapon_wheel_test.cpp` runs the layer, the copied code and the wheel on a fake game:
  - the items offered (none of the Items page), the selection through the loops, the d-pad and the picks (an item, item 0x18,
    a blank, the item in hand, Circle, a release before moving);
  - the icons' sources: the built-in pack, a mod's pack and the player's file over it, a pack's
    category and colours, a gold weapon, an equipment mod's item 36 from the disc data (a synthetic
    data file), the packs read again only at a level's load;
  - the glyphs from game memory when there is no disc data (synthetic icons only: no game pixels in
    the tests): their capture with the pages made stale after it (kept) and before it (rejected
    with the reason, the game's sprite), the pause menu's capture and a level change; the health
    meter hidden and restored on every way out;
  - the toggle mode and the draw (the slots' glyphs, the badges' numbers in the small font, the
    name and ammo in the normal and large fonts over their shadow, in the menu's blue);
  - the slow-down into the pause and the ease back;
  - the pause from the hold to the release, the gate's conditions, taps, double taps and holds at
    each "Hold before pausing", 50/60 Hz, and the watchdogs.
- The Going Commando layer (`src/rac2/`) has no fake-game test yet: it was checked in game on
  NTSC-U v2.00 (scripted runs and play), the shared spiral and its painter by the tests above.
- `src/icons_test.cpp`: the WAD reader, a level's HUD set from a synthetic data file, the JSON
  reader, icon packs (ICONS.md's example, bad entries, plain files, the order they count in, the
  pictures kept until a file changes), and the mod's own pack through the same loader: all 38
  drawings drawn, each at its category.

## Credits

- **Prey Menu** by **KerosenileArsonist** (<https://www.nexusmods.com/newvegas/mods/94499>): the
  spiral's design, used with credit as its Nexus permissions ask. (Up to 1.1.2 the wheel also used
  its art; since 1.2.0 the mod ships none.)
- **Going Commando's code**: [rac2-decomp](https://github.com/OpenRAC/rac2-decomp) (Kryštof
  "Lynder063" Malinda and its contributors; earlier llesieur99).
- **Ratchet & Clank's**: [OpenRAC](https://github.com/OpenRAC/OpenRAC)'s decompilations and the
  OpenRAC mod SDK.
- **The glyphs**: original drawings by **Henning Berge**.
- **nanosvg** by Mikko Mononen (zlib licence): draws the SVG glyphs. **stb_image** by Sean Barrett
  (public domain or MIT): reads PNG glyphs.
- **The HUD and WAD formats**: OpenRAC's readers, after [ReRAC](https://github.com/re-rac/rerac)
  (ISC).
- Prey's wheel was studied through [Chairloader](https://github.com/thelivingdiamond/Chairloader)'s
  headers. Nothing of Prey's is copied.

## License

- **The code** is under the GNU General Public License version 3 ([LICENSE](LICENSE)). The files
  copied from rac2-decomp, and `src/gc/rac1_spiral.cpp`, are GPL-3.0-only. The mod's own files are
  GPL-3.0-or-later.
- **The glyphs** (`assets/glyphs/`) are original drawings by Henning Berge, under the GNU General
  Public License version 2 or any later version (GPL-2.0-or-later, `assets/glyphs/LICENSE-glyphs`).
  Nothing in
  the mod is taken from the game: no game-derived art is shipped. `docs/wheel.png` and
  `docs/categories.png` are drawn by the mod's own code with these glyphs; `docs/icon.png` (the hub
  icon) is Henning Berge's own design, made with them.
- **`docs/banner.png`** is a screenshot of the mod running in the game, used as the mod hub's banner.
  It is only in the repository for the hub listing: it is **not** part of the mod's package.
- [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) has the details. The package carries it as
  `LICENSE.THIRD_PARTY_NOTICES.md`.

Ratchet & Clank and Ratchet & Clank: Going Commando are trademarks of Sony Interactive
Entertainment, developed by Insomniac Games. Prey is a trademark of ZeniMax Media. This mod is not
affiliated with or endorsed by any of them, and contains none of their code or assets.
