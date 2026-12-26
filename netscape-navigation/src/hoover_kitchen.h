// hoover_kitchen.h - the kitchen of Hoover!: its pictures, its furniture, the light that falls on them, and where a vacuum cleaner can go.
// Meters. x goes east, y north, z up. The floor is a grid of cells of 2.5 cm.
#pragma once

static const int HGX = 256, HGY = 208;
static const float HCELL = .025f, HROOM_X = HGX * HCELL, HROOM_Y = HGY * HCELL, HROOM_Z = 2.5f;
static const float HBODY = .165f, HREACH = .245f, HEYE = .22f;   // how wide the vacuum cleaner is, how far it cleans (into a corner, just), and where its eye is
static V3 hvCross(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }

// ------------------------------------------------------------------ the pictures on everything. u goes right, v goes up, both 0 to 1
enum { HT_TILE, HT_DIRTY, HT_RUG, HT_MAT, HT_CEIL, HT_WALL, HT_SPLASH, HT_BASE, HT_CABINET, HT_WOOD, HT_COUNTER, HT_KICK, HT_FRIDGE, HT_ENAMEL, HT_OVEN, HT_DISH,
    HT_DOOR, HT_RADIATOR, HT_CAN, HT_BOWL, HT_CEREAL, HT_STRAW, HT_STEEL, HT_SHADE, HT_GLOW, HT_WINDOW, HT_SEAT, HT_TILES, HT_ALL };
static float hvEdge(float u, float v) { return std::min(std::min(u, 1 - u), std::min(v, 1 - v)); }
static float hvNoise(float u, float v, int k, int s) { return pnoise(u * k, v * k, k, k, s); }
static C4 hvWood(float u, float v, u32 dark, u32 light, int s) {   // the grain runs along v
    const float bend = .10f * hvNoise(u, v, 3, s), ring = .5f + .5f * sinf((u + bend) * TAU * 7), fine = pnoise(u * 64, v * 4, 64, 4, s + 1);
    return mixc(hex(dark), hex(light), .15f + .45f * ring + .4f * fine);
}
static C4 hvPaint(int t, float u, float v) {
    auto in = [&](float x0, float y0, float x1, float y1) { return u > x0 && u < x1 && v > y0 && v < y1; };
    auto panel = [&](C4 c, float x0, float y0, float x1, float y1, float w) {   // a raised field: light on its upper left edge, dark on the lower right one
        if (!in(x0, y0, x1, y1)) return c; const float l = u - x0, r = x1 - u, b = v - y0, a = y1 - v, m = std::min(std::min(l, r), std::min(b, a)); if (m > w) return c;
        return mulc(c, m == a || m == l ? 1.28f : .62f);
    };
    switch (t) {
    case HT_TILE: case HT_DIRTY: {                           // two by two: cream and sky blue
        const bool odd = (u < .5f) != (v < .5f); const float a = fractf(u * 2), b = fractf(v * 2), e = hvEdge(a, b), n = hvNoise(u, v, 32, 3), m = hvNoise(u, v, 6, 4);
        C4 c = odd ? mixc(hex(0x4FA8D8), hex(0x7CC8EC), .3f * n + .7f * m) : mixc(hex(0xE8E2CC), hex(0xFFFCF0), .3f * n + .7f * m); if (e < .022f) c = hex(0x8C9098); else if (e < .045f) c = mulc(c, a < .05f || b > .95f ? 1.12f : .86f);
        if (t == HT_TILE) return c;
        const float f = pfbm(u * 8, v * 8, 8, 8, 9, 4), g = hvNoise(u, v, 64, 12); C4 d = mixc(hex(0x5C4A34), hex(0xA08C6C), .5f * f + .5f * g); if (g > .80f) d = hex(0x2C2018); if (g < .13f) d = hex(0xD0BC90);
        d = mixc(d, c, .16f); d.a = .6f * f + .4f * g; return d;   // a: where the dirt holds on the longest
    }
    case HT_RUG: { const float b = fractf(v * 3), knot = .7f + .5f * hvNoise(u, v, 64, 21) * (.6f + .4f * sinf(u * TAU * 32)); C4 c = b < .30f ? hex(0xB83428) : b < .36f ? hex(0xF0D8A0) : b < .62f ? hex(0x2C5C4C) : b < .68f ? hex(0xF0D8A0) : hex(0xD88830); return mulc(c, knot); }
    case HT_MAT: return mulc(hex(0x7A5C34), .55f + .8f * hvNoise(u, v, 64, 22));
    case HT_CEIL: return mulc(hex(0xDAD6CC), .88f + .16f * hvNoise(u, v, 32, 23));
    case HT_WALL: {                                          // wallpaper with hens, one of them looks the other way
        const float a = fractf(u * 2), b = fractf(v * 2); const bool turn = u > .5f && v > .5f; const float x = (turn ? 1 - a : a) - .5f, y = b - .5f;
        C4 c = mixc(hex(0xEFC95C), hex(0xF8DA80), hvNoise(u, v, 24, 24)); if (fabsf(a - .02f) < .02f) c = hex(0xD8A040);
        if (hypotf(x / .20f, (y + .02f) / .13f) < 1 || hypotf((x - .16f) / .07f, (y - .13f) / .07f) < 1 || (x < -.10f && x > -.26f && fabsf(y - .05f + (x + .10f) * .8f) < .07f)) c = hex(0xFFF8E8);
        if (hypotf((x - .16f) / .035f, (y - .21f) / .03f) < 1) c = hex(0xC83028); if (x > .22f && x < .28f && fabsf(y - .12f) < .018f) c = hex(0xE07820); if (y < -.13f && y > -.22f && (fabsf(x - .03f) < .012f || fabsf(x + .04f) < .012f)) c = hex(0xE07820); if (hypotf(x - .175f, y - .145f) < .014f) c = hex(0x201010);
        return c;
    }
    case HT_SPLASH: { const float a = fractf(u * 4), b = fractf(v * 4), e = hvEdge(a, b); return e < .05f ? hex(0xA8A498) : mulc(hex(0xF4F2EA), e < .11f ? (a < .11f || b > .89f ? 1.05f : .84f) : .95f); }
    case HT_BASE: return mulc(hex(0xF0ECE0), v > .86f ? 1.05f : v > .78f ? .75f : .92f + .06f * hvNoise(u, v, 32, 25));
    case HT_CABINET: {                                       // a drawer above a door, brass knobs
        C4 c = hvWood(u, v, 0x9A5C24, 0xD89848, 26); if (hvEdge(u, v) < .012f) return hex(0x3A200C);
        c = panel(c, .03f, .80f, .97f, .975f, .025f); if (v > .775f && v < .80f) return hex(0x3A200C); c = panel(c, .03f, .025f, .97f, .775f, .025f); c = panel(c, .17f, .13f, .83f, .66f, .022f); if (in(.17f, .13f, .83f, .66f)) c = mulc(c, 1.07f);
        for (V2 k : { V2{ .5f, .885f }, V2{ .90f, .60f } }) { const float d = hypotf(u - k.x, (v - k.y) * 1.3f); if (d < .040f) c = mixc(hex(0x8C6010), hex(0xFFE890), sat(1.1f - hypotf(u - k.x + .014f, v - k.y - .012f) / .045f)); else if (hypotf(u - k.x - .015f, (v - k.y + .015f) * 1.3f) < .045f) c = mulc(c, .55f); }
        return c;
    }
    case HT_WOOD: return hvWood(u, v, 0x7C4418, 0xB87838, 27);
    case HT_COUNTER: { const float n = hvNoise(u, v, 64, 28), m = hvNoise(u, v, 24, 29); return n > .78f ? hex(0xD8D8E0) : m > .70f ? hex(0x74808C) : mixc(hex(0x202830), hex(0x4C5864), n); }
    case HT_KICK: return mulc(hex(0x2C2018), .7f + .5f * hvNoise(u, v, 32, 30));
    case HT_FRIDGE: {                                        // two doors, handles, and what people put on them
        C4 c = mixc(hex(0x86A050), hex(0x9CB868), .4f + .3f * v + .3f * hvNoise(u, v, 32, 31)); if (hvEdge(u, v) < .012f || fabsf(v - .70f) < .008f) return hex(0x303820);
        if (in(.08f, .74f, .13f, .90f) || in(.08f, .42f, .13f, .66f)) c = mixc(hex(0x707880), hex(0xF4F8FC), sat((u - .08f) / .05f)); else if (in(.12f, .73f, .16f, .89f) || in(.12f, .41f, .16f, .65f)) c = mulc(c, .7f);
        if (in(.42f, .40f, .78f, .60f)) { c = hex(0xF8F4E8); const float x = (u - .60f) / .18f, y = (v - .50f) / .10f; if (fabsf(hypotf(x, y) - .55f) < .08f || hypotf(fabsf(x) - .2f, y - .15f) < .07f) c = hex(0x2040C0); if (y < -.72f && y > -.82f && fabsf(x) < .7f) c = hex(0xC02020); }   // somebody drew you
        for (int i = 0; i < 4; i++) { const float x = .45f + i * .10f, y = .60f + .012f * (i & 1); if (hypotf(u - x, (v - y) * 2) < .022f) c = hex(i == 0 ? 0xE02828 : i == 1 ? 0xF8D020 : i == 2 ? 0x2868D0 : 0xE070B0); }
        return c;
    }
    case HT_ENAMEL: return mulc(hex(0x90AA5C), .88f + .14f * hvNoise(u, v, 24, 32));
    case HT_OVEN: {
        C4 c = mulc(hex(0xF0EEE6), .90f + .08f * hvNoise(u, v, 32, 33)); if (hvEdge(u, v) < .012f || fabsf(v - .80f) < .007f || fabsf(v - .16f) < .007f) return hex(0x302C28);
        for (int i = 0; i < 5; i++) { const float d = hypotf(u - .14f - i * .18f, (v - .90f) * 1.3f); if (d < .055f) c = fabsf(u - .14f - i * .18f) < .012f && v > .90f ? hex(0xE02020) : mixc(hex(0x404048), hex(0x101014), d / .055f); }
        if (in(.12f, .70f, .88f, .745f)) c = mixc(hex(0x687078), hex(0xF4F8FC), sat((v - .70f) / .045f)); if (in(.16f, .28f, .84f, .62f)) { c = mixc(hex(0x180C08), hex(0x6A2C10), .5f + .5f * sinf(u * 5) - fabsf(v - .45f) * 2); if (fabsf(fractf((u + v * .7f) * 2) - .5f) < .05f) c = addc(c, .10f); if (fabsf(fractf(v * 11) - .5f) < .07f) c = hex(0x806850); }
        return c;
    }
    case HT_DISH: { C4 c = mulc(hex(0xE8E8E4), .92f + .07f * hvNoise(u, v, 32, 34)); if (hvEdge(u, v) < .012f || fabsf(v - .82f) < .007f) return hex(0x302C28); if (in(.30f, .87f, .70f, .93f)) c = hex(0x404850); if (in(.74f, .885f, .78f, .915f)) c = hex(0x30F040); if (in(.10f, .885f, .24f, .915f)) c = hex(0x806020); return c; }
    case HT_DOOR: {
        C4 c = mulc(hex(0xF0EADC), .92f + .07f * pnoise(u * 48, v * 6, 48, 6, 35)); if (hvEdge(u, v * 1.0f) < .02f) return hex(0xB8B0A0); for (float y : { .10f, .56f }) for (float x : { .12f, .55f }) c = panel(c, x, y, x + .33f, y + (y < .3f ? .38f : .36f), .018f);
        if (hypotf(u - .92f, (v - .50f) * 2.2f) < .04f) c = mixc(hex(0x8C6010), hex(0xFFE890), sat((v - .485f) * 30)); if (v < .008f) c = hex(0xFFE8A0); return c;   // there is light on the other side
    }
    case HT_RADIATOR: { const float a = fractf(u * 6); return a < .16f ? hex(0x504C44) : mulc(hex(0xF4F0E4), .70f + .34f * sinf((a - .16f) / .84f * PI_)); }
    case HT_CAN: { const float a = fractf(u * 5); return v > .90f ? hex(0x585C64) : mixc(hex(0x7C8690), hex(0xDCE4EC), .5f + .5f * sinf(a * TAU)); }
    case HT_BOWL: return fabsf(v - .5f) < .2f && fractf(u * 3) < .5f ? hex(0xF8F4E8) : hex(0xC83828);
    case HT_CEREAL: { C4 c = v > .62f ? hex(0xF8D820) : hex(0xE03820); if (hypotf(u - .5f, (v - .36f) * 1.4f) < .27f) c = hypotf(u - .5f, (v - .36f) * 1.4f) < .22f ? (fractf(u * 7 + v * 3) < .4f ? hex(0xE8A040) : hex(0xF8F4F0)) : hex(0x2848B0); if (v > .72f && v < .90f && fractf(u * 5) < .7f && u > .1f && u < .9f) c = hex(0xC01818); return c; }
    case HT_STRAW: return mulc(hex(0xE0B850), .45f + .75f * pnoise(u * 48, v * 3, 48, 3, 36));
    case HT_STEEL: return mulc(hex(0xC8CED6), .72f + .35f * pnoise(u * 4, v * 64, 4, 64, 37));
    case HT_SHADE: return mulc(hex(0xD04838), .8f + .3f * v);
    case HT_GLOW: return hex(0xFFF8E0);
    case HT_WINDOW: { if (hvEdge(u, v) < .035f || fabsf(u - .5f) < .016f || fabsf(v - .5f) < .016f) return hex(0xF4F0E4); const float hill = .28f + .07f * sinf(u * 9); C4 c = v < hill ? mixc(hex(0x50A838), hex(0x88D058), v / hill) : mixc(hex(0xD8F0FF), hex(0x70B8F8), v); const float n = pfbm(u * 4, v * 6, 4, 6, 38, 3); return v > hill ? mixc(c, hex(0xFFFFFF), smooth(.5f, .7f, n)) : c; }
    case HT_SEAT: return hvWood(u, v, 0x5C3014, 0x945828, 39);
    }
    return hex(0xFF00FF);
}
struct HvTex {   // with smaller versions of itself for the distance
    int bits = 0; std::vector<u32> m[8];
    void make(int t, int b) {
        bits = b; const int n = 1 << b; m[0].resize((size_t)n * n);
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { const C4 c = hvPaint(t, (x + .5f) / n, (y + .5f) / n); m[0][(size_t)y * n + x] = toU(c) | (u32)(sat(c.a) * 255) << 24; }
        for (int l = 1; l < 8 && l <= b; l++) { const int w = n >> l; m[l].resize((size_t)w * w); for (int y = 0; y < w; y++) for (int x = 0; x < w; x++) { u32 o = 0; for (int s = 0; s < 32; s += 8) { u32 k = 2; for (int i = 0; i < 4; i++) k += m[l - 1][(size_t)(y * 2 + (i >> 1)) * w * 2 + x * 2 + (i & 1)] >> s & 255; o |= k / 4 << s; } m[l][(size_t)y * w + x] = o; } }
    }
};

// ------------------------------------------------------------------ the furniture
struct HvQuad { V3 o, u, v, n; int tex; float su, sv; int lw = 0, lh = 0; std::vector<u8> light; bool glow = false; };   // a corner, two edges, and how often the picture repeats along them
struct HvBox { float x, y, hx, hy, z0, z1, c, s; };          // turned around its middle; c, s: how much
struct HvOb { float x, y, hx, hy, c, s, r, top; };           // what the vacuum cleaner runs into: a box, or a circle if r is not 0. top: how high one has to jump
enum { HF_TILE, HF_RUG, HF_WET, HF_JAM };                    // what the floor is
static float hvObDist(const HvOb& b, float x, float y, V2& n) {
    const float dx = x - b.x, dy = y - b.y; if (b.r > 0) { const float l = std::max(1e-5f, hypotf(dx, dy)); n = { dx / l, dy / l }; return l - b.r; }
    const float u = dx * b.c + dy * b.s, v = dy * b.c - dx * b.s, a = fabsf(u) - b.hx, e = fabsf(v) - b.hy; float p, q, d;
    if (a > 0 && e > 0) { d = hypotf(a, e); p = a / d; q = e / d; } else if (a > e) { d = a; p = 1; q = 0; } else { d = e; p = 0; q = 1; }
    if (u < 0) p = -p; if (v < 0) q = -q; n = { p * b.c - q * b.s, p * b.s + q * b.c }; return d;
}
struct HvKitchen {
    HvTex tex[HT_ALL]; std::vector<HvQuad> quads; std::vector<HvBox> boxes; std::vector<HvOb> obs;
    std::vector<u8> light, open, reach, ground;              // for each cell: how bright; whether the middle of a vacuum cleaner can be there; whether it can be cleaned; HF_
    static constexpr float TX = 3.1f, TY = 1.9f, THX = .82f, THY = .46f, TOP = .74f;   // the table
    static constexpr float CAN_X = 6.08f, CAN_Y = .34f, CAN_R = .15f, START_X = 4.9f, START_Y = 2.9f;
    std::atomic<int> done{ 0 }; int all = HGY + 1;

    void quad(V3 o, V3 u, V3 v, int t, float su, float sv, bool glow = false) { HvQuad q; q.o = o; q.u = u; q.v = v; q.n = norm(hvCross(u, v)); q.tex = t; q.su = su; q.sv = sv; q.glow = glow; quads.push_back(q); }
    // size: how many meters one picture is wide; front: another picture for the side that looks to `side` (0 south, 1 east, 2 north, 3 west), fn of them next to each other
    void box(float x0, float y0, float z0, float x1, float y1, float z1, int t, float size, int side = -1, int front = 0, float fn = 1, float turn = 0) {
        const float cx = (x0 + x1) / 2, cy = (y0 + y1) / 2, hx = (x1 - x0) / 2, hy = (y1 - y0) / 2, c = cosf(turn), s = sinf(turn), h = z1 - z0; boxes.push_back({ cx, cy, hx, hy, z0, z1, c, s });
        auto P = [&](float u, float v, float z) { return V3{ cx + u * c - v * s, cy + u * s + v * c, z }; }; const V3 X = V3{ c, s, 0 } * (2 * hx), Y = V3{ -s, c, 0 } * (2 * hy), Z = { 0, 0, h };
        const V3 O[4] = { P(-hx, -hy, z0), P(hx, -hy, z0), P(hx, hy, z0), P(-hx, hy, z0) }, U[4] = { X, Y, X * -1, Y * -1 };
        for (int i = 0; i < 4; i++) { if (i == side) quad(O[i], U[i], Z, front, fn, 1); else quad(O[i], U[i], Z, t, len(U[i]) / size, h / size); }
        if (z1 < .5f) quad(P(-hx, -hy, z1), X, Y, t, 2 * hx / size, 2 * hy / size); if (z0 > .05f) quad(P(-hx, hy, z0), X, Y * -1, t, 2 * hx / size, 2 * hy / size);   // nobody down here sees the top of anything high
    }
    void solid(float x0, float y0, float x1, float y1, float top, float turn = 0) { obs.push_back({ (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, cosf(turn), sinf(turn), 0, top }); }
    void post(float x, float y, float r, float top) { obs.push_back({ x, y, 0, 0, 1, 0, r, top }); }
    void barrel(float x, float y, float r, float z0, float z1, int t, float n) {
        const int N = 12; for (int i = 0; i < N; i++) { const float a = i * TAU / N, b = (i + 1) * TAU / N; const V3 p = { x + r * cosf(a), y + r * sinf(a), z0 }, q = { x + r * cosf(b), y + r * sinf(b), z0 }; quad(p, q - p, { 0, 0, z1 - z0 }, t, n / N, 1); }
        if (z1 < .5f) quad({ x - r * .7f, y - r * .7f, z1 - .012f }, { r * 1.4f, 0, 0 }, { 0, r * 1.4f, 0 }, HT_KICK, 1, 1);
        boxes.push_back({ x, y, r * .86f, r * .86f, z0, z1, 1, 0 });
    }
    void chair(float x, float y, float turn) {               // turn 0: whoever sits on it looks north
        const float c = cosf(turn), s = sinf(turn); auto at = [&](float u, float v) { return V2{ x + u * c - v * s, y + u * s + v * c }; };
        auto part = [&](float u, float v, float hx, float hy, float z0, float z1, int t, float size) { const V2 p = at(u, v); box(p.x - hx, p.y - hy, z0, p.x + hx, p.y + hy, z1, t, size, -1, 0, 1, turn); };
        for (float u : { -.20f, .20f }) for (float v : { -.20f, .20f }) { part(u, v, .02f, .02f, 0, v < 0 ? .95f : .44f, HT_WOOD, .35f); const V2 p = at(u, v); post(p.x, p.y, .026f, 9); }
        part(0, 0, .23f, .23f, .44f, .48f, HT_SEAT, .5f); for (float z : { .62f, .74f, .86f }) part(0, -.20f, .18f, .012f, z, z + .07f, HT_WOOD, .35f); part(0, .20f, .18f, .012f, .22f, .25f, HT_WOOD, .35f);
    }
    void furnish() {
        // the room
        quad({ 0, HROOM_Y, 0 }, { HROOM_X, 0, 0 }, { 0, 0, HROOM_Z }, HT_WALL, HROOM_X / .6f, HROOM_Z / .6f); quad({ HROOM_X, 0, 0 }, { -HROOM_X, 0, 0 }, { 0, 0, HROOM_Z }, HT_WALL, HROOM_X / .6f, HROOM_Z / .6f);
        quad({ 0, 0, 0 }, { 0, HROOM_Y, 0 }, { 0, 0, HROOM_Z }, HT_WALL, HROOM_Y / .6f, HROOM_Z / .6f); quad({ HROOM_X, HROOM_Y, 0 }, { 0, -HROOM_Y, 0 }, { 0, 0, HROOM_Z }, HT_WALL, HROOM_Y / .6f, HROOM_Z / .6f);
        const float b = .012f; quad({ 4.5f, b, 0 }, { -4.5f, 0, 0 }, { 0, 0, .09f }, HT_BASE, 40, 1); quad({ HROOM_X, b, 0 }, { -.8f, 0, 0 }, { 0, 0, .09f }, HT_BASE, 7, 1); quad({ b, 0, 0 }, { 0, 2.6f, 0 }, { 0, 0, .09f }, HT_BASE, 24, 1); quad({ HROOM_X - b, HROOM_Y, 0 }, { 0, -HROOM_Y, 0 }, { 0, 0, .09f }, HT_BASE, 48, 1); quad({ 5.6f, HROOM_Y - b, 0 }, { .8f, 0, 0 }, { 0, 0, .09f }, HT_BASE, 7, 1);
        quad({ 5.5f, b, 0 }, { -.9f, 0, 0 }, { 0, 0, 2.05f }, HT_DOOR, 1, 1); quad({ 5.6f, b * .5f, 0 }, { -1.1f, 0, 0 }, { 0, 0, 2.15f }, HT_BASE, 1, .7f);
        quad({ b, 3.0f, 1.08f }, { 0, 1.2f, 0 }, { 0, 0, 1.0f }, HT_WINDOW, 1, 1, true); quad({ b, 2.6f, .92f }, { 0, 2.0f, 0 }, { 0, 0, .16f }, HT_SPLASH, 5, .4f); quad({ 0, HROOM_Y - b, .92f }, { 4.92f, 0, 0 }, { 0, 0, .55f }, HT_SPLASH, 12.3f, 1.4f);
        // along the north wall: cupboards, the dishwasher, the sink, the oven, the fridge. All of them stand back a little at the floor
        auto low = [&](float x0, float x1, int front, float n) { box(x0, 4.6f, .10f, x1, 5.2f, .88f, HT_WOOD, .5f, 0, front, n); };
        low(.6f, 1.2f, HT_CABINET, 1); low(1.2f, 1.8f, HT_DISH, 1); low(1.8f, 2.7f, HT_CABINET, 2); low(2.7f, 3.3f, HT_OVEN, 1); low(3.3f, 4.9f, HT_CABINET, 3); box(0, 4.66f, 0, 4.9f, 5.2f, .10f, HT_KICK, .5f); box(0, 4.57f, .88f, 4.92f, 5.2f, .92f, HT_COUNTER, .5f); solid(0, 4.6f, 4.9f, 5.2f, 9);
        box(4.95f, 4.5f, .05f, 5.65f, 5.2f, 1.85f, HT_ENAMEL, .7f, 0, HT_FRIDGE); box(4.98f, 4.56f, 0, 5.62f, 5.2f, .05f, HT_KICK, .5f); solid(4.95f, 4.5f, 5.65f, 5.2f, 9);
        box(0, 2.6f, .10f, .6f, 4.6f, .88f, HT_WOOD, .5f, 1, HT_CABINET, 3); box(0, 2.66f, 0, .54f, 4.66f, .10f, HT_KICK, .5f); box(0, 2.57f, .88f, .63f, 4.6f, .92f, HT_COUNTER, .5f); solid(0, 2.6f, .6f, 4.6f, 9);
        box(0, 4.85f, 1.47f, 2.0f, 5.2f, 2.15f, HT_WOOD, .5f, 0, HT_CABINET, 4); box(3.4f, 4.85f, 1.47f, 4.9f, 5.2f, 2.15f, HT_WOOD, .5f, 0, HT_CABINET, 3); box(2.7f, 4.75f, 1.6f, 3.3f, 5.2f, 1.72f, HT_STEEL, .6f); box(2.9f, 4.95f, 1.72f, 3.1f, 5.2f, HROOM_Z, HT_STEEL, .6f);
        // on the counters
        box(.12f, 2.75f, .92f, .20f, 2.98f, 1.24f, HT_CEREAL, 1, 1, HT_CEREAL); box(3.7f, 4.85f, .92f, 4.0f, 5.05f, 1.10f, HT_STEEL, .5f); box(4.35f, 4.9f, .92f, 4.43f, 5.1f, 1.24f, HT_CEREAL, .4f, 0, HT_CEREAL); barrel(.95f, 4.95f, .08f, .92f, 1.16f, HT_BOWL, 3); barrel(3.0f, 4.88f, .11f, .92f, 1.06f, HT_CAN, 5);
        // the table, four chairs. Somebody got up in a hurry from one of them
        box(TX - THX, TY - THY, TOP, TX + THX, TY + THY, TOP + .04f, HT_SEAT, .6f); for (float u : { -1.f, 1.f }) { box(TX - .70f, TY + u * .36f - .012f, .66f, TX + .70f, TY + u * .36f + .012f, TOP, HT_WOOD, .4f); for (float v : { -1.f, 1.f }) { const float x = TX + u * .74f, y = TY + v * .38f; box(x - .033f, y - .033f, 0, x + .033f, y + .033f, TOP, HT_WOOD, .35f); solid(x - .033f, y - .033f, x + .033f, y + .033f, 9); } }
        chair(TX - .30f, TY - .62f, .06f); chair(TX + .36f, TY + .68f, PI_ - .10f); chair(TX - .42f, TY + .72f, PI_ + .16f); chair(1.55f, 1.35f, -1.05f);
        // a radiator, the trash, the bowl of a cat that has moved out, the broom
        box(6.28f, 2.1f, .12f, 6.40f, 3.3f, .72f, HT_BASE, .6f, 3, HT_RADIATOR, 3); solid(6.28f, 2.1f, 6.4f, 3.3f, 9); barrel(CAN_X, CAN_Y, CAN_R, 0, .48f, HT_CAN, 2); post(CAN_X, CAN_Y, CAN_R, 9);
        barrel(6.18f, 4.0f, .085f, 0, .055f, HT_BOWL, 3); post(6.18f, 4.0f, .085f, .055f); box(6.02f, 5.08f, 0, 6.36f, 5.19f, .16f, HT_STRAW, .3f); box(6.17f, 5.15f, .16f, 6.195f, 5.175f, 1.5f, HT_WOOD, .4f); solid(6.02f, 5.08f, 6.36f, 5.2f, 9);
        // the lamps
        box(TX - .16f, TY - .16f, 1.72f, TX + .16f, TY + .16f, 1.90f, HT_SHADE, .3f); quad({ TX - .13f, TY + .13f, 1.715f }, { .26f, 0, 0 }, { 0, -.26f, 0 }, HT_GLOW, 1, 1, true); box(TX - .008f, TY - .008f, 1.9f, TX + .008f, TY + .008f, HROOM_Z, HT_KICK, 1); quad({ 1.4f, 3.75f, 2.47f }, { 1.2f, 0, 0 }, { 0, -.2f, 0 }, HT_GLOW, 1, 1, true);
    }

    // ---- light. A straight line from a to b: is there something on it?
    float far_(V3 o, V3 d, float t1) const {                 // how far until something is hit
        float best = t1;
        for (const HvBox& b : boxes) {
            const float px = o.x - b.x, py = o.y - b.y, ox = px * b.c + py * b.s, oy = py * b.c - px * b.s, dx = d.x * b.c + d.y * b.s, dy = d.y * b.c - d.x * b.s; float a = 1e-4f, z = best;
            auto cut = [&](float p, float q, float lo, float hi) { if (fabsf(q) < 1e-7f) return p > lo && p < hi; float t = (lo - p) / q, u = (hi - p) / q; if (t > u) std::swap(t, u); a = std::max(a, t); z = std::min(z, u); return a < z; };
            if (cut(ox, dx, -b.hx, b.hx) && cut(oy, dy, -b.hy, b.hy) && cut(o.z, d.z, b.z0, b.z1)) best = a;
        }
        return best;
    }
    float lit(V3 p, V3 n, u32 seed) const {
        p = p + n * .006f; float o = 0, sum = 0; const float turn = (seed & 1023) / 1023.f;
        struct Lamp { float x, y, hx, hy, z, k; }; static const Lamp L[] = { { TX, TY, .13f, .13f, 1.70f, 1.15f }, { 2.0f, 3.65f, .6f, .1f, 2.46f, 1.75f } };
        for (const Lamp& l : L) for (int i = 0; i < 9; i++) {
            const V3 to = { l.x + l.hx * ((i % 3 + hashf(i, seed, 1)) / 1.5f - 1), l.y + l.hy * ((i / 3 + hashf(i, seed, 2)) / 1.5f - 1), l.z }, d = to - p; const float r = len(d); const V3 e = d * (1 / r); const float c = dot(n, e); if (c <= 0 || e.z <= 0) continue;
            if (far_(p, e, r) >= r - 1e-3f) o += l.k * c * (.35f + .65f * e.z) / (9 * (.35f + .28f * r * r));
        }
        const int N = 14; const V3 a = norm(fabsf(n.z) > .5f ? hvCross(n, { 1, 0, 0 }) : hvCross(n, { 0, 0, 1 })), b = hvCross(n, a);
        for (int i = 0; i < N; i++) {                        // what comes back from the walls: less where something is near
            const float r = sqrtf((i + .5f) / N), w = i * 2.39996f + turn * TAU; const V3 d = a * (r * cosf(w)) + b * (r * sinf(w)) + n * sqrtf(1 - r * r); float t = 1.4f;
            if (d.x) t = std::min(t, ((d.x > 0 ? HROOM_X : 0) - p.x) / d.x); if (d.y) t = std::min(t, ((d.y > 0 ? HROOM_Y : 0) - p.y) / d.y); if (d.z < 0) t = std::min(t, -p.z / d.z); sum += sqrtf(sat(far_(p, d, std::max(t, .001f)) / 1.4f));
        }
        o += .50f * sum / N;
        static const V3 SUN = norm({ -1, .22f, .72f }); const float s = dot(n, SUN);   // through the window, onto the floor
        if (s > 0 && p.x > .05f) { const float t = -p.x / SUN.x, y = p.y + SUN.y * t, z = p.z + SUN.z * t; if (y > 3.04f && y < 4.16f && z > 1.12f && z < 2.04f && fabsf(y - 3.6f) > .02f && fabsf(z - 1.58f) > .02f && far_(p, SUN, t - .02f) >= t - .03f) o += .95f * s; }
        return o;
    }
    static u8 pack(float l) { return (u8)clampv(l * 128, 0.f, 255.f); }   // 128 is as bright as the picture itself

    // ---- where can it go, and what can it reach from there
    float gap(float x, float y) const { float d = std::min(std::min(x, HROOM_X - x), std::min(y, HROOM_Y - y)); V2 n; for (auto& b : obs) d = std::min(d, hvObDist(b, x, y, n)); return d; }
    static int cell(float x, float y) { return clampv((int)(y / HCELL), 0, HGY - 1) * HGX + clampv((int)(x / HCELL), 0, HGX - 1); }
    static V2 mid(int c) { return { (c % HGX + .5f) * HCELL, (c / HGX + .5f) * HCELL }; }
    void explore() {
        const int n = HGX * HGY; std::vector<float> g(n); for (int i = 0; i < n; i++) { const V2 p = mid(i); g[i] = gap(p.x, p.y); }
        open.assign(n, 0); reach.assign(n, 0); std::vector<int> q = { cell(START_X, START_Y) }; open[q[0]] = 1;
        for (size_t k = 0; k < q.size(); k++) for (int d : { 1, -1, HGX, -HGX }) { const int c = q[k] + d; if (c < 0 || c >= n || open[c] || g[c] < HBODY + .004f || abs(c % HGX - q[k] % HGX) > 1) continue; open[c] = 1; q.push_back(c); }
        const int R = (int)(HREACH / HCELL); const float far2 = (HREACH - .030f) * (HREACH - .030f);   // with a little to spare, so nobody has to scrape along a wall for the last dot
        for (int i = 0; i < n; i++) {
            if (g[i] < .004f) continue; const int x = i % HGX, y = i / HGX;
            for (int v = -R; v <= R && !reach[i]; v++) for (int u = -R; u <= R; u++) { const int a = x + u, b = y + v; if (a < 0 || b < 0 || a >= HGX || b >= HGY || (u * u + v * v) * HCELL * HCELL > far2) continue; if (open[b * HGX + a]) { reach[i] = 1; break; } }
        }
        ground.assign(n, HF_TILE); auto spill = [&](float x, float y, float r, int what, int s) { for (int i = 0; i < n; i++) { const V2 p = mid(i); const float a = atan2f(p.y - y, p.x - x), d = hypotf(p.x - x, p.y - y); if (d < r * (.78f + .22f * sinf(a * 3 + s) + .14f * sinf(a * 7 + s * 2)) && reach[i]) ground[i] = (u8)what; } };
        for (int i = 0; i < n; i++) { const V2 p = mid(i); if ((p.x > 1.7f && p.x < 2.9f && p.y > 3.85f && p.y < 4.47f) || (p.x > 4.62f && p.x < 5.48f && p.y > .06f && p.y < .52f)) ground[i] = HF_RUG; }
        spill(5.35f, 4.05f, .42f, HF_WET, 1); spill(1.0f, .75f, .30f, HF_WET, 4); spill(4.15f, 4.25f, .17f, HF_JAM, 2); spill(3.6f, 1.45f, .16f, HF_JAM, 5); spill(.95f, 2.9f, .15f, HF_JAM, 3);
    }
    void make() {
        for (int t = 0; t < HT_ALL; t++) tex[t].make(t, t == HT_SHADE || t == HT_GLOW ? 4 : 7);
        furnish(); explore(); light.assign((size_t)HGX * HGY, 0);
        pRows(HGY, [&](int y) { for (int x = 0; x < HGX; x++) light[(size_t)y * HGX + x] = pack(lit({ (x + .5f) * HCELL, (y + .5f) * HCELL, 0 }, { 0, 0, 1 }, hash2(x, y, 5))); ++done; });
        pRows((int)quads.size(), [&](int i) {
            HvQuad& q = quads[i]; if (q.glow) return; q.lw = clampv((int)ceilf(len(q.u) / .07f) + 1, 2, 96); q.lh = clampv((int)ceilf(len(q.v) / .07f) + 1, 2, 48); q.light.resize((size_t)q.lw * q.lh);
            for (int y = 0; y < q.lh; y++) for (int x = 0; x < q.lw; x++) q.light[(size_t)y * q.lw + x] = pack(lit(q.o + q.u * clampv(x / (float)(q.lw - 1), .01f, .99f) + q.v * clampv(y / (float)(q.lh - 1), .01f, .99f), q.n, hash2(x, y, i)));
        });
        ++done;
    }
};
