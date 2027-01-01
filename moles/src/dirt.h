#pragma once
// The soil of theme 1: no tiles and no patterns, only filth. Clods, cracks, stains and grit come out of a few noise
// textures that are bent and mixed differently in every layer, lit from the upper left and broken up with noise. Then
// things are buried in it: roots, bones, skulls, nerves, maggot holes, mouths, eyes and faces.
static const int DT = 1024, DM = DT - 1;   // the textures wrap around
static u8 g_cloud[DT][DT], g_clod[DT][DT], g_slab[DT][DT], g_slabId[DT][DT], g_crack[DT][DT];   // smoke; lumps; big broken plates and which plate; 0 on the line of a crack

static float wrapNoise(float x, float y, int cells, uint32_t seed) {   // x, y in cells
    int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    auto h = [&](int a, int b) { return (hash2(((a % cells + cells) % cells) + (int)seed * 131, ((b % cells + cells) % cells) - (int)seed * 57) & 0xFFFF) / 65535.f; };
    return lerpf(lerpf(h(ix, iy), h(ix + 1, iy), fx), lerpf(h(ix, iy + 1), h(ix + 1, iy + 1), fx), fy);
}
static void makeDirt() {
    static bool made = false; if (made || g_headless) return; made = true;
    auto fbmW = [](float x, float y, int cells, uint32_t s) { float u = x * cells / DT, v = y * cells / DT; return wrapNoise(u, v, cells, s) * .5f + wrapNoise(u * 2, v * 2, cells * 2, s + 1) * .27f + wrapNoise(u * 4, v * 4, cells * 4, s + 2) * .15f + wrapNoise(u * 8, v * 8, cells * 8, s + 3) * .08f; };
    par(16, [&](int part) { for (int y = part * 64; y < part * 64 + 64; y++) for (int x = 0; x < DT; x++) {
        float c = fbmW((float)x, (float)y, 32, 11), w1 = fbmW((float)x, (float)y, 64, 23) - .5f, w2 = fbmW((float)x, (float)y, 64, 37) - .5f;
        g_cloud[y][x] = (u8)(sat((c - .5f) * 1.7f + .5f) * 255);
        g_crack[y][x] = (u8)(fabsf(fbmW(x + w1 * 26, y + w2 * 26, 12, 51) * 2 - 1) * 255);
        // distance to the nearest and second nearest of scattered points; where they are equal is a crevice
        auto cells = [&](int n, float warp, uint32_t seed, float& a, float& b, int& id) {
            float u = (x + w1 * warp) * n / DT, v = (y + w2 * warp) * n / DT; int iu = (int)floorf(u), iv = (int)floorf(v); a = b = 9; id = 0;
            for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { uint32_t h = hash2((iu + i + n * 2) % n + (int)seed, (iv + j + n * 2) % n); float dx = iu + i + (h & 255) / 255.f - u, dy = iv + j + (h >> 8 & 255) / 255.f - v, d = sqrtf(dx * dx + dy * dy); if (d < a) { b = a; a = d; id = h >> 16 & 255; } else if (d < b) b = d; }
        };
        float a, b; int id; cells(76, 16, 500, a, b, id); g_clod[y][x] = (u8)(sat((b - a) * 2.4f) * (.45f + .3f * (1 - tmin(a, 1.f)) + .25f * id / 255) * 255);
        cells(34, 9, 900, a, b, id); g_slab[y][x] = (u8)(sat((b - a) * 3.2f) * 255); g_slabId[y][x] = (u8)id;
    } });
}

// How a layer mixes them. sx, sy squeeze the lumps (above 1: smaller), slab brings in big plates, stain makes dark
// patches, crack is the width of the cracks and vein the shade they glow in (0: just black)
struct Soil { float base, clod, slab, lump, sx, sy, slant, stain; int crack, vein, grit; };
static const Soil SOIL[ZONES + 1] = {
    { .37f, .75f, .15f, .50f, 1.0f, 1.0f, 0.f,  .55f, 7, 0, 26 },    // the graveyard: wet clods
    { .36f, .50f, .55f, .35f, 1.2f, 1.2f, 0.f,  .60f, 9, 0, 34 },    // the catacombs: rubble and dust
    { .35f, .45f, .00f, .95f, 0.7f, 0.9f, .25f, .70f, 5, 0, 16 },    // the rot: soft, swollen
    { .39f, .85f, .10f, .30f, 1.5f, 1.5f, 0.f,  .55f, 6, 0, 44 },    // the ossuary: ground bone
    { .34f, .40f, .00f, .70f, 0.4f, 1.7f, .10f, .70f, 4, 0, 14 },    // the drowned vault: silt in thin beds
    { .34f, .35f, .65f, .40f, 1.0f, 1.0f, 0.f,  .55f, 9, 4, 18 },    // the crystal nerve: plates with nerves between them
    { .36f, .30f, .75f, .60f, 1.6f, 1.0f, 0.f,  .70f, 7, 0, 48 },    // the ironworks: flaking rust
    { .37f, .95f, .00f, .45f, 0.8f, 0.8f, 0.f,  .60f, 8, 0, 24 },    // the sulfur pits: scabs
    { .36f, .45f, .00f, .75f, 0.5f, 1.4f, .85f, .60f, 7, 3, 10 },    // the marrow: sinew
    { .21f, .45f, .80f, .30f, 1.0f, 1.0f, 0.f,  .55f, 9, 6, 26 },  // the furnace: char with embers in the cracks
    { .56f, .85f, .00f, .40f, 1.3f, 1.3f, 0.f,  .25f, 0, 0, 30 },    // packed by the spider
};
// (in the archipelago sx is rounded to quarters: then everything repeats after 4096 pixels, where the map starts over)
static inline float relief(const Soil& s, int x, int y) {
    int b = g_cloud[(y + 517) & DM][(x + 211) & DM] - 128, wx = x + b / 14 + (int)(y * s.slant), wy = y - b / 11, u = (int)floorf(wx * (g_isles ? floorf(s.sx * 4 + .5f) * .25f : s.sx)), v = (int)floorf(wy * s.sy);
    return (g_clod[v & DM][u & DM] * s.clod + g_slab[wy & DM][wx & DM] * s.slab + g_cloud[(v * 3 + 77) & DM][(u * 3) & DM] * s.lump) / 255.f;
}
static inline float dirtTone(const Soil& s, int x, int y) {
    float h = relief(s, x, y), lit = h - relief(s, x - 1, y - 2), patch = (g_cloud[(y / 3 + 300) & DM][(x / 4 + 90) & DM] - 128) / 255.f + (g_cloud[(y + 700) & DM][(x + 400) & DM] - 128) / 600.f;
    int r = hash2(x + 40, y + 9) & 255; return s.base + tclamp(lit * .55f, -.30f, .30f) + (h - .55f) * .26f + patch * s.stain + (r < s.grit ? -.20f : r > 255 - s.grit / 4 ? .24f : 0);
}
static inline float rough(int x, int y) { return .1f + .8f * (bayer8(x, y) * .4f / 64 + (hash2(x, y + 5000) & 255) * .6f / 256); }   // the dither: more noise than grid
static int dirtShade(int z, int x, int y, bool wall = false) {   // wall: the back of a cave, two shades only
    const Soil& s = SOIL[z]; float v = dirtTone(s, x, y); if (wall) return v * 2.1f - .28f > rough(x, y);
    int k = tclamp((int)floorf(v * 5 + rough(x, y)) , 0, 4); if (!s.crack) return k;
    // cracks open where the stains are; some of them carry something
    int c = g_crack[(y + 150) & DM][(x + 600) & DM], w = s.crack * g_cloud[(y / 2 + 40) & DM][(x / 2 + 800) & DM] / 100 - s.crack / 2;
    if (c < w) { if (!s.vein) return c * 2 < w ? 0 : tmax(0, k - 1); int crust = (g_cloud[(y * 3) & DM][(x * 3 + 60) & DM] < 120) + (g_cloud[(y * 2 + 9) & DM][(x * 2) & DM] < 100) * 2; return c * 5 < w ? tmax(s.vein - crust, 1) : c * 2 < w ? tmax(s.vein - 1 - crust, 0) : tmin(k, 1); }
    return k;
}
static int rockShade(int x, int y) {   // broken plates, each tilted its own way, in the accent colors with black between them
    int wx = x * 3 / 4, h = g_slab[y & DM][wx & DM]; float v = .50f + ((g_slabId[y & DM][wx & DM] & 7) - 3.5f) * .045f + (g_cloud[(y * 2) & DM][(x * 2 + 300) & DM] - 128) / 700.f + tclamp((h - g_slab[(y - 2) & DM][((x - 2) * 3 / 4) & DM]) / 420.f, -.3f, .3f);
    if (h < 34) return 0; if ((hash2(x + 7, y) & 31) == 0) v -= .2f; if (g_crack[(y * 2) & DM][(x * 2) & DM] < 9) v -= .3f; return 8 + tclamp((int)floorf(v * 3.4f - .55f + rough(x, y)), 0, 2);
}
static u32 packedB(int x, int y) { return TK(tclamp(dirtShade(ZONES, x, y), 1, 4)); }

// ---- buried in it ----
// (without pictures, g_headless, each of these stops once it has thrown its last dice: the bones after them have to fall the same way)
static void put(int x, int y, int k) { if (g_headless) return; if (g_isles) { x = wrapX(x); if (y < 1 || y >= WH - 1 || g_lay[y][x] < L_DEEP || g_lay[y][x] >= L_DEEP + ZONES) return; g_art.set(x, y); g_col[y][x] = TK(tclamp(k, 0, 7)); return; } if (x < 1 || y < 1 || x >= WW - 1 || y >= WH - 1 || y < g_surf[x] + 7) return; int l = g_lay[y][x]; if (l < L_DEEP || l >= L_DEEP + ZONES || g_hard.get(x, y)) return; g_col[y][x] = TK(tclamp(k, 0, 7)); }
struct Pt { float x, y, r; };
static void tube(const std::vector<Pt>& p, int base) {   // a round thing along a line, with a black rim
    if (g_headless) return; for (int pass = 0; pass < 2; pass++) for (auto& q : p) { float r = q.r + (pass ? 0 : 1.1f); int R = (int)ceilf(r); int cx = (int)floorf(q.x), cy = (int)floorf(q.y);
        for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { if (i * i + j * j > r * r) continue; if (!pass) { put(cx + i, cy + j, 0); continue; } float e = i * .6f + j; int k = base + (e < -q.r * .45f) - (e > q.r * .45f); if ((hash2(cx + i, cy + j) & 7) == 0) k--; put(cx + i, cy + j, tmax(k, 1)); } }
}
static void tendril(float x, float y, float a, float len, float r, int base, float curl, int depth, uint32_t& s) {   // roots, nerves, sinew, wire
    std::vector<Pt> p; float turn = 0; for (float t = 0; t < len; t += .8f) { turn = turn * .86f + frange(s, -.075f, .075f) * curl; a += turn; x += cosf(a) * .8f; y += sinf(a) * .8f; p.push_back({ x, y, tmax(r * (1 - t / len), .3f) }); }
    for (int k = 0; k < depth && p.size() > 8; k++) { const Pt& q = p[p.size() / 4 + xrand(s) % (p.size() / 2)]; tendril(q.x, q.y, a + frange(s, .4f, 1.1f) * (xrand(s) & 1 ? 1 : -1), len * frange(s, .35f, .65f), q.r * .8f, base, curl, depth - 1, s); }
    tube(p, base);
}
static void oldBone(float x, float y, float a, float l, float r, int base) { std::vector<Pt> p; float c = cosf(a), n = sinf(a); for (int e = -1; e <= 1; e += 2) for (int q = -1; q <= 1; q += 2) p.push_back({ x + c * l * e - n * q * r, y + n * l * e + c * q * r, r * 1.15f }); for (float t = -l; t <= l; t += .7f) p.push_back({ x + c * t, y + n * t, r * .8f }); tube(p, base); }
static void burrow(int x, int y, float r, bool maggot, uint32_t& s) {   // a hole something ate, lit on its lower lip
    int R = (int)r + 2; for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { float d = sqrtf((float)(i * i) + j * j * 1.3f); if (d < r) put(x + i, y + j, 0); else if (d < r + 1.3f) put(x + i, y + j, j > 0 ? 3 : 1); }
    if (maggot) { std::vector<Pt> p; float a = frange(s, -2.4f, -.7f); for (int i = 0; i < 6; i++) p.push_back({ x + cosf(a) * i, y + 1 + sinf(a) * i + sinf(i * .9f), 1.1f }); tube(p, 4); }
}
static void tone(int x, int y, float v, int top) { put(x, y, tclamp((int)floorf(v * (top + .6f) + rough(x, y) * .8f), 0, top)); }
// Flesh with eyes in it: n of them from big down to tiny, and skin that folds around every one like the grain of wood
// around a knot. With n = 1 it is a single eye
static void eyeMass(int x, int y, float R, float big, int n, uint32_t& s) {
    struct Eye { float x, y, r, c, n, lx, ly, open; }; std::vector<Eye> e; float gx = frange(s, -.32f, .32f), gy = frange(s, -.18f, .28f);   // they all look the same way
    for (int t = 0; t < 500 && (int)e.size() < n; t++) {
        float r = big * (e.empty() ? 1.f : t < 160 ? frange(s, .40f, .85f) : frange(s, .16f, .5f)), a = frange(s, 0, TAU), d = e.empty() ? 0 : sqrtf(frand(s)) * R * .82f, b = frange(s, -.6f, .6f); Eye k = { cosf(a) * d * 1.25f, sinf(a) * d * .8f, tmax(r, 2.f), cosf(b), sinf(b), gx + frange(s, -.08f, .08f), gy + frange(s, -.08f, .08f), frange(s, .62f, .98f) };
        bool ok = true; for (auto& o : e) if (sqrtf((o.x - k.x) * (o.x - k.x) + (o.y - k.y) * (o.y - k.y)) < (o.r + k.r) * 1.18f + 1) ok = false; if (ok) e.push_back(k);
    }
    int W1 = (int)(R * 1.45f), H1 = (int)(R * 1.05f); uint32_t seed = xrand(s) & 4095; if (g_headless) return;
    for (int j = -H1; j <= H1; j++) for (int i = -W1; i <= W1; i++) {
        int X = x + i, Y = y + j; float edge = sqrtf(i * i / (R * R * 1.9f) + j * j / (R * R)) + (g_cloud[(Y * 2) & DM][(X * 2) & DM] - 128) / 700.f; if (edge > 1 || (1 - edge) * 4.5f < rough(X, Y)) continue;
        const Eye* k = nullptr; float q = 1e9f; for (auto& o : e) { float d = sqrtf((i - o.x) * (i - o.x) + (j - o.y) * (j - o.y)) - o.r; if (d < q) { q = d; k = &o; } } if (!k) continue;
        float u = ((i - k->x) * k->c + (j - k->y) * k->n) / k->r, v = (-(i - k->x) * k->n + (j - k->y) * k->c) / k->r, lid = 1 - u * u / 1.5f, up = -1.02f * k->open * lid, lo = .90f * k->open * lid;
        if (v > up && v < lo && lid > 0) {   // the ball
            float dx = u - k->lx, dy = v - k->ly, d = sqrtf(dx * dx + dy * dy), an = atan2f(dy, dx), w;
            if (d < .19f) w = 0; else if (d < .46f) w = d > .40f ? .05f : .30f + .30f * vnoise(an * 5 + 40, d * 2, seed); else { w = 1.02f - (u * u + v * v) * .38f - (u + v) * .10f; float vein = fabsf(vnoise(an * 4.5f + 40 + sinf(d * 9) * .3f, d * 1.4f + 9, seed + 1) * 2 - 1); if (k->r > 4 && vein < .13f && d > .6f) w *= .5f; }
            if (v < up + .30f) w *= .45f; if (k->r > 5 && (dx + .13f) * (dx + .13f) + (dy + .15f) * (dy + .15f) < .007f) w = 1.2f; tone(X, Y, w, 6); continue;
        }
        float rim = lid > 0 ? tmin(fabsf(v - up), fabsf(v - lo)) * k->r : q + 1; if (rim < 1.1f) { put(X, Y, 0); continue; }
        // skin. The folds run along lines of equal distance, bent a little
        float f = q + (g_cloud[(Y * 2 + 60) & DM][(X * 2) & DM] - 128) / 40.f, fold = cosf(f * 1.75f), light = -((i - k->x) * .55f + (j - k->y) * .75f) / (k->r + q + 1); tone(X, Y, .34f + fold * .17f + light * .20f * (fold > 0 ? 1 : .4f) - (q > 7 ? .06f : 0), 4);
    }
}
// A round mouth with rows of teeth that all point in, in puckered skin
static void gullet(int x, int y, float a, float b, float ang, uint32_t& s) {
    uint32_t h = xrand(s) & 4095; if (g_headless) return; float ca = cosf(ang), sa = sinf(ang), n = floorf((a + b) * PI / 5.2f); int R = (int)(tmax(a, b) * 1.75f);
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
        float u = (i * ca + j * sa) / a, v = (-i * sa + j * ca) / b, an = atan2f(v, u), q = sqrtf(u * u + v * v) * (1 + (vnoise(cosf(an) * 1.6f + 9, sinf(an) * 1.6f + 9, h) - .5f) * .42f), px = tmin(a, b); int X = x + i, Y = y + j; float up = -(i * .6f + j * .8f) / R;
        if (q > 1) { float out = (q - 1) * px; if (q > 1.7f || (1.7f - q) * 2.6f < rough(X, Y)) continue; if (out < 1.2f) { put(X, Y, 1); continue; } float pucker = vnoise(an * n * .35f + 40, q * 1.5f, h + 1); tone(X, Y, .30f + cosf(out * 1.5f + pucker * 2.5f) * .15f + pucker * .16f - up * .22f, 4); continue; }
        float w = tmax(0.f, q - .55f) * .35f + (cosf(q * px * 1.3f) > .75f ? .16f * q : 0);   // the throat
        for (int row = 1; row >= 0; row--) {
            float root = row ? .60f : 1.f, t = (an / TAU + 1) * n + row * .5f, c = floorf(t), f = t - c - .5f; uint32_t k = hash2((int)c % (int)n + (int)h, row); float l = (row ? .24f : .46f) * (.55f + (k & 7) * .09f), z = (root - q) / l; if (z < 0 || z > 1 || k % 9 == 0) continue; f += ((k >> 4 & 3) - 1.5f) * .10f * z;
            if (fabsf(f) < .47f * (1 - z * z * .9f)) w = (row ? .48f : .84f) - f * .5f - (z < .18f ? .35f : 0); else if (!row && fabsf(f) < .62f * (1 - z * z * .9f)) w = .02f;
        }
        tone(X, Y, w, 5);
    }
}
// Something modeled in relics.h, half swallowed: shadow all around it, earth washed over it, gone where it goes deeper
static void bury(const Relief& r, int x, int y, float ang, bool flip, int top, int cover, bool sink) {
    if (g_headless) return; float ca = cosf(ang), sa = sinf(ang); int R = (int)sqrtf((float)(r.w * r.w + r.h * r.h)) + 6; auto at = [&](int i, int j) { float u = i * ca + j * sa, v = -i * sa + j * ca; if (flip) u = -u; return r.at((int)floorf(u + r.cx + .5f), (int)floorf(v + r.cy + .5f)); };
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
        float deep = -i * sa + j * ca + r.cy, side = i * ca + j * sa; if (deep < -7 || deep > r.h + 7 || fabsf(side) > r.w * .5f + 9) continue;
        int X = x + i, Y = y + j; float v = at(i, j), low = sink ? (deep / r.h - .62f) * 2.6f : 0; if (low > 0 && low > rough(X, Y)) continue; bool dirt = g_cloud[(Y * 3 / 2 + 31) & DM][(X * 3 / 2) & DM] < cover;
        if (v >= 0 && !dirt) { put(X, Y, relicShade(v, X, Y, top, .045f, true)); continue; }
        if (v >= 0) continue; float shade = 0; for (int k = 1; k <= 3 && !shade; k++) for (int q = 0; q < 8; q++) { static const int DX[8] = { 1, 1, 0, -1, -1, -1, 0, 1 }, DY[8] = { 0, 1, 1, 1, 0, -1, -1, -1 }; if (at(i + DX[q] * k * k * 2 / 3 + DX[q] * (k == 1), j + DY[q] * k * k * 2 / 3 + DY[q] * (k == 1)) >= 0) { shade = 1.25f - k * .30f; break; } }
        if (shade > rough(X, Y) && Y >= 0 && Y < WH && onMap(X) == wrapX(X)) put(X, Y, shade > .9f ? 0 : tmax(0, shadeOf(g_col[Y][wrapX(X)]) - 2));
    }
}
static const Relief& deadOne(int from, int n, uint32_t& s) { return g_dead[from + xrand(s) % n]; }
static void choir(int x, int y, uint32_t& s) {   // a black pit full of them, all screaming
    float R = frange(s, 34, 52); int n = 6 + xrand(s) % 6; for (int j = (int)-R - 12; j <= R + 12; j++) for (int i = (int)(-R * 1.5f) - 12; i <= R * 1.5f + 12; i++) { float q = sqrtf(i * i / (R * R * 2.1f) + j * j / (R * R)) + (g_cloud[(y + j) & DM][(x + i) & DM] - 128) / 260.f; if ((1.12f - q) * 3.2f > rough(x + i, y + j)) put(x + i, y + j, (hash2(x + i, y + j) & 31) == 0); }
    for (int k = 0; k < 16; k++) { int cx = x + (int)(frange(s, -1.2f, 1.2f) * R), l = (int)frange(s, 12, 46), y0 = y + (int)(R * .55f); for (int j = 0; j < l; j++) { put(cx, y0 + j, 0); if (j < l / 2) put(cx + 1, y0 + j, 0); } }   // it runs down
    std::vector<Pt> at; for (int t = 0; t < 200 && (int)at.size() < n; t++) { Pt p = { frange(s, -1.05f, 1.05f) * R, frange(s, -.72f, .50f) * R, 0 }; bool ok = true; for (auto& o : at) if (fabsf(o.x - p.x) < 21 && fabsf(o.y - p.y) < 25) ok = false; if (ok) at.push_back(p); }
    std::sort(at.begin(), at.end(), [](const Pt& a, const Pt& b) { return a.y < b.y; }); for (auto& p : at) bury(deadOne(0, SCREAMS, s), x + (int)p.x, y + (int)p.y, frange(s, -.35f, .35f), xrand(s) & 1, 5, 40, true);
}
static void grasping(int x, int y, uint32_t& s) {   // several reach for the same thing
    int n = 3 + xrand(s) % 4; for (int i = 0; i < n; i++) { float u = n > 1 ? i / (n - 1.f) * 2 - 1 : 0; bury(deadOne(SCREAMS + GRIPS, REACHES, s), x + (int)(u * 34 + frange(s, -6, 6)), y + (int)frange(s, -12, 12) + (int)(fabsf(u) * 10), u * .55f + frange(s, -.25f, .25f), xrand(s) & 1, 5, 58, true); }
}
static void feather(float x, float y, float a, float l, float w) { if (g_headless) return; float c = cosf(a), n = sinf(a); for (float t = 0; t < l; t += .6f) { float u = t / l, h = w * sqrtf(sat(u * 5)) * sqrtf(sat((1 - u) * 2.2f)); for (float q = -h - 1; q <= h + 1; q += .6f) { int X = (int)floorf(x + c * t - n * q), Y = (int)floorf(y + n * t + c * q); if (fabsf(q) > h) { put(X, Y, 0); continue; } tone(X, Y, fabsf(q) < .5f ? .85f : (q * (c > 0 ? 1 : -1) < 0 ? .62f : .36f) - (sinf(t * 1.6f + fabsf(q) * 1.8f) > .55f ? .22f : 0) - u * .1f, 5); } } }
static void seraph(int x, int y, uint32_t& s) {   // six wings and an eye. It fell a long way
    float tilt = frange(s, -.4f, .4f), z = frange(s, .8f, 1.15f); static const float A[3] = { .62f, -.10f, -.85f }, L[3] = { 34, 50, 42 };
    for (int w = 0; w < 3; w++) for (int e = -1; e <= 1; e += 2) { bool broken = !(xrand(s) & 3); float a = tilt + (e > 0 ? A[w] : PI - A[w]), bend = -e * .5f, l = L[w] * z * (broken ? .6f : 1);
        for (int row = 0; row < 2; row++) for (int k = 11; k >= 0; k--) { float u = k / 11.f, px = x + cosf(a + bend * u) * l * .62f * u, py = y + sinf(a + bend * u) * l * .62f * u; if (xrand(s) % 9 == 0) continue; feather(px, py, a + e * (1.15f - u * 1.05f) + frange(s, -.06f, .06f), l * (row ? .28f : .50f + u * .40f), row ? 3.0f : 4.2f); }
        std::vector<Pt> p; for (float u = 0; u <= 1; u += .02f) p.push_back({ x + cosf(a + bend * u) * l * .64f * u, y + sinf(a + bend * u) * l * .64f * u, 2.2f - u }); tube(p, 3); }
    eyeMass(x, y, 15 * z, 9 * z, 1, s);
}
static void entrails(float x, float y, float r, float len, uint32_t& s) {   // thick coils, wet, ringed
    std::vector<Pt> p; float a = frange(s, 0, TAU), c = 0, x0 = x, y0 = y; for (float t = 0; t < len; t += .7f) { c = c * .985f + frange(s, -.022f, .022f); float hx = x0 - x, hy = y0 - y, home = sqrtf(hx * hx + hy * hy); a += tclamp(c, -.13f, .13f); if (home > r * 6) a += .05f * (cosf(a) * hy - sinf(a) * hx > 0 ? 1 : -1); x += cosf(a) * .7f; y += sinf(a) * .7f; p.push_back({ x, y, r * (.86f + .14f * sinf(t * .8f / r)) * tmin(1.f, tmin(t, len - t) / 14 + .25f) }); }
    if (g_headless) return;   // every pixel takes the light of the stretch of tube that is on top of it
    int B = (int)(r * 9) + 14, S = 2 * B + 1; std::vector<float> best(S * S, 9.f); std::vector<int> own(S * S, -9999); std::vector<u8> k(S * S, 255);
    for (int m = 0; m < (int)p.size(); m++) { const Pt& q = p[m]; int cx = (int)floorf(q.x - x0) + B, cy = (int)floorf(q.y - y0) + B, R = (int)q.r + 2; for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
        int X = cx + i, Y = cy + j; if (X < 0 || Y < 0 || X >= S || Y >= S) continue; float d = sqrtf((float)(i * i + j * j)) / (q.r + .01f); if (d > 1 + 1.4f / q.r) continue; int o = Y * S + X; bool over = m - own[o] > (int)(r * 5); if (!over && d >= best[o]) continue; best[o] = d; own[o] = m;
        float v = d > 1 ? 0 : .42f - (i * .5f + j * .75f) / q.r * .40f - d * d * .16f - (sinf(m * .7f * 1.3f) > .72f ? .16f : 0); int wx = X - B + (int)floorf(x0), wy = Y - B + (int)floorf(y0); if (d < 1 && (i * .5f + j * .75f) / q.r < -.38f && (i * .5f + j * .75f) / q.r > -.62f && (hash2(wx / 2, wy) & 3)) v = .95f; k[o] = (u8)tclamp((int)floorf(v * 5.6f + rough(wx, wy) * .7f), 0, 5); } }
    for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) if (k[j * S + i] != 255) put(i - B + (int)floorf(x0), j - B + (int)floorf(y0), k[j * S + i]);
}
// A face pushed up from below: sockets, a nose, a mouth pulled open. It has no edge, it fades back into the dirt
static void face(int x, int y, float r, float ang, bool wall) {
    if (g_headless) return; uint32_t h = hash2(x, y); float ew = .85f + (h & 7) * .05f, ey = .75f + (h >> 3 & 7) * .07f, mh = .55f + (h >> 6 & 7) * .09f, mx = ((h >> 9 & 7) - 3.5f) * .03f, droop = ((h >> 12 & 7) - 3.5f) * .035f;   // no two alike
    float ca = cosf(ang), sa = sinf(ang); int R = (int)(r * 1.5f); auto pit = [](float u, float v, float a, float b) { float q = u * u / (a * a) + v * v / (b * b); return tmax(0.f, 1.35f - q); };
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
        float u = (i * ca + j * sa) / r, v = (-i * sa + j * ca) / r, q = u * u * 1.9f + v * v * .8f; if (q > 1) continue; float in = sat((1 - q) * 2.4f);
        float w = 1 + .14f * ((g_cloud[(y + j) & DM][(x + i) & DM] - 128) / 128.f), k = .42f - u * .26f - v * .12f; int Z = zoneAt(tclamp(x, 0, WW - 1), y); k += (dirtTone(SOIL[Z], x + i, y + j) - SOIL[Z].base) * .75f;   // the dirt lies on it like skin
        float brow = fabsf(v + .42f - fabsf(u) * .30f), bs = sat(1 - brow / .13f) * sat(1.6f - fabsf(fabsf(u) - .30f) * 6); k += bs * .24f; k -= sat(1 - fabsf(v + .62f + u * u * .5f) / .05f) * .12f + sat(1 - fabsf(v + .76f + u * u * .5f) / .04f) * .09f;   // furrowed
        for (int e = -1; e <= 1; e += 2) if (v > 0 && v < .75f) k -= sat(1 - fabsf(u - e * (.31f + .05f * sinf(v * 9 + e))) / .05f) * .22f;   // what ran out of the eyes
        float cheek = pit(fabsf(u) - .42f, v - .12f, .20f, .13f); k += cheek * .16f; if (fabsf(u) < .07f && v > -.25f && v < .12f) k += .2f; k -= pit(fabsf(u) - .10f, v - .15f, .06f, .05f) * .5f; k -= pit(fabsf(u) - .30f, v + .16f + (u > 0 ? droop : -droop) + fabsf(u) * .12f, .19f * w * ew, .17f * w * ey) * .95f; k -= pit(u - mx, v - .60f, .22f * w, .34f * w * mh) * .95f;
        float t = rough(x + i, y + j); if (t > in) continue; int X = x + i, Y = y + j; if (wall) { if (X >= 0 && Y >= 0 && X < WW && Y < WH && g_back.get(X, Y)) g_colBack[Y][X] = TK(k * 1.25f > t); } else put(X, Y, tclamp((int)floorf(k * 4.6f + t), 0, 4));
    }
}
static void wallSkull(int x, int y, float r, float ang) {   // the size of a house, scratched into the back of a cave
    uint32_t h = hash2(x, y); const Relief& m = h & 1 ? g_big[(h >> 1) % BIGS] : g_dead[SCREAMS + (h >> 1) % GRIPS]; if (!(h & 1)) r *= .8f; float k = m.size / r, ca = cosf(ang), sa = sinf(ang); int R = (int)(r * 3.4f);
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
        int X = x + i, Y = y + j; if (X < 0 || Y < 0 || X >= WW || Y >= WH || !g_back.get(X, Y)) continue; float u = (i * ca + j * sa) * k + m.cx, v = (-i * sa + j * ca) * k + m.cy, a = m.at((int)floorf(u), (int)floorf(v)); if (a < 0) continue;
        g_colBack[Y][X] = TK(a * 1.55f - .06f + (g_cloud[Y & DM][X & DM] - 128) / 420.f > rough(X, Y)); }
}
static void lostSkull(int x, int y, int which) {   // half swallowed by the dirt
    if (g_headless) return; const Relief& r = g_skull[which % SKULLS]; int x0 = x - (int)r.cx, y0 = y - (int)r.cy; for (int p = 0; p < 2; p++) for (int j = -1; j <= r.h; j++) for (int i = -1; i <= r.w; i++) {
        float v = r.at(i, j); int X = x0 + i, Y = y0 + j; if (X < 0 || Y < 0 || g_cloud[(Y * 2) & DM][(X * 2) & DM] < 84) continue; if (v >= 0) { if (p) put(X, Y, relicShade(v, X, Y, 5, .05f, true)); } else if (!p && (r.at(i - 1, j) >= 0 || r.at(i + 1, j) >= 0 || r.at(i, j - 1) >= 0 || r.at(i, j + 1) >= 0)) put(X, Y, 0); }
}

// what every layer hides, by how many of each: roots, bones, skulls, holes, mouths, eyes, faces, sinew
static const short HORROR[ZONES][8] = {
    { 150, 60, 14, 40, 0, 2, 10, 0 }, { 30, 130, 170, 20, 3, 2, 16, 0 }, { 60, 30, 14, 330, 14, 14, 14, 50 }, { 8, 620, 60, 10, 4, 0, 10, 0 }, { 200, 40, 20, 40, 5, 8, 22, 0 },
    { 0, 16, 10, 30, 5, 30, 16, 170 }, { 0, 40, 26, 50, 5, 3, 14, 120 }, { 14, 40, 20, 420, 10, 6, 14, 20 }, { 0, 50, 14, 60, 34, 40, 24, 260 }, { 20, 90, 44, 40, 12, 6, 30, 20 } };
// and the big ones: choirs of screaming skulls, heads torn at by their own hands, reaching arms, flesh full of eyes, round
// mouths, curled up bodies, winged eyes, entrails
static const int DREADS = 8;
static const u8 DREAD[ZONES][DREADS] = {
    { 5, 7, 8, 3, 2, 9, 2, 2 }, { 9, 7, 9, 3, 4, 10, 2, 0 }, { 5, 6, 7, 10, 10, 5, 1, 11 }, { 11, 8, 9, 2, 2, 13, 2, 0 }, { 8, 9, 12, 7, 5, 8, 3, 5 },
    { 4, 7, 7, 15, 6, 5, 4, 7 }, { 6, 9, 10, 6, 9, 6, 2, 7 }, { 6, 7, 7, 10, 12, 6, 1, 8 }, { 7, 9, 10, 11, 12, 7, 2, 12 }, { 11, 10, 13, 7, 7, 9, 4, 4 } };
struct Spot { int kind; float x, y, r; }; static std::vector<Spot> g_dread;   // where they are, so that they leave each other room
// The archipelago has no layers from top to bottom: there, places come from lists of points inside the islands of each kind
static std::vector<Pt> g_inside[ZONES]; static const int INSTEP = 6;
static bool roomy(int x, int y, float r) { for (int k = 0; k < 8; k++) if (!g_back.get(x + (int)(cosf(k * TAU / 8) * r), y + (int)(sinf(k * TAU / 8) * r))) return false; return g_back.get(x, y); }
static void buryHorrors(uint32_t& s) {
    g_dread.clear(); static const float ROOM[DREADS] = { 52, 42, 40, 42, 26, 38, 46, 30 };
    for (int z = 0; z < ZONES; z++) { int n[8]; float share = g_isles ? g_inside[z].size() * (float)(INSTEP * INSTEP) / (WW0 * ZONE_H) * 1.3f : 1; for (int i = 0; i < 8; i++) n[i] = (int)(HORROR[z][i] * share + .5f); if (g_isles && g_inside[z].empty()) continue; int py = 0;
        auto X = [&] { if (g_isles) { const Pt& p = g_inside[z][xrand(s) % g_inside[z].size()]; py = (int)p.y; return (int)p.x; } return (int)frange(s, 20, WW - 20.f); }; auto Y = [&] { if (g_isles) return py; return (int)frange(s, ZONE_TOP + z * ZONE_H - (z ? 0 : 90.f), (float)ZONE_TOP + (z + 1) * ZONE_H); };
        // several things in a heap rather than one by one all over
        auto heap = [&](int count, auto f) { while (count > 0) { int x = X(), y = Y(), k = 1 + xrand(s) % 7; for (int i = 0; i < k && count > 0; i++, count--) f(x + (int)frange(s, -34, 34), y + (int)frange(s, -20, 20)); } };
        for (int i = 0; i < n[6]; i++) { int x = X(), y = Y(); float r = frange(s, 20, 44); face(x, y, r, frange(s, -.5f, .5f), false); g_dread.push_back({ -1, (float)x, (float)y, r * .9f }); }
        for (int k = 0; k < DREADS; k++) for (int i = 0; i < (int)(DREAD[z][k] * share * (g_isles ? 1.6f : 1) + .5f); i++) for (int t = 0; t < 30; t++) {
            int x = X(), y = Y(); bool ok = !g_hard.get(x, y) && (g_isles ? roomy(x, y, ROOM[k] * .72f) : y > g_surf[x] + ROOM[k] * .7f); for (auto& o : g_dread) if (ok && fabsf(o.y - y) < 130) { float dx = (float)gapX((int)o.x, x), dy = o.y - y; if (sqrtf(dx * dx + dy * dy) < o.r + ROOM[k]) ok = false; } if (!ok) continue; g_dread.push_back({ k, (float)x, (float)y, ROOM[k] });
            if (k == 0) choir(x, y, s); else if (k == 1) bury(deadOne(SCREAMS, GRIPS, s), x, y - 14, frange(s, -.45f, .45f), xrand(s) & 1, 5, 50, true); else if (k == 2) grasping(x, y, s); else if (k == 3) eyeMass(x, y, frange(s, 32, 50), frange(s, 11, 18), 12 + xrand(s) % 22, s);
            else if (k == 4) { float a = frange(s, 12, 24); gullet(x, y, a, a * frange(s, .55f, 1), frange(s, 0, PI), s); } else if (k == 5) bury(deadOne(SCREAMS + GRIPS + REACHES, HUSKS, s), x, y, frange(s, -.7f, .7f), xrand(s) & 1, 5, 52, false); else if (k == 6) seraph(x, y, s); else entrails((float)x, (float)y, frange(s, 3.2f, 6.2f), frange(s, 150, 330), s);
            break;
        }
        for (int i = 0; i < n[7]; i++) { int x = X(), y = Y(); float a = z == 8 ? frange(s, -1.1f, -.5f) : frange(s, 0, TAU); tendril((float)x, (float)y, a, frange(s, 50, 150), z == 6 ? 1.2f : frange(s, .9f, 2.6f), z == 5 ? 4 : z == 8 ? 3 : 2, z == 6 ? .35f : .8f, z == 5 ? 3 : 1, s); }
        for (int i = 0; i < n[0]; i++) { int x = X(), y = Y(); tendril((float)x, (float)y, PI / 2 + frange(s, -.8f, .8f), frange(s, 40, 130), frange(s, .8f, 2.8f), 2, 1, 2, s); }
        heap(n[1], [&](int x, int y) { oldBone((float)x, (float)y, frange(s, 0, TAU), frange(s, 3, 13), frange(s, .8f, 1.7f), z == 3 ? 3 + (xrand(s) & 1) : 3); });
        heap(n[2], [&](int x, int y) { lostSkull(x, y, (int)(xrand(s) % SKULLS)); });
        heap(n[3], [&](int x, int y) { burrow(x, y, frange(s, 1.2f, z == 7 ? 5.5f : 3.6f), z == 2 && !(xrand(s) & 3), s); });
        for (int i = 0; i < n[4]; i++) { int x = X(), y = Y(); float a = frange(s, 7, 14); gullet(x, y, a, a * frange(s, .4f, .9f), frange(s, -.6f, .6f), s); }
        heap(n[5], [&](int x, int y) { float r = frange(s, 3, 7.5f); eyeMass(x, y, r * 1.9f, r, 1, s); });
    }
}
static void hauntCaves() {   // something huge looks out of the back wall of every cave
    uint32_t s = g_mapSeed * 7919u + 13 | 1; for (int i = 0; i < 6; i++) xrand(s);
    for (auto& c : g_caves) for (size_t i = xrand(s) & 1; i < c.d.size(); i += 2) { auto& d = c.d[i]; float r = d.r * frange(s, .50f, .66f), a = frange(s, -.4f, .4f); if (xrand(s) & 1) face((int)d.x, (int)(d.y - d.r * .1f), r * 1.5f, a, true); else wallSkull((int)d.x, (int)(d.y - d.r * .2f), r, a); }
}
