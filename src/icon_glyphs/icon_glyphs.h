/* The icon-glyphs reader: which glyph a mod draws for an item (ICON_GLYPHS.md, format 2 and 1).
 *
 * Copy icon_glyphs.h and icon_glyphs.cpp into a mod. They need C++17 to build and nothing else; what
 * is below is plain C. The reader finds the packs, settles which one counts and says whose it is. It
 * draws nothing: it gives the glyph's file (SVG or PNG), and the mod draws it as it likes.
 *
 *     icon_glyphs_where where = {sizeof where, "rac3", plugins, data};
 *     icon_glyphs* packs = icon_glyphs_open(&where, log_line, NULL);
 *     icon_glyphs_ask ask = {sizeof ask, 39, NULL, 5, "Shock Cannon"};
 *     icon_glyph glyph = {sizeof glyph};
 *     if (icon_glyphs_find(packs, &ask, &glyph)) draw(glyph.file);
 *
 * One thread at a time. Texts are UTF-8 and stay valid until the next icon_glyphs_read or
 * icon_glyphs_close. Structures grow at their end only: set `size`.
 *
 * Copyright (c) 2026 Henning Berge. SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef ICON_GLYPHS_H
#define ICON_GLYPHS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The newest format of icons.json this reader knows. */
#define ICON_GLYPHS_FORMAT 2

typedef struct icon_glyphs icon_glyphs;

/* Where to look. */
typedef struct icon_glyphs_where {
    uint32_t size;
    const char* game;    /* the running game's id: "rac1" (openrac_api.game) */
    const char* plugins; /* the plugins folder (openrac_api.plugins_folder); NULL or "": no mods' packs */
    const char* data;    /* the game's data folder (openrac_api.game_data_dir); NULL: the folder `plugins` is in */
} icon_glyphs_where;

/* What to draw. */
typedef struct icon_glyphs_ask {
    uint32_t size;
    int32_t item;      /* the item's id in the running game; negative: no item */
    const char* thing; /* something that is no item ("bolt"); with an item too: that item's ("ammo"). NULL: the item itself */
    int32_t level;     /* the item's level now, 1 the first; 0: not known, taken as 1 */
    const char* name;  /* the name the game shows for it now; NULL: not known */
} icon_glyphs_ask;

/* The glyph that counts. */
typedef struct icon_glyph {
    uint32_t size;
    const char* file;     /* its path, .svg or .png */
    const char* name;     /* the item's name as the pack gives it; "" none */
    const char* category; /* "weapon", ...; "" none. May be one this reader does not know. */
    const char* pack;     /* the pack's name (its folder's where it has none) */
    const char* from;     /* whose it is: "mod:<id>", or "player:<folder>" */
    const char* author;   /* "" none */
    const char* license;  /* "" none */
    int32_t format;       /* of its pack; 0 for plain files */
    int32_t level;        /* the lowest level this glyph is for (1 when it is for all) */
    int32_t asked;        /* the level asked for, 1 or more: icon_glyphs_hint goes by it */
    const void* entry;    /* for icon_glyphs_hint */
    int32_t crop;         /* 1: draw the shape alone, the room around it cut off. 0: draw the whole view box, so that
                             glyphs with the same one lie over each other (icon_glyphs_picture_crop) */
} icon_glyph;

/* A line for the mod's log. */
typedef void (*icon_glyphs_log)(void* user, const char* line);

/* Reads the packs. Returns NULL only for no `where`, no game or no memory: without a pack it is an
 * empty reader. `log` may be NULL. */
icon_glyphs* icon_glyphs_open(const icon_glyphs_where* where, icon_glyphs_log log, void* user);
void icon_glyphs_close(icon_glyphs* packs);

/* Reads the packs again (at a level's load, say). Returns how many entries there are for the game. */
int icon_glyphs_read(icon_glyphs* packs);

/* The glyph for `ask` into `out` (its `size` set). Returns 1, or 0 when no pack has one. */
int icon_glyphs_find(const icon_glyphs* packs, const icon_glyphs_ask* ask, icon_glyph* out);

/* Whose glyph it is, and whose it stands over, as one line of text for a log, into `out` (`size`
 * bytes, always ended). Returns the whole line's length, 0 when no pack has one. */
int icon_glyphs_who(const icon_glyphs* packs, const icon_glyphs_ask* ask, char* out, uint32_t size);

/* A hint of the glyph's: `key` of the block named `reader` ("spiral-weapon-wheel"); `reader` NULL:
 * of the hints meant for everyone. At the level asked for: a colour may change where the drawing does
 * not. A number or a truth value comes as its text. NULL: not there. */
const char* icon_glyphs_hint(const icon_glyph* glyph, const char* reader, const char* key);

#ifdef __cplusplus
}
#endif

#endif
