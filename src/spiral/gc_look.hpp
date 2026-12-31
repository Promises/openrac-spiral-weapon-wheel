// SPDX-License-Identifier: GPL-3.0-or-later
//
// The Going Commando look (2.0.0, Ratchet & Clank: Going Commando): the user's design "Going
// Commando · quick select" and its rules ("Going Commando · helper rules"). The spiral is the
// RaC1 wheel's (look.hpp: 12 a loop, 30 degrees a slot, 11 pixels a step, the quick select's ring
// innermost from 163 to 284, fading over 6 slots either side); the painter differs: each slot is
// Going Commando's upright cut-corner panel, with a double-line band along the spiral behind them.
// Sizes are the design's pixels at 1280 x 720, its colours its hex values, all read off its SVG.
// Game-agnostic: gc_paint.hpp turns them into quads.
#pragma once

#include "look.hpp"

namespace spiral::gc_look {

using look::Rgb;

// A slot's panel: upright, 1.3 : 1, its height 0.30 of its radius (the unpushed one), its corners
// cut at 45 degrees by 0.24 of its height. The cursor's panel is 14 % larger (and pushed out 10,
// look::kPush).
constexpr float kHeight = 0.30f;
constexpr float kAspect = 1.30f;
constexpr float kCut = 0.24f;
constexpr float kCursorGrow = 1.14f;

// The frame: a stroke centred on the panel's outline, 0.075 of its height (the cursor's 0.113).
constexpr float kFrame = 0.075f;
constexpr float kFrameCursor = 0.113f;
// The brackets inside the cursor's and the equipped slot's frame: either side, from 0.26 in at
// 0.20 and 0.80 down to 0.142 in at 0.30 and 0.70 (a fraction of the height each), 0.059 wide
// (the cursor's 0.068).
constexpr float kBracketOuterX = 0.142f, kBracketInnerX = 0.26f;
constexpr float kBracketTop = 0.20f, kBracketKnee = 0.30f;
constexpr float kBracket = 0.059f, kBracketCursor = 0.068f;

// The bar under the panel (a weapon's XP, a gadget's tab): along the bottom flat, 0.10 of the
// height tall, its bottom 0.06 below the panel's; a 1 pixel #0D273C edge. The XP fill 1.5 in from
// each edge, its length the XP's fraction.
constexpr float kBarHeight = 0.10f, kBarBelow = 0.06f, kBarEdge = 1.0f, kBarInset = 1.5f;

// The icon: 0.70 of the height square, 0.04 of it above the panel's middle.
constexpr float kIcon = 0.70f, kIconUp = 0.04f;
// An icon pack's glyph in its place: its larger side as large as the game's symbols are inside their
// icons. Its colour is its item's version's, the game's; this (the base version's) without one.
constexpr float kPackGlyph = 0.63f;
constexpr Rgb kPackGlyphColour = {0xAE, 0xEE, 0xEE};

// The pill (a quick select number): 24 x 18, round ends of 8, graded #F4F6F7 to #9AA3A8 top to
// bottom, a 2 wide #16222A edge, its middle 4 in from the panel's right and 2 below its top; the
// number in #1A2329.
constexpr float kPillWidth = 24.0f, kPillHeight = 18.0f, kPillRound = 8.0f, kPillEdge = 2.0f;
constexpr float kPillIn = 4.0f, kPillDown = 2.0f;
constexpr Rgb kPillTop = {0xF4, 0xF6, 0xF7}, kPillBottom = {0x9A, 0xA3, 0xA8}, kPillEdgeColour = {0x16, 0x22, 0x2A};
constexpr Rgb kPillDigit = {0x1A, 0x23, 0x29};

// The band along the spiral, behind the panels: through the panels' middles, a 14 wide #4B88AC
// line with a 7 wide #0D273C one inside it.
constexpr float kBandOuter = 14.0f, kBandInner = 7.0f;

// The middle: the cut-corner panel 200 across the flats (its corners cut by 42), filled #0D273C at
// 94 %, its 12 wide #5695B6 frame at 90 % centred on its outline, and a 3 wide #4B88AC line 12
// inside (176 across, cut 37).
constexpr float kMiddleHalf = 100.0f, kMiddleCut = 42.0f, kMiddleFrame = 12.0f;
constexpr float kMiddleLineInset = 12.0f, kMiddleLineCut = 37.0f, kMiddleLine = 3.0f;
constexpr float kMiddleFill = 0.94f, kMiddleFrameAlpha = 0.90f;

// The middle's text block, centred on the wheel's middle with gaps of 8: the name (21 pixel
// lines, #E4ECEE), the ammo (19, #BFD3D8), the XP bar (110 x 8, black, a 1 pixel #4B88AC edge,
// the #F08A24 fill inside it).
constexpr float kNameLine = 21.0f, kAmmoLine = 19.0f, kTextGap = 8.0f;
constexpr float kMiddleBarWidth = 110.0f, kMiddleBarHeight = 8.0f;
constexpr Rgb kName = {0xE4, 0xEC, 0xEE}, kAmmo = {0xBF, 0xD3, 0xD8};

// The pointer: a triangle, its tip 134 out, its base 118 out 12.3 either side; #B9D5DD, a 2 wide
// #16222A edge.
constexpr float kPointerTip = 134.0f, kPointerBase = 118.0f, kPointerHalfWidth = 12.3f, kPointerEdge = 2.0f;

// The palette.
constexpr Rgb kFrameColour = {0x4B, 0x88, 0xAC};      // a slot's frame, the band's outer line
constexpr Rgb kMiddleFrameColour = {0x56, 0x95, 0xB6};  // the middle's frame
constexpr Rgb kFill = {0x0D, 0x27, 0x3C};             // slot and middle fill, the band's inner line
constexpr Rgb kFillOut = {0x6A, 0x26, 0x28};          // (2.0.0) a weapon with no ammo left: its fill red (the game's Weapons menu)
constexpr float kFillAlpha = 0.92f;
constexpr Rgb kCursor = {0xB9, 0xD5, 0xDD};           // the cursor's frame, brackets, bar; the pointer
constexpr Rgb kCursorDim = {0x8F, 0xA5, 0xAE};
// (2.0.0) The equipped slot: the game's Weapons menu's bright frame (0x80FFDE8D), as wide as
// the cursor's, without brackets (the design's dim teal one with brackets read as a second cursor).
constexpr Rgb kEquipped = {0x8D, 0xDE, 0xFF};
constexpr Rgb kIconLine = {0x79, 0xBD, 0xC1};         // the game's icons' line colour
constexpr Rgb kXp = {0xF0, 0x8A, 0x24};               // the XP fill
constexpr Rgb kTrack = {0x00, 0x00, 0x00};            // its track
constexpr Rgb kTab = {0x5F, 0xA7, 0xD1};              // a gadget's (and an empty slot's) tab
constexpr Rgb kWashWeapon = {0x5B, 0x6F, 0xE0};
constexpr Rgb kWashGadget = {0x49, 0xB3, 0x6A};
// The wash: 20 % (the cursor's 32 %), the design's "tint" (low by default).
constexpr float kWash = 0.20f, kWashCursor = 0.32f;
constexpr Rgb kText = {0xE4, 0xEC, 0xEE};
constexpr Rgb kTextShadow = {0x04, 0x12, 0x1D};

}  // namespace spiral::gc_look
