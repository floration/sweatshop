// room_logo.h - the name on the title of Room, cut out of metal. Every letter is a list of corners with straight edges between them,
// so every corner stays sharp at every size: no font, nothing round. The bevel is made of one flat facet for each edge.
#pragma once
#include "room_level.h"

struct RmLogo {
    static constexpr float BEVEL = .036f, DEPTH = .095f, SHRINK = .045f;   // of the height: the bevel, how thick the letters are. And how much smaller their back is
    struct Loop { std::vector<V2> p, q, in; };               // the corners, the same corners at the inner end of the bevel, and for each edge which way the metal is
    struct Letter { std::vector<Loop> loops; float l, r, t, b; };
    std::vector<Letter> letters; const RmWords& W; float x0, y0, wide, tall, bevel, depth;

    // The letters at the ends are longer than those in the middle
    float foot(float x) const { const float e = 2 * (x - x0) / wide - 1; return tall * (.74f + .26f * e * e); }

    RmLogo(const RmWords& words, int w, int h) : W(words), x0(w * .115f), y0(h * .035f), wide(w * .785f), tall(h * .565f) {
        bevel = std::max(2.f, tall * BEVEL); depth = std::max(4.f, tall * DEPTH);
        typedef std::vector<V2> P;                           // 0 to 1 across the letter, 0 to 1 down
        static const P R = { { 0, 0 }, { .76f, 0 }, { 1, .11f }, { 1, .42f }, { .85f, .51f }, { 1, .60f }, { 1, 1 }, { .64f, 1 }, { .64f, .67f }, { .54f, .61f }, { .36f, .61f }, { .36f, 1 }, { 0, 1 } };
        static const P R_HOLE = { { .36f, .16f }, { .54f, .16f }, { .64f, .21f }, { .64f, .38f }, { .54f, .44f }, { .36f, .44f } };
        static const P O = { { .25f, 0 }, { .75f, 0 }, { 1, .13f }, { 1, .87f }, { .75f, 1 }, { .25f, 1 }, { 0, .87f }, { 0, .13f } };
        static const P O_HOLE = { { .5f, .15f }, { .65f, .23f }, { .65f, .77f }, { .5f, .85f }, { .35f, .77f }, { .35f, .23f } };
        static const P M = { { 0, 0 }, { .30f, 0 }, { .5f, .34f }, { .70f, 0 }, { 1, 0 }, { 1, 1 }, { .71f, 1 }, { .71f, .46f }, { .66f, .46f }, { .5f, .80f }, { .34f, .46f }, { .29f, .46f }, { .29f, 1 }, { 0, 1 } };
        add({ R, R_HOLE }, 0, .235f); add({ O, O_HOLE }, .245f, .480f); add({ O, O_HOLE }, .490f, .725f); add({ M }, .735f, 1);
    }
    void add(const std::vector<std::vector<V2>>& shape, float u0, float u1) {
        Letter a = { {}, 1e9f, -1e9f, 1e9f, -1e9f };
        for (size_t k = 0; k < shape.size(); k++) {
            Loop o; const size_t n = shape[k].size(); float turn = 0;
            for (const V2& c : shape[k]) {
                const float x = x0 + wide * mixf(u0, u1, c.x), y = y0 + c.y * foot(x); o.p.push_back({ x, y });
                a.l = std::min(a.l, x); a.r = std::max(a.r, x); a.t = std::min(a.t, y); a.b = std::max(a.b, y);
            }
            for (size_t i = 0; i < n; i++) { const V2 &p = o.p[i], &q = o.p[(i + 1) % n]; turn += p.x * q.y - q.x * p.y; }
            const float side = (turn > 0) != (k > 0) ? 1.f : -1.f;   // the metal is inside of the first loop and outside of a hole
            for (size_t i = 0; i < n; i++) { const V2 &p = o.p[i], &q = o.p[(i + 1) % n]; const float l = hypotf(q.x - p.x, q.y - p.y); o.in.push_back({ -side * (q.y - p.y) / l, side * (q.x - p.x) / l }); }
            for (size_t i = 0; i < n; i++) {                 // two facets meet in a miter
                const V2 &e = o.in[(i + n - 1) % n], &f = o.in[i]; const float m = bevel / std::max(.12f, 1 + e.x * f.x + e.y * f.y);
                o.q.push_back({ o.p[i].x + (e.x + f.x) * m, o.p[i].y + (e.y + f.y) * m });
            }
            a.loops.push_back(o);
        }
        letters.push_back(a);
    }
    static bool within(const V2* p, size_t n, float x, float y) {
        bool in = false; for (size_t i = 0, j = n - 1; i < n; j = i++) if ((p[i].y > y) != (p[j].y > y) && x < (p[j].x - p[i].x) * (y - p[i].y) / (p[j].y - p[i].y) + p[i].x) in = !in; return in;
    }
    static bool metal(const Letter& a, float x, float y) {
        if (x < a.l || x > a.r || y < a.t || y > a.b) return false;
        bool in = false; for (auto& o : a.loops) in ^= within(o.p.data(), o.p.size(), x, y); return in;
    }
    // how far it is to the nearest edge, and which way the metal is there
    static float edge(const Letter& a, float x, float y, V2& in) {
        float best = 1e9f;
        for (auto& o : a.loops) for (size_t i = 0; i < o.p.size(); i++) {
            const V2 &p = o.p[i], &q = o.p[(i + 1) % o.p.size()]; const float ex = q.x - p.x, ey = q.y - p.y, t = sat(((x - p.x) * ex + (y - p.y) * ey) / (ex * ex + ey * ey)), d = hypotf(x - p.x - ex * t, y - p.y - ey * t);
            if (d < best) { best = d; in = o.in[i]; }
        }
        return best;
    }

    // ---- what it is made of. All noise is measured in letters, so it looks the same at every size
    C4 worn(C4 c, float x, float y, float much) const {      // scratches, pits and soot
        const float u = x / tall * 160, v = y / tall * 160, pit = bNoise(u * .55f, v * .55f, 271), soot = pfbm(u * .045f + 20, v * .06f + 20, 4096, 4096, 272, 4), bend = 9 * bNoise(u * .03f, v * .03f, 276), line = bNoise(u * .05f + v * .04f, v * .8f - u * .35f + bend, 273), where = smooth(.52f, .68f, bNoise(u * .07f, v * .07f, 277));
        c = mulc(c, 1 - much * (.62f * smooth(.44f, .70f, soot) + .30f * smooth(.62f, .80f, pit)));
        return line > .82f ? mixc(c, hex(0xFFE8B0), much * .30f * where) : line < .16f ? mulc(c, 1 - .5f * much * where) : c;   // scratches only here and there
    }
    C4 front(const Letter& a, float x, float y) const {
        for (auto& o : a.loops) for (size_t i = 0; i < o.p.size(); i++) {   // the bevel: one flat piece for every edge
            const size_t j = (i + 1) % o.p.size(); const V2 quad[4] = { o.p[i], o.p[j], o.q[j], o.q[i] }; if (!within(quad, 4, x, y)) continue;
            const V2& n = o.in[i]; const float deep = ((x - o.p[i].x) * n.x + (y - o.p[i].y) * n.y) / bevel, light = .45f * n.x + .89f * n.y;   // the light is above, a bit to the left
            C4 c = mixc(hex(0x4A1E04), hex(0xFFE078), sat(.42f + .56f * light)); if (deep < .16f) c = mixc(c, hex(0xFFF4C0), light > 0 ? .6f : .15f);
            return deep > .80f ? hex(0x1C0A04) : worn(c, x, y, .75f);
        }
        const float u = (x - x0) / wide, v = (y - y0) / foot(x), step = .565f + .075f * fabsf(fractf(u * 13) * 2 - 1);   // where blue meets gold: teeth, like a saw
        if (v < step) {                                      // the wallpaper of the room, by night
            const C4 g = rmPaint(RT_PAPER, fractf(u * 2.4f), fractf(1 - v * 1.25f), W);
            return worn(mulc(mixc(hex(0x02041C), hex(0x4C7CF0), sat((g.r + g.g) * .80f - .30f)), 1.25f - .95f * v / .6f), x, y, .9f);
        }
        if (v < step + .016f) return hex(0xFFECA0);
        const float q = (v - step) / (1 - step), grain = bNoise(x / tall * 95, y / tall * 14, 250);
        return worn(mulc(mixc(hex(0x4C1C04), hex(0xF0A830), sat(1.05f - q * .95f)), .55f + .75f * grain), x, y, .9f);
    }
    C4 side(const Letter& a, float x, float y, float back) const {   // the thickness below and beside it. back: 0 at the front, 1 at the wall
        V2 in; edge(a, x, y, in); const float light = .62f + .45f * in.x, grain = bNoise((x + y * .15f) / tall * 130, 3, 249);
        return worn(mulc(mixc(hex(0xA85410), hex(0x2C0C02), sqrtf(back)), light * (.55f + .8f * grain)), x, y, .8f);
    }

    // a: how much of the dot is letter
    C4 at(float x, float y, float& a) const {
        for (auto& l : letters) if (metal(l, x, y)) { a = 1; return satc(front(l, x, y)); }
        const int n = (int)(depth * 2); const float mid = x0 + wide / 2;
        for (int i = 1; i <= n; i++) {
            const float s = (float)i / n, X = mid + (x - mid) / (1 - SHRINK * s), Y = y - depth * s;
            for (auto& l : letters) if (metal(l, X, Y)) { a = 1; return satc(side(l, X, Y, s)); }
        }
        a = 0; return { 0, 0, 0, 0 };
    }
    float shadow(float x, float y) const {                   // on the sky behind it
        float d = 1e9f; V2 in; y -= depth * .7f; for (auto& l : letters) { if (metal(l, x, y)) return .9f; d = std::min(d, edge(l, x, y, in)); }
        const float s = sat(1 - d / (depth * 1.3f)); return .9f * s * s;
    }
    void draw(BShot& o) const {
        const int foot_ = std::min(o.h, (int)(y0 + tall + depth * 3));
        pRows(foot_, [&](int y) { for (int x = 0; x < o.w; x++) {
            u32& c = o.c[(size_t)y * o.w + x]; c = mixu(c, 0x060000, shadow(x + .5f, y + .5f));
            C4 s = { 0, 0, 0, 0 }; float all = 0;
            for (int i = 0; i < 4; i++) { float a; const C4 q = at(x + .25f + .5f * (i & 1), y + .25f + .5f * (i >> 1), a); s = { s.r + q.r, s.g + q.g, s.b + q.b, 1 }; all += a; }
            if (all > 0) c = mixu(c, toU(mulc(s, 1 / all)), all / 4);
        } });
    }
};
