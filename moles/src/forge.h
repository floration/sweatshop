#pragma once
// Everything that is made of metal: the health bars, what comes out of the mouth of a centipede, the slots for that, the pointers
// to the other players and the heart, and two of the pickups. Each is built from solids with a height and a direction at every pixel, lit like
// metal from the upper left, and kept as a small picture (Stamp) until something about it changes.
#include <map>
enum { MT_NONE, MT_IRON, MT_BRASS, MT_RUST, MT_VOID, MT_LIFE, MT_DEAD, MT_GLINT, MT_LOST, MT_OVER };   // LIFE glows in the color of a player, LOST is what a hit has just taken, OVER is health above 100
static const u32 METAL[3][8] = {
    { RAW(0x060409), RAW(0x120f17), RAW(0x221e29), RAW(0x37323f), RAW(0x554f5d), RAW(0x827c88), RAW(0xb9b4ba), RAW(0xf6f2f0) },
    { RAW(0x080405), RAW(0x1a100c), RAW(0x2f1f13), RAW(0x4a341d), RAW(0x6c502d), RAW(0x977648), RAW(0xc8a977), RAW(0xf8eac4) },
    { RAW(0x080304), RAW(0x1a0b0a), RAW(0x2e1410), RAW(0x472218), RAW(0x633626), RAW(0x86543e), RAW(0xb58a70), RAW(0xecd2bc) } };
static const u32 CLEAR = 0xFFFFFFFFu;
// Without color: what is left of somebody, and the whole picture of whoever has just died. The greys are those of the iron.
// monoPal: laid out like a player's colors. monoLevel: how bright a color is, as a place between the eight greys
static const u32* monoPal() { static const u32 M[13] = { METAL[0][7], METAL[0][6], METAL[0][5], METAL[0][0], METAL[0][1], METAL[0][2], METAL[0][2], METAL[0][3], METAL[0][3], METAL[0][4], METAL[0][5], METAL[0][6], METAL[0][7] }; return M; }
static int lumOf(u32 c) { return (int)(c & 255) + (int)(c >> 8 & 255) + (int)(c >> 16 & 255); }
static float monoLevel(u32 c) {
    static float L[766]; static bool made = false; if (!made) { made = true; int s[8]; for (int i = 0; i < 8; i++) s[i] = lumOf(METAL[0][i]); for (int v = 0; v < 766; v++) { int k = 0; while (k < 6 && v > s[k + 1]) k++; L[v] = tclamp(k + (v - s[k]) / (float)tmax(1, s[k + 1] - s[k]), 0.f, 7.f); } }
    return L[lumOf(c)]; }
static u32 monoOf(u32 c) { return METAL[0][(int)(monoLevel(c) + .5f)]; }
struct Stamp { int w = 0, h = 0; std::vector<u32> px; void draw(int x, int y) const { for (int j = tmax(0, -y); j < h && y + j < H; j++) for (int i = tmax(0, -x); i < w && x + i < W; i++) { u32 c = px[j * w + i]; if (c != CLEAR) FB[(y + j) * W + x + i] = c; } } };
template <int FW_, int FH_> struct ForgeT {   // FW_, FH_: the room on its anvil
    static const int FW = FW_, FH = FH_; struct Px { float z, nx, ny, nz; u8 m; }; Px p[FH][FW]; int w = FW, h = FH; float ox = 0, oy = 0, c = 1, s = 0, sc = 1; bool clean = false;   // clean: no rust comes through the iron. sc: everything that times bigger, set after begin
    void begin(int w_, int h_, float x = 0, float y = 0, float a = 0) { w = tmin(w_, FW); h = tmin(h_, FH); ox = x; oy = y; c = cosf(a); s = sinf(a); sc = 1; for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) p[j][i] = { -99, 0, 0, 1, MT_NONE }; }   // x, y: where 0, 0 is; a: turned by that much
    void at(float& x, float& y) const { float u = (x * c - y * s) * sc + ox, v = (x * s + y * c) * sc + oy; x = u; y = v; }
    void put(int x, int y, float z, float nx, float ny, float nz, int m) { if ((unsigned)x < (unsigned)w && (unsigned)y < (unsigned)h && z > p[y][x].z) { float l = 1 / sqrtf(nx * nx + ny * ny + nz * nz); p[y][x] = { z, nx * l, ny * l, nz * l, (u8)m }; } }
    // a rod that gets thinner. edge: ground like a blade, two flat sides that meet in a ridge
    void cone(float x0, float y0, float r0, float x1, float y1, float r1, float z, int m, bool edge = false) {
        at(x0, y0); at(x1, y1); r0 *= sc; r1 *= sc; float ex = x1 - x0, ey = y1 - y0, l2 = tmax(ex * ex + ey * ey, 1e-4f), l = sqrtf(l2), R = tmax(r0, r1) + 1;
        for (int y = tmax(0, (int)floorf(tmin(y0, y1) - R)), yy = tmin(h - 1, (int)ceilf(tmax(y0, y1) + R)); y <= yy; y++) for (int x = tmax(0, (int)floorf(tmin(x0, x1) - R)), xx = tmin(w - 1, (int)ceilf(tmax(x0, x1) + R)); x <= xx; x++) {
            float dx = x + .5f - x0, dy = y + .5f - y0, t = sat((dx * ex + dy * ey) / l2), r = tmax(lerpf(r0, r1, t), .56f); dx -= ex * t; dy -= ey * t; float d = sqrtf(dx * dx + dy * dy); if (d > r) continue;
            if (edge) { float q = (dx * -ey + dy * ex) > 0 ? .8f : -.8f; put(x, y, z + (r - d) * .6f, -ey / l * q, ex / l * q, .6f, m); } else put(x, y, z + sqrtf(r * r - d * d), dx, dy, sqrtf(r * r - d * d) + .05f, m); }
    }
    void hook(float ax, float ay, float bx, float by, float cx, float cy, float r0, float r1, float z, int m, bool edge = false, int n = 9) {
        float px = ax, py = ay, pr = r0; for (int i = 1; i <= n; i++) { float t = i / (float)n, u = 1 - t, x = ax * u * u + bx * 2 * u * t + cx * t * t, y = ay * u * u + by * 2 * u * t + cy * t * t, r = lerpf(r0, r1, t); cone(px, py, pr, x, y, r, z, m, edge); px = x; py = y; pr = r; } }
    // a slab with convex corners and ground edges
    void plate(std::vector<std::pair<float, float>> k, float z, float bevel, int m, float bulge = 0) {
        float a = 0, x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; const int n = (int)k.size(); bevel *= sc; for (auto& q : k) at(q.first, q.second); for (int i = 0; i < n; i++) { auto& p0 = k[i]; auto& p1 = k[(i + 1) % n]; a += p0.first * p1.second - p1.first * p0.second; x0 = tmin(x0, p0.first); x1 = tmax(x1, p0.first); y0 = tmin(y0, p0.second); y1 = tmax(y1, p0.second); } if (a < 0) std::reverse(k.begin(), k.end());
        for (int y = tmax(0, (int)floorf(y0)); y <= tmin(h - 1, (int)ceilf(y1)); y++) for (int x = tmax(0, (int)floorf(x0)); x <= tmin(w - 1, (int)ceilf(x1)); x++) {
            float best = 1e9f, nx = 0, ny = 0; for (int i = 0; i < n; i++) { auto& p0 = k[i]; auto& p1 = k[(i + 1) % n]; float ex = p1.first - p0.first, ey = p1.second - p0.second, l = sqrtf(ex * ex + ey * ey), d = (ex * (y + .5f - p0.second) - ey * (x + .5f - p0.first)) / l; if (d < best) { best = d; nx = ey / l; ny = -ex / l; } }
            if (best < 0) continue; if (best < bevel) put(x, y, z + best * .8f, nx * .8f, ny * .8f, .6f, m); else put(x, y, z + bevel * .8f, bulge * (x + .5f - (x0 + x1) / 2) / (x1 - x0), bulge * (y + .5f - (y0 + y1) / 2) / (y1 - y0) * 2, 1, m); }
    }
    void dome(float cx, float cy, float rx, float ry, float z, float high, int m) {
        at(cx, cy); rx *= sc; ry *= sc; float R = tmax(rx, ry); for (int y = (int)floorf(cy - R); y <= (int)ceilf(cy + R); y++) for (int x = (int)floorf(cx - R); x <= (int)ceilf(cx + R); x++) { float dx = x + .5f - cx, dy = y + .5f - cy, u = (dx * c + dy * s) / rx, v = (dy * c - dx * s) / ry, d = u * u + v * v; if (d <= 1) put(x, y, z + high * sqrtf(1 - d), u * c - v * s, u * s + v * c, sqrtf(1 - d) + .05f, m); } }
    // The light. dim: how many shades darker, for what is switched off or far away; below 0 brighter
    void shade(Stamp& out, int slot, int seed, float dim = 0) const {
        const u32* S = HUE_PAL[slot]; const u32 HOT[6] = { S[9], S[11], S[12], S[12], S[0], PURE }; out.w = w; out.h = h; out.px.assign(w * h, CLEAR);
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            const Px& q = p[y][x]; u32& o = out.px[y * w + x]; auto Z = [&](int i, int j) { return (unsigned)(x + i) < (unsigned)w && (unsigned)(y + j) < (unsigned)h ? p[y + j][x + i].z : -99.f; };
            if (!q.m) { if (Z(-1, 0) > -50 || Z(1, 0) > -50 || Z(0, -1) > -50 || Z(0, 1) > -50 || Z(-1, -1) > -50) o = METAL[0][0]; continue; }
            float dif = tmax(0.f, q.nx * -.49f + q.ny * -.69f + q.nz * .53f), e = tmax(0.f, q.nx * -.28f + q.ny * -.40f + q.nz * .87f), spec = e > .7f ? powf(e, 22) : 0, d = bayer8(x, y) / 64.f; bool dark = Z(-1, -1) > q.z + 1.3f || Z(0, -1) > q.z + 1.5f || Z(-2, -2) > q.z + 2.8f;
            switch (q.m) {
            case MT_GLINT: o = S[0]; continue;
            case MT_VOID: o = METAL[0][dark ? 0 : q.ny > .5f ? 2 : 0]; continue;
            case MT_DEAD: o = vnoise(x / 2.5f, y / 2.5f, 31 + seed) > .72f ? S[5] : METAL[0][spec > .8f && !dark ? 3 : dark ? 0 : 1]; continue;
            case MT_LOST: o = dark ? S[11] : d < .6f ? S[0] : S[12]; continue;
            case MT_LIFE: case MT_OVER: {   // like thick glass: a hard light where the lamp is, and glowing on the other side
                float in = tmax(0.f, q.nx * .45f + q.ny * .75f + .25f), v = (vnoise(x / 4.f, y / 2.6f, 77 + seed) - .5f) * 2.6f - (dark ? 2.6f : 0) - (q.nz < .35f ? 2.f : 0); if (q.m == MT_OVER) { o = HOT[tclamp((int)(1.6f + 3.4f * in + v * .5f + d), 0, 5)]; continue; }
                o = spec > .93f && !dark ? S[0] : S[3 + tclamp((int)(2.7f + 5.6f * in + v + d * .8f - dim), 0, 8)]; continue; }
            }
            float v = 1.35f + 3.9f * dif + 3.3f * spec + (vnoise(x / 3.1f, y / 2.3f, 5 + seed) - .5f) * 1.7f; if (hash2(x * 7 + seed, y * 3) % 23 == 0) v -= 1.3f; if (q.ny > -.05f && q.ny < .35f && q.nz < .9f) v -= .7f; if (dark) v = tmin(v - 1.8f, 2.2f); v -= dim;
            int pal = q.m - MT_IRON; if (pal == 0 && !clean && vnoise(x / 6.f, y / 5.f, 91 + seed) > .66f && v < 4.5f) pal = 2;   // rust in the iron
            if (q.nx * .45f + q.ny * .80f + q.nz * .1f > .8f && !dark && dim <= 0) { o = SPIDER_PAL[d < .5f ? 8 : 7]; continue; } o = METAL[pal][tclamp((int)(v + d * .55f), 0, 7)];   // first the red light of the sky from below
        }
    }
};
typedef ForgeT<300, 58> Forge;
static Forge g_forge;
static float barR(int i, int k) { return (hash2(i * 31 + 7, k * 17 + 3) & 1023) / 1023.f; }
// Small pictures that are needed again and again, each made the first time somebody asks for it. What: one of these, everything else is up to it
enum { ST_ROCKET, ST_GRENADE, ST_ICON, ST_SLOT, ST_POINT, ST_PHIAL, ST_SPUR, ST_HEAD, ST_FRAME, ST_UI };
static std::map<u32, Stamp> g_stamps;
template <class F> static const Stamp& stamp(int what, int slot, int a, int b, F make) { Stamp& s = g_stamps[(u32)(what << 24 | slot << 20 | a << 10 | b)]; if (!s.w) make(s); return s; }

// ---- the health bars ----
// Six of them. Everybody has the first one; the others wait here for a way to unlock them
enum { BAR_TATTOO, BAR_SPINE, BAR_TALONS, BAR_ALTAR, BAR_SAW, BAR_NAILS, BARS }; static int g_bar = BAR_TATTOO;
static const char* const BAR_NAME[BARS] = { "Tattoo", "Scythe spine", "Talons", "Reliquary", "Saw", "Nails" };
static const float BAR_CY = 29;
struct Fill { float life, was, over, panic = 0; };   // parts of the bar from 0 to 1: health up to 100, where that was before a hit, health above 100. panic: how hard its legs twitch
static void tube(Forge& f, float a, float b, float r0, float r1, float z, const Fill& q, bool drops) {   // glass with q in it, torn at its end
    const float cy = BAR_CY; f.cone(a, cy, r0, b, cy, r1, z, MT_DEAD); const float part[3] = { q.was, q.life, q.over }; static const int M[3] = { MT_LOST, MT_LIFE, MT_OVER };
    for (int k = 0; k < 3; k++) { if (part[k] <= 0 || (!k && q.was <= q.life)) continue; float e = a + (b - a) * part[k], r = lerpf(r0, r1, part[k]); f.cone(a, cy, r0 + .1f, e, cy, r + .1f, z + .2f * (k + 1), M[k]); if (drops && part[k] < .97f) { int n = (int)(r * 2 / 2.6f); for (int i = 0; i < n; i++) { float y = cy - r + 1.8f + i * (2 * r - 3.6f) / tmax(1, n - 1); f.cone(e - 3, y, 1.7f, e + 1 + barR(i, 50 + k) * 8, y, .4f, z + r - 1.4f + k * .2f, M[k]); } } }
}
static int makeBar(Forge& f, int kind, const Fill& q, float time) {   // how wide it is comes back
    const int beat = (int)(time * 20 + .5f); auto J = [&](int i) { return q.panic > 0 && barR(i * 7 + beat * 13, 90) < .3f + .4f * q.panic ? (barR(i + beat * 29, 91) - .5f) * 14 * q.panic : 0.f; };   // a leg that twitches
    f.begin(Forge::FW, Forge::FH); const float cy = BAR_CY; auto part = [&](int i, int n) { float u = (i + .01f) / n; return u < q.over ? MT_OVER : u < q.life ? MT_LIFE : u < q.was ? MT_LOST : MT_DEAD; };
    if (kind == BAR_TATTOO) {   // after the drawing: plates with a window each, jointed legs with hooked ends. Dead plates have lost their legs
        const int N = 20; for (int i = N - 1; i >= 0; i--) {
            float x = 33 + i * 10.f, k = i < 3 ? .86f + i * .05f : i > 13 ? 1 - (i - 13) * .055f : 1, y = cy + sinf(i * .62f + time) * 1.3f, h = 8.6f * k, z = 20 - i * .25f; int m = part(i, N); bool on = m != MT_DEAD;
            f.plate({ { x - 6, y - h * .55f }, { x - 2, y - h }, { x + 4, y - h }, { x + 7, y - h * .5f }, { x + 7, y + h * .5f }, { x + 4, y + h }, { x - 2, y + h }, { x - 6, y + h * .55f } }, z, 1.9f, MT_IRON);
            f.dome(x, y, 4.1f, h * .74f, z + 1.7f, .2f, MT_VOID); f.dome(x + .2f, y, 2.9f, h * .58f, z + 2, 1.4f, m); if (m == MT_LIFE) f.hook(x - .2f, y - h * .42f, x - 2.2f, y - h * .3f, x - 1.8f, y + h * .05f, .3f, .3f, z + 4, MT_GLINT, false, 4);
            for (int s = -1; s <= 1; s += 2) { float w = sinf(i * 1.1f + time * 5 + s) * 1.6f + J(i * 2 + (s > 0)), l = k * (on ? 1 : .32f + barR(i, s + 2) * .2f), ax = x + 1, ay = y + s * h * .8f, bx = ax + 1 + w * .4f, by = ay + s * 6 * l, ex = bx + 6 * l + w, ey = by + s * 9.5f * l;
                f.cone(ax, ay, 1.9f, bx, by, 1.3f, 8, MT_IRON); if (on) { f.dome(bx, by, 1.9f, 1.9f, 9, 1.9f, MT_IRON); f.hook(bx, by, ex + 1, by + s * 3, ex, ey, 1.4f, .2f, 8, MT_IRON, true, 5); } } }
        f.plate({ { 15, cy }, { 18, cy - 6 }, { 24, cy - 8.5f }, { 30, cy - 6 }, { 31, cy + 6 }, { 24, cy + 8.5f }, { 18, cy + 6 } }, 21, 2, MT_IRON); f.dome(23, cy, 4.6f, 5, 22.7f, .2f, MT_VOID); f.dome(23.4f, cy, 3.3f, 3.6f, 23, 1.6f, part(0, 1));
        for (int s = -1; s <= 1; s += 2) { f.hook(18, cy + s * 5, 4, cy + s * 12, 7, cy + s * 2.2f, 2.3f, .3f, 18, MT_IRON, true); f.hook(21, cy + s * 7, 12, cy + s * 27, 2, cy + s * 17, 1.2f, .3f, 12, MT_IRON); f.hook(228, cy + s * 3, 246, cy + s * 4, 258, cy + s * 15, 1.7f, .3f, 8, MT_IRON, true); } return 260;
    }
    if (kind == BAR_SPINE) {   // a spine: forged vertebrae with marrow between them and a pair of scythes on each
        const int N = 13; const float x0 = 20, step = 16, x1 = x0 + N * step; tube(f, x0, x1 - 6, 6.4f, 4.6f, 0, q, false);
        for (int i = 0; i < N; i++) { float x = x0 + i * step, t = i / (N - 1.f), k = 1 - fabsf(t - .35f) * .55f, b = barR(i, 1) * 2, sway = sinf(time * 2 + i * .7f) * 1.2f + J(i); bool on = part(i, N) != MT_DEAD;
            f.plate({ { x - 5, cy - 3 }, { x - 2, cy - 8 * k }, { x + 3, cy - 6 * k }, { x + 1, cy }, { x - 3, cy } }, 9, 1.6f, MT_IRON); f.plate({ { x - 5, cy + 3 }, { x - 2, cy + 8 * k }, { x + 3, cy + 6 * k }, { x + 1, cy }, { x - 3, cy } }, 9, 1.6f, MT_IRON); f.hook(x - 4, cy, x + 2, cy - 1, x + 7, cy, 1.9f, .2f, 11, MT_IRON, true);
            for (int s = -1; s <= 1; s += 2) { float l = (19 + b) * k * (on ? 1 : .36f); f.hook(x - 1, cy + s * 5, x + 1, cy + s * (6 + l), x + (on ? 19 * k + sway : 5), cy + s * (5 + l * .93f), 3.2f, on ? .2f : 1.3f, 6 - i * .1f, MT_IRON, true); if (on) f.cone(x + 1, cy + s * (4 + l * .55f), 1.2f, x - 4, cy + s * (6 + l * .78f), .2f, 5, MT_IRON, true); } }
        f.hook(x1 - 10, cy, x1 + 10, cy - 5, x1 + 28, cy + 4, 4, .2f, 10, MT_IRON, true); f.hook(18, cy - 4, 2, cy - 12, 3, cy + 1, 3.4f, .2f, 12, MT_IRON, true); f.hook(18, cy + 4, 2, cy + 14, 6, cy + 3, 3, .2f, 12, MT_IRON, true); return 258;
    }
    if (kind == BAR_TALONS) {   // a tube of blood that iron claws have closed around
        const float a = 24, b = 232; tube(f, a, b, 7.4f, 7.4f, 0, q, true);
        for (int s = -1; s <= 1; s += 2) { f.cone(a - 6, cy + s * 9.2f, 2.5f, b + 4, cy + s * 9.2f, 2.5f, 7, MT_IRON); for (int i = 0; i < 11; i++) { float x = a + 9 + i * 19 + (s > 0 ? 7 : 0), j = barR(i, s + 5) * 3 + sinf(time * 2 + i) * .6f + J(i) * .5f; f.dome(x, cy + s * 9.5f, 4, 3.6f, 7.5f, 3.6f, MT_IRON); f.hook(x - 1, cy + s * 10, x + 6, cy + s * 5, x + 2 - j, cy - s * (1.5f + j * .6f), 2.7f, .2f, 9, MT_IRON, true); f.hook(x, cy + s * 11, x + 1, cy + s * 19, x + 9, cy + s * (22 + j), 2.4f, .2f, 6, MT_IRON, true); f.cone(x + 9, cy + s * 10, 1.6f, x + 12, cy + s * (15 + j * .5f), .2f, 6, MT_IRON, true); } }
        for (int e = 0; e < 2; e++) { float x = e ? b + 3 : a - 3, k = e ? 1.f : -1.f; f.plate({ { x - 5, cy - 12 }, { x + 5, cy - 12 }, { x + 7, cy }, { x + 5, cy + 12 }, { x - 5, cy + 12 }, { x - 7, cy } }, 11, 2.4f, MT_IRON); f.dome(x, cy, 3, 3, 13, 2.5f, MT_BRASS); f.cone(x + k * 5, cy, 3.6f, x + k * 19, cy, .2f, 9, MT_IRON, true); for (int s = -1; s <= 1; s += 2) { f.hook(x, cy + s * 10, x + k * 3, cy + s * 23, x + k * 15, cy + s * 23, 3.2f, .2f, 9, MT_IRON, true); f.cone(x + k * 4, cy + s * 7, 2, x + k * 13, cy + s * 11, .2f, 9, MT_IRON, true); } } return 256;
    }
    if (kind == BAR_ALTAR) {   // an altar piece, the same to both sides: thorns that grow towards the middle. It empties from the ends inwards
        const float mid = 130, half = 108; for (int x = (int)(mid - half); x <= mid + half; x++) { float u = fabsf(x + .5f - mid) / half, r = 6.2f * sqrtf(tmax(0.f, 1 - u * u * .9f)); for (int y = (int)(cy - r); y <= cy + r; y++) { float v = (y + .5f - cy) / (r + .5f), t = (barR(y, x > mid ? 51 : 52) - .5f) * .07f; if (fabsf(v) > 1) continue; auto in = [&](float w) { return w > 0 && (w >= 1 || u < w + t); }; f.put(x, y, 0, 0, v, sqrtf(1 - v * v) + .05f, in(q.over) ? MT_OVER : in(q.life) ? MT_LIFE : in(q.was) ? MT_LOST : MT_DEAD); } }
        for (int s = -1; s <= 1; s += 2) for (int k = -1; k <= 1; k += 2) {
            f.hook(mid, cy + s * 9, mid + k * 62, cy + s * 9.5f, mid + k * (half + 3), cy + s * 2, 2.6f, 1.8f, 7, MT_BRASS); f.hook(mid + k * 8, cy + s * 12, mid + k * 60, cy + s * 12, mid + k * 99, cy + s * 6.5f, 1.1f, .6f, 5, MT_IRON);
            for (int i = 0; i < 9; i++) { float x = 11 + i * 10.6f, u = x / half, g = 1 - u * .62f, r = 8.8f * (1 - u * u * .5f), X = mid + k * x, w = sinf(time * 2 + i * .8f) * .8f + J(i); f.hook(X, cy + s * r, X + k * 1, cy + s * (r + 13 * g), X + k * 10 * g + w, cy + s * (r + 15.5f * g), 2.5f * g + .5f, .2f, 6, MT_IRON, true); if (i & 1) f.hook(X + k * 2, cy + s * (r + 3), X + k * 9, cy + s * (r + 7), X + k * 8, cy + s * (r + 1.5f), 1.2f, .3f, 4, MT_BRASS); f.dome(X, cy + s * r, 2.1f, 2.1f, 8.5f, 2, MT_IRON); if (i % 3 == 2) f.hook(X, cy + s * r, X + k * 1, cy + s * 2, X + k * 4, cy + s * .5f, 1.9f, .3f, 8, MT_BRASS); }
            f.hook(mid + k * (half + 2), cy, mid + k * (half + 12), cy + s * 12, mid + k * (half + 18), cy + s * 2, 2.6f, .3f, 8, MT_IRON, true); }
        for (int k = -1; k <= 1; k += 2) { f.cone(mid, cy + k * 5, 5.2f, mid, cy + k * 25, .3f, 11, MT_IRON, true); f.cone(mid + k * 3, cy, 4, mid + k * 20, cy, .3f, 11, MT_IRON, true); f.cone(mid + k * (half + 4), cy, 3, mid + k * (half + 20), cy, .2f, 10, MT_IRON, true); f.hook(mid + k * 4, cy - 12, mid + k * 10, cy - 15, mid + k * 9, cy - 21, 1.8f, .2f, 10, MT_BRASS); f.hook(mid + k * 4, cy + 12, mid + k * 10, cy + 15, mid + k * 9, cy + 21, 1.8f, .2f, 10, MT_BRASS); }
        f.plate({ { mid - 8, cy }, { mid, cy - 9 }, { mid + 8, cy }, { mid, cy + 9 } }, 14, 2.2f, MT_BRASS); f.dome(mid, cy, 4, 4.6f, 15.6f, .2f, MT_VOID); f.dome(mid, cy, 3, 3.6f, 16, 1.6f, part(0, 1)); return 262;
    }
    if (kind == BAR_SAW) {   // one slab of chipped steel with teeth on both edges, and blood in the groove of it
        const float a = 30, b = 236; for (int i = 0; i < 9; i++) { float x = a + i * 21, w = 22, k = 1 - i * .035f; f.plate({ { x, cy - 11 * k }, { x + w, cy - 11 * k + barR(i, 2) * 1.5f }, { x + w, cy + 11 * k - barR(i, 3) * 1.5f }, { x, cy + 11 * k } }, 2, 1.5f, MT_IRON, .3f); }
        for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 17; i++) { float x = a + 4 + i * 11.3f + (s > 0 ? 4 : 0), k = 1 - i * .018f, l = (8 + barR(i, 6 + s) * 7) * k, chip = barR(i, 11 + s) > .84f ? .45f : 1; f.cone(x, cy + s * 8 * k, 5.4f * k, x + 6 * chip + J(i) * .6f, cy + s * (11 * k + l * chip), chip < 1 ? 1.6f : .2f, 3.2f, MT_IRON, true); }
        f.cone(b - 14, cy, 9, b + 24, cy + 2, .2f, 3, MT_IRON, true); f.cone(a + 6, cy, 6, b - 10, cy, 4.8f, 4.5f, MT_VOID); tube(f, a + 7, b - 11, 4.3f, 3.3f, 7, q, true);
        for (int i = 0; i < 4; i++) { float u = (17 + i * 47 + barR(i, 21) * 14) / (b - a - 18); if (u > q.life - .02f) continue; float l = 7 + barR(i, 22) * 8 + sinf(time * 1.3f + i * 2) * 2, x = a + 7 + u * (b - a - 18); f.cone(x, cy + 3, 1.1f, x, cy + 3 + l, .7f, 9, MT_LIFE); f.dome(x, cy + 4 + l, 1.5f, 2.2f, 10, 1.5f, MT_LIFE); }
        f.plate({ { 17, cy - 15 }, { 33, cy - 13 }, { 31, cy }, { 33, cy + 13 }, { 17, cy + 15 }, { 20, cy } }, 11, 2.5f, MT_RUST); for (int i = -1; i < 2; i++) f.dome(26, cy + i * 8, 2.2f, 2.2f, 13, 2, MT_IRON);
        for (int s = -1; s <= 1; s += 2) { f.hook(24, cy + s * 13, 20, cy + s * 23, 6, cy + s * 24, 3.3f, .2f, 9, MT_IRON, true); f.hook(20, cy + s * 4, 9, cy + s * 4, 3, cy + s * 11, 2.8f, .2f, 9, MT_IRON, true); } return 262;
    }
    // riveted plates with a slit each, and long crooked nails through them as legs. Where it is dead the nails are bent or gone
    const int N = 10; f.cone(16, cy, 3, 240, cy, 3, 0, MT_IRON);
    for (int i = N - 1; i >= 0; i--) { float x = 30 + i * 21.5f, k = 1 - fabsf(i - 4.f) * .03f, h = 11 * k, z = 12 - i * .3f, j = (barR(i, 1) - .5f) * 2; bool on = part(i, N) != MT_DEAD;
        f.plate({ { x - 11, cy - h + 3 + j }, { x - 8, cy - h }, { x + 11, cy - h - j }, { x + 14, cy }, { x + 11, cy + h + j }, { x - 8, cy + h }, { x - 11, cy + h - 3 - j } }, z, 2, i % 3 == 1 ? MT_RUST : MT_IRON, .5f);
        f.plate({ { x - 7, cy - 1 }, { x - 3, cy - 4.2f }, { x + 7, cy - 4.6f }, { x + 11, cy }, { x + 7, cy + 4.6f }, { x - 3, cy + 4.2f }, { x - 7, cy + 1 } }, z + 1.8f, .1f, MT_VOID); f.cone(x - 3.5f, cy, 2.5f, x + .5f, cy, 2.6f, z + 1.2f, part(i * 2, N * 2)); f.cone(x + 3.5f, cy, 2.6f, x + 7.5f, cy, 2.6f, z + 1.2f, part(i * 2 + 1, N * 2)); f.hook(x + 1.5f, cy - 5, x + 2.5f, cy, x + 1.5f, cy + 5, 1.2f, 1.2f, z + 4, MT_IRON);
        for (int s = -1; s <= 1; s += 2) { f.dome(x - 6, cy + s * (h - 3.3f), 1.5f, 1.5f, z + 2, 1.4f, MT_IRON); for (int n = 0; n < 2; n++) { float X = x - 2 + n * 9, r = barR(i * 2 + n, 30 + s), l = 10 + r * 6, lean = (barR(i * 2 + n, 40 + s) - .25f) * 9 + sinf(time * 3 + i) * .7f + J(i * 2 + n); f.dome(X, cy + s * (h - 3), 2.5f, 1.9f, z + 2.4f, 1.9f, MT_IRON); if (on) f.cone(X, cy + s * h, 1.6f, X + lean, cy + s * (h + l), .2f, 4, r > .6f ? MT_RUST : MT_IRON); else if (n) f.hook(X, cy + s * h, X, cy + s * (h + 7), X + 7, cy + s * (h + 4), 1.5f, .3f, 4, MT_RUST); } } }
    for (int s = -1; s <= 1; s += 2) { f.hook(21, cy + s * 6, 6, cy + s * 9, 4, cy + s * 20, 3.2f, .2f, 9, MT_IRON, true); f.hook(21, cy + s * 2, 9, cy + s * 2, 2, cy + s * 7, 2.6f, .2f, 9, MT_IRON, true); f.hook(236, cy + s * 4, 250, cy + s * 4, 258, cy + s * 14, 2.8f, .2f, 9, MT_IRON, true); } return 260;
}

// ---- the weapons: never a gun, always what comes out of the mouth ----
// Lying to the right, about 46 pixels long at size 1, around 0, 0. lit: LIFE, or what the glass in them shows instead
static void forgeRocket(Forge& f, float k, float turn, int lit) {   // a drill with a glowing belly and the tail of an insect
    f.cone(-10 * k, 0, 4.4f * k, 5 * k, 0, 4.9f * k, 1, MT_IRON); f.cone(-9 * k, -4.6f * k, .9f * k, -9 * k, 4.6f * k, .9f * k, 5 * k, MT_BRASS); f.cone(5 * k, -5.2f * k, 1.2f * k, 5 * k, 5.2f * k, 1.2f * k, 5 * k, MT_BRASS);
    f.dome(-2 * k, 0, 5.2f * k, 2.9f * k, 5.2f * k, .2f, MT_VOID); f.dome(-2 * k, 0, 4.2f * k, 2 * k, 5.5f * k, 1.4f, lit);
    f.cone(6 * k, 0, 5 * k, 21 * k, 0, .3f, .5f, MT_IRON, true); for (int i = 0; i < 5; i++) { float x = (6 + fmodf(i + turn, 5.f) * 3) * k, r = 5.4f * k * (1 - (x / k - 6) / 15.5f); f.cone(x - 1.2f * k, -r, .5f, x + 1.6f * k, r, .9f * k, 3 * k, i & 1 ? MT_IRON : MT_RUST); }
    for (int s = -1; s <= 1; s += 2) { f.hook(-8 * k, s * 3 * k, -12 * k, s * 11 * k, -22 * k, s * 9 * k, 2.6f * k, .2f, 2, MT_IRON, true); f.hook(-3 * k, s * 4 * k, -5 * k, s * 10 * k, -12 * k, s * 11 * k, 1.5f * k, .2f, 0, MT_IRON, true); } f.dome(-12 * k, 0, 3.4f * k, 2.4f * k, 1, 2, lit);
}
static void forgeGrenade(Forge& f, float k, int lit) {   // an iron egg that holds on with eight claws
    for (int i = 0; i < 8; i++) { float a = i * TAU / 8 + .2f, c = cosf(a), s = sinf(a), c2 = cosf(a + .55f), s2 = sinf(a + .55f); f.hook(c * 5 * k, s * 5 * k, c * 11 * k, s * 11 * k, c2 * 12.5f * k, s2 * 12.5f * k, 2.2f * k, .2f, 0, MT_IRON, true, 5); }
    f.dome(0, 0, 7.4f * k, 7.4f * k, 2, 6 * k, MT_IRON); f.hook(-6.5f * k, -3 * k, 0, -7.5f * k, 6.5f * k, -3 * k, 1 * k, 1 * k, 5 * k, MT_BRASS); f.hook(-6.5f * k, 3 * k, 0, 7.5f * k, 6.5f * k, 3 * k, 1 * k, 1 * k, 5 * k, MT_BRASS); f.dome(0, 0, 4 * k, 4 * k, 2 + 6 * k, .3f, MT_VOID); f.dome(0, 0, 3.1f * k, 3.1f * k, 2.4f + 6 * k, 1.6f, lit);
}
static void forgeSpikes(Forge& f, int lit) {   // what the shotgun spits: five iron spikes that fan out, hot where they come from
    for (int i = -2; i <= 2; i++) { float b = 1.f - abs(i) * 4, e = 24.f - abs(i) * 4, y0 = i * 3.9f, y1 = i * 5.1f, k = (y1 - y0) / 23; f.cone(b - 17, y0 - 17 * k, .3f, b + 1, y0, 1.7f, 1, lit); f.cone(b, y0, 2.6f, e, y1, .2f, 3, MT_IRON); }
}
static void forgeBeam(Forge& f, int lit) {   // the shot of the railgun: a glowing spine with legs on both sides, like the line it leaves in the air
    f.cone(-25, 0, 1.3f, 19, 0, 2.7f, 3, lit); f.cone(18, 0, 2.7f, 26, 0, .2f, 3, lit);
    for (int i = 0; i < 6; i++) { float x = -18.f + i * 7, k = .68f + i * .064f; f.cone(x, -3.1f * k, 1, x, 3.1f * k, 1, 6, MT_IRON); for (int s = -1; s <= 1; s += 2) { f.cone(x, s * 3 * k, 1.5f, x + 2.6f, s * 6.4f * k, 1.1f, 2, MT_IRON); f.hook(x + 2.6f, s * 6.4f * k, x + 2.2f, s * 9 * k, x - 3, s * 11 * k, 1.2f, .3f, 1, MT_IRON, true, 5); f.cone(x - .6f, s * 10 * k, .7f, x - 3, s * 11 * k, .4f, 4, lit); } }
}
static void forgeLaser(Forge& f, int lit) {   // the laser: a crystal in the grip of claws, and the thin ray that comes out of it through two iron eyes
    f.plate({ { -23, 0 }, { -15.5f, -6.5f }, { -8, 0 }, { -15.5f, 6.5f } }, 6, 2.4f, lit); f.cone(-7, 0, 1.5f, 25.5f, 0, .6f, 5, lit); if (lit == MT_LIFE) f.cone(-4, 0, .4f, 21, 0, .4f, 9, MT_GLINT);
    for (int s = -1; s <= 1; s += 2) { f.hook(-25, s * 3.f, -22, s * 11.f, -10, s * 8.5f, 2.1f, .3f, 4, MT_IRON, true); f.hook(-9, s * 3.f, -3, s * 7.f, 2, s * 2.f, 1.7f, .2f, 4, MT_IRON, true); f.cone(8, s * 1.6f, 1.1f, 9, s * 5.f, .4f, 3, MT_IRON, true); f.cone(16, s * 1.4f, .9f, 17, s * 4.f, .3f, 3, MT_IRON, true); }
}
static void drawIcon(int w, int cx, int cy, int slot, bool ready) {
    const Stamp& s = stamp(ST_ICON, slot, w, ready, [&](Stamp& o) { Forge& f = g_forge; f.begin(54, 30, 27, 15); int lit = ready ? MT_LIFE : MT_DEAD; if (w == W_SHOTGUN) forgeSpikes(f, lit); else if (w == W_ROCKET) forgeRocket(f, 1, 0, lit); else if (w == W_GRENADE) forgeGrenade(f, .95f, lit); else if (w == W_LASER) forgeLaser(f, lit); else forgeBeam(f, lit); f.shade(o, slot, w * 17 + 3, ready ? 0 : 1.8f); }); s.draw(cx - 27, cy - 15); }
// A rocket or a grenade in the air, turned to any side. hot: it is about to go off
static void drawShot(int w, float x, float y, float a, float time, int slot, bool hot) {
    const int A = 48; int q = ((int)floorf(a / TAU * A + .5f) % A + A) % A, n = w == W_ROCKET ? (int)(time * .5f) % 5 : hot;
    const Stamp& s = stamp(w == W_ROCKET ? ST_ROCKET : ST_GRENADE, slot, q, n, [&](Stamp& o) { Forge& f = g_forge; f.begin(40, 40, 20, 20, q * TAU / A); if (w == W_ROCKET) forgeRocket(f, .78f, (float)n, MT_LIFE); else forgeGrenade(f, .72f, hot ? MT_LOST : MT_LIFE); f.shade(o, slot, 9); }); s.draw((int)floorf(x) - 20, (int)floorf(y) - 20); }
// What the weapon slots are: a plate with a window for the weapon and a glass rod below it. The one in use has its legs out, and is
// polished: two lights run around its frame, opposite each other
static const int SLOT_W = 62; static const int ROD = 42;
static void drawSlot(int cx, int cy, int slot, int k, bool on, float time) {
    const Stamp& s = stamp(ST_SLOT, slot, k, on, [&](Stamp& o) {
        Forge& f = g_forge; f.begin(72, 58, 36, 29); f.plate({ { -30, -12 }, { -25, -17 }, { 25, -17 }, { 30, -12 }, { 30, 12 }, { 25, 17 }, { -25, 17 }, { -30, 12 } }, 10, 2.6f, MT_IRON); f.plate({ { -27, -11 }, { -23, -14 }, { 23, -14 }, { 27, -11 }, { 27, 7 }, { 23, 9 }, { -23, 9 }, { -27, 7 } }, 12.3f, .1f, MT_VOID);
        f.cone(-ROD / 2 - 1.f, 12.6f, 2.2f, ROD / 2 + 1.f, 12.6f, 2.2f, 11.6f, MT_DEAD); for (int s = -1; s <= 1; s += 2) { f.dome(s * 26.5f, 12.4f, 2, 2, 12, 1.8f, MT_IRON); f.dome(s * 27.f, -13.5f, 1.7f, 1.7f, 12, 1.6f, MT_IRON); }
        for (int s = -1; s <= 1; s += 2) for (int i = -2; i <= 2; i++) { float x = i * 11.f; if (on) f.hook(x, s * 15.f, x + 1, s * 24.f, x + (i < 0 ? -6 : 6) * (i != 0), s * 27.f, 2.3f, .2f, 4, MT_IRON, true); else f.hook(x, s * 15.f, x + 1, s * 20.f, x + 6, s * 18.5f, 2, .4f, 4, MT_IRON, true); }
        for (int s = -1; s <= 1; s += 2) f.hook(s * 28.f, -6, s * 36.f, 0, s * 29.f, 7, 2, .6f, 5, MT_IRON, true); f.shade(o, slot, k * 31 + 5, on ? -.7f : .6f); });
    if (!on) { s.draw(cx - 36, cy - 29); return; }
    static float around[58][72]; static bool made = false; if (!made) { made = true; for (int y = 0; y < 58; y++) for (int x = 0; x < 72; x++) around[y][x] = atan2f((y - 28.5f) / 17, (x - 35.5f) / 30) / PI; }   // where on the frame, -1 to 1
    const float at = time * .8f; for (int y = 0; y < 58; y++) for (int x = 0; x < 72; x++) {
        u32 c = s.px[y * s.w + x]; if (c == CLEAR) continue; float u = around[y][x] - at; u = fabsf(u - floorf(u + .5f)); int up = (int)(4.6f * sat(1 - u / .17f) + bayer8(x, y) / 64.f * .8f);
        if (up) for (int p = 0; p < 3; p++) for (int i = 2; i < 8; i++) if (c == METAL[p][i]) { c = METAL[p][tmin(7, i + up)]; p = 3; break; }
        pset(cx - 36 + x, cy - 29 + y, c); } }

// ---- the pointers to the others: one plate of the first health bar with a spike on one side ----
// lv: how close they are, from 0, small and dark, to POINT_LV - 1, in full size and light
static const int POINT_LV = 6; static float pointSize(int lv) { return .55f + .45f * lv / (POINT_LV - 1); }
static void drawPointer(float x, float y, float a, int slot, int lv) {
    const int A = 64; int q = ((int)floorf(a / TAU * A + .5f) % A + A) % A;
    const Stamp& s = stamp(ST_POINT, slot, q, lv, [&](Stamp& o) {
        const float k = pointSize(lv); auto plate = [&](std::vector<std::pair<float, float>> v, float z, float bevel, int m) { for (auto& p : v) { p.first *= k; p.second *= k; } g_forge.plate(v, z, bevel * k, m); };
        Forge& f = g_forge; f.begin(46, 46, 23, 23, q * TAU / A); plate({ { -7, -3.4f }, { -3.4f, -7.4f }, { 3.4f, -7.4f }, { 7.4f, -3.6f }, { 7.4f, 3.6f }, { 3.4f, 7.4f }, { -3.4f, 7.4f }, { -7, 3.4f } }, 10, 2, MT_IRON); f.dome(0, 0, 5 * k, 5 * k, 11.6f, .2f, MT_VOID); f.dome(0, 0, 3.8f * k, 3.8f * k, 12, 2, MT_LIFE);
        plate({ { 6.5f, -8 }, { 21.5f, 0 }, { 6.5f, 8 } }, 7, 1.8f, MT_IRON); plate({ { 9, -4.2f }, { 17.5f, 0 }, { 9, 4.2f } }, 10, .8f, MT_LIFE); for (int s = -1; s <= 1; s += 2) for (int i = -1; i <= 1; i++) f.hook((i * 3.6f - 1) * k, s * 6.f * k, (i * 4.f - 1) * k, s * 10.5f * k, (i * 4.f - 6) * k, s * 12.f * k, 1.6f * k, .2f, 5, MT_IRON, true, 5);
        if (lv > 2) { float gx = 0, gy = 0; f.at(gx, gy); for (int i = 0; i < 3; i++) f.put((int)gx - 2 + (i == 2), (int)gy - 1 - (i == 1) - 1 * (i == 2), 30, 0, 0, 1, MT_GLINT); } f.shade(o, slot, 7, (POINT_LV - 1 - lv) * .45f); }); s.draw((int)floorf(x) - 23, (int)floorf(y) - 23); }
static void drawHeartPointer(float x, float y, float a, int lv) {   // the same spike in bare iron, and claws that hold the heart. The heart itself is drawn on top
    const int A = 64; int q = ((int)floorf(a / TAU * A + .5f) % A + A) % A;
    const Stamp& s = stamp(ST_POINT, 0, q, 16 + lv, [&](Stamp& o) {
        const float k = pointSize(lv); Forge& f = g_forge; f.begin(46, 46, 23, 23, q * TAU / A); f.plate({ { 8 * k, -8 * k }, { 23 * k, 0 }, { 8 * k, 8 * k } }, 7, 1.8f * k, MT_IRON); f.plate({ { 11 * k, -4 * k }, { 19 * k, 0 }, { 11 * k, 4 * k } }, 10, .8f * k, MT_OVER);
        for (int s = -1; s <= 1; s += 2) { f.hook(10 * k, s * 6 * k, 4 * k, s * 15 * k, -9 * k, s * 9 * k, 2.2f * k, .2f, 5, MT_IRON, true); f.hook(3 * k, s * 11 * k, 0, s * 15 * k, -5 * k, s * 16 * k, 1.4f * k, .2f, 4, MT_IRON, true, 5); } f.shade(o, 0, 13, (POINT_LV - 1 - lv) * .2f); }); s.draw((int)floorf(x) - 23, (int)floorf(y) - 23); }

// ---- two things to pick up ----
static const float ITEM_BIG = 1.55f;   // how much bigger than they were first drawn: as big as fits into their ring (drawFrame)
static void drawPhial(float x, float y, float time) {   // blood in glass, in the grip of iron claws
    int n = (int)(time * 6) % 8; const Stamp& s = stamp(ST_PHIAL, 0, n, 0, [&](Stamp& o) {
        Forge& f = g_forge; f.begin(64, 58, 32, 29); f.sc = ITEM_BIG; float w = sinf(n * TAU / 8); f.cone(0, -7, 6, 0, 7, 6.6f, 2, MT_DEAD); f.cone(0, -2.5f + w * .6f, 6.1f, 0, 7, 6.7f, 2.2f, MT_LIFE); f.hook(-3.4f, -4, -3.8f, -2.5f, -3.6f, -1, .4f, .4f, 12, MT_GLINT, false, 3);
        for (int s = -1; s <= 1; s += 2) { f.plate({ { -6.f, s * 8.f }, { 6.f, s * 8.f }, { 4.f, s * 12.5f }, { -4.f, s * 12.5f } }, 7, 1.6f, MT_IRON); f.cone(0, s * 12.f, 2.4f, 0, s * 18.f, .2f, 5, MT_IRON, true); for (int i = -1; i <= 1; i += 2) { f.hook(s * 6.f, i * 9.f, s * 9.5f, i * 5.f, s * 6.f, i * 2.f, 1.6f, .2f, 9, MT_IRON, true); f.hook(s * 5.f, i * 9.f, s * 12.f, i * (10.f + w * .6f), s * 14.f, i * 4.f, 1.8f, .2f, 4, MT_IRON, true); } } f.shade(o, 0, 3); }); s.draw((int)floorf(x) - 32, (int)floorf(y) - 29); }
static void drawSpur(float x, float y, float time) {   // the wheel of a spur, always turning, white hot inside
    int n = (int)(time * 14) % 8; const Stamp& s = stamp(ST_SPUR, 2, n, 0, [&](Stamp& o) {
        Forge& f = g_forge; f.begin(64, 58, 32, 29, n * TAU / 8 / 7); f.sc = ITEM_BIG; for (int i = 0; i < 7; i++) { float a = i * TAU / 7, c = cosf(a), s = sinf(a), c1 = cosf(a + .5f), s1 = sinf(a + .5f), c2 = cosf(a + .95f), s2 = sinf(a + .95f); f.hook(c * 7, s * 7, c1 * 15, s1 * 15, c2 * 17, s2 * 17, 3.2f, .2f, 3, i & 1 ? MT_BRASS : MT_IRON, true); }
        f.dome(0, 0, 9, 9, 4, 3, MT_IRON); f.dome(0, 0, 6, 6, 7.6f, .2f, MT_VOID); f.dome(0, 0, 4.8f, 4.8f, 8, 2.4f, MT_LIFE); f.dome(0, 0, 2.2f, 2.2f, 10.5f, 1, MT_OVER); f.shade(o, 2, 11); }); s.draw((int)floorf(x) - 32, (int)floorf(y) - 29); }

// ---- the head of what a railgun shoots: plated, with two big fangs that close in front of it, and feelers that lie back. dim: going out ----
static const float RAIL_HEAD = 1.35f;   // how big it is; the hole it burns into the ground has the same measure (doOp)
static void drawRailHead(float x, float y, float a, int slot, int dim) {
    const int A = 48; int q = ((int)floorf(a / TAU * A + .5f) % A + A) % A;
    const Stamp& s = stamp(ST_HEAD, slot, q, dim, [&](Stamp& o) {
        const float K = RAIL_HEAD; Forge& f = g_forge; f.begin(58, 58, 29, 29, q * TAU / A); f.dome(-7 * K, 0, 5 * K, 5.5f * K, 5, 2.5f, MT_IRON);
        f.plate({ { -5 * K, -6 * K }, { 2 * K, -7.5f * K }, { 7 * K, -4.5f * K }, { 9 * K, 0 }, { 7 * K, 4.5f * K }, { 2 * K, 7.5f * K }, { -5 * K, 6 * K } }, 8, 2.8f, MT_IRON, .6f); f.cone(-5 * K, 0, 1.8f, 5 * K, 0, .4f, 11, MT_IRON, true);
        for (int sd = -1; sd <= 1; sd += 2) {
            f.hook(3 * K, sd * 6 * K, 13 * K, sd * 13 * K, 18.5f * K, sd * 2 * K, 3.1f * K, .3f, 6, MT_IRON, true, 9); f.hook(6 * K, sd * 7.5f * K, 12.5f * K, sd * 10.8f * K, 16.5f * K, sd * 3.6f * K, 1.2f, .3f, 10, MT_LIFE, false, 7);
            f.hook(7 * K, sd * 2.4f * K, 11 * K, sd * 4.2f * K, 13 * K, sd * K, 1.8f, .2f, 7, MT_IRON, true, 5); f.hook(0, sd * 6 * K, -4 * K, sd * 15 * K, -15 * K, sd * 18 * K, 1.5f, .2f, 4, MT_IRON, true, 7);
            f.dome(3.5f * K, sd * 3.5f * K, 2.3f, 2, 12, 1.5f, MT_LIFE); }
        f.shade(o, slot, 23, dim * .9f - .4f); }); s.draw((int)floorf(x) - 29, (int)floorf(y) - 29); }

// ---- the frame around everything that can be picked up: a ring of polished iron with spikes to the outside and to the inside, the
// longest ones up, down, left and right. It turns slowly, and two lights run around it like around the slot of the weapon in use ----
typedef ForgeT<84, 84> RingForge;
static void drawFrame(float x, float y, float time, float ph) {
    const int A = 24, q = (((int)floorf(time * 5 + ph * 7)) % A + A) % A; static RingForge* f = new RingForge;
    const Stamp& s = stamp(ST_FRAME, 0, q, 0, [&](Stamp& o) {
        f->begin(84, 84, 42, 42, q * (TAU / 4) / A); f->clean = true; const float R = 24;
        for (int i = 0; i < 48; i++) { const float a0 = i * TAU / 48, a1 = (i + 1) * TAU / 48; f->cone(cosf(a0) * R, sinf(a0) * R, 2.5f, cosf(a1) * R, sinf(a1) * R, 2.5f, 5, MT_IRON); }
        for (int i = 0; i < 16; i++) { const float a = i * TAU / 16, c = cosf(a), sn = sinf(a); const int kind = i % 4 == 0 ? 0 : i % 2 == 0 ? 1 : 2; static const float LEN[3] = { 15.5f, 9.5f, 5.5f }, WID[3] = { 3, 2.4f, 1.7f };
            f->cone(c * (R + .5f), sn * (R + .5f), WID[kind], c * (R + LEN[kind]), sn * (R + LEN[kind]), .2f, 7, MT_IRON, true);
            if (kind < 2) { const float in = kind ? 4.5f : 7; f->cone(c * (R - .5f), sn * (R - .5f), kind ? 1.8f : 2.3f, c * (R - in), sn * (R - in), .2f, 7, MT_IRON, true); f->dome(c * R, sn * R, kind ? 2.8f : 3.6f, kind ? 2.8f : 3.6f, 7, 2.2f, MT_IRON); } }
        f->shade(o, 0, 19, -.6f); });
    const int X = (int)floorf(x) - 42, Y = (int)floorf(y) - 42; const float at = time * .45f + ph;
    for (int j = 0; j < 84; j++) for (int i = 0; i < 84; i++) { u32 c = s.px[j * 84 + i]; if (c == CLEAR) continue; float u = atan2f(j - 41.5f, i - 41.5f) / PI - at; u = fabsf(u - floorf(u + .5f)); const int up = (int)(4.4f * sat(1 - u / .16f) + bayer8(i, j) / 64.f * .8f);
        if (up) for (int k = 2; k < 8; k++) if (c == METAL[0][k]) { c = METAL[0][tmin(7, k + up)]; break; } pset(X + i, Y + j, c); } }

// ---- what flares up where something was picked up: a thin dotted ring that is thrown open, spikes that burst out of it, most of them
// to the upper right, and stars with long dotted rays that light up one after the other, with small crosses and dots between them ----
static void drawStar(float cx, float cy, float r, const u32* S, int rays) {   // four points with hollow sides; rays: 0 none, 1 four dotted ones, 2 eight
    const int X = (int)floorf(cx), Y = (int)floorf(cy), R = (int)ceilf(r); if (r < .8f) return;
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { const float d = powf(abs(i) / r, .62f) + powf(abs(j) / r, .62f); if (d >= 1) continue; const bool ch = (X + i + Y + j) & 1;
        pset(X + i, Y + j, d < .5f ? S[0] : d < .78f ? (ch ? S[0] : S[11]) : j > 0 ? (ch ? S[9] : S[11]) : S[11]); }
    if (!rays) return; static const int DX[8] = { 1, 0, -1, 0, 1, -1, -1, 1 }, DY[8] = { 0, 1, 0, -1, 1, 1, -1, -1 };
    for (int k = 0; k < (rays > 1 ? 8 : 4); k++) { const int from = k < 4 ? R : (int)(r * .45f), to = k < 4 ? (int)(r * 2.5f) : (int)(r * 1.1f); for (int q = from; q <= to; q++) { const float u = (q - from) / (float)tmax(1, to - from); if (q % (u < .35f ? 1 : u < .7f ? 2 : 3)) continue; pset(X + DX[k] * q, Y + DY[k] * q, u < .5f ? S[0] : S[11]); } }
}
static void drawFlash(float x, float y, int t, int kind) {
    static const u32 WH[12] = { PURE, PURE, PURE, METAL[0][2], METAL[0][3], METAL[0][3], METAL[0][4], METAL[0][4], METAL[0][4], METAL[0][5], METAL[0][5], METAL[0][6] }; const u32* S = WH; const bool dud = kind == FL_DENIED; const int X = (int)floorf(x), Y = (int)floorf(y), seed = kind * 7 + 3; const float big = kind == FL_HEART ? 1.3f : 1; auto h01 = [](u32 h) { return (h & 0xFFFF) / 65535.f; };
    if (t < 22) { const float u = t / 22.f, rr = (6 + 26 * (1 - (1 - u) * (1 - u))) * big; const int Q = (int)rr + 2;
        for (int j = -Q; j <= Q; j++) for (int i = -Q; i <= Q; i++) { const float d = sqrtf((float)(i * i + j * j)); if (d < rr - 1 || d > Q) continue; const float a = atan2f((float)j, (float)i), by = bayer8(X + i, Y + j) / 64.f;
            if (d < rr + .6f) { if ((hash2((int)(a * 40), seed) & 3) && by > u * 1.1f - .3f) pset(X + i, Y + j, dud ? S[8] : S[0]); continue; }
        }
        // lightning crackles out of the ring: bolts of a few crooked pieces, some with a fork, and new ones every other tick
        if (!dud) for (int b = 0; b < 9; b++) { const u32 hb = hash2(b * 13 + (t / 2) * 57, seed + 21); if ((hb & 3) == 0) continue; float a = b * TAU / 9 + h01(hb >> 2) * .6f, px = x + cosf(a) * rr, py = y + sinf(a) * rr; const int n = 3 + (int)(hb >> 20 & 3); const float step = (4 + 5 * h01(hb >> 9)) * big * (1 - .45f * u);
            for (int k = 0; k < n; k++) { const u32 hk = hash2((int)hb + k * 7, b + 3); a += (h01(hk) - .5f) * 1.5f; const float qx = px + cosf(a) * step, qy = py + sinf(a) * step; lineThick(px, py, qx, qy, 1, k < 2 ? S[0] : S[11]);
                if (k == 1 && (hk >> 16 & 1)) { const float f = a + (hk >> 17 & 1 ? 1.f : -1.f), fx = qx + cosf(f) * step * .8f, fy = qy + sinf(f) * step * .8f; lineThick(qx, qy, fx, fy, 1, S[11]); lineThick(fx, fy, fx + cosf(f + .6f) * step * .5f, fy + sinf(f + .6f) * step * .5f, 1, S[10]); } px = qx; py = qy; } } }
    if (dud) return; if (t < 3) circleFill(x, y, (7 - t * 2) * big, S[0]);
    if (t >= 3 && t < 40) { const float u = (t - 3) / 37.f; drawStar(x, y, 12 * big * powf(sinf(u * PI), .55f), S, 2); }
    for (int i = 0; i < 6; i++) { const u32 h = hash2(i, seed + 5); const int t0 = 5 + i * 4, life = 16 + (int)(h & 7); if (t < t0 || t >= t0 + life) continue; const float a = i * TAU / 6 + h01(h >> 3) * .9f, d = (13 + 17 * h01(h >> 9)) * big, u = (t - t0) / (float)life;
        drawStar(x + cosf(a) * d, y + sinf(a) * d, (3.2f + 3.3f * h01(h >> 14)) * sinf(u * PI), S, i & 1); }
    for (int i = 0; i < 14; i++) { const u32 h = hash2(i, seed + 9); const int t0 = 2 + (int)(h & 31), life = 5 + (int)(h >> 5 & 7); if (t < t0 || t >= t0 + life) continue; const float a = h01(h >> 8) * TAU, d = (8 + 30 * h01(h >> 16)) * big; const int px = X + (int)(cosf(a) * d), py = Y + (int)(sinf(a) * d);
        pset(px, py, S[0]); if (i % 3 == 0) { pset(px - 1, py, S[11]); pset(px + 1, py, S[11]); pset(px, py - 1, S[11]); pset(px, py + 1, S[11]); } }
}

// ---- menus ----
// Buttons, the lines one types into and the frames around lists are iron as well: a plate with ground corners around a black window,
// with rivets. What the mouse is on, or what is being typed into, is polished and puts its legs out, and a light runs across it.
// Frames have claws at their corners. Each size is forged once and kept
enum { UI_PLATE, UI_HOT, UI_FRAME };
static float g_uiTime;   // for the light
typedef ForgeT<640, 360> UiForge;
static const Stamp& uiStamp(int kind, int w, int h) {
    return stamp(ST_UI, kind, w, h, [&](Stamp& o) {
        static UiForge* F = new UiForge(); UiForge& f = *F; const int M = 8; f.begin(w + 2 * M, h + 2 * M, (float)M, (float)M); f.clean = kind == UI_HOT;
        const float A = (float)w, B = (float)h, ch = tmin(4.f, tmin(A, B) * .22f), in = kind == UI_FRAME ? 4.f : 3.f, c2 = ch * .6f, my = B / 2;
        f.plate({ { 0, ch }, { ch, 0 }, { A - ch, 0 }, { A, ch }, { A, B - ch }, { A - ch, B }, { ch, B }, { 0, B - ch } }, 10, 2.4f, MT_IRON);
        if (w > 2 * in + 4 && h > 2 * in + 4) f.plate({ { in, in + c2 }, { in + c2, in }, { A - in - c2, in }, { A - in, in + c2 }, { A - in, B - in - c2 }, { A - in - c2, B - in }, { in + c2, B - in }, { in, B - in - c2 } }, 12.3f, .1f, MT_VOID);
        if (kind == UI_FRAME) {   // rivets along the rim, never evenly, and a claw at every corner
            for (int s = 0; s < 2; s++) { float x = 9 + barR(w + s, h) * 30; for (int k = 0; x < A - 8; k++) { f.dome(x, s ? B - 2 : 2.f, 1.7f, 1.7f, 12, 1.6f, MT_IRON); x += 38 + barR(k * 3 + s, w + h) * 58; } }
            if (h > 60) for (int s = 0; s < 2; s++) { float y = 12 + barR(h + s, w) * 30; for (int k = 0; y < B - 10; k++) { f.dome(s ? A - 2 : 2.f, y, 1.7f, 1.7f, 12, 1.6f, MT_IRON); y += 34 + barR(k * 5 + s, w * 3 + h) * 52; } }
            if (w > 60) for (int sx = -1; sx <= 1; sx += 2) for (int sy = -1; sy <= 1; sy += 2) { const float x = sx < 0 ? 2.f : A - 2, y = sy < 0 ? 2.f : B - 2, l = 5 + barR(sx + 3, sy + 3 + w) * 2; f.hook(x + sx * -3.f, y, x + sx * l * .3f, y + sy * l, x + sx * (l + 1), y + sy * (l - 3), 2.3f, .3f, 5, MT_IRON, true); }
        } else if (w >= 44 && h >= 14) for (int s = 0; s < 2; s++) f.dome(s ? A - 1.8f : 1.8f, my, 1.5f, 1.5f, 12, 1.5f, MT_IRON);
        if (kind == UI_HOT && w >= 24 && h >= 14) {   // legs out at both ends, and short thorns above and below
            for (int s = -1; s <= 1; s += 2) { const float x = s < 0 ? 0 : A; f.hook(x - s * 2.f, my - 6, x + s * 7.f, my - 1, x - s * 1.f, my + 7, 2, .5f, 5, MT_IRON, true); }
            if (w >= 70) { float x = 10 + barR(w, 7) * 10; for (int k = 0; x < A - 12; k++) { const float lean = x < A / 2 ? -4.f : 4.f, l = 4.5f + barR(k, w) * 2; f.hook(x, 1, x + 1, -l * .7f, x + lean, -l, 1.9f, .3f, 4, MT_IRON, true); f.hook(x + 5, B - 1, x + 6, B + l * .7f, x + 5 + lean, B + l, 1.9f, .3f, 4, MT_IRON, true); x += 20 + barR(k + 9, w) * 16; } }
        }
        f.clean = false; f.shade(o, 0, w * 7 + h * 3 + kind, kind == UI_HOT ? -.7f : kind == UI_FRAME ? .3f : .6f); });
}
static void uiDraw(int kind, int x, int y, int w, int h) {
    if (w < 6 || h < 6) return; const Stamp& s = uiStamp(kind, w, h); const int X = x - 8, Y = y - 8; if (kind != UI_HOT) { s.draw(X, Y); return; } const float at = g_uiTime * .55f;
    for (int j = 0; j < s.h; j++) for (int i = 0; i < s.w; i++) {
        u32 c = s.px[j * s.w + i]; if (c == CLEAR) continue; float u = (i + j * .8f) / 300.f - at; u = fabsf(u - floorf(u + .5f)); const int up = (int)(3.6f * sat(1 - u / .05f) + bayer8(i, j) / 64.f * .8f);
        if (up) for (int p = 0; p < 3; p++) for (int k = 2; k < 8; k++) if (c == METAL[p][k]) { c = METAL[p][tmin(7, k + up)]; p = 3; break; }
        pset(X + i, Y + j, c); }
}
static void barBox(int x, int y, int w, int h) { uiDraw(UI_FRAME, x, y, w, h); }
