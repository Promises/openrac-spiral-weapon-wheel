# Icons for the Spiral Weapon Wheel

The wheel draws each item as a **glyph**: a single-colour shape that the wheel colours itself, by
the item's **category**. Glyphs come in **icon packs**, from other mods and from the player.

![The categories](docs/categories.png)

## New packs: use icon glyphs

The wheel reads **[icon glyphs](https://github.com/Promises/icon-glyphs)**, the common format that any
mod can read and write ([OpenRAC's page about it](https://git.openrac.dev/OpenRAC/OpenRAC/src/branch/develop/sdk/docs/icon-glyphs.md)).
**Put new packs there**, as [ICON_GLYPHS.md](https://github.com/Promises/icon-glyphs/blob/main/ICON_GLYPHS.md)
says: every mod that shows items can then use your drawing, not only this
one. It works in Ratchet & Clank and in Going Commando.

The rest of this page is the wheel's own first format, `spiral-wheel-icons/`. Packs in it go on working.

What the wheel takes from an icon glyphs pack:

| | |
|---|---|
| `glyph`, `levels`, `crop`, `only_if_name` | As the format says. The level is 2 for a gold weapon, and V1 to V4 in Going Commando. A weapon a mod registered (item 1 or 36) counts whatever its `only_if_name` says, because OpenRAC does not tell other mods its name. |
| `category` | Ratchet & Clank: the slot's colour, below. One the wheel does not have (`hands`, `suit`) counts as none. Going Commando: not used, its panels are all blue. |
| `hints`: `colour` | The glyph's colour. In Ratchet & Clank the glyph still turns yellow when pointed at. |
| `hints`: `wrap` | As [below](#long-names-wrap), in Ratchet & Clank. |
| `readers`: `spiral-weapon-wheel` | `wash`, `glyph_color`, `selected_glyph_color` (all `"#RRGGBB"`), over `colour`. |

What lies `behind` a glyph is drawn behind it, in its own colour.

## Which glyph counts

The mod icon-glyphs decides (this mod needs it since 3.0.0), by [its rule](https://github.com/Promises/icon-glyphs/blob/main/ICON_GLYPHS.md#which-glyph-counts),
for both formats alike. From the least to the most:

1. The glyphs of the mod icon-glyphs. The wheel shows them only for an item with no picture at all.
2. The wheel's own glyphs (`assets/glyphs/rac1/`), for an item that no pack has. In Going Commando: the
   game's own icons.
3. The packs of the mods that are **switched on**, in the order of the launcher's list; a later mod goes
   over an earlier one. If one mod has both formats, its `icon-glyphs/` goes over its
   `spiral-wheel-icons/`.
4. `<plugins>/spiral-weapon-wheel/icons/`, the player's place in the first format. An update of the wheel
   replaces this folder, so better use the next.
5. `<data>/icon-glyphs/`, the player's own packs, for every mod that reads them.

The log says whose glyph is shown and what it stands over:

```
icon packs: rac1 item 0x0B level 1: "mine" (player:mine), over "Laser" (mod:laser)
```

A drawing that cannot be read counts as not there. An item with no glyph gets one the mod makes from the
game's own HUD icon (read from the player's disc data, never shipped), or the game's own icon as it is. The
packs are read when a level loads: one you add, change or remove counts from the next level on.

**What became different in 2.1.0 for packs in the first format:**

- A pack whose mod is switched off no longer counts.
- Mods go by the launcher's list, no longer by their folders' names.
- An icon whose drawing is missing is left out, so the pack below it counts.

# The first format

## A pack: `icons.json` and the glyphs

```json
{
  "format": 1,
  "name": "Laser Pistol",
  "author": "A. Modder",
  "license": "CC BY 4.0",
  "icons": [
    {"game": "rac1", "item": "0x24", "glyph": "laser-pistol.svg", "category": "weapon"},
    {"game": "rac1", "item": 10, "glyph": "glyphs/bomb.png", "category": "weapon",
     "wash": "#803030", "glyph_color": "#FFD0D0", "selected_glyph_color": "#FFFFFF",
     "wrap": "Laser-|Pistol"}
  ]
}
```

Pack fields:

| Field | |
|---|---|
| `format` | `1` (required). |
| `name`, `author`, `license` | Shown in the log. Say what others may do with your drawings. |
| `icons` | The list. |

Fields of each icon:

| Field | |
|---|---|
| `game` | The game's id: `rac1`. An icon for another game is ignored by this one. |
| `item` | The item's id: a number (`10`), or hexadecimal as a string (`"0x0A"`, `"0a"`). |
| `glyph` | A file inside the pack's folder: `.svg` (recommended) or `.png`. |
| `category` | Optional: `weapon`, `gold`, `gadget`, `pack`, `head`, `feet` or `item`. Without it, the item's own category is used. |
| `wash`, `glyph_color`, `selected_glyph_color` | Optional `"#RRGGBB"`: your own colours over the category's (the slot's wash; the glyph; the glyph when pointed at). |
| `wrap` | Optional: where the item's name may break onto two lines in the wheel's middle, `|` marking the break. See below. |
| `special` | Instead of `item`, for something the game does not keep as an item (the built-in pack's Zoomerator, Raritanium, Codebot, Premium and Ultra Nanotech). It is kept with the pack but never shown on the wheel. |

A pack in the first format lies in `<plugins>/<your mod>/spiral-wheel-icons/`. A bad icon is left out,
and the log says why. The rest of the pack still counts.

### Long names: `wrap`

The wheel's middle disc is small, and the game draws its text at one fixed size. The wheel tries to
fit the name in this order:

1. the normal font;
2. the small font;
3. a break at a space onto two lines (normal font, then small);
4. the pack's `wrap` hint onto two lines (normal font, then small);
5. the small font, cut short with "…".

The hint is for a long single word, for example `"wrap": "Hydro-|displacer"`:

- The text before the `|`, including any hyphen you write there, ends line 1.
- The hint is used only when the game's name is exactly the hint with the `|` removed and with any
  hyphen written just before it ignored. "Hydro-|displacer" matches "Hydrodisplacer", and
  "Thruster-|Pack" matches "Thruster-Pack".
- A translated or renamed item does not match. It falls back to the steps above, so a hint never
  shows a name that is not the game's.

The built-in pack has hints for Hydrodisplacer, Morph-o-Ray, Map-o-Matic and Thruster-Pack.

### Without `icons.json`

Plain files also work: `<pack>/<game>/<item>.svg` or `.png`, with `<item>` in hexadecimal. For
example, `<plugins>/spiral-weapon-wheel/icons/rac1/0a.svg` replaces the Bomb Glove. These files take
the item's own category and colours.

## Drawing a glyph

- **SVG** (recommended), as the built-in glyphs are drawn: one `<path fill="currentColor" d="..."/>`
  on `viewBox="0 0 256 256"`. The wheel draws it at 256 pixels and crops it to the shape. Only the
  shape counts; the colour comes from the wheel.
- **PNG**: white on transparent. The alpha is the shape. Any size works; 128 px or more square is
  best.

The wheel fits the glyph's larger side to the slot's glyph square (0.64 of the slot's thickness, 0.7
when pointed at). It colours the glyph and adds a dark drop shadow, so draw it flat, without your
own shadow or outline.

## Categories and colours

Each category is one of Ratchet & Clank's menu groups, coloured as the game colours its icons. The
slot is washed with the category's colour (30 %, or 45 % when pointed at), and the glyph is drawn
in its light tint. When the slot is pointed at, it gets a yellow frame and a yellow glyph.

| Category | Wash | Glyph | The game's items |
|---|---|---|---|
| `weapon` | `#6B74D0` | `#AEB6F4` | the Quick Select page's weapons |
| `gold` | `#C49257` | `#EFCFAA` | a weapon whose gold version you own (automatic) |
| `gadget` | `#4FB55C` | `#9BE4A4` | the Quick Select page's hand gadgets |
| `pack` | `#B0AC4E` | `#E7E3A7` | Heli-Pack, Thruster-Pack, Hydro-Pack |
| `head` | `#B48A4E` | `#EBCBA6` | O2 Mask, Sonic Summoner, Pilot's Helmet |
| `feet` | `#AC4C4E` | `#EDA4A6` | Magneboots, Grindboots |
| `item` | `#724DAB` | `#B7A2DF` | Hoverboard, Map-o-Matic, Bolt Grabber, Persuader, ... |

**Gold needs no entries of its own.** A `weapon` whose gold version the player owns is drawn as
`gold`. This uses the game's own flag, the one its pause menu draws the gold icon by. Write
`"category": "gold"` to make an icon always gold.

Only weapons, gold weapons and gadgets normally appear on the wheel. The other categories are there
for completeness and for mods that add items.

## An equipment mod's new item

A weapon a mod registers (`rac1_weapon_register`) takes one of the port's two extension items, 1 or
36. It appears on the wheel when the player owns it and it has an icon (the weapon's `icon`, or its
presentation weapon's) or a glyph. Its HUD icon is usually a retail weapon's, so to give it its own:

1. Ship an [icon glyphs](#new-packs-use-icon-glyphs) pack in your mod's assets folder, with your item's
   number (`"item": "0x24"` for 36) and `only_if_name` with your weapon's name, since another mod may use
   the same number.
2. Give it `"category": "weapon"`, or nothing: a registered weapon is a weapon.
3. A mod with code must copy its assets folder into its package itself, since the SDK's
   `openrac_add_mod` does not. After that call, in `CMakeLists.txt` (`my_mod` is your target):

   ```cmake
   get_target_property(package my_mod OPENRAC_MOD_PACKAGE_DIR)
   file(COPY assets DESTINATION "${package}")
   ```

That is all. No dependency on this mod is needed: without the wheel, the folder is ignored. With a glyph,
your weapon needs no HUD icon to be on the wheel. In Going Commando the same goes for a weapon in one of
the numbers its disc leaves free.

The wheel caps nothing: any number of items, any item id (up to `0xFFFFFFF`), as many spiral loops as it
takes.

## What the wheel does not ship

The built-in glyphs are original drawings, GPL-2.0-or-later (see `assets/glyphs/LICENSE-glyphs`). The mod ships
nothing taken from the game. Its fallback glyphs are made from the player's own disc data while it
runs.
