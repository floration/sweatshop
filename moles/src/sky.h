#pragma once
// The sky of theme 1: a blood red night. It has a palette of its own, SKY_PAL (goochie's nine reds and the white of the moon),
// and like the spider it is written as finished pixels. Everything big is drawn once into strips that repeat every SKP pixels;
// a frame only slides them past each other, back to front:
//   glow and rays, stars, moon, high streaks, far bank, mountains, near bank, cliffs with two ruined churches, dark shelf, rocks with trees
static const uint32_t SKY_PAL[10] = { RAW(0x130310), RAW(0x1d0518), RAW(0x270721), RAW(0x3c0921), RAW(0x520b20), RAW(0x7d0f1f), RAW(0xa8141d), RAW(0xd3181c), RAW(0xff252b), PURE };
static const int SKP = 1280, SBW = W + 64, SBH = H + 112, MOONX = 452, MOONY = 102, MOONR = 92, LIT = 200;
struct Strip { int h; std::vector<u8> p; void init(int hh) { h = hh; p.assign(SKP * hh, 255); } void set(int x, int y, int v) { if (y >= 0 && y < h) p[y * SKP + ((x % SKP) + SKP) % SKP] = (u8)tclamp(v, 0, 9); } int get(int x, int y) const { return y < 0 || y >= h ? 255 : p[y * SKP + ((x % SKP) + SKP) % SKP]; } };
static Strip g_streaks, g_bankA, g_bankB, g_shelf, g_ridge[3];
static u8 g_skyBack[SBH][SBW], g_moonPx[2 * MOONR][2 * MOONR], g_moonlight[LIT][LIT];

static inline float smooth01(float a, float b, float v) { v = tclamp((v - a) / (b - a), 0.f, 1.f); return v * v * (3 - 2 * v); }
static inline int skyDither(float v, int x, int y, float soft) { return (int)floorf(v + (bayer8(x, y) / 64.f - 0.5f) * soft + 0.5f); }
// noise that repeats every SKP pixels
static float skyNoise(float x, float y, float sx, float sy, uint32_t seed) { float t = smooth01(SKP - 260.f, (float)SKP, x); float a = fbm(x / sx, y / sy, seed); return t > 0 ? a * (1 - t) + fbm((x - SKP) / sx, y / sy, seed) * t : a; }

// One puff: a round ball with a clean edge, lit from where the light is, in flat steps, and darkest along the edge turned away
// from it, which is what sets it off from the puffs around it. Many of them, back to front, make a towering cloud.
static void puff(Strip& s, float cx, float cy, float r, float lx, float ly, float base, float rim) {
    int R = (int)r + 1;
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
        float d2 = (float)(i * i + j * j) / (r * r); if (d2 > 1) continue; float lit = (i * lx + j * ly) / r, nz = sqrtf(1 - d2), l = lit * .85f + nz * .30f;
        float v = base - .5f + (rim - base + .5f) * smooth01(.20f, 1.0f, l) - 1.3f * smooth01(.72f, 1.f, d2) * smooth01(.15f, -.55f, lit);
        int x = (int)floorf(cx) + i, y = (int)floorf(cy) + j; s.set(x, y, tmin(8, skyDither(v, x, y, 0.22f)));
    }
}
struct Puffy { float x, y, r, u; };
// A bank of cumulus. top: how high the towers reach; the lower a puff sits, the bigger, darker and closer it is
static void makeBank(Strip& s, int h, int n, float r0, float r1, float base, float rim, float haze, uint32_t seed) {
    s.init(h); uint32_t q = seed; for (int i = 0; i < 6; i++) xrand(q); std::vector<Puffy> p; float a = frand(q) * TAU, b = frand(q) * TAU;
    auto top = [&](float x) { float k = x * TAU / SKP; float t = 0.5f + 0.30f * sinf(k * 3 + a) + 0.22f * sinf(k * 5 + b) + 0.12f * sinf(k * 11 + a * 2); return r1 * 0.7f + (1 - tclamp(t, 0.f, 1.f)) * h * 0.62f; };
    for (int i = 0; i < n; i++) { float x = frand(q) * SKP, u = powf(frand(q), 0.8f), t = top(x); p.push_back({ x, t + u * (h - t), (r0 + (r1 - r0) * u) * frange(q, 0.7f, 1.25f), u }); }
    for (float x = 0; x < SKP; x += r1 * 0.5f) for (int k = 0; k < 2; k++) p.push_back({ x + frange(q, 0, r1 * 0.4f), h * (0.76f + 0.17f * k), r1 * frange(q, 0.5f, 0.85f), 0.55f + 0.3f * k });   // no gaps along the foot
    std::sort(p.begin(), p.end(), [](const Puffy& c, const Puffy& d) { return c.y + c.r * 0.4f < d.y + d.r * 0.4f; });
    for (size_t i = p.size(); i-- > 0;) {   // from the foot up: a puff stays only if two others carry it
        int hold = 0; for (size_t j = i + 1; j < p.size() && hold < 2; j++) { float dx = fabsf(p[i].x - p[j].x), sum = p[i].r + p[j].r; dx = tmin(dx, SKP - dx); if (dx < sum * 0.5f && p[j].y - p[i].y < sum * 0.62f) hold++; }
        if (hold < 2 && p[i].y < h * 0.7f) p.erase(p.begin() + i);
    }
    for (auto& c : p) puff(s, c.x, c.y, c.r, 0.30f, -0.95f, base + haze * c.u * c.u, rim - 2.6f * c.u);
}

static void skyBranch(Strip& s, float x, float y, float an, float len, float r, int depth, int col, uint32_t& q) {
    for (float t = 0; t < len; t += 0.6f) { x += cosf(an) * 0.6f; y += sinf(an) * 0.6f; an += frange(q, -0.16f, 0.16f); float w = r * (1 - t / len * 0.5f); int k = (int)w; for (int j = -k; j <= k; j++) for (int i = -k; i <= k; i++) if (i * i + j * j <= w * w + 0.3f) s.set((int)floorf(x) + i, (int)floorf(y) + j, col); }
    if (depth) for (int k = 0; k < 3; k++) skyBranch(s, x, y, an + frange(q, 0.25f, 0.95f) * (k & 1 ? 1 : -1), len * frange(q, 0.55f, 0.85f), r * 0.6f, depth - 1, col, q);
}
static void skyBox(Strip& s, int x, int y, int w, int h, int col, int rim) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) s.set(x + i, y + j, i == w - 1 ? rim : col); }
static void skySpire(Strip& s, int cx, int y, int half, int h, int col, int rim) {   // y: its foot. A cross on top
    for (int j = 0; j < h; j++) { int w = (int)(half * powf(1 - (float)j / h, 1.25f) + 0.5f); for (int i = -w; i <= w; i++) s.set(cx + i, y - j, i == w ? rim : col); }
    for (int j = 0; j < 7; j++) s.set(cx, y - h - j, col); for (int i = -2; i <= 2; i++) s.set(cx + i, y - h - 4, col);
}
static void cathedral(Strip& s, int x, int y) {   // y: ground
    // one flat dark shape: all there is to it is its outline, and the sky seen through the two bell towers
    const int C = 1, FOOT = 22; auto post = [&](int px, int w, int h) { skyBox(s, x + px, y - h, w, h + FOOT, C, C); };
    // the nave under a steep roof that has fallen in near its end, then the lower choir
    post(-34, 56, 24); for (int j = 0; j < 17; j++) for (int i = -30 + j / 2; i < 22 - j / 2; i++) if (i < 9 - (int)(hash2(j, 5) & 1) || i > 16 + (int)(hash2(j, 6) & 1) || j < 4 + abs(i - 12)) s.set(x + i, y - 24 - j, C);
    post(22, 12, 15); for (int j = 0; j < 9; j++) for (int i = 22; i < 34 - j; i++) s.set(x + i, y - 15 - j, C);
    post(-5, 7, 47); skySpire(s, x - 2, y - 47, 4, 27, C, C);
    // buttresses that stand free, with the sky under their arches
    for (int k = 0; k < 2; k++) { int px = 40 + k * 9, h = 21 - k * 8; post(px, 3, h); skySpire(s, x + px + 1, y - h, 1, 5, C, C); int x0 = k ? 42 : 30, y0 = k ? 15 : 19; for (int i = x0; i <= px; i++) for (int j = 0; j < 2; j++) s.set(x + i, y - y0 + (i - x0) * (i - x0) / (k ? 14 : 20) + j, C); }
    for (int t = 0; t < 2; t++) {
        int tx = x - 48 + t * 21, h = 60 - t * 5; skyBox(s, tx, y - h, 14, h + FOOT, C, C); skyBox(s, tx - 1, y - h - 2, 16, 3, C, C); skyBox(s, tx - 1, y - 30, 16, 30 + FOOT, C, C); skySpire(s, tx + 7, y - h - 3, 7, 38 - t * 9, C, C); skySpire(s, tx, y - h - 3, 1, 8, C, C); skySpire(s, tx + 13, y - h - 3, 1, 8, C, C);
        for (int j = 0; j < 13; j++) for (int k = 0; k < 4; k++) if (j > 1 || k == 1 || k == 2) s.p[(y - h + 5 + j) * SKP + (tx + 5 + k + SKP) % SKP] = 255;
    }
}
// A huge dead tree, one flat dark shape like the churches: a trunk that leans and twists, roots, and bare limbs that reach out and sag
static void hugeTree(Strip& s, int x, int y, float z) {   // y: ground; z: size, 1 is about 110 pixels high
    uint32_t q = 90210; for (int i = 0; i < 6; i++) xrand(q); const int C = 1; auto dot = [&](float cx, float cy, float r) { int R = (int)ceilf(r); for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) if (i * i + j * j <= r * r + .3f) s.set((int)floorf(cx) + i, (int)floorf(cy) + j, C); };
    struct Limb { float x, y, a, len, r; int depth; }; std::vector<Limb> todo; float px = (float)x, py = y + 18 * z;
    for (float t = 0; t < 1; t += .008f) { float h = t * 68 * z, w = (7.6f - 3.4f * t + 9 * powf(1 - t, 7)) * z; px = x + (sinf(t * 4.2f + .4f) * 5 - t * 6) * z; py = y + 14 * z - h; dot(px, py, w); if (((int)(t * 125)) % 9 == 0) dot(px + (xrand(q) & 1 ? w : -w), py, 1.6f * z); }
    for (int k = -3; k <= 3; k++) if (k) { float a = k < 0 ? PI - .30f - (k + 3) * .25f : .30f + (3 - k) * .25f, rx = (float)x, ry = y - 1.f; for (float t = 0; t < 26 * z; t += .6f) { rx += cosf(a) * .6f; ry += sinf(a) * .35f; dot(rx, ry, (3.4f - t / (26 * z) * 2.6f) * z); } }
    static const float A[6][4] = { { -2.30f, 36, 3.6f, 0 }, { -.78f, 38, 3.9f, .08f }, { -1.90f, 27, 3.2f, .0f }, { -1.25f, 29, 3.4f, .0f }, { -2.75f, 27, 2.5f, .36f }, { -.32f, 25, 2.4f, .28f } };   // direction, length, thickness, how far below the crown
    for (auto& k : A) todo.push_back({ px + k[3] * 8 * z, py + k[3] * 62 * z, k[0], k[1] * z, k[2] * z, 4 });
    for (size_t i = 0; i < todo.size(); i++) {
        Limb b = todo[i]; float turn = 0, r1 = b.r * .58f; int kinks = 0; for (float t = 0; t < b.len; t += .5f) {
            if (((int)(t * 2)) % 11 == 0) turn = frange(q, -.075f, .075f); b.a += turn + (sinf(b.a) < -.1f ? 0 : -.02f) * (cosf(b.a) > 0 ? 1 : -1); if (b.y < y - 94 * z && sinf(b.a) < 0) b.a += cosf(b.a) > 0 ? .06f : -.06f; b.x += cosf(b.a) * .5f; b.y += sinf(b.a) * .5f; if (b.y < y - 116 * z) break; dot(b.x, b.y, lerpf(b.r, r1, t / b.len));
            if (b.depth > 1 && t > b.len * (.35f + .3f * kinks) && kinks < 2) { kinks++; todo.push_back({ b.x, b.y, b.a + frange(q, .55f, 1.15f) * (xrand(q) & 1 ? 1 : -1), b.len * frange(q, .35f, .55f), tmax(.3f, b.r * .42f), b.depth - 2 }); }   // twigs along the way
        }
        if (b.depth > 0) { float e = frange(q, .28f, .60f); todo.push_back({ b.x, b.y, b.a + e, b.len * frange(q, .55f, .78f), r1, b.depth - 1 }); todo.push_back({ b.x, b.y, b.a - frange(q, .25f, .65f), b.len * frange(q, .50f, .75f), r1 * .85f, b.depth - 1 }); }
    }
}
static const int RH = 260, RTOP[3] = { 130, 150, 150 };   // the strips of the ridges, and the row their middle line is on
static const int CHURCH[2] = { 760, 170 };   // the church, and where the second one was: the huge dead tree
// Broken rock, repeating every SKP pixels: from corner to corner in straight lines, some of them so steep that they are cliffs. -1..1
static float crag(float x, int step, int seed) {
    int n = SKP / step; x = fmodf(x + SKP * 2, (float)SKP) / step; int i = (int)x; float t = x - i; u32 h = hash2(i % n + 300, seed); auto at = [&](int c) { return (hash2(c % n, seed + 50) & 1023) / 511.5f - 1; };
    float w = h & 1 ? .16f : .75f, a = (1 - w) * ((h >> 4 & 255) / 255.f); return lerpf(at(i), at(i + 1), sat((t - a) / w));
}
// teeth of rock: some cells of the ridge have one, crooked, up to this high
static float fang(float x, int step, float high, int seed) {
    int i = (int)(fmodf(x + SKP, (float)SKP) / step); u32 h = hash2(i + 700, seed); if (h % 5 > 2) return 0;
    float t = fmodf(x + SKP, (float)SKP) - i * step, l = step * (.16f + (h >> 4 & 15) / 80.f), r = step * (.12f + (h >> 8 & 15) / 110.f), at = l + (step - l - r) * ((h >> 12 & 255) / 255.f), d = t - at; return high * (.45f + (h >> 20 & 255) / 460.f) * sat(d < 0 ? 1 + d / l : 1 - d / r);
}
static const int CLIFF = 30;   // how far the rocks with the churches stand out
static float ridgeLine(int l, float x) {
    float k = x * TAU / SKP; if (l == 2) return RTOP[2] + 10 + sinf(k * 3 + 2) * 9 + crag(x, 80, 11) * 17 + crag(x, 32, 12) * 11 + crag(x, 10, 13) * 5 + crag(x, 4, 14) * 1.5f - fang(x, 40, 24, 15);
    float y = RTOP[1] + 8 + sinf(k * 2 + 1) * 8 + crag(x, 64, 21) * 22 + crag(x, 20, 22) * 11 + crag(x, 8, 23) * 5 + crag(x, 4, 24) * 1.5f - fang(x, 40, 40, 25) - fang(x + 13, 20, 16, 26);
    for (int c : CHURCH) { float d = fabsf(x - (c + 1)) - 54, top = RTOP[1] - CLIFF + crag(x, 8, 23) * 1.5f; if (d <= 0) y = top; else if (d < 30) y = tmin(y, top + d * 1.5f + (d > 5) * 7 + (d > 14) * 9 + crag(x, 8, 27) * 5); }   // each church has a rock of its own, falling off in steps
    return y;
}
static float ridgeFoot(int l, int x, int w) { float y = 0; for (int i = -w; i <= w; i++) y = tmax(y, ridgeLine(l, (float)((x + i + SKP) % SKP))); return y; }   // the lowest ground under something that wide
static void makeRidges() {
    // far mountains: needles of rock, the back ones first. A crooked crest runs down from each summit, its right side is moonlit
    uint32_t q = 4711; Strip& f = g_ridge[0]; f.init(RH);
    for (int i = 0; i < 34; i++) {
        int ax = i * 377 % SKP + (int)(xrand(q) % 40), row = i < 17, h = row ? 62 + (int)(xrand(q) % 44) : 34 + (int)(xrand(q) % 34), top = 178 - h; float wl = frange(q, 0.42f, 0.72f), wr = frange(q, 0.42f, 0.72f), ph = frand(q) * 90;
        for (int y = top; y < RH; y++) { float d = (float)(y - top), n = (vnoise(d / 6, ph, 61) - 0.5f) * 7, a = -d * wl - n, b = d * wr + (vnoise(d / 6, ph + 9, 62) - 0.5f) * 7, crest = (vnoise(d / 9, ph + 20, 63) - 0.5f) * d * 0.45f + sinf(d * 0.5f) * 1.5f;
            for (int x = (int)a; x <= (int)b; x++) { bool lit = x > crest; float v = (lit ? 4.3f : 2.7f) + (row ? 0.7f : 0) + tmin(d / 90, 1.f) * 1.0f; if (lit && x < crest + 2 + d * 0.06f && d < h * 0.8f) v += 1.5f; if (lit && x >= (int)b - 1) v += 1; if (fabsf(vnoise((x - crest) / 7.f + d * 0.06f, d / 26 + ph, 64) - 0.5f) < 0.045f) v -= 0.9f; f.set(ax + x, y, tmin(7, skyDither(v, ax + x + SKP, y, 0.8f))); } }
    }
    for (int l = 1; l < 3; l++) g_ridge[l].init(RH);
    Strip& m = g_ridge[1]; cathedral(m, CHURCH[0], RTOP[1] - CLIFF + 2); hugeTree(m, CHURCH[1] + 6, RTOP[1] - CLIFF + 2, 1);
    // the cliffs: dark, split from top to bottom, and only what falls away toward the moon has a lit edge
    for (int l = 1; l < 3; l++) for (int x = 0; x < SKP; x++) {
        int t = (int)ridgeLine(l, (float)x), next = (int)ridgeLine(l, (float)((x + 1) % SKP)); bool church = false; for (int c : CHURCH) church |= l == 1 && abs(x - c - 1) < 54;
        for (int y = tmax(0, t); y < RH; y++) {
            int d = y - t; bool lit = !church && next > t && y < next && (hash2(x, y / 3 + l * 40) & 3); float v = 0;
            if (l == 1) { float split = skyNoise(x + d * .35f, (float)y, 5, 30, 66), face = skyNoise(x + d * .5f, (float)y, 17, 24, 67); v = 1 + (face > .54f ? 1.3f : 0) + (split > .66f ? .9f : 0) - (split < .34f ? 1 : 0); v = lerpf(v, 1, sat(d / 90.f)); if (church) v = lerpf(1, v, sat((d - 8) / 14.f)); }
            if (lit) v = l == 1 ? 5.f : 4.f; g_ridge[l].set(x, y, skyDither(v, x, y, l == 2 || lit ? 0.f : 0.5f));
        }
    }
    for (int i = 0; i < 26; i++) { int x = 20 + i * 49 + (int)(xrand(q) % 20), y = (int)ridgeLine(1, (float)x), h = 9 + (int)(xrand(q) % 7), foot = (int)ridgeFoot(1, x + 1, 3) - y; if (abs(x - CHURCH[0]) < 80 || abs(x - CHURCH[1]) < 80 || foot > 7) continue; if (xrand(q) & 1) { skyBox(m, x, y - h, 2, h + foot, 1, 1); skyBox(m, x - 3, y - h + 3, 8, 2, 1, 1); } else { skyBox(m, x - 1, y - h + 4, 6, h - 4 + foot, 1, 1); skyBox(m, x, y - h + 3, 4, 1, 1, 1); } }
    Strip& n = g_ridge[2]; for (int i = 0; i < 7; i++) { float x = 60 + i * 183.f + (xrand(q) % 60), y = ridgeFoot(2, (int)x, 3); skyBranch(n, x, y + 6, -PI / 2 + frange(q, -0.3f, 0.3f), frange(q, 26, 38), frange(q, 3.4f, 4.6f), 4, 0, q); }
    for (int i = 0; i < 16; i++) { int x = 10 + i * 80 + (int)(xrand(q) % 40), y = (int)ridgeLine(2, (float)x), h = 14 + (int)(xrand(q) % 9); if (xrand(q) & 1) { skyBox(n, x, y - h, 3, h + 4, 0, 4); skyBox(n, x - 4, y - h + 4, 11, 3, 0, 4); } }
}
static void makeSky() {
    // the glow: dark overhead, burning at the horizon, brightest around the moon, with rays fanning out of it
    for (int y = 0; y < SBH; y++) for (int x = 0; x < SBW; x++) {
        float yy = y - 30.f, dx = x - (float)MOONX, dy = yy - MOONY, d = sqrtf(dx * dx + dy * dy), a = atan2f(dy, dx), v = 0.2f + 5.6f * powf(tclamp(yy / 250, 0.f, 1.f), 1.25f);
        float ray = vnoise(a * 5.2f + 40, 3.5f, 91) * 0.65f + vnoise(a * 13 + 90, 8.5f, 92) * 0.35f; ray = smooth01(0.50f, 0.56f, ray);
        v += 3.0f * expf(-d / 85) + ray * 1.15f * tclamp(1 - d / 470, 0.f, 1.f) * smooth01(30, 90, d); v += (fbm(x / 120.f, y / 40.f, 17) - 0.5f) * 1.3f;
        g_skyBack[y][x] = (u8)tclamp(skyDither(tmin(v, 6.6f), x, y, 1.0f), 0, 7);
    }
    // the moon: a waxing sickle, its horns swept far around the dark disc and drawn out to needles
    for (int j = -MOONR; j < MOONR; j++) for (int i = -MOONR; i < MOONR; i++) {
        const float TILT = -0.42f, R = 50, SPAN = 2.62f; float u = i * cosf(TILT) - j * sinf(TILT), v = i * sinf(TILT) + j * cosf(TILT), r = sqrtf(u * u + v * v), q = fabsf(atan2f(v, u)) / SPAN; u8& o = g_moonPx[j + MOONR][i + MOONR]; o = 255;
        if (r < R - 3) { float c = 1.5f; static const float CR_[5][3] = { { -18, -14, 10 }, { -26, 12, 7 }, { -4, 20, 8 }, { 2, -26, 5 }, { -8, 0, 4 } }; for (auto& k : CR_) { float e = sqrtf((u - k[0]) * (u - k[0]) + (v - k[1]) * (v - k[1])) / k[2]; if (e < 1) c = e > 0.78f ? 3.f : 0.8f; } o = (u8)skyDither(c, i + 256, j + 256, 0.8f); }
        if (q < 1) {
            float out = R * (1 + 0.52f * q * q * q * q), th = 31 * powf(1 - q, 1.15f) + 0.8f, in = out - th; if (r <= out && r >= in) { float t = (r - in) / th, w = q < 0.55f ? t + (bayer8(i + 256, j + 256) / 64.f - 0.5f) * 0.22f : 1; o = w > 0.24f ? 9 : w > 0.10f ? 8 : 6; }
            static const float PIT[4][3] = { { 38, 7, 5 }, { 36, -14, 3.4f }, { 43, -4, 2.2f }, { 29, 24, 3 } }; if (o == 9) for (auto& k : PIT) { float e = sqrtf((u - k[0]) * (u - k[0]) + (v - k[1]) * (v - k[1])) / k[2]; if (e < 1 && (e > 0.62f ? (u - k[0]) + (v - k[1]) * 0.4f > 0 : (i + j & 1) == 0)) o = 8; }
        }
    }
    for (int y = 0; y < LIT; y++) for (int x = 0; x < LIT; x++) g_moonlight[y][x] = (u8)(tclamp(1.25f - sqrtf((float)(x * x + y * y)) / 155, 0.f, 1.f) * 150);
    // high streaks, torn by the wind and lit from below
    g_streaks.init(190); for (int y = 0; y < 190; y++) for (int x = 0; x < SKP; x++) {
        auto D = [&](float px, float py) { px = fmodf(px + SKP, (float)SKP); float yy = py + sinf(px * TAU * 2 / SKP) * 16 + skyNoise(px, py, 60, 26, 7) * 22; return skyNoise(px, yy, 105, 13, 5) + 0.10f * sinf(px * TAU * 3 / SKP + 1) - fabsf(py - 95) / 95 * 0.20f - sat((fabsf(py - 95) - 62) / 30) * 0.35f; };   // gone before the strip ends
        float d = D((float)x, (float)y); if (d < 0.52f) continue; float lit = tclamp((d - D(x + 2.f, y + 4.f)) * 9, -0.5f, 1.4f); int v = skyDither(3.4f + lit * 3.2f + (d - 0.52f) * 3, x, y, 0.8f); if (d < 0.55f && bayer8(x, y) > (d - 0.52f) / 0.03f * 64) continue; g_streaks.set(x, y, tclamp(v, 2, 8));
    }
    makeBank(g_bankA, 175, 520, 7, 24, 3.4f, 7.4f, 1.6f, 101); makeBank(g_bankB, 190, 520, 10, 38, 1.7f, 8.6f, 0.9f, 233);
    // the shelf hangs into the picture from above, black, with the fire of the horizon on its belly
    { Strip& s = g_shelf; s.init(120); uint32_t q = 77; for (int i = 0; i < 6; i++) xrand(q); std::vector<Puffy> p; for (int i = 0; i < 330; i++) { float x = frand(q) * SKP, k = x * TAU / SKP, len = 26 + 34 * sinf(k * 2 + 0.6f) + 20 * sinf(k * 5 + 2); if (len < 4) continue; float u = frand(q); p.push_back({ x, u * len - 6, (22 - 13 * u) * frange(q, 0.7f, 1.3f), u }); }
      std::sort(p.begin(), p.end(), [](const Puffy& c, const Puffy& d) { return c.y + c.r > d.y + d.r; }); for (auto& c : p) puff(s, c.x, c.y, c.r, 0.25f, 0.97f, 0.7f, 2.6f + 4.2f * c.u); }
    makeRidges();
}
#include "vortex.h"
static float g_moonX, g_moonY;   // the middle of the lit part of the moon on the screen
static int g_skyKind = 0, g_skyFull = 1; static const uint32_t* g_sky = SKY_PAL;   // which sky was drawn last, how many white pixels its light has when nothing covers it, and its colors
// loop: in the archipelago the world repeats sideways and camx has no limits. The moon, the vortex and the stars stand still
// there, as far away as they are, and everything else repeats on its own, so there is no place where the picture could jump
static void drawSkyC(double camx, int camy, float time, int kind, bool loop) {
    static bool made = false; if (!made) { made = true; makeSky(); makeVortex(); makeFloes(); }
    const bool vortex = kind == 1; const uint32_t* SKY_PAL = vortex ? VORTEX_PAL : ::SKY_PAL; g_sky = SKY_PAL; g_skyKind = kind;
    int sx = loop ? 24 : tclamp((int)(camx * 0.03f), 0, SBW - W), sy = tclamp((int)(camy * 0.12f) + 30, 0, SBH - H), mx = (vortex ? VX : MOONX) - sx, my = (vortex ? VY : MOONY) + 30 - sy; g_moonX = mx + (vortex ? 0.f : 26.f); g_moonY = my + (vortex ? 0.f : 12.f);
    for (int y = 0; y < H; y++) { const u8* p = vortex ? &g_vortBack[y + sy][sx] : &g_skyBack[y + sy][sx]; u32* o = &FB[y * W]; for (int x = 0; x < W; x++) o[x] = SKY_PAL[p[x]]; }
    for (int j = 0; j < 12; j++) for (int i = 0; i < 30; i++) {
        uint32_t h = hash2(i + 70, j + 9); if ((h >> 16 & 3) == 0) continue; int x = i * 24 + (h & 23) - sx, y = j * 14 + (h >> 8 & 15) - sy + 10, dx = x - mx, dy = y - my; if (dx * dx + dy * dy < 80 * 80) continue;
        bool big = (h >> 20 & 15) == 0; int tw = (int)(time * 2 + (h >> 12 & 63)) % 9; pset(x, y, SKY_PAL[tw ? big ? 9 : 7 : 5]); if (big && tw) { pset(x - 1, y, SKY_PAL[7]); pset(x + 1, y, SKY_PAL[7]); pset(x, y - 1, SKY_PAL[7]); pset(x, y + 1, SKY_PAL[7]); }
    }
    // a strip at a speed; light: clouds near the moon catch more of it
    auto lay = [&](const Strip& s, float y0, float par, float wind, bool light) {
        int off = (int)floor(posMod(camx * par - time * wind, SKP + 0.)) % SKP; int oy = (int)floorf(y0);
        for (int y = tmax(0, oy); y < tmin(H, oy + s.h); y++) {
            const u8* p = &s.p[(y - oy) * SKP]; u32* o = &FB[y * W]; int dy = abs(y - my), at = off; const u8* ml = light && dy < LIT ? g_moonlight[dy] : 0;
            for (int x = 0; x < W; x++, at++) { if (at >= SKP) at -= SKP; int v = p[at]; if (v == 255) continue; if (ml) { int dx = abs(x - mx); if (dx < LIT && v < 8 && ml[dx]) v = tmin(8, v + ((ml[dx] * v / 4 + bayer8(at, y - oy)) >> 6)); } o[x] = SKY_PAL[v]; }
        }
    };
    if (vortex) g_skyFull = tmax(1, drawVortex(mx, my, time));
    else { static int full = 0; if (!full) for (auto& r : g_moonPx) for (u8 v : r) full += v == 9; g_skyFull = full; for (int j = 0; j < 2 * MOONR; j++) for (int i = 0; i < 2 * MOONR; i++) if (g_moonPx[j][i] != 255) pset(mx + i - MOONR, my + j - MOONR, SKY_PAL[g_moonPx[j][i]]); }
    lay(g_streaks, 2 - camy * 0.13f, 0.045f, 1.6f, true);   // every cloud is in front of the moon
    if (vortex) drawFloes(true, camx, camy, time, mx, my);
    lay(g_bankA, 106 - camy * 0.17f, 0.08f, 3.0f, true);
    if (!vortex) lay(g_ridge[0], 78 - camy * 0.22f, 0.12f, 0, false);
    if (vortex) drawFloes(false, camx, camy, time, mx, my);
    lay(g_bankB, 128 - camy * 0.25f, 0.17f, 6.5f, true);
    if (!vortex) lay(g_ridge[1], 92 - camy * 0.34f, 0.24f, 0, false);
    // bats crossing the glow
    for (int i = 0; i < 9; i++) { uint32_t h = hash2(i, 505); float fx = (float)posMod(time * 13. + i * 11 + (h & 15) - camx * 0.2, 900.) - 130; int x = fl0(fx), y = fl0(74 + (h >> 4 & 31) + sinf(time * 1.3f + i) * 7 - camy * 0.18f), f = (int)(time * 7 + i) & 1; for (int s = -1; s <= 1; s += 2) { pset(x + s, y, SKY_PAL[0]); pset(x + s * 2, y - (f ? 1 : 0), SKY_PAL[0]); pset(x + s * 3, y - (f ? 2 : -1), SKY_PAL[0]); pset(x + s * 4, y - (f ? 1 : -2), SKY_PAL[0]); } pset(x, y, SKY_PAL[0]); pset(x, y + 1, SKY_PAL[0]); }
    lay(g_shelf, tmin(-14.f, -14 - camy * 0.30f), 0.33f, 12.f, true);   // never lower: its upper end is a straight cut
    lay(g_ridge[2], 128 - camy * 0.48f, 0.42f, 0, false);
    // embers, rising. (drawSkyB, the sky of the graveyard, follows below)
    for (int i = 0; i < 46; i++) { uint32_t h = hash2(i, 606); float sp = 9 + (h & 15), life = 260.f, t = fmodf(time * sp + (h >> 4 & 1023), life); int x = (int)floor(posMod((h >> 9) % 900 + t * 0.55f + sinf(t * 0.05f + i) * 9 - camx * (0.2 + (h & 3) * 0.1), 700.)) - 30, y = fl0(330 - t - camy * 0.4f); if (((h >> 3) + (int)(time * 6)) % 7 == 0) continue; int c = t < 90 ? 8 : t < 180 ? 7 : 5; pset(x, y, SKY_PAL[c]); if ((h >> 20 & 3) == 0) pset(x + 1, y, SKY_PAL[c]); }
}
static void drawSkyB(int camx, int camy, float time) { drawSkyC(camx, camy, time, 0, false); }
