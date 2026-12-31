/* A glyph's file as pixels: an own part beside the reader, for a mod that has no SVG or PNG reader of
 * its own. It needs nanosvg.h, nanosvgrast.h (zlib licence) and stb_image.h (public domain or MIT) on
 * the include path, and nothing of icon_glyphs.h.
 * Copyright (c) 2026 Henning Berge. SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ICON_GLYPHS_PICTURE_H
#define ICON_GLYPHS_PICTURE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The glyph in `file` (UTF-8; .svg or .png), its longer side `side` pixels, middled on a `side` x
 * `side` square: white, with the shape as its alpha, R G B A, top row first (what OpenRAC's
 * overlay_image_create takes). A path's opacity, or a PNG's alpha, comes through as it is: a drawing
 * in three strengths stays one. `rgba` holds side * side * 4 bytes. Colour it where it is drawn.
 * Returns 1, or 0 for a file that cannot be read or has no shape (then: as if no pack had it). */
int icon_glyphs_picture(const char* file, int side, uint8_t* rgba);

/* The same, and `crop` 0 keeps the room around the shape (icon_glyph.crop): the longer side of the SVG's
 * view box, or of the PNG's whole picture, is `side`, and what is outside it is not drawn. Glyphs with
 * the same view box then lie over each other as they were drawn. `crop` 1 is icon_glyphs_picture. */
int icon_glyphs_picture_crop(const char* file, int side, int crop, uint8_t* rgba);

#ifdef __cplusplus
}
#endif

#endif
