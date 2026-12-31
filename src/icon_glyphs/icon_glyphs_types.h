/* Icon glyphs (ICON_GLYPHS.md): a question and its answer, the same for the reader (icon_glyphs.h) and for the
 * core mod's service (icon_glyphs_service.h). Texts are UTF-8. Structures grow at their end only: set `size`.
 * Copyright (c) 2026 Henning Berge. SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef ICON_GLYPHS_TYPES_H
#define ICON_GLYPHS_TYPES_H

#include <stdint.h>

/* What to draw. */
typedef struct icon_glyphs_ask {
    uint32_t size;
    int32_t item;      /* the item's id in the running game; negative: no item */
    const char* thing; /* something that is no item ("bolt"); with an item too: that item's ("ammo"). NULL: the item itself */
    int32_t level;     /* the item's level now, 1 the first; 0: not known, taken as 1 */
    const char* name;  /* the name the game shows for it now, in the game's own bytes; NULL: not known */
    int32_t skip;      /* 0: the glyph that counts; 1: the one below it, and so on: for a drawing that cannot be
                          read. Smaller structures ask for 0 */
    const char* caller; /* whose own drawings count too (icon_glyphs_fallback); NULL: nobody's */
} icon_glyphs_ask;

/* The glyph that counts. */
typedef struct icon_glyph {
    uint32_t size;
    const char* file;     /* its path, .svg or .png */
    const char* name;     /* the item's name as the pack gives it; "" none */
    const char* category; /* "weapon", ...; "" none. May be one this reader does not know. */
    const char* pack;     /* the pack's name (its folder's where it has none) */
    const char* from;     /* whose it is: "mod:<id>", "player:<folder>", or "own:<caller>" */
    const char* author;   /* "" none */
    const char* license;  /* "" none */
    int32_t format;       /* of its pack; 0 for plain files */
    int32_t level;        /* the lowest level this glyph is for (1 when it is for all) */
    int32_t asked;        /* the level asked for, 1 or more: icon_glyphs_hint goes by it */
    const void* entry;    /* for icon_glyphs_hint */
    int32_t crop;         /* 1: draw the shape alone, the room around it cut off. 0: draw the whole view box, so that
                             glyphs with the same one lie over each other (icon_glyphs_picture_crop) */
    int32_t base;         /* 1: from a base pack, which only fills gaps: a mod that has a picture of its own for the
                             item may prefer that */
    int32_t layers;       /* how many drawings lie behind it (icon_glyphs_behind). With any, `crop` is 0 */
} icon_glyph;

/* A drawing that lies behind a glyph. */
typedef struct icon_glyph_layer {
    uint32_t size;
    const char* file;   /* its path */
    const char* colour; /* the colour it is meant to have, "#RRGGBB"; "" none */
} icon_glyph_layer;

#endif
