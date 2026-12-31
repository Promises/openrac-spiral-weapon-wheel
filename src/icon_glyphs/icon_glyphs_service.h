/* The service of the core mod "icon-glyphs": which glyph counts for an item, and its picture (ICON_GLYPHS.md).
 *
 * Copy this file and icon_glyphs_types.h into a mod, nothing else. The core mod reads the packs, once for all.
 * Ask for the service when every mod has loaded (interface 1.42), and keep it:
 *
 *     static const icon_glyphs_service* glyphs;
 *     mod.on_mods_loaded([&mod] { glyphs = mod.service<icon_glyphs_service>(ICON_GLYPHS_SERVICE, 1); });
 *
 * A mod that cannot do without it has "requires": [{"id": "icon-glyphs", "version": ">=1.0.0"}] in its manifest;
 * one that can has "load": {"after": ["icon-glyphs"]} and uses its own pictures while `glyphs` is null.
 *
 * On the game's thread only. What a call gives stays valid until generation() changes.
 * Copyright (c) 2026 Henning Berge. SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef ICON_GLYPHS_SERVICE_H
#define ICON_GLYPHS_SERVICE_H

#include <stdint.h>

#include "icon_glyphs_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ICON_GLYPHS_SERVICE "icon-glyphs/glyphs"

/* A drawing as pixels: white, its strength as the alpha, R G B A, top row first (what OpenRAC's
 * overlay_image_create takes). Colour it where it is drawn. */
typedef struct icon_glyphs_pixels {
    uint32_t size;
    int32_t width, height; /* cut to the shape, a pixel of room around it; with icon_glyph.crop 0 the whole view box
                              in the middle of a square */
    const uint8_t* rgba;
} icon_glyphs_pixels;

/* In every call `ask->caller` is the asking mod's own id: it lets its own drawings count (add_fallback). */
typedef struct icon_glyphs_service {
    uint32_t size;

    /* A number that changes when the packs are read again (another level has loaded, a mod added its drawings):
     * what was given before is gone then, so ask again. */
    uint32_t (*generation)(void);

    /* The glyph that counts, into `out` (its `size` set). Returns 1, or 0 when nobody has one. It says nothing on
     * whether the drawing can be read: picture does. */
    int (*find)(const icon_glyphs_ask* ask, icon_glyph* out);

    /* The glyph that counts and can be drawn, into `glyph` (may be NULL), and its pixels into `out`. `side`: how many
     * pixels the longer side of its view box is drawn at, 1 to 1024 (a PNG that is cropped keeps its own size).
     * `layer`: -1 the glyph itself, 0 and up what lies behind it (glyph->layers of them, the lowest first).
     * One that cannot be drawn is skipped, with a line in the log. The first call for a drawing takes some
     * milliseconds, so make them one a frame or while a level loads. Returns 1, or 0 for none. */
    int (*picture)(const icon_glyphs_ask* ask, int side, int layer, icon_glyph* glyph, icon_glyphs_pixels* out);

    /* icon_glyphs.h's: a drawing behind a glyph, a hint of it, and whose it is as a line for a log. */
    int (*behind)(const icon_glyph* glyph, int index, icon_glyph_layer* out);
    const char* (*hint)(const icon_glyph* glyph, const char* reader, const char* key);
    int (*who)(const icon_glyphs_ask* ask, char* out, uint32_t size);

    /* The mod's own drawings, for the questions of `caller` alone: the pack in `folder` (an absolute path), over the
     * base packs and under all others. Once, when every mod has loaded. Returns how many it has for the game. */
    int (*add_fallback)(const char* caller, const char* folder);
} icon_glyphs_service;

#ifdef __cplusplus
}
#endif

#endif
