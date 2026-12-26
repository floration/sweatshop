// epen_logo.h - the name on the title of Epenstein3D in blackletter. No font: every letter is a few strokes of a broad pen that is held at
// 45 degrees, which gives it its diamonds and hairlines. Then it is cast in chrome that somebody has dipped in ketchup.
#pragma once
#include "epen_people.h"

typedef std::vector<std::vector<V2>> EpStrokes;              // each stroke is a line through some points. x to the right, y down: 0 is the top of a small letter, 1 its foot
struct EpLetter { float wide; EpStrokes s; };
static const EpLetter& epLetter(char c) {
    static const std::map<char, EpLetter> L = {
        { 'E', { 1.00f, { { { .74f, -.36f }, { .42f, -.50f }, { .10f, -.24f }, { .06f, .62f }, { .34f, .92f }, { .84f, .62f } }, { { .42f, -.50f }, { .62f, -.34f }, { .90f, -.52f } }, { { .10f, .20f }, { .40f, .06f }, { .62f, .20f } }, { { .43f, -.34f }, { .41f, .70f } } } } },
        { 'p', { .74f, { { { -.02f, .06f }, { .10f, .18f }, { .10f, 1.40f } }, { { .10f, .24f }, { .38f, .05f }, { .54f, .20f }, { .54f, .76f }, { .38f, .92f }, { .10f, .80f } }, { { -.04f, 1.44f }, { .10f, 1.34f }, { .22f, 1.44f } } } } },
        { 'e', { .66f, { { { .46f, .74f }, { .24f, .93f }, { .08f, .78f }, { .08f, .24f }, { .30f, .05f }, { .48f, .22f }, { .46f, .36f }, { .10f, .58f } } } } },
        { 'n', { .78f, { { { -.02f, .06f }, { .10f, .18f }, { .10f, .82f }, { .22f, .94f } }, { { .02f, .88f }, { .10f, .82f } }, { { .10f, .28f }, { .42f, .05f }, { .56f, .19f }, { .56f, .82f }, { .68f, .94f } } } } },
        { 's', { .64f, { { { .50f, .20f }, { .30f, .05f }, { .10f, .22f }, { .12f, .38f }, { .46f, .58f }, { .47f, .77f }, { .26f, .94f }, { .04f, .78f } } } } },
        { 't', { .52f, { { { .14f, -.26f }, { .14f, .80f }, { .26f, .94f }, { .42f, .80f } }, { { -.04f, .12f }, { .04f, .06f }, { .38f, .06f } } } } },
        { 'i', { .36f, { { { -.02f, .06f }, { .10f, .18f }, { .10f, .82f }, { .22f, .94f } }, { { .05f, -.33f }, { .15f, -.23f } } } } },
        { '3', { .84f, { { { .04f, -.30f }, { .30f, -.50f }, { .56f, -.32f }, { .54f, -.04f }, { .24f, .16f } }, { { .24f, .16f }, { .62f, .34f }, { .62f, .72f }, { .32f, .93f }, { .02f, .70f } } } } },
        { 'D', { 1.02f, { { { .02f, -.34f }, { .16f, -.46f }, { .56f, -.50f }, { .86f, -.20f }, { .86f, .60f }, { .50f, .93f }, { .22f, .76f }, { .00f, .92f } }, { { .24f, -.42f }, { .24f, .78f } }, { { .48f, -.36f }, { .48f, .76f } } } } },
    };
    auto i = L.find(c); return i == L.end() ? L.begin()->second : i->second;
}
struct EpLogo {
    static constexpr float PEN = .118f, HAIR = .026f;        // half of the pen, across and down, and how thin it can get
    int w, h, S; std::vector<float> in, out;                 // for each of S x S dots in a dot: how far it is to the edge from the inside, and from the outside
    float base[2], xh; std::vector<u8> ink; std::vector<u8> row;

    EpLogo(int W, int H, int fine) : w(W * fine), h(H * fine), S(fine), ink((size_t)w * h, 0), row((size_t)w * h, 0) {   // W x H: the upper part of the title
        xh = w * .1045f; base[0] = xh * .70f; base[1] = xh * 2.38f; write("Epenstein", w * .175f, 0); write("3D", w * .690f, 1);
        std::vector<u8> no(ink.size()); for (size_t i = 0; i < no.size(); i++) no[i] = !ink[i]; in = toNext(no); out = toNext(ink);
    }
    void write(const char* s, float x, int line) { for (; *s; s++) { const EpLetter& l = epLetter(*s); for (auto& t : l.s) for (size_t i = 0; i + 1 < t.size(); i++) stroke({ x + t[i].x * xh, base[line] + t[i].y * xh }, { x + t[i + 1].x * xh, base[line] + t[i + 1].y * xh }, line); x += (l.wide + .055f) * xh; } }
    void stroke(V2 a, V2 b, int line) {
        const float p = PEN * xh, t = HAIR * xh, dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy, det = dx * -p - dy * p;   // the pen goes from lower left to upper right: (p, -p)
        for (int y = std::max(0, (int)(std::min(a.y, b.y) - p - t)); y < std::min(h, (int)(std::max(a.y, b.y) + p + t) + 2); y++) for (int x = std::max(0, (int)(std::min(a.x, b.x) - p - t)); x < std::min(w, (int)(std::max(a.x, b.x) + p + t) + 2); x++) {
            const float qx = x + .5f - a.x, qy = y + .5f - a.y; bool hit = false; if (fabsf(det) > 1e-3f) { const float s = (qx * -p - qy * p) / det, n = (dx * qy - dy * qx) / det; hit = s >= 0 && s <= 1 && fabsf(n) <= 1; }
            if (!hit) { const float s = sat((qx * dx + qy * dy) / l2); hit = hypotf(qx - dx * s, qy - dy * s) < t; } if (hit) { ink[(size_t)y * w + x] = 1; row[(size_t)y * w + x] = (u8)line; }
        }
    }
    std::vector<float> toNext(const std::vector<u8>& to) const { // the distance to the nearest dot that is set, in two sweeps
        std::vector<float> d(to.size()); for (size_t i = 0; i < d.size(); i++) d[i] = to[i] ? 0.f : 1e6f; const float D = 1.4142f;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { float& v = d[(size_t)y * w + x]; if (x) v = std::min(v, d[(size_t)y * w + x - 1] + 1); if (y) { v = std::min(v, d[(size_t)(y - 1) * w + x] + 1); if (x) v = std::min(v, d[(size_t)(y - 1) * w + x - 1] + D); if (x + 1 < w) v = std::min(v, d[(size_t)(y - 1) * w + x + 1] + D); } }
        for (int y = h - 1; y >= 0; y--) for (int x = w - 1; x >= 0; x--) { float& v = d[(size_t)y * w + x]; if (x + 1 < w) v = std::min(v, d[(size_t)y * w + x + 1] + 1); if (y + 1 < h) { v = std::min(v, d[(size_t)(y + 1) * w + x] + 1); if (x) v = std::min(v, d[(size_t)(y + 1) * w + x - 1] + D); if (x + 1 < w) v = std::min(v, d[(size_t)(y + 1) * w + x + 1] + D); } }
        return d;
    }
    float at(const std::vector<float>& f, int x, int y) const { return f[(size_t)clampv(y, 0, h - 1) * w + clampv(x, 0, w - 1)]; }
    static C4 chrome(float v) {                              // v: 0 at the top of the line, 1 at its foot
        static const struct { float v; u32 c; } K[] = { { 0, 0x585C64 }, { .20f, 0xE8ECF4 }, { .34f, 0xFFFFFF }, { .52f, 0x8C909C }, { .64f, 0x14080C }, { .68f, 0x380004 }, { .84f, 0xF01818 }, { .93f, 0xFF7058 }, { 1, 0x980808 } };
        for (int i = 0; i + 1 < (int)(sizeof K / sizeof *K); i++) if (v <= K[i + 1].v) return mixc(hex(K[i].c), hex(K[i + 1].c), sat((v - K[i].v) / (K[i + 1].v - K[i].v))); return hex(0x980808);
    }
    void draw(BShot& o) const {
        const float edge = xh * .036f, rim = xh * .030f; const int W = w / S, H = std::min(h / S, o.h);
        pRows(H, [&](int Y) { for (int X = 0; X < W; X++) {
            C4 a = { 0, 0, 0, 0 }; const C4 under = hex(o.c[(size_t)Y * o.w + X]);
            for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) {
                const int x = X * S + i, y = Y * S + j; const size_t q = (size_t)y * w + x; C4 c = under;
                if (ink[q]) {
                    const float d = in[q], line = base[row[q]]; c = chrome(sat((y - line + .62f * xh) / (1.70f * xh)));
                    if (d < edge) { const float gx = at(in, x + 2, y) - at(in, x - 2, y), gy = at(in, x, y + 2) - at(in, x, y - 2), light = (gx * .5f + gy * .85f) / std::max(.01f, hypotf(gx, gy)); c = light > 0 ? mixc(c, hex(0xFFFFFF), .80f * light) : mixc(c, hex(0x200408), .75f * -light); }
                } else if (out[q] < rim) c = hex(0xC01018); else if (out[q] < rim * 1.7f) c = hex(0x080004);
                else { const float s = at(out, x - (int)(xh * .07f), y - (int)(xh * .08f)); if (s < rim) c = mulc(under, .15f); }
                a = { a.r + c.r, a.g + c.g, a.b + c.b, 1 };
            }
            o.c[(size_t)Y * o.w + X] = toU(mulc(a, 1.f / (S * S)));
        } });
    }
};
