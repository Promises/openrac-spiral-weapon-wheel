// SPDX-License-Identifier: GPL-3.0-or-later
//
// The Going Commando look's painter (gc_paint.hpp).
#include "gc_paint.hpp"
#include "gc_look.hpp"

#include <algorithm>
#include <cmath>
#include <map>

namespace spiral {

namespace {

namespace g = gc_look;
constexpr float kDeg = kPi / 180.0f;

struct Point {
    float x = 0, y = 0;
};

// An upright cut-corner panel's outline: its eight corners clockwise from the top flat's left, for
// a half width `w`, half height `h` and cut `c`, around (x, y).
void octagon(float x, float y, float w, float h, float c, Point out[8]) {
    out[0] = {x - w + c, y - h};
    out[1] = {x + w - c, y - h};
    out[2] = {x + w, y - h + c};
    out[3] = {x + w, y + h - c};
    out[4] = {x + w - c, y + h};
    out[5] = {x - w + c, y + h};
    out[6] = {x - w, y + h - c};
    out[7] = {x - w, y - h + c};
}

struct Painter {
    const Frame& f;
    std::vector<Quad>& out;

    static void colour(Quad& q, const look::Rgb& c, float alpha) {
        q.rgba[0] = static_cast<float>(c.r) / 255.0f;
        q.rgba[1] = static_cast<float>(c.g) / 255.0f;
        q.rgba[2] = static_cast<float>(c.b) / 255.0f;
        q.rgba[3] = alpha;
    }
    // A quad of white by its corners (top left, top right, bottom left, bottom right).
    void quad(Point tl, Point tr, Point bl, Point br, const look::Rgb& c, float alpha) {
        if (alpha <= 0.0f) {
            return;
        }
        Quad q;
        q.art = Art::White;
        const Point p[4] = {tl, tr, bl, br};
        for (int i = 0; i < 4; ++i) {
            q.xy[2 * i] = p[i].x;
            q.xy[2 * i + 1] = p[i].y;
            q.uv[2 * i] = 0.5f;
            q.uv[2 * i + 1] = 0.5f;
        }
        colour(q, c, alpha);
        out.push_back(q);
    }
    void rect(float x0, float y0, float x1, float y1, const look::Rgb& c, float alpha) {
        quad({x0, y0}, {x1, y0}, {x0, y1}, {x1, y1}, c, alpha);
    }
    // The panel's inside: the top trapezoid, the middle, the bottom trapezoid.
    void fill_octagon(float x, float y, float w, float h, float c, const look::Rgb& colour, float alpha) {
        Point p[8];
        octagon(x, y, w, h, c, p);
        quad(p[0], p[1], p[7], p[2], colour, alpha);
        quad(p[7], p[2], p[6], p[3], colour, alpha);
        quad(p[6], p[3], p[5], p[4], colour, alpha);
    }
    // A stroke `width` wide centred on the outline (mitred, as the design's): between the outline
    // grown and shrunk by half of it (a 45 degree cut grows by (2 - sqrt 2) of the offset).
    void stroke_octagon(float x, float y, float w, float h, float c, float width, const look::Rgb& colour, float alpha) {
        const float d = width * 0.5f;
        const float k = 2.0f - std::sqrt(2.0f);
        Point o[8], i[8];
        octagon(x, y, w + d, h + d, c + d * k, o);
        octagon(x, y, w - d, h - d, std::max(0.0f, c - d * k), i);
        for (int e = 0; e < 8; ++e) {
            const int n = (e + 1) % 8;
            quad(o[e], o[n], i[e], i[n], colour, alpha);
        }
    }
    // A line from a to b, `width` wide (square ends).
    void line(Point a, Point b, float width, const look::Rgb& c, float alpha) {
        const float dx = b.x - a.x, dy = b.y - a.y;
        const float len = std::hypot(dx, dy);
        if (len <= 0.0f) {
            return;
        }
        const float nx = -dy / len * width * 0.5f, ny = dx / len * width * 0.5f;
        quad({a.x + nx, a.y + ny}, {b.x + nx, b.y + ny}, {a.x - nx, a.y - ny}, {b.x - nx, b.y - ny}, c, alpha);
    }
    // A polyline, its joins filled by squares of its width at the inner corners (its segments
    // overlapping a little there, as the design's round caps do).
    void polyline(const Point* p, int n, float width, const look::Rgb& c, float alpha) {
        for (int i = 0; i + 1 < n; ++i) {
            Point a = p[i], b = p[i + 1];
            // Each segment a half width longer at a join, so the joins close.
            const float dx = b.x - a.x, dy = b.y - a.y, len = std::hypot(dx, dy);
            if (len > 0.0f) {
                const float ex = dx / len * width * 0.5f, ey = dy / len * width * 0.5f;
                if (i > 0) {
                    a = {a.x - ex, a.y - ey};
                }
                if (i + 2 < n) {
                    b = {b.x + ex, b.y + ey};
                }
            }
            line(a, b, width, c, alpha);
        }
    }

    float px(float design) const { return design * f.unit; }

    // --- The band along the spiral ---

    // Between each two drawn slots next to each other on the path, the band's piece: the outer
    // lines first, then the inner ones over them.
    void band() {
        std::map<int, const Slot*> by_index;
        for (const Slot& s : f.slots) {
            by_index[s.index] = &s;
        }
        struct Piece {
            std::vector<Point> points;
            std::vector<float> alpha;
        };
        std::vector<Piece> pieces;
        for (const auto& [index, a] : by_index) {
            const auto next = by_index.find(index + 1);
            if (next == by_index.end()) {
                continue;
            }
            const Slot& b = *next->second;
            const float turn = std::remainder(b.angle_deg - a->angle_deg, 360.0f);
            Piece piece;
            constexpr int kSteps = 6;  // the design's: 5 degrees a step
            for (int i = 0; i <= kSteps; ++i) {
                const float t = static_cast<float>(i) / kSteps;
                const float deg = a->angle_deg + turn * t;
                const float r = a->radius + (b.radius - a->radius) * t;
                piece.points.push_back({std::cos(deg * kDeg) * r * f.unit, f.centre_y - std::sin(deg * kDeg) * r * f.unit});
                piece.alpha.push_back(a->opacity * (1.0f - t) + b.opacity * t);
            }
            pieces.push_back(std::move(piece));
        }
        for (const bool inner : {false, true}) {
            for (const Piece& piece : pieces) {
                for (std::size_t i = 0; i + 1 < piece.points.size(); ++i) {
                    const float alpha = 0.5f * (piece.alpha[i] + piece.alpha[i + 1]);
                    const Point seg[2] = {piece.points[i], piece.points[i + 1]};
                    // Each step a little past its ends, so the steps meet.
                    Point a = seg[0], b = seg[1];
                    const float dx = b.x - a.x, dy = b.y - a.y, len = std::hypot(dx, dy);
                    if (len > 0.0f) {
                        const float e = 0.25f / len * px(inner ? g::kBandInner : g::kBandOuter);
                        a = {a.x - dx * e, a.y - dy * e};
                        b = {b.x + dx * e, b.y + dy * e};
                    }
                    line(a, b, px(inner ? g::kBandInner : g::kBandOuter), inner ? g::kFill : g::kFrameColour, alpha);
                }
            }
        }
    }

    // --- A slot ---

    void slot(const Slot& s) {
        const GcPanel p = gc_panel(f, s);
        const float h = p.height * 0.5f, w = p.height * g::kAspect * 0.5f, c = p.height * g::kCut;
        const float a = s.opacity;
        const bool cursor = s.selected;
        const bool weapon = !s.empty && s.xp >= 0.0f;
        g_fill(p, w, h, c, s, a);
        // The frame: the cursor's pale and wider, the equipped slot's dim teal, else the frame blue.
        const bool equipped = !cursor && s.equipped && !s.empty;
        const look::Rgb frame = cursor ? g::kCursor : (equipped ? g::kEquipped : g::kFrameColour);
        stroke_octagon(p.x, p.y, w, h, c, p.height * (cursor || equipped ? g::kFrameCursor : g::kFrame), frame, a);
        if (cursor) {
            brackets(p, g::kCursor, p.height * g::kBracketCursor, a);
        }
        // The bar along the bottom flat: a weapon's XP on its black track (the cursor's track pale),
        // a gadget's and an empty slot's plain blue tab (the cursor's pale).
        const float bx0 = p.x - w + c, bx1 = p.x + w - c;
        const float by1 = p.y + h + p.height * g::kBarBelow, by0 = by1 - p.height * g::kBarHeight;
        const float edge = px(g::kBarEdge) * 0.5f;
        rect(bx0 - edge, by0 - edge, bx1 + edge, by1 + edge, g::kFill, a);
        const look::Rgb track = cursor ? g::kCursor : (weapon ? g::kTrack : g::kTab);
        rect(bx0 + edge, by0 + edge, bx1 - edge, by1 - edge, track, a);
        if (weapon && s.bar_from != 0) {
            // (2.0.0) The game's bar (its Weapons menu's meter): the two colours left to
            // right, as long as the experience; full when there is none left to earn.
            const float in = px(g::kBarInset);
            const float span = bx1 - bx0 - 2.0f * in;
            const float length = span * std::clamp(s.xp, 0.0f, 1.0f);
            constexpr int kPieces = 8;
            for (int i = 0; i < kPieces; ++i) {
                const float t0 = static_cast<float>(i) / kPieces, t1 = static_cast<float>(i + 1) / kPieces;
                const float x0 = bx0 + in + span * t0, x1 = std::min(bx0 + in + span * t1, bx0 + in + length);
                if (x1 <= x0) {
                    break;
                }
                auto mix = [&](int shift) {
                    const float from = static_cast<float>((s.bar_from >> shift) & 0xFFu), to = static_cast<float>((s.bar_to >> shift) & 0xFFu);
                    return from + (to - from) * (t0 + t1) * 0.5f;
                };
                const look::Rgb c{static_cast<std::uint8_t>(mix(16)), static_cast<std::uint8_t>(mix(8)), static_cast<std::uint8_t>(mix(0))};
                rect(x0, by0 + in, x1, by1 - in, c, a * mix(24) / 255.0f);
            }
        } else if (weapon && s.xp > 0.0f) {
            const float in = px(g::kBarInset);
            const float length = (bx1 - bx0 - 2.0f * in) * std::clamp(s.xp, 0.0f, 1.0f);
            rect(bx0 + in, by0 + in, bx0 + in + length, by1 - in, g::kXp, a);
        }
        // A pack's glyph where the game's icon goes (gc_icons), the larger side the square's.
        if (!s.empty && s.glyph != 0 && s.glyph_width > 0 && s.glyph_height > 0) {
            const float larger = static_cast<float>(std::max(s.glyph_width, s.glyph_height));
            const float half = p.height * g::kPackGlyph * 0.5f;
            const float hw = half * static_cast<float>(s.glyph_width) / larger, hh = half * static_cast<float>(s.glyph_height) / larger;
            const float y = p.y - p.height * g::kIconUp;
            Quad q;
            q.art = Art::Glyph;
            q.image = s.glyph;
            const float xy[8] = {p.x - hw, y - hh, p.x + hw, y - hh, p.x - hw, y + hh, p.x + hw, y + hh};
            const float uv[8] = {0, 0, 1, 0, 0, 1, 1, 1};
            std::copy(xy, xy + 8, q.xy);
            std::copy(uv, uv + 8, q.uv);
            for (const Item::Behind& b : s.behind) {
                q.image = b.image;
                colour(q, b.has_colour ? b.colour : g::kFrameColour, a * f.glyph_fade);
                out.push_back(q);
            }
            q.image = s.glyph;
            colour(q, cursor ? s.selected_colour : s.glyph_colour, a * f.glyph_fade);
            out.push_back(q);
        }
    }
    void g_fill(const GcPanel& p, float w, float h, float c, const Slot& s, float a) {
        // (2.0.0) A weapon with no ammo left: red, without its wash.
        const bool out = !s.empty && s.out;
        fill_octagon(p.x, p.y, w, h, c, out ? g::kFillOut : g::kFill, g::kFillAlpha * a);
        if (!s.empty && !out) {
            const look::Rgb wash = s.own_wash ? s.wash : s.category == look::Category::Gadget ? g::kWashGadget : g::kWashWeapon;
            fill_octagon(p.x, p.y, w, h, c, wash, (s.selected ? g::kWashCursor : g::kWash) * a);
        }
    }
    void brackets(const GcPanel& p, const look::Rgb& colour, float width, float a) {
        const float H = p.height, W = p.height * g::kAspect;
        const float left = p.x - W * 0.5f, top = p.y - H * 0.5f;
        for (const int side : {-1, 1}) {
            auto X = [&](float in) { return side < 0 ? left + in * H : left + W - in * H; };
            const Point pts[4] = {{X(g::kBracketInnerX), top + g::kBracketTop * H},
                                  {X(g::kBracketOuterX), top + g::kBracketKnee * H},
                                  {X(g::kBracketOuterX), top + (1.0f - g::kBracketKnee) * H},
                                  {X(g::kBracketInnerX), top + (1.0f - g::kBracketTop) * H}};
            polyline(pts, 4, width, colour, a);
        }
    }

    // --- The pills, the middle, the pointer ---

    void pills() {
        for (const Slot& s : f.slots) {
            if (s.empty || s.badge <= 0) {
                continue;
            }
            const GcPanel p = gc_panel(f, s);
            const float x = p.x + p.height * g::kAspect * 0.5f - px(g::kPillIn);
            const float y = p.y - p.height * 0.5f + px(g::kPillDown);
            // The pill's picture has a design pixel of room around it (make_art: Art::Pill).
            const float hw = px(g::kPillWidth * 0.5f + 1.0f), hh = px(g::kPillHeight * 0.5f + 1.0f);
            Quad q;
            q.art = Art::Pill;
            const float xy[8] = {x - hw, y - hh, x + hw, y - hh, x - hw, y + hh, x + hw, y + hh};
            const float uv[8] = {0, 0, 1, 0, 0, 1, 1, 1};
            std::copy(xy, xy + 8, q.xy);
            std::copy(uv, uv + 8, q.uv);
            colour(q, {255, 255, 255}, s.opacity);
            out.push_back(q);
            if (s.badge <= 9) {
                Quad d;
                d.art = Art::Digit;
                d.image = s.badge;
                const float dw = px((look::kDigitWidth + 2.0f) * 0.5f), dh = px((look::kDigitHeight + 2.0f) * 0.5f);
                const float dxy[8] = {x - dw, y - dh, x + dw, y - dh, x - dw, y + dh, x + dw, y + dh};
                std::copy(dxy, dxy + 8, d.xy);
                std::copy(uv, uv + 8, d.uv);
                colour(d, g::kPillDigit, s.opacity);
                out.push_back(d);
            }
        }
    }

    void middle(const GcMiddle& m) {
        const float x = 0.0f, y = f.centre_y;
        fill_octagon(x, y, px(g::kMiddleHalf), px(g::kMiddleHalf), px(g::kMiddleCut), g::kFill, g::kMiddleFill);
        stroke_octagon(x, y, px(g::kMiddleHalf), px(g::kMiddleHalf), px(g::kMiddleCut), px(g::kMiddleFrame), g::kMiddleFrameColour,
                       g::kMiddleFrameAlpha);
        const float in = g::kMiddleHalf - g::kMiddleLineInset;
        stroke_octagon(x, y, px(in), px(in), px(g::kMiddleLineCut), px(g::kMiddleLine), g::kFrameColour, 1.0f);
        if (m.shown && m.xp >= 0.0f) {
            const GcText t = gc_text(f, m.ammo, true, m.name_lines);
            const float hw = px(g::kMiddleBarWidth * 0.5f), hh = px(g::kMiddleBarHeight * 0.5f), e = px(1.0f);
            rect(-hw, t.bar_y - hh, hw, t.bar_y + hh, g::kFrameColour, m.alpha);
            rect(-hw + e, t.bar_y - hh + e, hw - e, t.bar_y + hh - e, g::kTrack, m.alpha);
            const float length = (2.0f * (hw - e)) * std::clamp(m.xp, 0.0f, 1.0f);
            rect(-hw + e, t.bar_y - hh + e, -hw + e + length, t.bar_y + hh - e, g::kXp, m.alpha);
        }
    }

    void pointer() {
        const float a = f.pointer_deg * kDeg;
        const float ux = std::cos(a), uy = -std::sin(a);  // outward, on the screen (y down)
        const float vx = -uy, vy = ux;                    // across
        auto at = [&](float out_, float across) {
            return Point{(ux * out_ + vx * across) * f.unit, f.centre_y + (uy * out_ + vy * across) * f.unit};
        };
        // The edge: the triangle grown by its width, then the triangle over it.
        const float e = g::kPointerEdge;
        const float grow = e * 1.9f;  // the tip's mitre (its half angle about 31 degrees)
        quad(at(g::kPointerTip + grow, 0), at(g::kPointerTip + grow, 0), at(g::kPointerBase - e, -g::kPointerHalfWidth - e * 1.6f),
             at(g::kPointerBase - e, g::kPointerHalfWidth + e * 1.6f), g::kPillEdgeColour, 1.0f);
        quad(at(g::kPointerTip, 0), at(g::kPointerTip, 0), at(g::kPointerBase, -g::kPointerHalfWidth),
             at(g::kPointerBase, g::kPointerHalfWidth), g::kCursor, 1.0f);
    }
};

}  // namespace

GcPanel gc_panel(const Frame& f, const Slot& s) {
    GcPanel p;
    const float a = s.angle_deg * kDeg;
    const float r = (s.radius + s.push) * f.unit;
    p.x = std::cos(a) * r;
    p.y = f.centre_y - std::sin(a) * r;
    p.height = gc_look::kHeight * s.radius * (s.selected ? gc_look::kCursorGrow : 1.0f) * f.unit;
    return p;
}

std::vector<Quad> paint_gc(const Frame& frame, const GcMiddle& middle) {
    std::vector<Quad> out;
    Painter p{frame, out};
    p.band();
    // The slots (the outer first, as the frame has them), the middle, then the cursor's slot over
    // them, as the design draws them.
    // (2.0.0) The blanks drawn as the RaC1 wheel's are: with fewer items than a loop, the
    // closed ring of 12 at one radius (1.6.0's circle), its empty slots as Empty panels.
    for (const Slot& s : frame.slots) {
        if (!s.selected) {
            p.slot(s);
        }
    }
    p.middle(middle);
    for (const Slot& s : frame.slots) {
        if (s.selected) {
            p.slot(s);
        }
    }
    p.pills();
    p.pointer();
    return out;
}

std::vector<Icon> gc_icons(const Frame& frame) {
    std::vector<Icon> icons;
    for (const Slot& s : frame.slots) {
        if (s.empty) {
            continue;
        }
        const GcPanel p = gc_panel(frame, s);
        Icon icon;
        icon.item = s.index;
        icon.size = p.height * gc_look::kIcon;
        icon.x = p.x;
        icon.y = p.y - p.height * gc_look::kIconUp;
        icon.alpha = s.opacity;
        icons.push_back(icon);
    }
    return icons;
}

GcText gc_text(const Frame& frame, bool ammo, bool xp, int name_lines) {
    namespace g = gc_look;
    // A name on two lines is one block of them, 2 apart.
    const bool two = name_lines >= 2;
    float heights[3] = {(two ? 2.0f * g::kNameLine + 2.0f : g::kNameLine) * frame.unit, 0, 0};
    int n = 1;
    if (ammo) {
        heights[n++] = g::kAmmoLine * frame.unit;
    }
    if (xp) {
        heights[n++] = g::kMiddleBarHeight * frame.unit;
    }
    float at[3] = {};
    stack_lines(frame.centre_y, heights, n, g::kTextGap * frame.unit, at);
    GcText t;
    const float half = (g::kNameLine + 2.0f) * 0.5f * frame.unit;
    t.name_y = two ? at[0] - half : at[0];
    t.name2_y = two ? at[0] + half : at[0];
    t.ammo_y = ammo ? at[1] : at[0];
    t.bar_y = xp ? at[n - 1] : at[0];
    return t;
}

}  // namespace spiral
