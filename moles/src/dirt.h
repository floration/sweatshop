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
    static bool made = false; if (made) return; made = true;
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
static inline float relief(const Soil& s, int x, int y) {
    int b = g_cloud[(y + 517) & DM][(x + 211) & DM] - 128, wx = x + b / 14 + (int)(y * s.slant), wy = y - b / 11, u = (int)floorf(wx * s.sx), v = (int)floorf(wy * s.sy);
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
static int rockShade(int x, int y) {   // broken plates, each tilted its own way
    int wx = x * 3 / 4, h = g_slab[y & DM][wx & DM]; float v = .50f + ((g_slabId[y & DM][wx & DM] & 7) - 3.5f) * .045f + (g_cloud[(y * 2) & DM][(x * 2 + 300) & DM] - 128) / 700.f + tclamp((h - g_slab[(y - 2) & DM][((x - 2) * 3 / 4) & DM]) / 420.f, -.3f, .3f);
    if (h < 34) return 0; if ((hash2(x + 7, y) & 31) == 0) v -= .2f; if (g_crack[(y * 2) & DM][(x * 2) & DM] < 9) v -= .3f; return tclamp((int)floorf(v * 5 + rough(x, y)), 1, 4);
}
static u32 packedB(int x, int y) { return TK(tclamp(dirtShade(ZONES, x, y), 1, 4)); }

// ---- buried in it ----
static void put(int x, int y, int k) { if (x < 1 || y < 1 || x >= WW - 1 || y >= WH - 1 || y < g_surf[x] + 7) return; int l = g_lay[y][x]; if (l < L_DEEP || l >= L_DEEP + ZONES || g_hard.get(x, y)) return; g_col[y][x] = TK(tclamp(k, 0, 7)); }
struct Pt { float x, y, r; };
static void tube(const std::vector<Pt>& p, int base) {   // a round thing along a line, with a black rim
    for (int pass = 0; pass < 2; pass++) for (auto& q : p) { float r = q.r + (pass ? 0 : 1.1f); int R = (int)ceilf(r); int cx = (int)floorf(q.x), cy = (int)floorf(q.y);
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
static void maw(int x, int y, float w, float h, float tilt, uint32_t& s) {   // a mouth in the wall, all teeth
    for (int i = (int)-w - 3; i <= (int)w + 3; i++) { float u = i / w, in = 1 - u * u, half = in > 0 ? h * sqrtf(in) : 0; int cy = y + (int)floorf(i * tilt + sinf(u * 3) * 1.5f), H1 = (int)half;
        for (int j = -H1 - 3; j <= H1 + 3; j++) { int e = abs(j) - H1; if (in <= 0 && abs(j) > 1) continue; put(x + i, cy + j, e > 1 ? (in > .15f && !(hash2(x + i, y + j) & 1) ? 3 : 2) : e > 0 ? 1 : 0); }
    }
    for (int side = -1; side <= 1; side += 2) for (float i = -w * .86f; i < w * .86f;) { int tw = 2 + (int)(xrand(s) % 2); float u = i / w, half = h * sqrtf(1 - u * u); int cy = y + (int)floorf(i * tilt + sinf(u * 3) * 1.5f), tl = (int)(half * frange(s, .45f, .95f)) + 1; if (xrand(s) % 7) for (int t = 0; t < tl; t++) for (int q = 0; q < tw - (t > tl * 2 / 3); q++) put(x + (int)i + q, cy + side * ((int)half - t), t == 0 ? 2 : q ? 4 : 5); i += tw + 1; }
}
static void eye(int x, int y, float r, uint32_t& s) {   // half open, veined, looking somewhere
    float lx = frange(s, -.35f, .35f) * r, ly = frange(s, -.1f, .3f) * r; int R = (int)r + 3;
    for (int j = -R; j <= R; j++) for (int i = -R - 2; i <= R + 2; i++) { float u = i / (r * 1.35f), lid = r * .75f * (1 - u * u), d = sqrtf((i - lx) * (i - lx) + (j - ly) * (j - ly)); if (fabsf(u) > 1.15f) continue;
        if (j > -lid * .7f && j < lid) put(x + i, y + j, d < r * .22f ? 0 : d < r * .5f ? 2 : (hash2(x + i, (y + j) / 2) & 7) == 0 ? 3 : i + j > r * .7f ? 4 : 6); else if (j > -lid * .7f - 2.5f && j < lid + 2) put(x + i, y + j, j < 0 ? (j > -lid * .7f - 1.2f ? 0 : 3) : 1); }
}
// A face pushed up from below: sockets, a nose, a mouth pulled open. It has no edge, it fades back into the dirt
static void face(int x, int y, float r, float ang, bool wall) {
    uint32_t h = hash2(x, y); float ew = .85f + (h & 7) * .05f, ey = .75f + (h >> 3 & 7) * .07f, mh = .55f + (h >> 6 & 7) * .09f, mx = ((h >> 9 & 7) - 3.5f) * .03f, droop = ((h >> 12 & 7) - 3.5f) * .035f;   // no two alike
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
    const Relief& m = g_big[hash2(x, y) % BIGS]; float k = m.size / r, ca = cosf(ang), sa = sinf(ang); int R = (int)(r * 2.3f);
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
        int X = x + i, Y = y + j; if (X < 0 || Y < 0 || X >= WW || Y >= WH || !g_back.get(X, Y)) continue; float u = (i * ca + j * sa) * k + m.cx, v = (-i * sa + j * ca) * k + m.cy, a = m.at((int)floorf(u), (int)floorf(v)); if (a < 0) continue;
        g_colBack[Y][X] = TK(a * 1.55f - .06f + (g_cloud[Y & DM][X & DM] - 128) / 420.f > rough(X, Y)); }
}
static void lostSkull(int x, int y, int which) {   // half swallowed by the dirt
    const Relief& r = g_skull[which % SKULLS]; int x0 = x - (int)r.cx, y0 = y - (int)r.cy; for (int p = 0; p < 2; p++) for (int j = -1; j <= r.h; j++) for (int i = -1; i <= r.w; i++) {
        float v = r.at(i, j); int X = x0 + i, Y = y0 + j; if (X < 0 || Y < 0 || g_cloud[(Y * 2) & DM][(X * 2) & DM] < 84) continue; if (v >= 0) { if (p) put(X, Y, relicShade(v, X, Y, 5, .05f, true)); } else if (!p && (r.at(i - 1, j) >= 0 || r.at(i + 1, j) >= 0 || r.at(i, j - 1) >= 0 || r.at(i, j + 1) >= 0)) put(X, Y, 0); }
}

// what every layer hides, by how many of each: roots, bones, skulls, holes, mouths, eyes, faces, sinew
static const short HORROR[ZONES][8] = {
    { 150, 60, 14, 40, 0, 2, 10, 0 }, { 30, 130, 170, 20, 3, 2, 16, 0 }, { 60, 30, 14, 330, 14, 14, 14, 50 }, { 8, 620, 60, 10, 4, 0, 10, 0 }, { 200, 40, 20, 40, 5, 8, 22, 0 },
    { 0, 16, 10, 30, 5, 30, 16, 170 }, { 0, 40, 26, 50, 5, 3, 14, 120 }, { 14, 40, 20, 420, 10, 6, 14, 20 }, { 0, 50, 14, 60, 34, 40, 24, 260 }, { 20, 90, 44, 40, 12, 6, 30, 20 } };
static void buryHorrors(uint32_t& s) {
    for (int z = 0; z < ZONES; z++) { const short* n = HORROR[z]; auto X = [&] { return (int)frange(s, 20, WW - 20.f); }; auto Y = [&] { return (int)frange(s, ZONE_TOP + z * ZONE_H - (z ? 0 : 90.f), (float)ZONE_TOP + (z + 1) * ZONE_H); };
        // several things in a heap rather than one by one all over
        auto heap = [&](int count, auto f) { while (count > 0) { int x = X(), y = Y(), k = 1 + xrand(s) % 7; for (int i = 0; i < k && count > 0; i++, count--) f(x + (int)frange(s, -34, 34), y + (int)frange(s, -20, 20)); } };
        for (int i = 0; i < n[6]; i++) { int x = X(), y = Y(); face(x, y, frange(s, 20, 44), frange(s, -.5f, .5f), false); }
        for (int i = 0; i < n[7]; i++) { int x = X(), y = Y(); float a = z == 8 ? frange(s, -1.1f, -.5f) : frange(s, 0, TAU); tendril((float)x, (float)y, a, frange(s, 50, 150), z == 6 ? 1.2f : frange(s, .9f, 2.6f), z == 5 ? 4 : z == 8 ? 3 : 2, z == 6 ? .35f : .8f, z == 5 ? 3 : 1, s); }
        for (int i = 0; i < n[0]; i++) { int x = X(), y = Y(); tendril((float)x, (float)y, PI / 2 + frange(s, -.8f, .8f), frange(s, 40, 130), frange(s, .8f, 2.8f), 2, 1, 2, s); }
        heap(n[1], [&](int x, int y) { oldBone((float)x, (float)y, frange(s, 0, TAU), frange(s, 3, 13), frange(s, .8f, 1.7f), z == 3 ? 3 + (xrand(s) & 1) : 3); });
        heap(n[2], [&](int x, int y) { lostSkull(x, y, (int)(xrand(s) % SKULLS)); });
        heap(n[3], [&](int x, int y) { burrow(x, y, frange(s, 1.2f, z == 7 ? 5.5f : 3.6f), z == 2 && !(xrand(s) & 3), s); });
        for (int i = 0; i < n[4]; i++) { int x = X(), y = Y(); maw(x, y, frange(s, 9, 24), frange(s, 4, 9), frange(s, -.4f, .4f), s); }
        heap(n[5], [&](int x, int y) { eye(x, y, frange(s, 2.6f, 6), s); });
    }
}
static void hauntCaves() {   // something huge looks out of the back wall of every cave
    uint32_t s = g_mapSeed * 7919u + 13 | 1; for (int i = 0; i < 6; i++) xrand(s);
    for (auto& c : g_caves) for (size_t i = xrand(s) & 1; i < c.d.size(); i += 2) { auto& d = c.d[i]; float r = d.r * frange(s, .50f, .66f), a = frange(s, -.4f, .4f); if (xrand(s) & 1) face((int)d.x, (int)(d.y - d.r * .1f), r * 1.5f, a, true); else wallSkull((int)d.x, (int)(d.y - d.r * .2f), r, a); }
}
