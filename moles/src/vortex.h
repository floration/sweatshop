#pragma once
// The second sky of the archipelago: everything of the red one that fits (streaks, clouds, bats, embers), in ten greens, but
// with a turning vortex in place of the moon, and bare rock with leaning monoliths on it instead of churches, graves and trees. Part of sky.h.
static const uint32_t VORTEX_PAL[10] = { RAW(0x020d0c), RAW(0x041512), RAW(0x061f1a), RAW(0x083020), RAW(0x0b4426), RAW(0x126a2c), RAW(0x1e9434), RAW(0x35c23c), RAW(0x62f04a), RAW(0xe8ffd8) };
static const int VX = 404, VY = 104, VRX = 262, VRY = 158;
// Every sky can be had in every one of these. The first three are the ones the skies were painted in
static const uint32_t ICE_PAL[10] = { RAW(0x03050f), RAW(0x070e20), RAW(0x0b1936), RAW(0x102c54), RAW(0x164a7c), RAW(0x2072a8), RAW(0x38a2cc), RAW(0x70d0e6), RAW(0xb4f2f6), PURE };
static const uint32_t VIOLET_PAL[10] = { RAW(0x0b0414), RAW(0x130722), RAW(0x1e0b36), RAW(0x2e1050), RAW(0x43176e), RAW(0x612494), RAW(0x8538bc), RAW(0xae58e0), RAW(0xd88cff), RAW(0xf8ecff) };
static const uint32_t AMBER_PAL[10] = { RAW(0x120804), RAW(0x1e0d05), RAW(0x301506), RAW(0x4a2107), RAW(0x6a320a), RAW(0x93500f), RAW(0xc07814), RAW(0xe4a424), RAW(0xffd650), RAW(0xfff8dc) };
static const uint32_t ASH_PAL[10] = { RAW(0x07080a), RAW(0x0d0f13), RAW(0x16191f), RAW(0x23272f), RAW(0x343a44), RAW(0x4c5460), RAW(0x6c7682), RAW(0x929ca6), RAW(0xc2cad0), PURE };
static const uint32_t EMBER_PAL[10] = { RAW(0x140603), RAW(0x210a05), RAW(0x351006), RAW(0x501a07), RAW(0x74280a), RAW(0xa33c0e), RAW(0xd45a14), RAW(0xf58426), RAW(0xffb85c), RAW(0xfff2dc) };
static const uint32_t TRENCH_PAL[10] = { RAW(0x020a0e), RAW(0x041318), RAW(0x072027), RAW(0x0a323a), RAW(0x0e4a52), RAW(0x146a70), RAW(0x1f9494), RAW(0x3cc2b8), RAW(0x7cecd8), RAW(0xeafff8) };
static const uint32_t MIDNIGHT_PAL[10] = { RAW(0x050614), RAW(0x0a0b24), RAW(0x11133a), RAW(0x1a1e58), RAW(0x262e7e), RAW(0x3646a8), RAW(0x4e68d0), RAW(0x7494ec), RAW(0xaac4fc), RAW(0xf4f8ff) };
static const uint32_t PLAGUE_PAL[10] = { RAW(0x090a03), RAW(0x121405), RAW(0x1e2208), RAW(0x2e340b), RAW(0x444c10), RAW(0x626c16), RAW(0x889220), RAW(0xb2ba34), RAW(0xdce45c), RAW(0xfcffe0) };
static const uint32_t NERVE_PAL[10] = { RAW(0x12030e), RAW(0x1e0518), RAW(0x300824), RAW(0x4a0c36), RAW(0x6c104a), RAW(0x981662), RAW(0xc4227e), RAW(0xea3e9c), RAW(0xff7cc0), RAW(0xffeef8) };
static const uint32_t BONE_PAL[10] = { RAW(0x0d0908), RAW(0x17100d), RAW(0x261a14), RAW(0x3a2a20), RAW(0x554032), RAW(0x785c48), RAW(0xa08064), RAW(0xc4a686), RAW(0xe6d0ae), RAW(0xfffaf0) };
// and four that go from one hue in the dark to another in the light
static const uint32_t ECLIPSE_PAL[10] = { RAW(0x0a0518), RAW(0x140828), RAW(0x240c3a), RAW(0x3c104a), RAW(0x641a4c), RAW(0x922a42), RAW(0xc44834), RAW(0xec7428), RAW(0xffae44), RAW(0xfff0cc) };
static const uint32_t GANGRENE_PAL[10] = { RAW(0x0a0612), RAW(0x140b20), RAW(0x1e1430), RAW(0x242440), RAW(0x2c3e48), RAW(0x3a6248), RAW(0x568c42), RAW(0x86b83e), RAW(0xc0e650), RAW(0xf8ffdc) };
static const uint32_t HELL_PAL[10] = { RAW(0x030d10), RAW(0x06181c), RAW(0x0a2428), RAW(0x1e2c2e), RAW(0x4a2a28), RAW(0x862a22), RAW(0xc0321c), RAW(0xec4e1e), RAW(0xff8a3a), RAW(0xfff0d8) };
static const uint32_t LAST_PAL[10] = { RAW(0x060a1c), RAW(0x0c1230), RAW(0x161c48), RAW(0x2a2860), RAW(0x4a3470), RAW(0x76447a), RAW(0xa85c7c), RAW(0xd88278), RAW(0xfcb884), RAW(0xfff6e0) };
static const uint32_t* const SKYCOL[TINTS] = { SKY_PAL, VORTEX_PAL, ICE_PAL, VIOLET_PAL, AMBER_PAL, ASH_PAL, EMBER_PAL, TRENCH_PAL, MIDNIGHT_PAL, PLAGUE_PAL, NERVE_PAL, BONE_PAL, ECLIPSE_PAL, GANGRENE_PAL, HELL_PAL, LAST_PAL };
static const uint32_t* g_sky = SKY_PAL;   // the colors of the sky that was drawn last

static u8 g_vortBack[SBH][SBW]; static short g_vortA[2 * VRY][2 * VRX], g_vortL[2 * VRY][2 * VRX]; static float g_vortR[2 * VRY][2 * VRX], g_sine[1024];
static void makeVortex() {
    for (int i = 0; i < 1024; i++) g_sine[i] = sinf(i * TAU / 1024);
    for (int y = 0; y < SBH; y++) for (int x = 0; x < SBW; x++) {   // dark overhead, a sick glow low down and around the vortex, and bent rays
        float yy = y - 30.f, dx = x - (float)VX, dy = (yy - VY) * 1.35f, d = sqrtf(dx * dx + dy * dy) + 1, a = atan2f(dy, dx) + logf(d) * 1.15f, v = .2f + 4.3f * powf(tclamp(yy / 260, 0.f, 1.f), 1.4f);
        float ray = vnoise(cosf(a) * 3 + 20, sinf(a) * 3 + 20, 93) * .6f + vnoise(cosf(a) * 8 + 40, sinf(a) * 8 + 40, 94) * .4f; v += 3.0f * expf(-d / 120) + smooth01(.50f, .57f, ray) * 1.05f * tclamp(1 - d / 520, 0.f, 1.f) * smooth01(60, 150, d) + (fbm(x / 120.f, y / 40.f, 19) - .5f) * 1.3f;
        g_vortBack[y][x] = (u8)tclamp(skyDither(tmin(v, 5.6f), x, y, 1.0f), 0, 7);
    }
    for (int j = 0; j < 2 * VRY; j++) for (int i = 0; i < 2 * VRX; i++) {   // seen at an angle: squashed and tilted
        float p = i - VRX + .5f, q = j - VRY + .5f, u = p * cosf(.16f) - q * sinf(.16f), v = (p * sinf(.16f) + q * cosf(.16f)) * 1.72f, r = sqrtf(u * u + v * v);
        g_vortA[j][i] = (short)((int)(atan2f(v, u) / TAU * 1024 + 2048) & 1023); g_vortL[j][i] = (short)(logf(r + 6) * 256); g_vortR[j][i] = r;
    }
}
static int drawVortex(int cx, int cy, float time) {   // returns how many of its brightest pixels there are
    std::atomic<int> whites{ 0 }; const int t1 = (int)(time * 74), t2 = (int)(time * 190), in = (int)(time * 26); static float glow[300], fade[300]; if (!glow[0]) for (int i = 0; i < 300; i++) { glow[i] = 1.3f + 6.4f * expf(-i / 62.f); fade[i] = 1 - smooth01(95, 250, (float)i); }
    par(12, [&](int part) { int white = 0; for (int y = tmax(part * 30, cy - VRY); y < tmin(part * 30 + 30, cy + VRY); y++) { const int j = y - cy + VRY; u32* o = &FB[y * W]; for (int i = tmax(0, VRX - cx); i < 2 * VRX && i + cx - VRX < W; i++) {
        float r = g_vortR[j][i]; if (r >= 250) continue; int a = g_vortA[j][i], l = g_vortL[j][i], s = a + l * 5 / 2;   // s is constant along an arm
        int n0 = g_cloud[(l + in) & DM][(s - t1) & DM]; float n = (n0 - 128) / 255.f, lit = (n0 - g_cloud[(l + in) & DM][(s - t1 + 14) & DM]) / 255.f, f = (g_cloud[(l * 2 + in * 3) & DM][(s * 3 - t2) & DM] - 128) / 255.f, b = bayer8(i, j) / 64.f;
        if (fade[(int)r] + n * .9f * (r > 60) < .06f + b * .8f) continue;
        float v = glow[(int)r] + g_sine[(s * 3 - t1 * 3) & 1023] * 1.25f + n * 4.2f + lit * 5 + f * 1.6f; int k = tclamp((int)floorf(v + b), 0, 8);
        float e = r + n * 7; if (e < 13) k = 0; else if (e < 18) { k = 9; white++; } else if (e < 21) k = 8;   // the eye of it
        o[i + cx - VRX] = g_sky[k];
    } } whites += white; });
    return whites;
}
static double posMod(double v, double m) { v = fmod(v, m); return v < 0 ? v + m : v; }

// The monoliths: bare slabs, each leaning its own way, as flat and dark as the church under the blood moon. They stand in two strips of
// rock: cliffs, and a dark ridge in front of them. A cross runs over each of the bigger ones from edge to edge, but it can only
// be seen while the slab passes one spot on the screen
struct Slab { int x, w, h; float lean, cut, spot; float y, c, s; };   // where its foot is in the strip, width, height above the rock, degrees to the right, how slanted its top is, the x on the screen (0: no cross)
static std::vector<Slab> g_slab2[2] = { {
        { 40, 14, 54, -7, .2f, 180 }, { 128, 34, 120, 5, 0, 300 }, { 214, 9, 32, 15, .3f, 0 }, { 300, 20, 76, -11, -.2f, 470 }, { 380, 12, 42, 3, 0, 120 }, { 468, 26, 98, 9, .15f, 240 }, { 562, 8, 27, -17, 0, 0 },
        { 640, 16, 62, -4, -.3f, 520 }, { 742, 38, 128, -8, 0, 340 }, { 838, 11, 37, 12, .2f, 0 }, { 908, 22, 84, 2, -.15f, 150 }, { 1000, 10, 33, -10, 0, 0 }, { 1080, 28, 104, 12, 0, 410 }, { 1196, 18, 57, -13, .25f, 230 } }, {
        { 90, 12, 42, -6, 0, 0 }, { 205, 24, 86, 8, .1f, 430 }, { 290, 7, 22, -15, 0, 0 }, { 400, 16, 58, 11, -.2f, 200 }, { 540, 10, 30, -3, .3f, 0 }, { 655, 30, 102, -10, 0, 360 }, { 770, 9, 27, 14, 0, 0 },
        { 860, 18, 66, 4, .2f, 110 }, { 985, 13, 40, -12, 0, 0 }, { 1110, 26, 90, 7, -.1f, 500 }, { 1215, 8, 24, -8, 0, 0 } } };
static Strip g_stones[2]; static std::vector<u8> g_stoneOf[2];   // which slab a pixel of the strip shows, counted from 1
static const float STONE_V[2] = { .24f, .42f }, STONE_WIN[2] = { 14, 18 };   // how fast the strips go past; how many pixels to either side of its spot a cross shows
static float stoneLine(int l, float x) {
    if (l) return ridgeLine(2, x); float k = x * TAU / SKP;
    return RTOP[1] + 8 + sinf(k * 2 + 3) * 8 + crag(x, 64, 121) * 15 + crag(x, 20, 122) * 9 + crag(x, 8, 123) * 4 + crag(x, 4, 124) * 1.5f - fang(x, 40, 15, 125);
}
// where a pixel is on a slab: across from its middle, and up from its foot
static inline void onSlab(const Slab& b, float dx, float y, float& u, float& t) { float dy = y - b.y; u = dx * b.c + dy * b.s; t = dx * b.s - dy * b.c; }
static inline int shortX(int d) { d = ((d % SKP) + SKP) % SKP; return d > SKP / 2 ? d - SKP : d; }
static void makeStones() {
    for (int l = 0; l < 2; l++) {
        Strip& m = g_stones[l]; m.init(RH); g_stoneOf[l].assign(SKP * RH, 0); int id = 0;
        for (auto& b : g_slab2[l]) { b.y = stoneLine(l, (float)b.x); b.h = tmin(b.h, (int)b.y - 12); b.c = cosf(b.lean * PI / 180); b.s = sinf(b.lean * PI / 180); id++;
            for (int y = 0; y < RH; y++) for (int i = -90; i <= 90; i++) { float u, t; onSlab(b, (float)i, (float)y, u, t); if (fabsf(u) > b.w * .5f || t < -60 || t > b.h + u * b.cut) continue; m.set(b.x + i, y, 1 - l); g_stoneOf[l][y * SKP + (b.x + i + SKP) % SKP] = (u8)id; } }
        for (int x = 0; x < SKP; x++) {   // the rock covers their feet
            int t = (int)stoneLine(l, (float)x), next = (int)stoneLine(l, (float)((x + 1) % SKP));
            for (int y = tmax(0, t); y < RH; y++) {
                int d = y - t; bool lit = next > t && y < next && (hash2(x, y / 3 + l * 40 + 90) & 3) && !g_stoneOf[l][y * SKP + (x + 1) % SKP]; float v = 0;
                if (!l) { float split = skyNoise(x + d * .35f, (float)y, 5, 30, 166), face = skyNoise(x + d * .5f, (float)y, 17, 24, 167); v = 1 + (face > .54f ? 1.3f : 0) + (split > .66f ? .9f : 0) - (split < .34f ? 1 : 0); v = lerpf(1, lerpf(v, 1, sat(d / 90.f)), sat(d / 10.f)); }
                if (lit) v = l ? 4.f : 5.f; m.set(x, y, skyDither(v, x, y, l || lit ? 0.f : .5f)); g_stoneOf[l][y * SKP + x] = 0;
            }
        }
    }
}
// The cross comes up as the slab gets near its spot and is gone again behind it. A glint runs along all four arms on the way, and
// right on the spot a star flares where they meet
static int g_crosses;   // drawn so far, for the self-test
static void stoneCrosses(int l, double camx, float y0, float time) {   // right after its strip was drawn, in the same place
    const int off = (int)floor(posMod(camx * STONE_V[l], SKP + 0.)) % SKP, oy = (int)floorf(y0); int id = 0;
    for (auto& b : g_slab2[l]) {
        id++; if (!b.spot) continue; const float at = b.h * .7f; const int mx = b.x + (int)floorf(b.s * at + .5f), my = (int)floorf(b.y - b.c * at + .5f), cx = shortX(mx - off - W / 2) + W / 2, cy = my + oy;
        float d = (cx - b.spot) / STONE_WIN[l]; if (d <= -1 || d >= 1) continue; g_crosses++; const float th = b.w > 24 ? 1.5f : .5f, up = smooth01(1, .45f, fabsf(d)), run = d * .5f + .5f;
        auto dot = [&](int x, int y, float v) { if (v >= 1 && (unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) { int k = tclamp((int)floorf(v + bayer8(x, y) / 64.f), 0, 9); if (k > 2) FB[y * W + x] = g_sky[k]; } };
        auto lit = [&](float a) { float e = (a - run) * 5; return up * (4.2f + 5.5f * expf(-e * e)); };   // a: 0 to 1 along an arm
        for (int y = 0; y < RH; y++) for (int i = -90; i <= 90; i++) {
            if (g_stoneOf[l][y * SKP + (b.x + i + SKP) % SKP] != id) continue; float u, t; onSlab(b, (float)i, (float)y, u, t); const float a = fabsf(u), c = fabsf(t - at);
            if (a <= th) dot(cx + b.x + i - mx, y + oy, lit(1 - t / b.h) - (a > .5f ? 1.6f : 0)); if (c <= th) dot(cx + b.x + i - mx, y + oy, lit(u / b.w + .5f) - (c > .5f ? 1.6f : 0));
        }
        float star = smooth01(.34f, .05f, fabsf(d)) * (.85f + .15f * sinf(time * 23)); if (star <= 0) continue; int L = (int)((b.w > 24 ? 34 : b.w > 15 ? 22 : 15) * star);
        for (int k = -L; k <= L; k++) { float f = 1 - fabsf((float)k) / (L + 1); dot(cx + k, cy, 4 + 7 * f); dot(cx, cy + k, 4 + 7 * f); if (abs(k) < L / 3) { dot(cx + k, cy + k, 3 + 6 * f); dot(cx + k, cy - k, 3 + 6 * f); } } for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) if (i * i + j * j < 6) dot(cx + i, cy + j, 9);
    }
}
