#pragma once
// The looks a centipede can have besides the one of bare bones (centipede.h): Forged, Flayed, Choir and Saw. Only the picture is different,
// what collides and where shots leave is the same for everybody.
// Body segments and heads are solids made of distance functions, as in relics.h: 1 unit is one pixel, x to the head, y to the belly, z toward
// the viewer. That is far too slow for every frame, so it goes in three steps:
//   1. styleStart: every segment, and every head with its mouth opened four ways, is looked at once from the side and kept with its
//      direction, depth and material at each point (Mold). Done on three threads behind the main menu; until then everybody is bare bones
//   2. sprite: a relief turned by one of 96 angles and lit from the upper left. Made when it is needed for the first time, then kept
//   3. drawStyled: puts these together along the living body, by depth. Legs, teeth, horns and tails move, so they are drawn here each time
#include <unordered_set>
enum { ST_BONE, ST_FORGED, ST_FLAYED, ST_CHOIR, ST_SAW, STYLES };
static const char* const STYLE[STYLES] = { "Bone", "Forged", "Flayed", "Choir", "Saw" }; static const char* const STYLE_ID[STYLES] = { "bone", "forged", "flayed", "choir", "saw" };   // the second in moles_settings.txt
static int g_style = ST_BONE;   // what the player at this PC has picked

// ---- the clay ----
enum { SM_NONE, SM_IRON, SM_BRASS, SM_RUST, SM_BONE, SM_FLESH, SM_ICE, SM_STONE, SM_ROOT, SM_SKIN, SM_DARK, SM_LIFE, SM_HOT, SM_WHITE, SM_THROAT, SMS };
struct Clay {
    V3 p; float d = 1e9f; int m = SM_NONE;
    void add(float e, int k) { if (e < d) { d = e; m = k; } }
    void cut(float e, int k) { if (-e > d) { d = -e; m = k; } }
    void bar(V3 a, V3 b, float r0, float r1, int k) { add(sdBar(p, a, b, r0, r1), k); }
    void egg(V3 c, V3 r, int k) { add(sdEgg(p, c, r), k); }
    void ball(V3 c, float r, int k) { add(len3(p - c) - r, k); }
    void arc(V3 a, V3 b, V3 c, float r0, float r1, int k, float flat = 1, int n = 5) {   // a bent horn; flat: a blade
        V3 q = p; auto F = [&](V3 v) { v.z = a.z + (v.z - a.z) * flat; return v; }; if (flat != 1) q = F(q); V3 o = F(a); float r = r0, e = 1e9f; for (int i = 1; i <= n; i++) { float t = i / (float)n, u = 1 - t, s = lerpf(r0, r1, t); V3 v = F(a * (u * u) + b * (2 * u * t) + c * (t * t)); e = tmin(e, sdBar(q, o, v, r, s)); o = v; r = s; } add(flat != 1 ? e * .55f : e, k); }
};
static float sr(int i, int k) { return (hash2(i * 37 + 11, k * 19 + 5) & 1023) / 1023.f; }
static V3 spun(V3 p, float a) { float c = cosf(a), s = sinf(a); return { p.x * c + p.y * s, -p.x * s + p.y * c, p.z }; }
static V3 yawed(V3 p, float a) { float c = cosf(a), s = sinf(a); return { p.x * c - p.z * s, p.y, p.x * s + p.z * c }; }
static void skullHead(Clay& c, V3 at, float R, float yaw, float jaw, int id, int bone, int eyes) {   // a human one, turned to the side
    V3 q = (c.p - at) * (1 / R); float far_ = len3(q - V3{ 0, .2f, 0 }); if (far_ > 2.3f) { c.add((far_ - 1.7f) * R, bone); return; } q = yawed(q, yaw); c.add(skullShape(q, jaw, id, 1.15f) * R, bone); if (!eyes) return; V3 a = { fabsf(q.x), q.y, q.z };
    if (eyes == 1 || q.x < 0) c.add((len3(a - V3{ .35f, .05f, .62f }) - .13f) * R, SM_LIFE); }
static void screamHead(Clay& c, V3 at, float R, float yaw, float roll, float gape, int id, bool lit) {
    V3 q = (c.p - at) * (1 / R); float far_ = len3(q - V3{ 0, .5f, 0 }); if (far_ > 2.8f) { c.add((far_ - 2.2f) * R, SM_BONE); return; } q = yawed(spun(q, roll), yaw); t_tone = 1; float e = screamShape(q, id, gape, lit) * R; c.add(e, t_tone > 1 ? SM_LIFE : t_tone < .5f ? (lit ? SM_THROAT : SM_DARK) : SM_BONE); t_tone = 1; }
static u32 styleMix(u32 a, u32 b, float t) { u32 o = 0; for (int s = 0; s < 24; s += 8) o |= (u32)((a >> s & 255) * (1 - t) + (b >> s & 255) * t + .5f) << s; return o; }
static u32 styleColor(int m, float v, int slot) {   // v: 0 to 1
    static const u32 C[8] = { 0xff252b, 0x2f78ff, 0xffd420, 0x35e04a, 0xff4fc8, 0x28ecec, 0xff8418, 0x9a48ff }; const u32* S = HUE_PAL[slot]; int i = tclamp((int)(v * 8), 0, 7);
    auto ramp = [&](u32 a, u32 b, u32 c, u32 d, float tint) { float u = i / 7.f * 3; u32 k = u < 1 ? styleMix(a, b, u) : u < 2 ? styleMix(b, c, u - 1) : styleMix(c, d, u - 2); return RAW(styleMix(k, C[slot], tint)); };
    switch (m) {
    case SM_IRON: return METAL[0][i]; case SM_BRASS: return METAL[1][i]; case SM_RUST: return METAL[2][i]; case SM_DARK: return METAL[0][tmin(i, 1)];
    case SM_BONE: return ramp(0x0c0509, 0x5c4440, 0xb8a088, 0xfff6e4, .10f); case SM_FLESH: return S[tclamp(3 + (int)(v * 8.5f), 3, 10)]; case SM_ICE: return ramp(0x05070f, 0x1d3348, 0x5f8ba6, 0xf2fdff, .06f);
    case SM_STONE: return ramp(0x08060b, 0x332e3a, 0x6f6a74, 0xc9c4c6, .03f); case SM_ROOT: return ramp(0x0a0405, 0x2c1a14, 0x5d3f2b, 0xa98a63, .03f); case SM_SKIN: return ramp(0x0c0509, 0x4a3a3c, 0x94807a, 0xe8d8c8, .08f);
    case SM_LIFE: return S[tclamp(7 + (int)(v * 5), 7, 11)]; case SM_HOT: return v < .42f ? S[11] : v < .58f ? S[12] : v < .8f ? S[0] : PURE; case SM_THROAT: return S[tclamp(5 + (int)(v * 6), 5, 11)]; case SM_WHITE: return i < 3 ? S[2] : i < 5 ? S[1] : PURE; } return METAL[0][0];
}

// ---- the solids: one segment (i of n, k: how big, less toward the tail), and the heads. What moves is missing here ----
static const int STN[STYLES] = { 0, 9, 12, 7, 18 }, MOUTHS = 4;   // segments; how many ways each mouth is kept, from shut to wide open
static float segSize(int style, int i) { float t = i / (STN[style] - 1.f); return 1 - .38f * t * t; }
static float sawJaw(int mouth) { return .40f * mouth / (MOUTHS - 1) - .10f; }   // how far its lower jaw is turned
static void segShape(Clay& c, int style, int i) {
    const float k = segSize(style, i); const V3 P = c.p;
    switch (style) {
    case ST_FORGED:   // riveted plates with a window, like the health bar
        c.add(sdBox(P, { 0, 0, 0 }, { 4.5f, 5.2f * k, 3.8f * k }, 1.5f), SM_IRON); c.cut(sdEgg(P, { .2f, .2f, 4.2f * k }, { 2.9f, 3.6f * k, 2.4f }), SM_DARK); c.egg({ .2f, .3f, 2.3f * k }, { 2.1f, 2.7f * k, 1.7f }, SM_LIFE); c.bar({ -6.5f, 0, 0 }, { 5, 0, 0 }, 2.6f * k, 2.6f * k, SM_RUST);
        for (int s = -1; s <= 1; s += 2) for (int r = -1; r <= 1; r += 2) c.ball({ r * 3.3f, s * 3.9f * k, 3.5f * k }, .8f, SM_BRASS); break;
    case ST_FLAYED: {   // muscle in strands, with the spine shining through. The ribs are legs
        float a = atan2f(P.y, P.z), e = sdBar(P, { -4, 0, 0 }, { 4, 0, 0 }, 4.9f * k, 4.9f * k) + sinf(a * 9 + P.x * .5f + i) * .34f + sinf(P.x * .9f) * .35f; c.add(e, SM_FLESH); V3 q = { P.x, P.y - 1.2f * sinf(P.x * .45f + i * 3.15f), P.z }; c.add(sdBar(q, { -4, -1.5f, 4.3f * k }, { 4, -1.5f, 4.3f * k }, .75f, .75f), SM_BONE); break; }
    case ST_CHOIR: {   // faces. Two of three scream
        const bool lit = (i * 5 + 1) % 3 != 0; screamHead(c, { 0, -2.5f * k, 1 }, 6.1f * k, -.35f + sr(i, 1) * 1.1f, (sr(i, 2) - .5f) * .9f, lit ? .40f + sr(i, 3) * .55f : .05f, i * 2 + 1, lit); c.bar({ -6, -.5f, -2.5f }, { 6, -.5f, -2.5f }, 4 * k, 4 * k, SM_FLESH); break; }
    default:   // a chain around a groove of blood
        c.add(sdBox(P, { 0, 0, 0 }, { 2.9f, 4.6f * k, 2.1f }, .6f), i & 1 ? SM_IRON : SM_RUST); c.cut(sdBox(P, { 0, 0, 2.8f }, { 4, 1.5f * k, 1.4f }, .3f), SM_DARK); c.bar({ -3, 0, 1.2f }, { 3, 0, 1.2f }, 1.25f * k, 1.25f * k, SM_LIFE); c.ball({ 0, -3.1f * k, 2.1f }, .85f, SM_IRON); c.ball({ 0, 3.1f * k, 2.1f }, .85f, SM_IRON); }
}
static void headShape(Clay& c, int style, int mouth) {   // the neck is at 0, 0
    const float R = 9, o = mouth / (MOUTHS - 1.f); const V3 at = { 7, -3.5f, 0 };
    switch (style) {
    case ST_FORGED: skullHead(c, at, R, 1.0f, .28f + .48f * o, 2, SM_IRON, 1); c.ball({ 5, .5f, 5.6f }, 1.9f, SM_BRASS); for (int i = 0; i < 5; i++) { float a = -2.5f + i * .42f; c.ball({ 5.5f + cosf(a) * 7.6f, -6 + sinf(a) * 6.2f, 3.5f }, .7f, SM_BRASS); } break;
    case ST_FLAYED: {   // the eyes are gone, and what was inside comes out at the back
        skullHead(c, at, R, 1.0f, .22f + .48f * o, 3, SM_BONE, 0); V3 q = c.p - at; if (c.m == SM_BONE && vnoise(q.x * .32f + 20, q.y * .32f + 20, 41) + (q.y > 1 && q.y < 7 && q.x < 4 ? .25f : 0) + (q.x < 1 && fabsf(q.y) < 5 ? .35f : 0) - (q.x > 5 ? .2f : 0) > .52f) { c.m = SM_FLESH; c.d -= .25f + .09f * sinf(q.y * 1.3f + q.x * 1.1f); } c.cut(sdEgg(c.p, { 12.4f, -3.3f, 6 }, { 2.5f, 2.3f, 4 }), SM_DARK);
        V3 h = spun(c.p - V3{ -7.5f, -3.2f, 4.5f }, -.5f); float e = melt(sdEgg(h, { 0, 1, 0 }, { 3.7f, 5.4f, 3.3f }), sdEgg(h, { -2.2f, -2.4f, .3f }, { 2.8f, 2.9f, 2.8f }), 1); e = melt(e, sdEgg(h, { 2.4f, -2.6f, .2f }, { 2.3f, 2.4f, 2.4f }), .8f); float g = fabsf(h.x - .5f - sinf(h.y * .6f) * .8f); c.add(e + (vnoise(h.x * .9f + 30, h.y * .6f + 30, 3) - .5f) * .7f, SM_LIFE); if (c.m == SM_LIFE && g < .45f && h.y > -2.5f) c.m = SM_BONE; else if (c.m == SM_LIFE && vnoise(h.x * .8f + 9, h.y * .5f + 50, 8) > .5f) c.m = SM_FLESH;
        c.arc({ -6.5f, -8, 4.5f }, { -7.5f, -14, 4 }, { -12, -12, 3 }, 1.5f, 1.1f, SM_LIFE); c.arc({ -6, -7.5f, 4 }, { -4, -12, 4 }, { 1, -9, 3 }, 1.3f, 1, SM_FLESH); c.arc({ -9, -7.5f, 4 }, { -10, -12, 3 }, { -14, -8, 2 }, 1.2f, .8f, SM_FLESH); break; }
    case ST_CHOIR: screamHead(c, { 6, -6, 0 }, 8.6f, .95f, 0, .45f + .75f * o, 4, true); break;
    default: { skullHead(c, at, R, 1.0f, -1, 6, SM_BONE, 1); V3 q = spun(c.p - V3{ 1, 5, 0 }, sawJaw(mouth)); q.z *= .6f; c.add(sdBar(q, { 0, 0, 0 }, { 17, 7, 0 }, 2.6f, 1.6f) * .8f, SM_IRON); c.ball({ 2, 3, 4.5f }, 2, SM_RUST); } }
}

// ---- 1. looked at from the side ----
static const int RELIEF = 3;   // points per pixel
struct Mold { struct Pt { signed char nx, ny, nz, a, z; u8 ao, m; }; int w = 0, h = 0; float x0 = 0, y0 = 0; std::vector<Pt> p; };   // a: lighter or darker in this spot, 1/200
template <class F> static void look(Mold& g, float x0, float y0, float x1, float y1, float seed, F shape) {
    const float R = (float)RELIEF; g.x0 = x0; g.y0 = y0; g.w = (int)((x1 - x0) * R); g.h = (int)((y1 - y0) * R); g.p.assign(g.w * g.h, Mold::Pt{}); auto D = [&](V3 q) { Clay c; c.p = q; shape(c); return c.d; };
    for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) {
        V3 p = { x0 + (x + .5f) / R, y0 + (y + .5f) / R, 13 }; int m = 0; for (int q = 0; q < 110 && p.z > -12; q++) { Clay c; c.p = p; shape(c); if (c.d < .05f) { m = c.m; break; } p.z -= tmax(c.d * .75f, .06f); } if (!m) continue;
        const float E = .12f; float n1 = D(p + V3{ E, -E, -E }), n2 = D(p + V3{ -E, -E, E }), n3 = D(p + V3{ -E, E, -E }), n4 = D(p + V3{ E, E, E }); V3 n = { n1 - n2 - n3 + n4, -n1 - n2 + n3 + n4, -n1 + n2 - n3 + n4 }; n = n * (1 / tmax(len3(n), 1e-5f)); float ao = 1; for (int q = 1; q <= 3; q++) { float t = q * .9f; ao -= tmax(0.f, t - D(p + n * t)) * .30f / q; } ao = sat(ao);
        const float X = p.x + seed * 17, Y = p.y; float noise = vnoise(X * .9f + 200, Y * .9f + 200, 31) - .5f, fine = vnoise(X * 2.6f + 300, Y * 2.6f + 300, 77) - .5f, a;
        switch (m) { case SM_IRON: case SM_BRASS: case SM_RUST: a = noise * .16f + fine * .08f; if (m == SM_IRON && vnoise(X * .5f + 90, Y * .5f + 90, 91) > .70f) m = SM_RUST; break; case SM_LIFE: case SM_THROAT: a = noise * .4f; break; case SM_FLESH: a = noise * .2f; break; default: a = noise * .18f + fine * .08f; if (m == SM_BONE && fabsf(vnoise(X * .45f + 70, Y * .7f + 70, 55) - .5f) < .016f) a -= .22f; }
        g.p[y * g.w + x] = { (signed char)(n.x * 127), (signed char)(n.y * 127), (signed char)(n.z * 127), (signed char)tclamp(a * 200, -127.f, 127.f), (signed char)tclamp(p.z * 8, -127.f, 127.f), (u8)(ao * 255), (u8)m };
    }
}
static const int PARTS = 18 + MOUTHS; static Mold* g_relief[STYLES]; static std::atomic<int> g_looked[STYLES], g_lookNext{ 0 }; static int g_lookFirst = 0;
static void lookPart(int style, int part) {   // the segments, then the heads. A head turns around 0, 0 of its HeadPose, which is at 2, -3.5
    Mold& g = g_relief[style][part]; const int n = STN[style]; if (part >= n) { look(g, style == ST_FLAYED ? -18.f : -6.f, -17, 19, 27, (float)style, [&](Clay& c) { c.p = c.p + V3{ 2, -3.5f, 0 }; headShape(c, style, part - n); }); return; }
    static const float X[STYLES] = { 0, 9.5f, 9.5f, 10.5f, 4.5f }, T[STYLES] = { 0, 6, 6, 11, 5.5f }, B[STYLES] = { 0, 6, 6, 13, 5.5f }; look(g, -X[style], -T[style], X[style], B[style], (float)part, [&](Clay& c) { segShape(c, style, part); });
}
static bool styleReady(int style) { return style > ST_BONE && style < STYLES && g_looked[style] == STN[style] + MOUTHS; }
static u32 g_styleLut[PLAYERS][SMS][64]; static std::unordered_set<u32> g_styleHas;   // every color there is, for the self-test
static void styleStart() {   // three threads of the lowest priority. What they write to is never deleted, so that the game can end at any time
    static bool begun = false; if (begun || g_headless) return; begun = true; g_lookFirst = tmax(0, g_style - 1); for (int s = 1; s < STYLES; s++) g_relief[s] = new Mold[PARTS];
    for (int s = 0; s < PLAYERS; s++) for (int m = 1; m < SMS; m++) for (int v = 0; v < 64; v++) { g_styleLut[s][m][v] = styleColor(m, (v + .5f) / 64, s); if (m != SM_ICE && m != SM_STONE && m != SM_ROOT && m != SM_SKIN) g_styleHas.insert(g_styleLut[s][m][v]); }
    for (int k = 0; k < 3; k++) std::thread([] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); for (int i; (i = g_lookNext++) < (STYLES - 1) * PARTS;) { const int s = 1 + (i / PARTS + g_lookFirst) % (STYLES - 1), part = i % PARTS; if (part < STN[s] + MOUTHS) { lookPart(s, part); g_looked[s]++; } } }).detach();
}

// ---- 2. turned and lit ----
// n: where the surface looks in the picture; in: how open the spot is; a: its own tone; front: how much it looks forward
static float styleLight(int& m, V3 n, float in, float a, float front) {
    const V3 L = { -.52f, -.68f, .52f }, Hv = { -.30f, -.39f, .87f }; float dif = tmax(0.f, dot3(n, L)), e = tmax(0.f, dot3(n, Hv)), e2 = e * e, e4 = e2 * e2, e8 = e4 * e4, v;
    switch (m) {
    case SM_IRON: case SM_BRASS: case SM_RUST: v = .15f + .42f * dif + .42f * e8 * e4 * e2 + .05f * in + a; break;
    case SM_THROAT: return .15f + .7f * sat(n.z) * in + a;
    case SM_LIFE: case SM_HOT: case SM_WHITE: v = .35f + .35f * tmax(0.f, n.z) + .25f * tmax(0.f, n.y) + a + (e > .965f ? .5f : 0); if (m == SM_LIFE && e > .985f) m = SM_HOT; return v;
    case SM_FLESH: v = .14f + .62f * dif + .45f * e8 * e8 * e2 + .10f * in + a; break;
    default: v = .08f + .10f * in + .86f * dif * (.4f + .6f * in) + a; }
    return (v + .38f * in * tmax(0.f, front)) * (.45f + .55f * in);
}
static const int TURNS = 96; struct Sprite { struct Px { u8 v, m; signed char z; }; int x = 0, y = 0, w = 0, h = 0; std::vector<Px> p; }; static std::vector<Sprite> g_sprites[STYLES]; static int g_spritesMade;
static const Sprite& sprite(int style, int part, int turn, int up) {   // up: -1 if the belly is on the other side
    auto& all = g_sprites[style]; if (all.empty()) all.resize(PARTS * 2 * TURNS); Sprite& o = all[(part * 2 + (up < 0)) * TURNS + turn]; if (o.w) return o; g_spritesMade++;
    const Mold& g = g_relief[style][part]; const float a = turn * TAU / TURNS, c = cosf(a), s = sinf(a), R = (float)RELIEF; float lx = 1e9f, ly = 1e9f, hx = -1e9f, hy = -1e9f; for (int k = 0; k < 4; k++) { float u = g.x0 + (k & 1) * g.w / R, v = (g.y0 + (k >> 1) * g.h / R) * up, x = u * c - v * s, y = u * s + v * c; lx = tmin(lx, x); hx = tmax(hx, x); ly = tmin(ly, y); hy = tmax(hy, y); }
    o.x = (int)floorf(lx) - 1; o.y = (int)floorf(ly) - 1; o.w = (int)ceilf(hx) + 2 - o.x; o.h = (int)ceilf(hy) + 2 - o.y; struct Cell { float v, z; int m; }; std::vector<Cell> t(o.w * o.h, Cell{}); const int SS = 3;
    for (int y = 0; y < o.h; y++) for (int x = 0; x < o.w; x++) {
        float sum = 0, z = 0; int hit = 0, votes[SMS] = {}; for (int j = 0; j < SS * SS; j++) {
            float dx = o.x + x + (j % SS + .5f) / SS - .5f, dy = o.y + y + (j / SS + .5f) / SS - .5f; int gx = (int)floorf((dx * c + dy * s - g.x0) * R), gy = (int)floorf(((-dx * s + dy * c) * up - g.y0) * R); if ((unsigned)gx >= (unsigned)g.w || (unsigned)gy >= (unsigned)g.h) continue; const Mold::Pt& q = g.p[gy * g.w + gx]; if (!q.m) continue;
            V3 n = { q.nx / 127.f, q.ny / 127.f, q.nz / 127.f }; int m = q.m; float v = styleLight(m, { n.x * c - n.y * up * s, n.x * s + n.y * up * c, n.z }, q.ao / 255.f, q.a / 200.f, n.x * .62f - n.y * .1f + n.z * .45f - .25f); if (q.z < -12 && m < SM_LIFE) v *= .55f; sum += v; z += q.z; votes[m]++; hit++; }
        if (hit * 2 < SS * SS) continue; int best = 1; for (int q = 2; q < SMS; q++) if (votes[q] * (q >= SM_LIFE ? 1.6f : 1) > votes[best] * (best >= SM_LIFE ? 1.6f : 1)) best = q; t[y * o.w + x] = { sum / hit, z / hit, best };
    }
    // sharper, and no pixel whose material is nowhere around it
    o.p.assign(o.w * o.h, Sprite::Px{}); for (int y = 1; y < o.h - 1; y++) for (int x = 1; x < o.w - 1; x++) {
        const Cell& q = t[y * o.w + x]; if (!q.m) continue; float sum = 0; int n = 0, same = 0, votes[SMS] = {}; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { const Cell& e = t[(y + j) * o.w + x + i]; if (!e.m) continue; sum += e.v; n++; if (i || j) { same += e.m == q.m; votes[e.m]++; } }
        int m = q.m; if (!same && n > 1) for (int k = 1; k < SMS; k++) if (votes[k] > votes[m]) m = k; o.p[y * o.w + x] = { (u8)(sat(q.v + (q.v - sum / n) * .6f) * 255), (u8)m, (signed char)q.z }; }
    return o;
}

// ---- 3. put together. One small picture with depth, which is colored at the end ----
struct Table {
    static const int N = 380; struct Px { short z; u8 v, m; }; Px p[N][N]; int x0 = N, y0 = N, x1 = -1, y1 = -1, ox = 0, oy = 0;   // ox, oy: the screen position of its corner; the rest: what has been touched
    void begin(float x, float y) { ox = fl0(x) - N / 2; oy = fl0(y) - N / 2; }
    void put(int x, int y, float z, float v, int m) { if (x < 1 || y < 1 || x >= N - 1 || y >= N - 1) return; Px& q = p[y][x]; short k = (short)(z * 8); if (q.m && q.z >= k) return; q = { k, (u8)(sat(v) * 255), (u8)m }; if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
    void stamp(const Sprite& s, float X, float Y, float z, bool blink = false) { const int cx = fl0(X) - ox + s.x, cy = fl0(Y) - oy + s.y; for (int j = 0; j < s.h; j++) for (int i = 0; i < s.w; i++) { const Sprite::Px& q = s.p[j * s.w + i]; if (!q.m) continue; const bool shut = blink && (q.m == SM_LIFE || q.m == SM_HOT); put(cx + i, cy + j, q.z / 8.f + z, shut ? .1f : q.v / 255.f, shut ? SM_DARK : q.m); } }
    // A rod that gets thinner, a to b in the picture. edge: ground like a blade. hot: it glows from the tip on. u0, u1: which part of the whole limb this is.
    // It is never thinner than one pixel, and where it is thin it has one tone: so every tip ends in a single clean pixel
    void rod(V3 a, V3 b, float r0, float r1, int mat, bool edge, float hot, float u0, float u1) {
        a.x -= ox; b.x -= ox; a.y -= oy; b.y -= oy; const float ex = b.x - a.x, ey = b.y - a.y, l2 = tmax(ex * ex + ey * ey, 1e-4f), R = tmax(r0, r1) + 1;
        for (int y = fl0(tmin(a.y, b.y) - R); y <= fl0(tmax(a.y, b.y) + R); y++) for (int x = fl0(tmin(a.x, b.x) - R); x <= fl0(tmax(a.x, b.x) + R); x++) {
            float px = x + .5f - a.x, py = y + .5f - a.y, t = sat((px * ex + py * ey) / l2), r = lerpf(r0, r1, t), dx = px - ex * t, dy = py - ey * t, d = sqrtf(dx * dx + dy * dy); if (d > tmax(r, .58f)) continue;
            const float u = lerpf(u0, u1, t), full = sat((r - .9f) / .5f), q = edge ? .72f * full : tmin(1.f, d / tmax(r, .6f)) * full, k = d > .01f ? q / d : 0; V3 n = { dx * k, dy * k, sqrtf(tmax(0.f, 1 - (d > .01f ? q * q : 0))) }; const float z = lerpf(a.z, b.z, t); int m = mat;
            float v = tmin(edge ? .62f : .74f, styleLight(m, n, .7f + .3f * u, 0, 0)) + (edge ? .22f : .08f) * u; if (z < -1.5f) v *= .55f; const float h = hot * 1.6f - (1 - u) * .9f; if (hot > .05f && h > .12f) { m = h > 1 ? SM_HOT : SM_LIFE; v = h > 1 ? .30f + (h - 1) * .9f : .15f + h * .8f; } put(x, y, z + n.z * tmin(r, 2.f), v, m); } }
    void limb(V3 a, V3 b, V3 c, float r0, float r1, int mat, bool edge, float hot = 0, int n = 6) { V3 o = a; for (int i = 1; i <= n; i++) { float t = i / (float)n, u = 1 - t, w = (i - 1) / (float)n; V3 v = a * (u * u) + b * (2 * u * t) + c * (t * t); rod(o, v, lerpf(r0, r1, w), lerpf(r0, r1, t), mat, edge, hot, w, t); o = v; } }
    void finish(int slot, bool flash, float keep = 1, int wx = 0, int wy = 0, bool mono = false) {   // keep: below 1 it falls to dust. wx, wy: the corner of the picture in the world, so that the dither stays where it is. mono: in greys
        if (mono) { const int a0 = x0, b0 = y0, a1 = x1, b1 = y1, X0 = ox, Y0 = oy; static u32 was[(N + 2) * (N + 2)]; const int w = a1 - a0 + 3; if (a1 >= 0) for (int y = b0 - 1; y <= b1 + 1; y++) for (int x = a0 - 1; x <= a1 + 1; x++) { const int X = x + X0, Y = y + Y0; was[(y - b0 + 1) * w + x - a0 + 1] = (unsigned)X < (unsigned)W && (unsigned)Y < (unsigned)H ? FB[Y * W + X] : 0; }
            finish(slot, flash, keep, wx, wy, false); if (a1 >= 0) for (int y = b0 - 1; y <= b1 + 1; y++) for (int x = a0 - 1; x <= a1 + 1; x++) { const int X = x + X0, Y = y + Y0; if ((unsigned)X < (unsigned)W && (unsigned)Y < (unsigned)H && FB[Y * W + X] != was[(y - b0 + 1) * w + x - a0 + 1]) FB[Y * W + X] = monoOf(FB[Y * W + X]); } return; }
        const u32* S = HUE_PAL[slot]; if (x1 >= 0) for (int y = y0 - 1; y <= y1 + 1; y++) for (int x = x0 - 1; x <= x1 + 1; x++) {
            const Px& q = p[y][x]; const int X = x + ox, Y = y + oy; if ((unsigned)X >= (unsigned)W || (unsigned)Y >= (unsigned)H) continue; const int by = bayer8((X + wx) & 7, (Y + wy) & 7); if (keep < 1 && by >= keep * 64) continue;
            if (!q.m) { if (p[y][tmax(0, x - 1)].m || p[y][tmin(N - 1, x + 1)].m || p[tmax(0, y - 1)][x].m || p[tmin(N - 1, y + 1)][x].m) FB[Y * W + X] = S[3]; continue; } float v = q.v / 255.f;
            if (flash) { FB[Y * W + X] = v > .42f ? S[11] : S[9]; continue; }
            if (q.m < SM_LIFE) {   // in the shadow of something, or right next to something that is far in front of it
                static const int SX[4] = { -1, -2, -3, -4 }, SY[4] = { -1, -2, -4, -5 }; static const float SZ[4] = { 1.5f, 2.5f, 3.8f, 4.7f }; bool dark = false; for (int k = 0; k < 4 && !dark; k++) { int a = x + SX[k], b = y + SY[k]; if (a < 0 || b < 0) break; const Px& e = p[b][a]; dark = e.m && e.z > q.z + SZ[k] * 8; }
                if (!dark) for (int k = 0; k < 4 && !dark; k++) { const Px& e = p[y + (k == 2) - (k == 3)][x + (k == 0) - (k == 1)]; dark = e.m && e.z > q.z + 28; } if (dark) v *= .6f; v += (by / 64.f - .5f) * .09f; }
            FB[Y * W + X] = g_styleLut[slot][q.m][tclamp((int)(v * 64), 0, 63)]; }
        for (int y = tmax(0, y0); y <= y1; y++) memset(&p[y][x0], 0, sizeof(Px) * (x1 - x0 + 1)); x0 = y0 = N; x1 = y1 = -1; }
};
static Table& table() { static Table* t = new Table(); return *t; }   // not before it is needed: a server never does
static int turnOf(float a) { int t = (int)floorf(a / TAU * TURNS + .5f) % TURNS; return t < 0 ? t + TURNS : t; }
static int hueSlot() { int i = (int)((g_hue - HUE_PAL[0]) / 13); return g_hue >= HUE_PAL[0] && i < PLAYERS ? i : 0; }

static bool g_sawRun;   // whoever is drawn next is eating: the chain of the Saw runs
static void drawStyled(int style, const Crawler& b, float sx, float sy, bool ground, float aim, float open, float kick, int spit, float heat, bool blink, bool flash, float time) {
    Table& T = table(); const int n = STN[style], slot = hueSlot(); T.begin(b.s[0].x - sx, b.s[0].y - sy);
    // the chain of the body as a line that the segments are spread over
    V3 p[SEGS]; float at[SEGS] = {}; for (int i = 0; i < SEGS; i++) { p[i] = { b.s[i].x - sx, b.s[i].y - sy, 0 }; if (i) at[i] = at[i - 1] + len3(p[i] - p[i - 1]); } const float all = tmax(at[SEGS - 1], 1.f);
    auto on = [&](float d, int* who = 0) { if (d <= 0) { if (who) *who = 0; return p[0]; } for (int i = 1; i < SEGS; i++) if (d <= at[i] || i == SEGS - 1) { float l = at[i] - at[i - 1], t = l > 1e-3f ? tmin(1.f, (d - at[i - 1]) / l) : 1; if (who) *who = t > .5f ? i : i - 1; return p[i - 1] + (p[i] - p[i - 1]) * t; } return p[SEGS - 1]; };
    static const float LIFT[STYLES] = { 0, 2, 2, 3, 1 }, LONG[STYLES] = { 0, 15, 13.5f, 15, 0 }; static const int CORE[STYLES] = { 0, SM_RUST, SM_FLESH, SM_FLESH, SM_RUST }, TAIL[STYLES] = { 0, SM_IRON, SM_BONE, SM_BONE, SM_IRON }; V3 was = p[0]; float tx = 1, ty = 0;
    const float gap = tmax(all, .9f * SEG * (SEGS - 1)) / n;   // when the body is bunched up they aren't squeezed together: the first ones slide under the head
    for (int i = 0; i < n; i++) {
        const float d = all - (n - i - .35f) * gap; if (d < 0 && i < n - 2) continue; const float k = segSize(style, i), j = tmax(0.f, d / all) * (SEGS - 1); int who = 0; V3 c = on(d, &who), f = on(d - 3), e = on(d + 3); const int up = b.s[who].side < 0 ? -1 : 1; { float x = f.x - e.x, y = f.y - e.y, l = sqrtf(x * x + y * y); if (l > .5f) { tx = x / l; ty = y / l; } else if (!i) { tx = (float)up; ty = 0; } }
        const float nx = ty * up, ny = -tx * up, rise = LIFT[style] * sat(d / 14) + sinf(time * 2.6f - j * .75f) * .5f, hot = hotLeg((int)(j + .5f), heat, time); c.x += nx * rise; c.y += ny * rise; c.z = 0;
        auto P = [&](float u, float v, float z) { return V3{ c.x + tx * u - nx * v, c.y + ty * u - ny * v, z }; };
        if (i) T.rod({ was.x, was.y, -1 }, { c.x, c.y, -1 }, 2.3f * k, 2.3f * k, CORE[style], false, 0, 0, 0); was = c;
        T.stamp(sprite(style, i, turnOf(atan2f(ty, tx)), up), c.x, c.y, 0);
        auto reach = [&](float lean, float from, float most, float more) { if (!ground) return most; float dx = -nx + tx * lean, dy = -ny + ty * lean, l = sqrtf(dx * dx + dy * dy), t = rayGround(c.x + sx, c.y + sy, dx / l, dy / l, 15); return t < 0 ? most : tclamp(t + more, from, most); };   // how far down the ground is
        if (style == ST_SAW && g_sawRun) {   // eating: the chain runs. The teeth above race forward along the body, the ones below back, and they shake
            const float ph = time * 9 - floorf(time * 9), dd = d + (i & 1 ? -1 : 1) * ph * 2 * gap; if (dd < 2 || dd > all - 1) continue; const V3 c2 = on(dd), f2 = on(dd - 3), e2 = on(dd + 3); float ux = f2.x - e2.x, uy = f2.y - e2.y; const float ul = sqrtf(ux * ux + uy * uy); if (ul > .5f) { ux /= ul; uy /= ul; } else { ux = tx; uy = ty; }
            const float mx = uy * up, my = -ux * up, in = sat(tmin(dd, all - dd) / 7), jit = ((hash2(i * 31 + (int)(time * 60), 7) & 255) / 255.f - .5f) * 1.4f, top = (11.5f + sr(i, 8) * 2.5f) * k * in + jit, low = reach(0, 4 * k + 4, (11 + sr(i, 10) * 2.5f) * k, 3) * in + jit;
            auto Q = [&](float u, float v, float z) { return V3{ c2.x + mx * rise + ux * u - mx * v, c2.y + my * rise + uy * u - my * v, z }; }; const V3 o = i & 1 ? Q(-.6f, 2.5f * k, -.6f) : Q(.6f, -2.5f * k, -.6f), a = i & 1 ? Q(4.6f, low, -.6f) : Q(-4.6f, -top, -.6f); T.rod(o, a, 3.7f * k * (.5f + .5f * in), .3f, SM_IRON, true, tmax(hot, .55f), 0, 1); continue; }
        if (style == ST_SAW) {   // no legs: teeth, which rock while it runs
            const float q =sinf(b.walk * .40f - i * 1.05f) * (.3f + .9f * b.gait), top = (11.5f + sr(i, 8) * 2.5f) * k, low = reach(0, 4 * k + 4, (11 + sr(i, 10) * 2.5f) * k, 3); const V3 o = i & 1 ? P(-.6f, 2.5f * k, -.6f) : P(.6f, -2.5f * k, -.6f), a = i & 1 ? P(3.4f - q, low, -.6f) : P(-3.4f + q, -top, -.6f); T.rod(o, a, 3.7f * k, .3f, SM_IRON, true, hot, 0, 1); continue; }   // above and below in turn: any closer and they are a brush
        for (int s = -1; s <= 1; s += 2) for (int pair = 0; pair < (style == ST_CHOIR ? 2 : 1); pair++) {
            const float w = b.walk * .40f - j * 1.05f + (s < 0 ? 2.4f : 0) + pair * PI, q = sinf(w) * (.8f + 1.7f * b.gait), step = tmax(0.f, cosf(w)) * 2.2f * b.gait, x = style == ST_CHOIR ? pair * 5 - 2.5f : 0, F = reach(x * .1f + q * .1f - .1f, 8, LONG[style] * k, 1) - step, z = (float)s;
            if (style == ST_FORGED) { V3 kn = P(2.4f + q * .5f, F * .54f, z * 5); T.rod(P(0, 2.5f * k, z * 3.4f), kn, 1.6f, 1.2f, SM_IRON, false, hot * .6f, 0, .3f); T.rod(kn, kn, 1.7f, 1.7f, SM_IRON, false, hot * .7f, .3f, .3f); T.limb(kn, P(5 + q, F * .80f, z * 6), P(-2 + q * 1.5f, F, z * 4), 1.5f, .3f, SM_IRON, true, hot); }
            else if (style == ST_FLAYED) T.limb(P(1, -3.5f * k, z * 3.4f), P(4.5f + q * .6f, F * .25f, z * 9), P(-2 + q * 1.3f, F, z * 4), 1.25f, .3f, SM_BONE, false, hot, 8);
            else { V3 kn = P(x + 2.5f + q * .5f, F * .55f, z * 5); T.rod(P(x, 2.5f * k, z * 2.5f - 1), kn, 1.1f, .8f, SM_BONE, false, hot * .6f, 0, .4f); T.rod(kn, kn, 1.1f, 1.1f, SM_BONE, false, hot * .7f, .4f, .4f); T.rod(kn, P(x - .5f + q * 1.3f, F, z * 4), .8f, .3f, SM_BONE, false, hot, .4f, 1); }
        }
        if (style == ST_FORGED) T.limb(P(1, -4 * k, 0), P(0, -10 * k, 0), P(-6, -11.5f * k, 0), 1.9f, .3f, SM_IRON, true, hot * .8f); else if (style == ST_FLAYED) T.limb(P(0, -3.6f * k, 0), P(-1, -7 * k, 0), P(-3.4f, -8 * k, 0), 1.1f, .3f, SM_BONE, false, hot * .8f, 4);
        if (i == n - 1) break;
    }
    { const float nx = ty * (b.s[SEGS - 1].side < 0 ? -1 : 1), ny = -tx * (b.s[SEGS - 1].side < 0 ? -1 : 1), hot = hotLeg(SEGS - 1, heat, time); auto P = [&](float u, float v, float z) { return V3{ was.x + tx * u - nx * v, was.y + ty * u - ny * v, z }; }; for (int s = -1; s <= 1; s += 2) { float w = sinf(time * 2 + s) * .9f; T.limb(P(-2, 0, s * 1.5f), P(-10, -1.f + s * 3, s * 1.4f), P(-17, 3.f + s * 4.5f + w, s * 1.4f), 1.5f, .3f, TAIL[style], style != ST_CHOIR && style != ST_FLAYED, hot); } }
    // the head. Its depth is in front of everything that comes near it when it looks back
    const Spit q = spitOf(kick, spit); const float x = b.s[0].x - sx, y = b.s[0].y - sy; const HeadPose m = headPose(x, y, aim); HeadPose h = headPose(x - m.c * q.back, y - m.s * q.back, aim - m.up * (q.gape * .20f + q.toss)); h.up = m.up; const int mouth = tclamp((int)(tmax(open, q.gape) * (MOUTHS - 1) + .5f), 0, MOUTHS - 1); const float HZ = 7;
    T.stamp(sprite(style, n + mouth, turnOf(atan2f(h.s, h.c)), h.up), h.x, h.y, HZ, blink && style != ST_FLAYED); auto P = [&](float u, float v, float z) { V3 o; h.at(u - 2, v + 3.5f, o.x, o.y); o.z = z + HZ; return o; };
    if (style == ST_FORGED) { T.limb(P(3, -10, 1), P(2, -17, 1), P(-7, -17, 0), 2, .3f, SM_IRON, true); T.limb(P(7, -11, -1), P(8, -18, -1), P(0, -21, -1), 1.8f, .3f, SM_IRON, true); }
    else if (style == ST_SAW) { const float run = g_sawRun ? time * 9 - floorf(time * 9) : 0; for (int i = 0; i < 3; i++) { float u = fmodf(i * 4.8f + run * 4.8f, 14.4f) - 1, v = -10.5f - sinf(i * 1.2f + .3f) * 1.8f; T.rod(P(u, v + 2, 0), P(u - 3.5f, v - 6, 0), 2.6f, .3f, SM_IRON, true, 0, 0, 1); } const float a = sawJaw(mouth); for (int i = 0; i < 4; i++) { float u = 5.f + i * 3.5f, v = u * .41f; V3 o = spun({ u, v, 3.4f }, -a), t = spun({ u - .8f, v - 5.4f, 4.2f }, -a); V3 A = P(o.x + 1, o.y + 5, o.z), B = P(t.x + 1, t.y + 5, t.z); T.rod(A, B, 1.7f, .3f, SM_IRON, true, 0, 0, 1); } }
    else { const int k = style == ST_CHOIR ? SM_BONE : SM_FLESH; const float w = sinf(time * 2.3f) * 1.3f, v = sinf(time * 2.3f + 1.7f) * 1.3f; T.limb(P(7, -8, 2), P(8, -16, 3), P(19 + w * .4f, -18 + w, 4), .9f, .5f, k, false, 0, 8); T.limb(P(5, -8, -2), P(4, -15, -3), P(12 + v * .5f, -21 + v, -3), .9f, .5f, k, false, 0, 8); }
    for (int i = SEGS - 1; i > 0; i -= 3) { float e = hotLeg(i, heat, time); if (e > .3f) glow(p[i].x, p[i].y, 15, HUE_PAL[slot][10], e * .42f); }
    T.finish(slot, flash, 1, (int)sx, (int)sy); spitFx(m, h, kick, spit, q, time);
}
// Somebody in the style they have picked. g_hue is their color
static void drawBody(int style, const Crawler& b, float sx, float sy, bool ground, float aim, float open, float kick, int spit, float heat, bool blink, bool flash, float time) {
    if (styleReady(style)) drawStyled(style, b, sx, sy, ground, aim, open, kick, spit, heat, blink, flash, time); else drawCentipede(b, sx, sy, ground, aim, open, kick, spit, heat, blink, flash, time);
}
// A piece of somebody: a segment, a head (part -1) or a leg (-2)
static void drawPiece(int style, int part, int slot, float x, float y, float a, float size, float keep, bool mono = false) {
    Table& T = table(); T.begin(x, y); if (part == -2) { float c = cosf(a), s = sinf(a); const bool iron = style == ST_FORGED || style == ST_SAW; T.limb({ x - c * size, y - s * size, 0 }, { x - s * size, y + c * size, 0 }, { x + c * size, y + s * size, 0 }, 1.3f, .3f, iron ? SM_IRON : SM_BONE, iron); } else T.stamp(sprite(style, part < 0 ? STN[style] + 2 : part, turnOf(a), 1), x, y, 0); T.finish(slot, false, keep, 0, 0, mono);
}
