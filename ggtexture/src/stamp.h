// stamp.h - every symbol and every line of lettering becomes a "stamp": a distance field built at the element's own
// proportions, so the compositor can paint it, carve it, raise it, light it up or blow it up into chrome.
#pragma once
#include "base.h"

struct Stamp { int w = 0, h = 0, pad = 0; float maxIn = 1; std::vector<float> d, soft; };   // distances in stamp pixels, negative inside; soft: rounded off for chrome
typedef std::shared_ptr<Stamp> StampP;

// ---------------------------------------------------------------- symbols
enum SymKind {
    SY_SPARK, SY_LONGSPARK, SY_TWINSPARK, SY_STARBURST, SY_THORNBALL, SY_BURSTRING, SY_SIGIL, SY_DAGGER, SY_WINGS, SY_GLOBE,
    SY_PLANET, SY_ORBITS, SY_SMILEY, SY_MELT, SY_TARGET, SY_REGMARK, SY_BRACKETS, SY_TREFOIL, SY_TRIRING, SY_FLOWER,
    SY_DAISY, SY_ASTERISK, SY_CHEVRONS, SY_ARROW, SY_LONGARROW, SY_SPIN, SY_BARCODE, SY_MATRIX, SY_CHECKER, SY_CHECKBALL,
    SY_WARPGRID, SY_TUNNEL, SY_FLOORGRID, SY_HALFTONE, SY_DOTBALL, SY_WAVES, SY_SPIRAL, SY_INFINITY, SY_EYE, SY_BOLT,
    SY_BUTTERFLY, SY_HEXNUT, SY_BLOB, SY_HAZARD, SY_LOADBAR, SY_PLUSES, SY_HELIX, SY_DIAL, SY_YIN, SY_CIRCUIT,
    SY_SEGBAR, SY_PINS, SY_RINGS, SY_LADDER, SY_DOTGRID, SY_ORB, SY_SMOKE, SY_CELLS, SY_FUNNEL, SY_COUNT
};
struct SymInfo { const char* name; int n; float w; float aspect; };   // default count, weight, width/height
static const SymInfo SYM[SY_COUNT] = {
    { "Spark", 4, .35f, 1 }, { "Long spark", 4, .3f, .5f }, { "Twin spark", 4, .3f, 1 }, { "Starburst", 12, .5f, 1 }, { "Thorn ball", 9, .4f, 1 },
    { "Burst ring", 16, .5f, 1 }, { "Sigil", 7, .5f, 1.3f }, { "Dagger sigil", 3, .5f, .6f }, { "Wing sigil", 4, .5f, 2.2f }, { "Wire globe", 6, .3f, 1 },
    { "Ringed planet", 1, .4f, 1.5f }, { "Orbits", 3, .3f, 1 }, { "Smiley", 1, .4f, 1 }, { "Melted smiley", 5, .4f, 1 }, { "Target", 4, .4f, 1 },
    { "Register mark", 1, .25f, 1 }, { "Brackets", 1, .3f, 1 }, { "Trefoil", 3, .5f, 1 }, { "Three rings", 3, .35f, 1 }, { "Flower", 6, .5f, 1 },
    { "Daisy", 10, .5f, 1 }, { "Asterisk", 6, .4f, 1 }, { "Chevrons", 3, .5f, 1.6f }, { "Arrow", 1, .5f, 1.2f }, { "Long arrow", 1, .3f, 3.5f },
    { "Spin arrows", 3, .45f, 1 }, { "Barcode", 26, .5f, 2.2f }, { "Data matrix", 14, .5f, 1 }, { "Checker", 6, .5f, 1 }, { "Checker ball", 8, .5f, 1 },
    { "Warp grid", 9, .3f, 1 }, { "Tunnel", 7, .5f, 1 }, { "Floor grid", 10, .3f, 1.8f }, { "Halftone", 12, .5f, 1 }, { "Dot ball", 12, .5f, 1 },
    { "Waves", 6, .4f, 1.6f }, { "Spiral", 4, .5f, 1 }, { "Infinity", 1, .4f, 2.1f }, { "Eye", 1, .4f, 1.7f }, { "Bolt", 1, .5f, .7f },
    { "Butterfly", 1, .4f, 1.2f }, { "Hex nut", 6, .45f, 1 }, { "Liquid", 5, .5f, 1.3f }, { "Hazard block", 5, .5f, 2.5f }, { "Load bar", 10, .7f, 6 },
    { "Pluses", 4, .35f, 1 }, { "Helix", 4, .4f, 2.6f }, { "Dial", 36, .4f, 1 }, { "Yin", 1, .4f, 1 }, { "Circuit", 5, .35f, 1.2f },
    { "Segments", 14, .5f, 7 }, { "Pin row", 4, .5f, 2.6f }, { "Ring dial", 1, .5f, 1 }, { "Node ladder", 10, .5f, 3 }, { "Dot grid", 10, .4f, 1.5f },
    { "Dither orb", 44, .5f, 1 }, { "Dither smoke", 56, .5f, 1.4f }, { "Cells", 6, .4f, 1.6f }, { "Wormhole", 20, .4f, 1.2f }
};
static float bayer(int x, int y) { static const u8 B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; return (B[(y & 3) * 4 + (x & 3)] + .5f) / 16; }

struct Blade { static const int N = 18; float x[3], y[3], w; vec3 p[N + 1]; float x0, y0, x1, y1; };
struct SymCtx { int kind, n; float w, asp; std::vector<Blade> bl; std::vector<vec3> bx; };

static float segD(float px, float py, float ax, float ay, float bx, float by, float* tOut = nullptr) {
    float dx = bx - ax, dy = by - ay, l = dx * dx + dy * dy, t = l > 0 ? sat(((px - ax) * dx + (py - ay) * dy) / l) : 0; if (tOut) *tOut = t;
    return len2(px - ax - dx * t, py - ay - dy * t);
}
static bool inBlade(const Blade& b, float x, float y) {
    if (x < b.x0 || x > b.x1 || y < b.y0 || y > b.y1) return false;
    for (int i = 0; i < Blade::N; i++) { float k, d = segD(x, y, b.p[i].x, b.p[i].y, b.p[i + 1].x, b.p[i + 1].y, &k); if (d < lerpf(b.p[i].z, b.p[i + 1].z, k)) return true; }
    return false;
}
static void bakeBlade(Blade& b) {   // the curve as points with a half width each, thin at both ends
    b.x0 = b.y0 = 9; b.x1 = b.y1 = -9;
    for (int i = 0; i <= Blade::N; i++) {
        float t = (float)i / Blade::N, u = 1 - t, W = i == 0 || i == Blade::N ? 0 : b.w * powf(std::max(0.f, sinf(PI * powf(t, .7f))), 1.15f); vec3 q(u * u * b.x[0] + 2 * u * t * b.x[1] + t * t * b.x[2], u * u * b.y[0] + 2 * u * t * b.y[1] + t * t * b.y[2], W); b.p[i] = q;
        b.x0 = std::min(b.x0, q.x - W); b.x1 = std::max(b.x1, q.x + W); b.y0 = std::min(b.y0, q.y - W); b.y1 = std::max(b.y1, q.y + W);
    }
}
// mirrored curved blades grown from a number, fitted to the unit square
static void growSigil(SymCtx& c) {
    Rng r((u32)c.n * 7919u + c.kind * 131u); auto add = [&](float x0, float y0, float x1, float y1, float x2, float y2, float w) { Blade b; b.x[0] = x0; b.x[1] = x1; b.x[2] = x2; b.y[0] = y0; b.y[1] = y1; b.y[2] = y2; b.w = std::min(w, .15f * (len2(x1 - x0, y1 - y0) + len2(x2 - x1, y2 - y1))) * (.5f + c.w); bakeBlade(b); c.bl.push_back(b); };
    if (c.kind == SY_SIGIL) {
        add(0, -1.05f, 0, 0, 0, 1.15f, .09f); int n = 4 + r.i(3);
        for (int i = 0; i < n; i++) { float y = lerpf(-.65f, .6f, i / (n - 1.f)), l = r.range(.6f, 1.15f), up = r.range(-.75f, .75f), bow = r.range(-.6f, .6f); add(-.02f, y, l * .55f, y + bow, l, y + up, r.range(.07f, .13f)); if (r.chance(.6f)) { float up2 = r.chance(.7f) ? -1.f : 1.f; add(l * .3f, y + bow * .4f, l * .62f, y + bow * .4f + up2 * .1f, l * r.range(.8f, 1.05f), y + bow * .4f + up2 * r.range(.4f, .7f), .06f); } }
    } else if (c.kind == SY_DAGGER) {
        add(0, -1.3f, 0, .2f, 0, 1.4f, .13f); int n = 3 + r.i(3);
        for (int i = 0; i < n; i++) { float y = lerpf(-.7f, .7f, i / (n - 1.f)) + r.range(-.08f, .08f), l = r.range(.28f, .6f); add(-.02f, y, l, y + r.range(-.1f, .15f), l * .9f, y - r.range(.2f, .6f) * (r.chance(.3f) ? -1 : 1), r.range(.06f, .1f)); }
    } else {
        add(0, -.45f, 0, 0, 0, .6f, .09f); int n = 4 + r.i(3);
        for (int i = 0; i < n; i++) { float k = i / (n - 1.f), l = lerpf(2.f, .7f, k) * r.range(.85f, 1.1f); add(.04f, lerpf(-.1f, .3f, k), l * .45f, lerpf(-.75f, .1f, k) + r.range(-.15f, .15f), l, lerpf(-.45f, .75f, k), lerpf(.13f, .08f, k)); }
    }
    float mx = .01f, y0 = 9, y1 = -9;
    for (auto& b : c.bl) { mx = std::max(mx, b.x1); y0 = std::min(y0, b.y0); y1 = std::max(y1, b.y1); }
    float sx = .98f / mx, sy = 1.96f / (y1 - y0), cy = (y0 + y1) / 2;   // blade widths follow the smaller scale
    for (auto& b : c.bl) { for (int i = 0; i < 3; i++) { b.x[i] *= sx; b.y[i] = (b.y[i] - cy) * sy; } b.w *= std::min(sx, sy); bakeBlade(b); }
}
static void symPrep(SymCtx& c) {
    if (c.kind == SY_SIGIL || c.kind == SY_DAGGER || c.kind == SY_WINGS) growSigil(c);
    Rng r((u32)c.n * 977u + 5);
    if (c.kind == SY_BLOB) { c.bx.push_back(vec3(0, 0, .42f)); for (int i = 0; i < c.n; i++) { float a = i * 2 * PI / std::max(1, c.n) + r.range(-.4f, .4f), l = r.range(.4f, .72f); c.bx.push_back(vec3(cosf(a) * l, sinf(a) * l, r.range(.13f, .27f))); } }
    if (c.kind == SY_BARCODE) { float x = 0; bool on = true; for (int i = 0; i < c.n * 2; i++) { float w = 1.f + r.i(3); if (on) c.bx.push_back(vec3(x, x + w, 0)); x += w; on = !on; } float e = c.bx.back().y; for (auto& b : c.bx) { b.x = b.x / e * 2 - 1; b.y = b.y / e * 2 - 1; } }
    if (c.kind == SY_CIRCUIT) for (int i = 0; i < c.n; i++) c.bx.push_back(vec3(r.range(-.95f, -.1f), r.range(.05f, .85f), r.chance(.5f) ? 1.f : -1.f));
}

static bool starIn(float x, float y, int n, float inner) {   // straight-edged star polygon
    float r = len2(x, y), s = PI / n, a = fabsf(wrapf(atan2f(x, -y) + s, 2 * s) - s); float px = r * cosf(a), py = r * sinf(a), qx = inner * cosf(s), qy = inner * sinf(s);
    return (px - 1) * qy - py * (qx - 1) < 0;
}
static bool boxIn(float x, float y, float cx, float cy, float hx, float hy) { return fabsf(x - cx) < hx && fabsf(y - cy) < hy; }

// is the point inside the symbol? x and y run -1..1 (y down), n is the count, w the weight 0..1
static bool symIn(const SymCtx& c, float x, float y) {
    const int n = std::max(1, c.n); const float w = c.w, r = len2(x, y), a = atan2f(y, x), ln = .02f + w * .12f;
    switch (c.kind) {
    case SY_SPARK: { float k = lerpf(.3f, .95f, w); return powf(fabsf(x), k) + powf(fabsf(y), k) < 1; }
    case SY_LONGSPARK: { float k = lerpf(.3f, .95f, w); return powf(fabsf(x), k) + powf(fabsf(y + .25f) / (y < -.25f ? .75f : 1.25f), k) < 1; }
    case SY_TWINSPARK: { float k = lerpf(.3f, .95f, w), u = (x + y) * .7071f / .6f, v = (x - y) * .7071f / .6f; return powf(fabsf(x), k) + powf(fabsf(y), k) < 1 || powf(fabsf(u), k) + powf(fabsf(v), k) < 1; }
    case SY_STARBURST: return starIn(x, y, std::max(3, n), lerpf(.25f, .9f, w));
    case SY_THORNBALL: { float t = fabsf(fractf(a / (2 * PI) * n + .5f) * 2 - 1); float in = lerpf(.2f, .7f, w); return r < in + (1 - in) * powf(1 - t, 3.f); }
    case SY_BURSTRING: return starIn(x, y, std::max(3, n), lerpf(.6f, .92f, w)) && r > lerpf(.7f, .3f, w);
    case SY_SIGIL: case SY_DAGGER: case SY_WINGS: for (auto& b : c.bl) if (inBlade(b, fabsf(x), y)) return true; return false;
    case SY_GLOBE: {
        if (r > 1) return false; if (r > 1 - ln) return true; float m = sqrtf(std::max(0.f, 1 - y * y));
        for (int i = 0; i <= n / 2; i++) { float k = sinf(i * PI / n); if (fabsf(fabsf(x) - k * m) < ln * .5f * std::max(.35f, 1.f)) return true; }
        for (int i = 0; i <= n / 2; i++) { float k = sinf(i * PI / n); if (k < .97f && fabsf(fabsf(y) - k) < ln * .5f) return true; } return false; }
    case SY_PLANET: {
        float cs = .94f, sn = .34f, X = x * 1.5f, u = X * cs + y * sn, v = -X * sn + y * cs, e = len2(u / 1.42f, v / .36f), R = len2(X, y), hw = .06f + w * .12f; bool ring = e < 1 && e > 1 - hw * 1.6f, halo = e < 1 + hw * .9f && e > 1 - hw * 2.6f;
        if (R < .68f && !(halo && v > 0)) return true; return ring && (v > 0 || R > .75f); }
    case SY_ORBITS: { if (r < .1f + w * .2f) return true; for (int i = 0; i < n; i++) { float t = i * PI / n, u = x * cosf(t) + y * sinf(t), v = -x * sinf(t) + y * cosf(t), e = len2(u, v / .34f); float g = len2(u, v / (.34f * .34f)); if (fabsf(e - (1 - ln)) * e / std::max(g, .05f) < ln * .5f) return true; if (len2(u - .8f, v - .19f) < ln * 1.1f) return true; } return false; }
    case SY_SMILEY: case SY_MELT: {
        float X = x, Y = y; if (c.kind == SY_MELT) { float s = sat((Y + .3f)); X += .1f * sinf(Y * 5 + c.n) * s; float dr = .5f + .5f * sinf(X * 9 + c.n * 1.7f); Y = Y * 1.28f + .24f; if (Y > 0) Y -= Y * .42f * dr; }
        float R = len2(X, Y); if (R > .98f) return false; if (len2((fabsf(X) - .32f) / .13f, (Y + .3f) / .25f) < 1) return false;
        float m = len2(X, Y - .02f); if (Y > .1f && fabsf(m - .6f) < .03f + w * .1f) return false; if (len2(fabsf(X) - .6f, Y - .1f) < .05f + w * .1f) return false; return true; }
    case SY_TARGET: { if (fabsf(x) < ln * .3f || fabsf(y) < ln * .3f) { if (r > .1f && r < 1) return true; } if (r > .94f) return false; return fractf(r * n + .5f) < .15f + w * .7f && r * n > .5f; }
    case SY_REGMARK: return (fabsf(x) < ln * .5f && fabsf(y) < 1) || (fabsf(y) < ln * .5f && fabsf(x) < 1) || fabsf(r - .62f) < ln * .5f || (r < .3f && x * y > 0);
    case SY_BRACKETS: { float X = fabsf(x), Y = fabsf(y), t = .04f + w * .2f; if (X > 1 || Y > 1) return false; return ((X > 1 - t && Y > .55f) || (Y > 1 - t && X > .55f)) || (X < t * .4f && Y < .22f) || (Y < t * .4f && X < .22f); }
    case SY_TREFOIL: { if (r < .16f) return true; float t = fractf(a / (2 * PI) * n + .25f); return r > .27f && r < 1 && t < .2f + w * .6f; }
    case SY_TRIRING: { for (int i = 0; i < n; i++) { float t = i * 2 * PI / n - PI / 2; if (fabsf(len2(x - cosf(t) * .42f, y - sinf(t) * .42f) - .5f) < .03f + w * .11f) return true; } return false; }
    case SY_FLOWER: { float p = fabsf(cosf(a * n * .5f)); return r < lerpf(.35f, .75f, w) + (1 - lerpf(.35f, .75f, w)) * powf(p, .55f) && r > .2f; }
    case SY_DAISY: { float s = 2 * PI / n, t = wrapf(a + s / 2, s) - s / 2, u = r * cosf(t), v = r * sinf(t); return len2((u - .66f) / .33f, v / (.33f * std::min(1.f, .4f + w) * sinf(s / 2) * 2.1f)) < 1 || r < .22f; }
    case SY_ASTERISK: { float s = 2 * PI / n, t = wrapf(a + PI / 2 + s / 2, s) - s / 2; return r < 1 && r * cosf(t) > 0 && fabsf(r * sinf(t)) < .05f + w * .24f * (.45f + .55f * r); }
    case SY_CHEVRONS: { float u = (x + 1) / 2 * (n + .6f) - (1 - fabsf(y)) * .6f; return u >= 0 && u < n && fractf(u) < .25f + w * .5f; }
    case SY_ARROW: { if (x > 1 || x < -1) return false; if (x > 0) return fabsf(y) < 1 - x; return fabsf(y) < .15f + w * .5f; }
    case SY_LONGARROW: { float t = .08f + w * .35f; if (fabsf(y) < t && x > -1 && x < .92f) return true; float u = (1 - x) * c.asp; return u > 0 && u < 1.35f && fabsf(fabsf(y) - u * .85f) < t * 1.3f && fabsf(y) < 1; }
    case SY_SPIN: { float t = wrapf(a, 2 * PI) / (2 * PI) * n, f = fractf(t), R0 = .72f, hw = .07f + w * .16f; if (f < .62f) return fabsf(r - R0) < hw; if (f < .92f) return fabsf(r - R0) < hw * 2.1f * (.92f - f) / .3f; return false; }
    case SY_BARCODE: for (auto& b : c.bx) if (x >= b.x && x < b.x + (b.y - b.x) * (.6f + w * .8f)) return fabsf(y) < 1; return false;
    case SY_MATRIX: { if (fabsf(x) >= 1 || fabsf(y) >= 1) return false; int i = (int)((x + 1) / 2 * n), j = (int)((y + 1) / 2 * n); if (i == 0 || j == n - 1) return true; if (j == 0) return i % 2 == 0; if (i == n - 1) return j % 2 == 1; return hashf(i, j, n * 31) < w; }
    case SY_CHECKER: { if (fabsf(x) >= 1 || fabsf(y) >= 1) return false; int i = (int)((x + 1) / 2 * n), j = (int)((y + 1) / 2 * n); return (i + j) % 2 == 0; }
    case SY_CHECKBALL: { if (r >= 1) return false; if (r > .975f) return true; float k = r > 0 ? asinf(r) / r : 1, u = x * k, v = y * k; return ((int)floorf(u * n / PI + 50.5f) + (int)floorf(v * n / PI + 50.5f)) % 2 == 0; }
    case SY_WARPGRID: { if (fabsf(x) > 1 || fabsf(y) > 1) return false; float k = 1 + (.9f) * expf(-r * r * 4), u = x * k, v = y * k; k = lerpf(k, 1, smooth01(std::max(fabsf(x), fabsf(y)))); u = x * k; v = y * k; float g = .06f + w * .3f; if (std::max(fabsf(x), fabsf(y)) > 1 - g / n) return true; float fu = fabsf(fractf((u + 1) / 2 * n + .5f) - .5f), fv = fabsf(fractf((v + 1) / 2 * n + .5f) - .5f); return fu < g * .5f || fv < g * .5f; }
    case SY_TUNNEL: { if (std::max(fabsf(x), fabsf(y)) >= 1) return false; float s = 1; for (int i = 0; i < n; i++) { float t = i * .16f, u = x * cosf(t) + y * sinf(t), v = -x * sinf(t) + y * cosf(t); float q = std::max(fabsf(u), fabsf(v)); if (q > s) return false; if (q > s * (1 - (.06f + w * .16f))) return true; s *= .8f; } return false; }
    case SY_FLOORGRID: { if (fabsf(x) > 1 || fabsf(y) > 1) return false; float t = (y + 1) / 2, z = 1 / (t * .95f + .05f), g = .05f + w * .25f; if (y > 1 - ln * .6f || y < -1 + ln * .4f) return true; float u = x * (1 + (z - 1) * .28f) * n * .5f; float fz = fabsf(fractf(z * 1.f + .5f) - .5f), fu = fabsf(fractf(u + .5f) - .5f); return fu < g * .5f || (z < 9 && fz < g * .5f * std::min(z, 1.6f) * .6f); }
    case SY_HALFTONE: { if (fabsf(x) >= 1 || fabsf(y) >= 1) return false; float v = (y + 1) / 2 * n; int j = (int)v; float u = (x + 1) / 2 * n + (j & 1) * .5f; float R = lerpf(.62f, .04f, (j + .5f) / n) * (.5f + w), cx = floorf(u) + .5f; float wx = (cx - (j & 1) * .5f) / n * 2 - 1; if (fabsf(wx) > 1 - R / n) return false; return len2(u - cx, fractf(v) - .5f) < std::min(R, .5f); }
    case SY_DOTBALL: { float u = (x + 1) / 2 * n, v = (y + 1) / 2 * n, cx = (floorf(u) + .5f) / n * 2 - 1, cy = (floorf(v) + .5f) / n * 2 - 1, R = 1 - (cx * cx + cy * cy); if (R <= .04f) return false; return len2(fractf(u) - .5f, fractf(v) - .5f) < .5f * sqrtf(R) * (.5f + w); }
    case SY_WAVES: { if (fabsf(x) > 1) return false; for (int i = 0; i < n; i++) { float cy = -1 + (i + .5f) * 2 / n + sinf(x * PI * 2.5f) * .55f / n; if (fabsf(y - cy) < (.12f + w * .5f) / n) return true; } return false; }
    case SY_SPIRAL: { if (r > 1) return false; return fractf(r * n * .5f - a / (2 * PI)) < .2f + w * .6f; }
    case SY_INFINITY: {   // a lemniscate, a little fatter on the outside of each loop
        float hw = .07f + w * .3f, X = x * c.asp, px = 0, py = 0; for (int i = 0; i <= 56; i++) { float t = i * 2 * PI / 56, s = sinf(t), k = cosf(t) / (1 + s * s), qx = k * (c.asp - hw), qy = k * s * 2.82f * (1 - hw); if (i) { float u, d = segD(X, y, px, py, qx, qy, &u); if (d < hw * (.62f + .38f * std::min(1.f, fabsf(lerpf(px, qx, u)) / c.asp * 1.2f))) return true; } px = qx; py = qy; } return false; }
    case SY_EYE: { float lid = 1 - x * x, t = .1f + w * .25f; if (fabsf(x) > 1 || fabsf(y) > lid) return false; if (fabsf(y) > lid - t * std::min(1.f, lid + .35f)) return true; float R = len2(x * c.asp, y); if (R < .2f) return false; return R < .52f; }
    case SY_BOLT: { float t = .25f + w * .5f, u = x + y * .55f; if (fabsf(y) > 1) return false; if (y < .12f && y > -1) { float l = -.5f + 0.f, h = l + t * 1.5f; if (u > l - .05f && u < h - .02f && x < 1) return true; } if (y > -.12f) { float k = (1 - y) / 1.12f; float l = .52f - t * 1.5f * k * 1.f; return u > l - .0f && u < .52f + .03f * k; } return false; }
    case SY_BUTTERFLY: {
        float X = fabsf(x) * c.asp; auto wing = [&](float cx, float cy, float rx, float ry, float an, float pinch) { float dx = X - cx, dy = y - cy, u = dx * cosf(an) + dy * sinf(an), v = -dx * sinf(an) + dy * cosf(an); return len2(u / rx, v / (ry * (1 + pinch * u / rx))); };
        if (len2(X / .06f, (y - .08f) / .5f) < 1) return true; for (int i = 0; i < 8; i++) { float t0 = i / 8.f, t1 = (i + 1) / 8.f; if (segD(X, y, .02f + .3f * t0 * t0, -.38f - .55f * t0, .02f + .3f * t1 * t1, -.38f - .55f * t1) < .022f) return true; }
        if (X < .085f) return false; float a1 = wing(.64f, -.34f, .62f, .4f, -.62f, .42f), b1 = wing(.48f, .48f, .48f, .3f, .72f, .35f), k = .05f + w * .25f; if (a1 < 1) return !(a1 < 1 - k * 1.5f && a1 > 1 - k * 2.6f) && !(len2(X - .82f, y + .48f) < .05f + w * .16f); if (b1 < 1) return !(b1 < 1 - k * 1.7f && b1 > 1 - k * 3.f); return false; }
    case SY_HEXNUT: { float m = 0; for (int i = 0; i < n; i++) { float t = i * 2 * PI / n; m = std::max(m, x * cosf(t) + y * sinf(t)); } return m < cosf(PI / std::max(3, n)) && r > lerpf(.8f, .2f, w); }
    case SY_BLOB: { float s = 0; for (auto& b : c.bx) { float dx = x - b.x, dy = y - b.y; s += b.z * b.z / (dx * dx + dy * dy + 1e-5f); } return s > lerpf(1.9f, .95f, w) && fabsf(x) < 1 && fabsf(y) < 1; }
    case SY_HAZARD: { if (fabsf(x) > 1 || fabsf(y) > 1) return false; return fractf((x + 1) / 2 * n + y * .5f * n / std::max(.2f, c.asp)) < w; }
    case SY_LOADBAR: { float t = .16f, tx = t / c.asp; if (fabsf(x) > 1 || fabsf(y) > 1) return false; if (fabsf(y) > 1 - t || fabsf(x) > 1 - tx) return true; float u = (x + 1 - 2 * tx) / (2 - 4 * tx); if (fabsf(y) > 1 - 2 * t || u < 0 || u > 1) return false; return fractf(u * n) < .7f && floorf(u * n) < w * n; }
    case SY_PLUSES: { if (fabsf(x) > 1 || fabsf(y) > 1) return false; float u = fabsf(fractf((x + 1) / 2 * n) - .5f), v = fabsf(fractf((y + 1) / 2 * n) - .5f), t = .03f + w * .14f; return (u < t && v < .33f) || (v < t && u < .33f); }
    case SY_HELIX: { if (fabsf(x) > 1) return false; float p = x * PI * n * .5f, A = sinf(p) * .82f, sl = sqrtf(1 + powf(cosf(p) * .82f * PI * n * .5f / c.asp, 2.f)), t = (.06f + w * .2f); if (fabsf(y - A) < t * sl || fabsf(y + A) < t * sl) return true; float f = fabsf(fractf(x * n * 2.f) - .5f); return f < .1f + w * .1f && fabsf(y) < fabsf(A); }
    case SY_DIAL: { float s = 2 * PI / n, t = fabsf(wrapf(a + s / 2, s) - s / 2) * r; int k = (int)floorf(wrapf(a + s / 2, 2 * PI) / s); bool big = k % std::max(1, n / 12) == 0; if (r < 1 && r > (big ? .72f : .84f) && t < (big ? .018f : .009f) * (1 + w * 2)) return true; if (fabsf(r - .62f) < .008f + w * .03f) return true; float u = x * .8f - y * .6f, v = x * .6f + y * .8f; return (u > 0 && u < .56f && fabsf(v) < .05f * (1 - u / .56f) + .004f) || r < .07f; }
    case SY_YIN: { if (r > 1) return false; if (r > 1 - (.03f + w * .08f)) return true; float t = len2(x, y + .5f), b = len2(x, y - .5f); if (t < .16f) return false; if (b < .16f) return true; if (t < .5f) return true; if (b < .5f) return false; return x > 0; }
    case SY_CIRCUIT: {
        float t = .02f + w * .06f, X = x * c.asp; int i = 0; for (auto& b : c.bx) { float y0 = -.85f + 1.7f * (i + .5f) / c.bx.size(), k = b.z * .8f / c.bx.size() * (1), x0 = -c.asp + .1f, x1 = b.x * c.asp, x2 = x1 + fabsf(k), x3 = b.y * c.asp; float y1 = clampf(y0 + k, -.9f, .9f); if (x3 < x2) x3 = x2 + .05f;
            if (segD(X, y, x0, y0, x1, y0) < t || segD(X, y, x1, y0, x2, y1) < t || segD(X, y, x2, y1, x3, y1) < t) { if (len2(X - x3, y - y1) > t * 1.2f) return true; } float e = len2(X - x3, y - y1); if (e < t * 2.6f && e > t * 1.2f) return true; if (len2(X - x0, y - y0) < t * 2.2f) return true; i++; } return false; }
    case SY_SEGBAR: { if (fabsf(x) >= 1 || fabsf(y) >= 1) return false; float u = (x + 1) / 2 * n; int i = (int)u; if (y < -.05f) return !(fractf(u) < .16f && i > 0 && hashf(i, n, 17) < .55f); if (y < .25f) return false; if (y < .25f + .16f) return true; return fractf(u * 3) < .14f + w * .28f; }
    case SY_PINS: { if (fabsf(x) >= 1 || fabsf(y) >= 1) return false; float u = (x + 1) / 2 * n, X = (fractf(u) - .5f) * 2 * c.asp / n; if (y < -.72f) return fractf(u * 1.5f + .3f) > .1f; if (y < -.58f) return false; if (y < -.3f) return fractf(u) > .07f; float t = .02f + w * .05f, R = .2f, d = len2(X, y - .78f); return (fabsf(X) < t && y < .58f) || (d < R && d > R - t * 2); }
    case SY_RINGS: { if (r > 1) return false; if (r > .95f || (r > .8f && r < .84f)) return true; float t = fabsf(wrapf(a + PI * .75f + PI, 2 * PI) - PI); return r > .36f && r < .36f + .1f + w * .3f && t > .22f; }
    case SY_LADDER: { if (fabsf(x) >= 1 || fabsf(y) >= 1) return false; float cell = 2 * c.asp / n, X = (fractf((x + 1) / 2 * n) - .5f) * cell, R = std::min(.24f, cell * .46f); return len2(X, fabsf(y) - (1 - R)) < R || (fabsf(X) < R * (.35f + w * .6f) && fabsf(y) < 1 - R) || (fabsf(fabsf(y) - (1 - R)) < R * .25f && fabsf(x) < 1 - cell * .5f / c.asp); }
    case SY_DOTGRID: { if (fabsf(x) >= 1 || fabsf(y) >= 1) return false; float m = std::max(1.f, floorf(n / c.asp + .5f)), u = fractf((x + 1) / 2 * n) - .5f, v = fractf((y + 1) / 2 * m) - .5f; return len2(u, v) < .1f + w * .3f; }
    case SY_ORB: case SY_SMOKE: {   // one bit shading on a coarse grid of square dots
        float m = std::max(2.f, floorf(n / c.asp + .5f)), u = (x + 1) / 2 * n, v = (y + 1) / 2 * m; if (u < 0 || v < 0 || u >= n || v >= m) return false; int i = (int)u, j = (int)v; float X = (i + .5f) / n * 2 - 1, Y = (j + .5f) / m * 2 - 1, R = len2(X, Y), k;
        if (c.kind == SY_ORB) { if (R > .98f) return false; float z = sqrtf(1 - R * R); k = std::max(0.f, X * -.5f + Y * -.55f + z * .67f); k = k * k * 1.15f + .22f * sat((R - .8f) * 5) * sat(X + Y); }
        else { float an = atan2f(Y * 1.1f - .1f, X), q = tnoise(X * 3 + 20, Y * 3 + 20, 64, 64, 71) * 2, f = 1 - fabsf(tnoise((an + PI) / (2 * PI) * 22 + q, R * 2.4f + 9, 22, 64, 72) * 2 - 1); k = powf(f, 2.6f) * sat(1.25f - R) + .75f * sat(.42f - R + q * .1f) * tnoise(X * 7 + 9, Y * 7 + 9, 64, 64, 73) * 1.7f; }
        return k * (.6f + w * .9f) > bayer(i, j); }
    case SY_CELLS: {   // a web of uneven cells
        if (fabsf(x) >= 1 || fabsf(y) >= 1) return false; float u = (x + 1) / 2 * n, v = (y + 1) / 2 * n / c.asp, d1 = 9, d2 = 9; int I = (int)floorf(u), J = (int)floorf(v); for (int j = J - 2; j <= J + 2; j++) for (int i = I - 2; i <= I + 2; i++) { float d = len2(u - i - .1f - .8f * hashf(i + 9, j + 9, 81), v - j - .1f - .8f * hashf(i + 9, j + 9, 82)); if (d < d1) { d2 = d1; d1 = d; } else d2 = std::min(d2, d); } return d2 - d1 < .05f + w * .3f; }
    case SY_FUNNEL: {   // a grid pulled down into a hole
        if (fabsf(x) >= 1 || fabsf(y) >= 1) return false; float X = x * c.asp - .12f, Y = (y - .1f) * 1.7f, R = len2(X, Y); float hole = .2f; Y -= .55f * expf(-R * 2.2f); R = len2(X, Y); if (R < hole) return false; float g = .03f + w * .13f, q = (R - hole) * 5 + 1.1f * logf(R / hole), f = fabsf(fractf(q + .5f) - .5f), an = atan2f(Y, X) / (2 * PI) * n, h = fabsf(fractf(an + .5f) - .5f) * R * 2 * PI / n; return f < g * std::min(1.f, .4f + R) * 1.6f || h < g * .13f * (.5f + R); }
    }
    return false;
}

// ---------------------------------------------------------------- lettering
// One skeleton alphabet on a 5 by 7 grid (pairs of x,y digits, commas between strokes), dressed up as several faces
static const char* skel(char ch) {
    switch (ch) {
    case 'A': return "06004046,0343"; case 'B': return "003033030600,03334346 06"; case 'C': return "40000646"; case 'D': return "003042443606 00"; case 'E': return "40000646,0333"; case 'F': return "400006,0333";
    case 'G': return "400006464323"; case 'H': return "0006,4046,0343"; case 'I': return "2026"; case 'J': return "40460604"; case 'K': return "0006,400346"; case 'L': return "000646"; case 'M': return "06004046,2024";
    case 'N': return "06004640"; case 'O': return "0040460600"; case 'P': return "0600404303"; case 'Q': return "0040460600,3437"; case 'R': return "0600404303,2346"; case 'S': return "400003434606"; case 'T': return "0040,2026";
    case 'U': return "00064640"; case 'V': return "0004264440"; case 'W': return "00064640,2226"; case 'X': return "0046,4006"; case 'Y': return "0002234240,2326"; case 'Z': return "00400646";
    case '0': return "0040460600,1531"; case '1': return "102026"; case '2': return "004043030646"; case '3': return "00404606,1343"; case '4': return "000343,4046"; case '5': return "4000023244 4606"; case '6': return "400006464303"; case '7': return "00404226";
    case '8': return "0040460600,0343"; case '9': return "430300404606"; case '.': return "2626"; case ',': return "2527"; case '-': return "1333"; case '+': return "1333,2224"; case '/': return "0640"; case '\\': return "0046"; case ':': return "2222,2525";
    case '_': return "0646"; case '!': return "2024,2626"; case '?': return "00404323 24,2626"; case '#': return "1016,3036,0242,0444"; case '(': case '[': return "30101636"; case ')': case ']': return "10303616"; case '*': return "2125,1234,3214";
    case '&': return "4000063643,0343"; case '%': return "0640,1010,3636"; case '=': return "0242,0444"; case '>': return "014305"; case '<': return "410345"; case '\'': return "2021"; case '"': return "1011,3031"; case '@': return "4606004044242242"; case '$': return "400003434606,2026"; case '|': return "2026";
    }
    return "";
}
static void skelSpan(char ch, float& x0, float& x1) { x0 = 0; x1 = 4; if (strchr("I.,:!'|", ch)) { x0 = x1 = 2; } else if (strchr("()[]-+\"*", ch)) { x0 = 1; x1 = 3; } else if (ch == '1') { x0 = 1; x1 = 2; } else if (ch == ' ') { x0 = 0; x1 = 1.6f; } }
enum Face { FA_ORBIT, FA_CHAMFER, FA_STENCIL, FA_THORN, FA_MATRIX, FA_INLINE, FA_SLICE, FA_TALL, FA_WIDE, FA_PIXEL, FA_BUILTIN };
struct FaceInfo { std::string name; std::wstring gdi; int px; };   // px > 0: a pixel font drawn at that size
static std::vector<FaceInfo> g_faces = { { "Orbit", L"", 0 }, { "Chamfer", L"", 0 }, { "Stencil", L"", 0 }, { "Thorn", L"", 0 }, { "Matrix", L"", 0 }, { "Inline", L"", 0 }, { "Slice", L"", 0 }, { "Tall", L"", 0 }, { "Wide", L"", 0 }, { "Pixel", L"", 12 } };
// how wide a face draws the grid, and the space between letters in grid steps
static float faceStretch(int f) { return f == FA_TALL ? .3f : f == FA_WIDE ? 1.8f : 1.f; }
static float faceGap(int f, float wt, float spacing) { return f == FA_TALL ? (wt + .32f + spacing * 2) / .3f : f == FA_WIDE ? (wt * 1.05f + .5f + spacing * 4) / 1.8f : .8f + wt * .55f + spacing * 4; }

static std::string ttfFace(const u8* d, size_t N) {   // family name out of a font file
    auto b16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto b32 = [&](size_t o) { return b16(o) << 16 | b16(o + 2); }; if (N < 12) return "";
    std::wstring face; int best = 0; u32 nt = b16(4);
    for (u32 i = 0; i < nt; i++) {
        size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; size_t t = b32(r + 8); u32 cnt = b16(t + 2), so = b16(t + 4);
        for (u32 k = 0; k < cnt; k++) {
            size_t e = t + 6 + 12 * k; u32 plat = b16(e), lang = b16(e + 4), nid = b16(e + 6), ln = b16(e + 8); size_t s = t + so + b16(e + 10); if (nid != 1 || s + ln > N) continue;
            int sc = plat == 3 ? (lang == 0x409 ? 4 : 3) : plat == 0 ? 2 : 1; if (sc <= best) continue; best = sc; face.clear();
            if (plat == 1) for (u32 q = 0; q < ln; q++) face.push_back(d[s + q]); else for (u32 q = 0; q + 1 < ln; q += 2) face.push_back((wchar_t)b16(s + q));
        }
    }
    return narrow(face);
}
// any .ttf / .otf put in fonts\ next to the exe becomes a face
static void loadUserFonts(const std::string& dir) {
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(widen(dir + "\\*.*").c_str(), &fd); if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::string n = narrow(fd.cFileName); if (n.size() < 5) continue; std::string e = n.substr(n.size() - 4); for (auto& c : e) c = (char)tolower((u8)c); if (e != ".ttf" && e != ".otf") continue;
        std::vector<u8> d; if (!readFile(dir + "\\" + n, d)) continue; std::string f = ttfFace(d.data(), d.size()); if (f.empty() || !AddFontResourceExW(widen(dir + "\\" + n).c_str(), FR_PRIVATE, 0)) continue;
        g_faces.push_back({ n.substr(0, n.size() - 4), widen(f), 0 }); LOG("font: %s (%s)", n.c_str(), f.c_str());
    } while (FindNextFileW(h, &fd) && g_faces.size() < 40);
    FindClose(h);
}

struct Stroke { float ax, ay, bx, by; bool ca, cb; float cx, u; };   // caps at a / b, glyph centre
struct TextArt { std::vector<Stroke> s; std::vector<vec3> dots; float w = 0; };
// the tall face gives busy letters more room, or their strokes would fill them up
static float letterK(int face, char ch) { if (face != FA_TALL) return 1; return strchr("MW", ch) ? 2.7f : strchr("N#&@%", ch) ? 2.f : strchr("KXVY", ch) ? 1.35f : 1.f; }
static float textUnits(const std::string& t, float gap, int face) { float w = 0; for (size_t i = 0; i < t.size(); i++) { float a, b; char ch = (char)toupper((u8)t[i]); skelSpan(ch, a, b); w += (b - a) * letterK(face, ch); if (i + 1 < t.size()) w += gap; } return w; }
static float textAspect(const std::string& t, int face, float weight, float spacing);

// strokes of a whole line in pixels: kx, ky are the size of a grid step
static void buildText(const std::string& t, int face, float gap, float kx, float ky, float half, float ox, float oy, TextArt& out) {
    float pen = 0;
    for (char raw : t) {
        char ch = (char)toupper((u8)raw); float x0, x1; skelSpan(ch, x0, x1); const char* p = skel(ch); const float lk = letterK(face, ch); float cx = ox + (pen + (x1 - x0) * lk / 2) * kx;
        while (*p) {
            std::vector<vec3> v; while (*p && *p != ',') { if (*p == ' ') { p++; continue; } v.push_back(vec3(ox + (pen + (p[0] - '0' - x0) * lk) * kx, oy + (p[1] - '0') * ky, 0)); p += 2; } if (*p == ',') p++;
            bool closed = v.size() > 2 && v.front().x == v.back().x && v.front().y == v.back().y; std::vector<vec3> q;
            bool sharp = face == FA_THORN; int m = (int)v.size(); int steps = face == FA_CHAMFER || face == FA_SLICE ? 1 : 6;
            for (int i = 0; i < m; i++) {
                bool corner = (i > 0 && i < m - 1) || closed; if (corner && strchr("BDEFLPR", ch) && v[i].x < ox + pen * kx + kx * .1f) corner = false; if (face == FA_TALL && strchr("NMW", ch)) corner = false;   // square stems keep D apart from O
                if (sharp || !corner) { q.push_back(v[i]); continue; }
                if (closed && i == m - 1) break; vec3 a = i ? v[i - 1] : v[m - 2], c = v[i], b = v[i + 1]; float la = len2(a.x - c.x, a.y - c.y), lb = len2(b.x - c.x, b.y - c.y), R = std::min(std::min(la, lb) * .5f, std::max(half * 1.5f, std::min(kx, ky) * 1.05f));
                vec3 s = c + (a - c) * (R / std::max(la, 1e-3f)), e = c + (b - c) * (R / std::max(lb, 1e-3f)); for (int k = 0; k <= steps; k++) { float f = (float)k / steps, g = 1 - f; q.push_back(s * (g * g) + c * (2 * f * g) + e * (f * f)); if (steps == 1) continue; }
            }
            if (closed && !sharp && (q.back().x != q.front().x || q.back().y != q.front().y || q.size() < 2)) q.push_back(q.front());
            if (q.size() == 1) q.push_back(q[0]);
            for (size_t i = 0; i + 1 < q.size(); i++) { Stroke s = { q[i].x, q[i].y, q[i + 1].x, q[i + 1].y, !closed && i == 0, !closed && i + 2 == q.size(), cx, 0 }; out.s.push_back(s); }
        }
        pen += (x1 - x0) * lk + gap;
    }
    out.w = pen - gap;
}
static bool textIn(const TextArt& t, int face, float x, float y, float half, float ky, float oy) {
    for (auto& s : t.s) {
        float dx = s.bx - s.ax, dy = s.by - s.ay, l = len2(dx, dy), ux = l > 1e-4f ? dx / l : 1, uy = l > 1e-4f ? dy / l : 0; float px = x - s.ax, py = y - s.ay, al = px * ux + py * uy, pe = -px * uy + py * ux;
        if (face == FA_THORN) {   // blades: heavy stems, thin bars, sharp corners, and a long spike wherever a stroke ends free
            float ea = s.ca ? half * 2.1f : half * .75f, eb = s.cb ? half * 2.1f : half * .75f, T = (al + ea) / (l + ea + eb); if (T <= 0 || T >= 1) continue; float up = fabsf(uy), fat = up > .9f ? 1.3f : up > .2f ? 1.05f : .72f;
            float body = powf(std::max(0.f, sinf(PI * T)), .7f), join = std::max(s.ca ? 0.f : .75f * (1 - T), s.cb ? 0.f : .75f * T); if (fabsf(pe) < half * fat * std::max(body, join)) return true; continue;
        }
        float a = s.ca ? -half : 0, b = l + (s.cb ? half : 0); bool in = al >= a && al <= b && fabsf(pe) <= half;
        if (!in && !s.ca && px * px + py * py <= half * half) in = true; if (!in && !s.cb && (x - s.bx) * (x - s.bx) + (y - s.by) * (y - s.by) <= half * half) in = true;
        if (!in) continue;
        if (face == FA_STENCIL) { float g = half * .42f; if (fabsf(s.ax - s.bx) > fabsf(s.ay - s.by) || s.ax != s.bx) { if (fabsf(x - s.cx) < g && fabsf(uy) < .3f) continue; } else if (fabsf(s.ax - s.cx) < 1 && fabsf(y - (oy + 3 * ky)) < g) continue; }
        if (face == FA_SLICE) { float v = (y - oy) / (ky * 6); if (v > .52f) { float f = fractf((v - .52f) * 10); if (f < (v - .4f) * .75f) continue; } }
        return true;
    }
    return false;
}

// ---------------------------------------------------------------- distance transform
static void edt1(const float* f, float* d, int n, int* v, float* z) {
    int k = 0; v[0] = 0; z[0] = -1e20f; z[1] = 1e20f;
    for (int q = 1; q < n; q++) { float s; do { int r = v[k]; s = ((f[q] + (float)q * q) - (f[r] + (float)r * r)) / (2.f * (q - r)); } while (s <= z[k] && --k >= 0); k++; v[k] = q; z[k] = s; z[k + 1] = 1e20f; }
    k = 0; for (int q = 0; q < n; q++) { while (z[k + 1] < q) k++; int r = v[k]; d[q] = (float)(q - r) * (q - r) + f[r]; }
}
static void edt2(std::vector<float>& g, int w, int h) {
    parallelFor(w, 32, [&](int a, int b) { std::vector<float> f(h), d(h), z(h + 1); std::vector<int> v(h); for (int x = a; x < b; x++) { for (int y = 0; y < h; y++) f[y] = g[(size_t)y * w + x]; edt1(f.data(), d.data(), h, v.data(), z.data()); for (int y = 0; y < h; y++) g[(size_t)y * w + x] = d[y]; } });
    parallelFor(h, 32, [&](int a, int b) { std::vector<float> d(w), z(w + 1); std::vector<int> v(w); for (int y = a; y < b; y++) { edt1(&g[(size_t)y * w], d.data(), w, v.data(), z.data()); memcpy(&g[(size_t)y * w], d.data(), w * 4); } });
}
static void coverToDist(const std::vector<float>& c, Stamp& s) {
    size_t n = c.size(); std::vector<float> o(n), i(n); const float INF = 1e8f;
    for (size_t k = 0; k < n; k++) { float a = c[k]; if (a >= 1) { o[k] = 0; i[k] = INF; } else if (a <= 0) { o[k] = INF; i[k] = 0; } else { float e = .5f - a; o[k] = e > 0 ? e * e : 0; i[k] = e < 0 ? e * e : 0; } }
    edt2(o, s.w, s.h); edt2(i, s.w, s.h); s.d.resize(n); s.maxIn = .5f;
    for (size_t k = 0; k < n; k++) { s.d[k] = clampf(sqrtf(o[k]) - sqrtf(i[k]), -4096, 4096); s.maxIn = std::max(s.maxIn, -s.d[k]); }
    // three box blurs take the creases and ripples out of the inside, which is what makes chrome look poured
    int r = std::max(1, std::min(14, (int)(s.maxIn * .2f + 1.5f))); s.soft = s.d; std::vector<float> tmp(n); auto cl = [](int i, int m) { return i < 0 ? 0 : i >= m ? m - 1 : i; };
    for (int pass = 0; pass < 3; pass++) {
        parallelFor(s.h, 32, [&](int a, int b) { for (int y = a; y < b; y++) { const float* q = &s.soft[(size_t)y * s.w]; double m = 0; for (int k = -r; k <= r; k++) m += q[cl(k, s.w)]; for (int x = 0; x < s.w; x++) { tmp[(size_t)y * s.w + x] = (float)(m / (2 * r + 1)); m += q[cl(x + r + 1, s.w)] - q[cl(x - r, s.w)]; } } });
        parallelFor(s.w, 32, [&](int a, int b) { for (int x = a; x < b; x++) { double m = 0; for (int k = -r; k <= r; k++) m += tmp[(size_t)cl(k, s.h) * s.w + x]; for (int y = 0; y < s.h; y++) { s.soft[(size_t)y * s.w + x] = (float)(m / (2 * r + 1)); m += tmp[(size_t)cl(y + r + 1, s.h) * s.w + x] - tmp[(size_t)cl(y - r, s.h) * s.w + x]; } } });
    }
    for (size_t k = 0; k < n; k++) s.soft[k] = std::min(s.soft[k], s.d[k] * .45f);
}

// a line of text through GDI, cropped to its ink
struct GdiText { int w = 0, h = 0; std::vector<u8> a; };
static bool gdiText(const std::string& t, const FaceInfo& f, GdiText& o) {
    int em = f.px ? f.px : 220; HFONT font = CreateFontW(-em, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, f.px ? NONANTIALIASED_QUALITY : ANTIALIASED_QUALITY, DEFAULT_PITCH, f.gdi.c_str()); if (!font) return false;
    HDC dc = CreateCompatibleDC(0); HGDIOBJ of = SelectObject(dc, font); std::wstring w = widen(t); SIZE sz = {}; GetTextExtentPoint32W(dc, w.c_str(), (int)w.size(), &sz); int W = std::max(8, std::min(12000, (int)sz.cx + em)), H = std::max(8, (int)sz.cy + em / 2);
    BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = -H; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0);
    if (!bm) { SelectObject(dc, of); DeleteObject(font); DeleteDC(dc); return false; }
    HGDIOBJ ob = SelectObject(dc, bm); memset(bits, 0, (size_t)W * H * 4); SetTextColor(dc, RGB(255, 255, 255)); SetBkMode(dc, TRANSPARENT); TextOutW(dc, em / 2, em / 4, w.c_str(), (int)w.size()); GdiFlush();
    const u32* p = (const u32*)bits; int x0 = W, y0 = H, x1 = -1, y1 = -1; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (p[(size_t)y * W + x] & 0xFF00) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
    if (x1 >= x0) { o.w = x1 - x0 + 1; o.h = y1 - y0 + 1; o.a.resize((size_t)o.w * o.h); for (int y = 0; y < o.h; y++) for (int x = 0; x < o.w; x++) o.a[(size_t)y * o.w + x] = (u8)(p[(size_t)(y + y0) * W + x + x0] >> 8); }
    SelectObject(dc, ob); SelectObject(dc, of); DeleteObject(bm); DeleteObject(font); DeleteDC(dc); return o.w > 0;
}
static bool faceIsGdi(int f) { return f >= FA_PIXEL && f < (int)g_faces.size(); }
static float textAspect(const std::string& t, int face, float weight, float spacing) {   // natural width / height of a line
    if (t.empty()) return 1; if (faceIsGdi(face)) { GdiText g; return gdiText(t, g_faces[face], g) ? (float)g.w / g.h : 1.f; }
    float wt = .4f + weight * 1.6f; return (textUnits(t, faceGap(face, wt, spacing), face) * faceStretch(face) + wt) / (6 + wt);
}

// ---------------------------------------------------------------- making and caching stamps
struct StampKey { bool text; int kind, n; float w, gap, asp; int res; std::string s; };
static void stampCover(const StampKey& k, Stamp& st, std::vector<float>& cov) {
    float asp = k.asp; int iw = asp >= 1 ? k.res : std::max(8, (int)(k.res * asp + .5f)), ih = asp >= 1 ? std::max(8, (int)(k.res / asp + .5f)) : k.res; st.pad = std::max(4, std::min(iw, ih) / 5); st.w = iw + 2 * st.pad; st.h = ih + 2 * st.pad; cov.assign((size_t)st.w * st.h, 0.f);
    const int SS = 3; std::function<bool(float, float)> in;
    SymCtx sc; TextArt ta; std::vector<TextArt> bins; GdiText gt; float half = 0, ky = 0; bool pix = false;
    if (!k.text) { sc.kind = k.kind; sc.n = k.n; sc.w = k.w; sc.asp = asp; symPrep(sc); in = [&](float x, float y) { return symIn(sc, x / iw * 2 - 1, y / ih * 2 - 1); }; }
    else if (faceIsGdi(k.kind)) { if (!gdiText(k.s, g_faces[k.kind], gt)) return; pix = g_faces[k.kind].px > 0; in = [&](float x, float y) { float u = x / iw * gt.w, v = y / ih * gt.h; if (u < 0 || v < 0 || u >= gt.w || v >= gt.h) return false; if (pix) return gt.a[(size_t)(int)v * gt.w + (int)u] > 127; u -= .5f; v -= .5f; int x0 = (int)floorf(u), y0 = (int)floorf(v); auto g = [&](int X, int Y) { return X < 0 || Y < 0 || X >= gt.w || Y >= gt.h ? 0.f : gt.a[(size_t)Y * gt.w + X] / 255.f; }; float fx = u - x0, fy = v - y0; return lerpf(lerpf(g(x0, y0), g(x0 + 1, y0), fx), lerpf(g(x0, y0 + 1), g(x0 + 1, y0 + 1), fx), fy) > .5f; }; }
    else {
        float wt = .4f + k.w * 1.6f, gap = faceGap(k.kind, wt, k.gap); ky = ih / (6 + wt); half = ky * wt / 2; float un = textUnits(k.s, gap, k.kind); float kx = un > .01f ? std::max(.5f, (iw - 2 * half) / un) : ky; buildText(k.s, k.kind, gap, kx, ky, half, half, half, ta);
        if (k.kind == FA_MATRIX) {   // light the dots of a 5 by 7 lamp grid that the skeleton touches
            TextArt sk; float pen = 0; for (char raw : k.s) { char ch = (char)toupper((u8)raw); float x0, x1; skelSpan(ch, x0, x1); TextArt g; buildText(std::string(1, ch), FA_THORN, gap, 1, 1, .1f, 0, 0, g); for (int j = 0; j < 7; j++) for (int i = (int)x0; i <= (int)x1; i++) { float d = 9; for (auto& s : g.s) d = std::min(d, segD((float)i - x0, (float)j, s.ax, s.ay, s.bx, s.by)); if (d < .45f) ta.dots.push_back(vec3(half + (pen + i - x0) * kx, half + j * ky, 0)); } pen += x1 - x0 + gap; }
            float R = std::min(std::min(kx, ky) * .47f, std::max(half, ky * .2f)); in = [&ta, R](float x, float y) { for (auto& d : ta.dots) if ((x - d.x) * (x - d.x) + (y - d.y) * (y - d.y) < R * R) return true; return false; };
        } else {
            // strokes sorted into 24 px columns, so each pixel only looks at the ones near it
            bins.resize(iw / 24 + 1); float m = half * 3.6f + 3; for (auto& s : ta.s) { int a = (int)floorf((std::min(s.ax, s.bx) - m) / 24), b = (int)floorf((std::max(s.ax, s.bx) + m) / 24); for (int i = std::max(0, a); i <= std::min((int)bins.size() - 1, b); i++) bins[i].s.push_back(s); }
            auto bin = [&](float x) -> const TextArt& { return bins[std::max(0, std::min((int)bins.size() - 1, (int)(x / 24)))]; };
            if (k.kind == FA_INLINE) in = [&, bin](float x, float y) { return textIn(bin(x), FA_ORBIT, x, y, half, ky, half) && !textIn(bin(x), FA_ORBIT, x, y, half * .42f, ky, half); };
            else in = [&, bin](float x, float y) { return textIn(bin(x), k.kind, x, y, half, ky, half); };
        }
    }
    // one sample per pixel first, then nine wherever a pixel differs from a neighbor
    std::vector<u8> one((size_t)st.w * st.h, 0); auto outside = [&](int x, int y) { int X = x - st.pad, Y = y - st.pad; return X < -2 || Y < -2 || X > iw + 1 || Y > ih + 1; };
    parallelFor(st.h, 16, [&](int a, int b) { for (int y = a; y < b; y++) for (int x = 0; x < st.w; x++) if (!outside(x, y)) one[(size_t)y * st.w + x] = in(x - st.pad + .5f, y - st.pad + .5f); });
    parallelFor(st.h, 16, [&](int a, int b) { for (int y = a; y < b; y++) for (int x = 0; x < st.w; x++) {
        if (outside(x, y)) continue; const u8* o = &one[(size_t)y * st.w + x]; int v = o[0];
        if (o[-1] == v && o[1] == v && o[-st.w] == v && o[st.w] == v && o[-st.w - 1] == v && o[-st.w + 1] == v && o[st.w - 1] == v && o[st.w + 1] == v) { cov[(size_t)y * st.w + x] = (float)v; continue; }
        float X = (float)(x - st.pad), Y = (float)(y - st.pad); int c = 0; for (int j = 0; j < SS; j++) for (int i = 0; i < SS; i++) if (in(X + (i + .5f) / SS, Y + (j + .5f) / SS)) c++; cov[(size_t)y * st.w + x] = (float)c / (SS * SS); } });
}
static std::map<std::string, StampP> g_stamps;
static StampP getStamp(StampKey k) {
    k.w = roundf(k.w * 50) / 50; k.gap = roundf(k.gap * 50) / 50; k.asp = clampf(k.asp, .02f, 50); k.asp = expf(roundf(logf(k.asp) * 60) / 60); int r = 192; while (r < k.res && r < 1536) r = r * 3 / 2; k.res = r;
    char b[160]; snprintf(b, sizeof b, "%d %d %d %.2f %.2f %.4f %d ", k.text, k.kind, k.n, k.w, k.gap, k.asp, k.res); std::string id = b + k.s; auto it = g_stamps.find(id); if (it != g_stamps.end()) return it->second;
    if (g_stamps.size() > 260) g_stamps.clear();
    StampP s = std::make_shared<Stamp>(); std::vector<float> cov; stampCover(k, *s, cov); coverToDist(cov, *s); g_stamps[id] = s; return s;
}
static inline float stampAt(const Stamp& s, const std::vector<float>& f, float x, float y) {   // bilinear, x and y in stamp pixels
    x = clampf(x - .5f, 0, s.w - 1.001f); y = clampf(y - .5f, 0, s.h - 1.001f); int i = (int)x, j = (int)y; float fx = x - i, fy = y - j; const float* p = &f[(size_t)j * s.w + i];
    return lerpf(lerpf(p[0], p[1], fx), lerpf(p[s.w], p[s.w + 1], fx), fy);
}
