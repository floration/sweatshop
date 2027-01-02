#pragma once
// The second thing soil can be full of (g_isleDeco): instead of a graveyard, something that was alive. Patches of muscle, membrane,
// brain and packed gut show where the dirt has torn open, and in them lie coils, cords, veins, carcasses, maggots and roots.
// It has nothing to do with the color: all of it ends in the eight shades of whatever soil the map is made of.
//   Everything here is a height map (Meat). Tubes and lumps are pressed into it, the higher one wins, and then one light from the upper
//   left goes over all of it, with shadows and dark seams. That is why things lie over and under each other properly.
struct Node { float x, y, z, r, k; }; typedef std::vector<Node> Path;   // k: how much of a tendon a muscle is there
enum { SK_GUT, SK_CORD, SK_VEIN, SK_ROOT, SK_MEAT, SK_GRUB, SK_BONE };
struct Meat {
    int x0 = 0, y0 = 0, w = 0, h = 0; bool wrap = false; std::vector<float> b, z, a; std::vector<signed char> k;   // b: height before the skin; z: with it; a: how light it is; k: the shade in the end, -1 nothing, -2 shadow on the soil
    static constexpr float NONE = -1e6f;
    void size(int X, int Y, int W_, int H_, bool wr = false) { x0 = X; y0 = Y; w = W_; h = H_; wrap = wr; b.assign((size_t)w * h, NONE); z = b; a.assign((size_t)w * h, 0.f); }
    int at(int i, int j) const { if (wrap) return (j & (h - 1)) * w + (i & (w - 1)); return i < 0 || j < 0 || i >= w || j >= h ? -1 : j * w + i; }
    float get(int i, int j, float other) const { int o = at(i, j); return o < 0 || z[o] == NONE ? other : z[o]; }
    void tube(const Path& p, int skin, float alb, float flat = 1, int r0 = 0, int r1 = 1 << 30) {   // r0, r1: only these rows, so that several threads can fill one map
        float s = 0; const float sd = p.empty() ? 0 : fabsf(p[0].x * .37f + p[0].y * .71f); const int n = (int)p.size();
        for (int m = 0; m < n; m++) {
            const Node &q = p[m], &e = p[tmax(m - 1, 0)], &f = p[tmin(m + 1, n - 1)]; float dx = f.x - e.x, dy = f.y - e.y, l = tmax(1e-4f, sqrtf(dx * dx + dy * dy)); dx /= l; dy /= l; if (m) s += sqrtf((q.x - e.x) * (q.x - e.x) + (q.y - e.y) * (q.y - e.y));
            const float r = tmax(q.r, .74f), r2 = r * r; const int R = (int)ceilf(r) + 1, cx = (int)floorf(q.x), cy = (int)floorf(q.y);
            for (int j = -R; j <= R; j++) { int J = cy + j - y0; if (wrap) J &= h - 1; if (J < tmax(r0, 0) || J >= tmin(r1, h)) continue; for (int i = -R; i <= R; i++) {
                float fx = cx + i + .5f - q.x, fy = cy + j + .5f - q.y, d2 = fx * fx + fy * fy; if (d2 >= r2) continue; int o = at(cx + i - x0, J); if (o < 0) continue; float up = q.z + sqrtf(r2 - d2) * flat; if (up <= b[o]) continue;
                b[o] = up; float u = (dx * fy - dy * fx) / r, t = s + dx * fx + dy * fy, c = alb; dress(skin, t, u, r, q.k, sd, up, c); z[o] = up; a[o] = c;
            } }
        }
    }
    static float frac(float v) { return v - floorf(v); }
    static void dress(int skin, float s, float u, float r, float k, float sd, float& up, float& c) {
        switch (skin) {
        case SK_GUT: { float gap = tmax(3.1f, r * .62f), f = frac((s + r * .34f * (1 - u * u) + vnoise(s * .1f + sd, 3, 9) * 3) / gap); if (f * gap < 1.05f) { c *= .50f; up -= .7f; } else up += sinf(f * PI) * r * .10f; c *= .82f + .36f * vnoise(s * .12f + sd, u * 2 + 9, 17); break; }   // ringed, swollen between the rings
        case SK_CORD: { float th = asinf(tclamp(u, -1.f, 1.f)), f = frac((th + s / (r * 1.25f)) / (TAU / 3)); if (f < .17f) { c *= .42f; up -= .8f; } else up += sinf((f - .17f) / .83f * PI) * r * .30f; break; }   // two arteries wound around a vein
        case SK_VEIN: c *= .85f + .3f * vnoise(s * .16f + sd, 5, 23); if (r > 2.6f && u * .5f + vnoise(s * .2f + sd, 9, 24) * .5f > .12f && frac(s / 2.7f + u * .5f) < .40f) c *= .62f; break;   // hatched on one side, as in an old engraving
        case SK_ROOT: { float g = vnoise(u * tmax(2.f, r) + sd, s * .09f, 31); up += (g - .5f) * 1.3f; c *= .55f + .75f * g; if (vnoise(s * .35f + sd, u * 2, 33) > .78f) c *= .6f; break; }
        case SK_MEAT: { float q = u * (r * .17f + 1.1f) + vnoise(s * .05f + sd, u * 2 + 5, 41) * 1.3f, f = frac(q), g = vnoise(floorf(q) * 7.3f + 50, s * .05f + sd, 43); float m = (f < .26f ? .45f : 1.f) * (.66f + .5f * g), t = 1.26f - (f < .2f ? .30f : 0); c *= lerpf(m, t, k); up += (f < .26f ? -.5f : .25f) * (1 - k * .6f); break; }   // fibers, and the pale ends they run into
        case SK_GRUB: if (s < 1.5f) c *= .22f; else if (frac(s / 2.3f) < .38f) { c *= .62f; up -= .3f; } break;
        default: { float g = vnoise(s * .3f + sd, u * 2 + 7, 51); c *= .80f + .36f * g; if (g < .17f) c *= .5f; break; }
        }
    }
    // f(u, v, q, X, Y, height, lightness) says what a lump is made of at a point; u, v: -1..1 along its axes, q: 0 in the middle, 1 on its edge
    template <class F> void lump(float cx, float cy, float rx, float ry, float ang, F f) {
        float ca = cosf(ang), sa = sinf(ang); int R = (int)(tmax(rx, ry) * 1.3f) + 2; for (int Y = (int)cy - R; Y <= (int)cy + R; Y++) for (int X = (int)cx - R; X <= (int)cx + R; X++) {
            int o = at(X - x0, Y - y0); if (o < 0) continue; float i = X + .5f - cx, j = Y + .5f - cy, u = (i * ca + j * sa) / rx, v = (-i * sa + j * ca) / ry, up = NONE, c = 1; if (!f(u, v, u * u + v * v, X, Y, up, c) || up <= b[o]) continue; b[o] = z[o] = up; a[o] = c;
        }
    }
    float light(int i, int j, float wet) const {
        const int o = at(i, j); const float Z = z[o], c = a[o]; auto g = [&](int x, int y) { return get(x, y, Z - 1.6f); }; float l = g(i - 1, j), r = g(i + 1, j), u = g(i, j - 1), d = g(i, j + 1); auto q = [](float v) { return tclamp(v, -1.7f, 1.7f); };
        float nx = -(q(r - Z) + q(Z - l)) * .5f, ny = -(q(d - Z) + q(Z - u)) * .5f, nl = 1 / sqrtf(nx * nx + ny * ny + 1), dif = tmax(0.f, (-.56f * nx - .66f * ny + .5f) * nl), occ = 0, sh = 1;
        static const int DX[8] = { 4, 3, 0, -3, -4, -3, 0, 3 }, DY[8] = { 0, 3, 4, 3, 0, -3, -4, -3 }; for (int k = 0; k < 8; k++) { occ += tclamp(get(i + DX[k], j + DY[k], Z) - Z, 0.f, 9.f) + tclamp(get(i + DX[k] * 2, j + DY[k] * 2, Z) - Z, 0.f, 9.f) * .6f; } occ = sat(occ / 46);
        for (int k = 1; k <= 6; k++) if (get(i - (int)(k * 1.0f + .5f), j - (int)(k * 1.2f + .5f), Z) > Z + k * 1.35f + .9f) { sh = .30f; break; }
        float v = c * (.13f + 1.06f * dif * sh + .07f * tmax(0.f, nx) * nl) * (1 - .62f * occ), s = (-.32f * nx - .38f * ny + .86f) * nl; if (s > .955f && sh == 1 && dif > .74f) v += wet * (s - .955f) / .045f; if (tmax(tmax(l, r), tmax(u, d)) > Z + 2.0f) v *= .36f; return v;
    }
    // cover: how much dirt was washed over it, 0..255
    void shade(int top, int cover, float wet) {
        k.assign((size_t)w * h, -1); for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
            const int X = x0 + i, Y = y0 + j, o = j * w + i; if (z[o] != NONE) { if (g_cloud[(Y * 3 / 2 + 31) & DM][(X * 3 / 2 + 70) & DM] < cover) continue; float v = light(i, j, wet) * (.80f + .4f * g_cloud[(Y * 2 + 9) & DM][(X * 2 + 400) & DM] / 255.f); k[o] = (signed char)tclamp((int)floorf(v * (top + .6f) + rough(X, Y) * .8f), 0, top); continue; }
            int n = 9; for (int e = 1; e <= 4 && n == 9; e++) if (get(i - e, j, NONE) != NONE || get(i, j - e, NONE) != NONE || get(i - e, j - e, NONE) != NONE || (e < 3 && (get(i + e, j, NONE) != NONE || get(i, j + e, NONE) != NONE))) n = e; if (n < 9 && 1.3f - n * .27f > rough(X, Y)) k[o] = n == 1 ? 0 : -2;
        }
    }
    void lay() const { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { int v = k[(size_t)j * w + i]; if (v == -1) continue; put(x0 + i, y0 + j, v >= 0 ? v : groundShade(x0 + i, y0 + j) - 2); } }
};

// ---- what the torn places are made of: four textures, already lit ----
enum { T_MUSCLE, T_WEB, T_FOLD, T_GUTS, TILES }; static std::vector<u8> g_tile[TILES]; static std::vector<u8> g_foldH;   // DT x DT each, but the folds of the brain are FD x FD, and their height is kept for the lumps
static const int FD = 512; static const char* const DECO_NAME[2] = { "Bones", "Flesh" };
static float wrapNoise2(float x, float y, int nx, int ny, uint32_t seed) {   // wrapNoise with a different number of cells each way
    int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); auto h = [&](int a, int b) { return (hash2(((a % nx + nx) % nx) + (int)seed * 131, ((b % ny + ny) % ny) - (int)seed * 57) & 0xFFFF) / 65535.f; };
    return lerpf(lerpf(h(ix, iy), h(ix + 1, iy), fx), lerpf(h(ix, iy + 1), h(ix + 1, iy + 1), fx), fy);
}
static void boxBlur(std::vector<float>& v, int n, int r) {   // both ways, around the edges
    std::vector<float> t((size_t)n * n); for (int pass = 0; pass < 2; pass++) { par(16, [&](int part) { for (int y = part * n / 16; y < (part + 1) * n / 16; y++) { float s = 0; for (int x = -r; x <= r; x++) s += v[y * n + (x & (n - 1))]; for (int x = 0; x < n; x++) { t[x * n + y] = s / (2 * r + 1); s += v[y * n + ((x + r + 1) & (n - 1))] - v[y * n + ((x - r) & (n - 1))]; } } }); v.swap(t); }
}
static Path worm(uint32_t& s, float x, float y, float r) {   // one short fat coil
    Path p; float a = frange(s, 0, TAU), side = xrand(s) & 1 ? 1.f : -1.f, len = r * frange(s, 5, 15), c0 = frange(s, .1f, .9f) / r, c1 = frange(s, -.2f, .75f) / r, z = frange(s, 0, 13), tip = frange(s, .35f, .95f);
    for (float t = 0; t < len; t += .8f) { float u = t / len; a += side * lerpf(c0, c1, u) * .8f; x += cosf(a) * .8f; y += sinf(a) * .8f; p.push_back({ x, y, z + u * r * .9f, r * lerpf(1, tip, u) * sqrtf(sat(tmin(t, len - t) / r + .25f)), 0 }); } return p;
}
static void makeFlesh() {
    if (!g_tile[0].empty() || g_headless) return; makeDirt(); for (auto& t : g_tile) t.assign(DT * DT, 0); Meat m;
    auto bake = [&](int id, float gain) { par(32, [&](int part) { for (int y = part * (m.h / 32); y < (part + 1) * (m.h / 32); y++) for (int x = 0; x < m.w; x++) g_tile[id][y * m.w + x] = (u8)(tclamp(m.light(x, y, .30f) * gain, 0.f, 1.25f) * 200); }); };
    // muscle: bundles of fibers that flow around each other
    m.size(0, 0, DT, DT, true); par(32, [&](int part) { for (int y = part * 32; y < part * 32 + 32; y++) for (int x = 0; x < DT; x++) {
        // fibers are the lines of equal height of a hilly field. Where it is flat they would get far apart, so there every bundle splits in two
        auto field = [](float x, float y) { return (wrapNoise2(x / 170.67f, y / 170.67f, 6, 6, 71) * .88f + wrapNoise2(x / 78.77f, y / 78.77f, 13, 13, 72) * .12f) * 46; }; float P = field((float)x, (float)y), gx = field(x + 1.f, (float)y) - P, gy = field((float)x, y + 1.f) - P, n = tclamp(floorf(log2f(.155f / tmax(1e-4f, sqrtf(gx * gx + gy * gy)))), -2.f, 4.f);
        float ph = P * exp2f(n), f = ph - floorf(ph), slow = sat((wrapNoise2(x / 32.f, y / 32.f, 32, 32, 73) - .5f) * 2 + .5f); auto line = [&](float v, uint32_t k) { return lerpf(wrapNoise2(v, 0, 1 << 14, 2, k), wrapNoise2(v, 0, 1 << 14, 2, k + 1), slow); }; float fine = sat((line(ph * 4.3f, 75) - .5f) * 1.8f + .5f), fat = line(ph * 1.0f, 78); int o = y * DT + x;
        m.z[o] = 5.0f * sqrtf(sat(f * (1 - f) * 4)) + fine * 2.2f; m.a[o] = (f < .07f || f > .93f ? .26f : .40f + .62f * fine) * (1 + .55f * sat((fat - .62f) * 3.5f));
    } }); bake(T_MUSCLE, 1);
    // membrane: strands with holes between them, and smaller holes in some of the strands
    m.size(0, 0, DT, DT, true); par(32, [&](int part) { for (int y = part * 32; y < part * 32 + 32; y++) for (int x = 0; x < DT; x++) {
        float w1 = g_cloud[y][x] / 255.f - .5f, w2 = g_cloud[(y + 333) & DM][(x + 177) & DM] / 255.f - .5f, s1 = wrapNoise2(x / 128.f, y / 128.f, 8, 8, 81) - .5f;
        auto cell = [&](int nx, int ny, float warp, int seed, int& id) { float u = (x + w1 * warp + s1 * 120) * nx / DT, v = (y + w2 * warp) * ny / DT, a = 9, b = 9; int iu = (int)floorf(u), iv = (int)floorf(v); id = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { uint32_t h = hash2((iu + i + nx * 4) % nx + seed, (iv + j + ny * 4) % ny); float dx = iu + i + .1f + (h & 255) / 320.f - u, dy = iv + j + .1f + (h >> 8 & 255) / 320.f - v, d = sqrtf(dx * dx + dy * dy); if (d < a) { b = a; a = d; id = h >> 16 & 255; } else if (d < b) b = d; } return b - a; };
        int id, id2; float e = cell(40, 27, 26, 300, id) * 19, e2 = cell(104, 84, 14, 800, id2) * 7.5f, depth = tmax(0.f, e - 4.2f) * (id < 150 ? 1.f : .16f); if (depth < 1.0f && id2 < 130) depth = tmax(depth, tmax(0.f, e2 - 2.6f) * 1.3f); int o = y * DT + x; float hatch = wrapNoise2(x * 340.f / DT, y * 60.f / DT, 340, 60, 83);   // stretched over the holes, which are smooth on the inside and black at the bottom
        m.z[o] = 9 - 9 * (1 - expf(-depth * .30f)) + (1 - sat(e / 4.2f)) * 2.6f + hatch * .8f; m.a[o] = tmax(.05f, .96f - depth * .145f) * (.68f + .5f * hatch);
    } }); bake(T_WEB, 1);
    // brain: noise that is blurred and sharpened until it folds by itself
    { std::vector<float> v((size_t)FD * FD), n, f; uint32_t s = 12345; for (auto& q : v) q = frand(s) * 2 - 1; for (int i = 0; i < 26; i++) { n = v; boxBlur(n, FD, 1); boxBlur(n, FD, 1); f = n; boxBlur(f, FD, 3); boxBlur(f, FD, 3); for (size_t k = 0; k < v.size(); k++) v[k] = tclamp((n[k] - f[k]) * 5.5f + .24f, -1.f, 1.f); }
      boxBlur(v, FD, 1); g_foldH.resize((size_t)FD * FD); m.size(0, 0, FD, FD, true); for (size_t k = 0; k < v.size(); k++) { float q = sqrtf(sat(v[k] * .5f + .56f)); g_foldH[k] = (u8)(q * 255); m.z[k] = q * 5.2f; m.a[k] = .12f + .84f * sat((q - .30f) * 2.0f); } bake(T_FOLD, 1); }
    // packed gut
    { m.size(0, 0, DT, DT, true); std::vector<Path> all; uint32_t s = 777; for (int i = 0; i < 6800; i++) { float x = frange(s, 0, (float)DT), y = frange(s, 0, (float)DT), r = frange(s, 3.2f, 5.2f) + (xrand(s) % 5 == 0 ? 2.6f : 0); all.push_back(worm(s, x, y, r)); } par(16, [&](int part) { for (auto& p : all) m.tube(p, SK_GUT, 1.06f, 1, part * 64, part * 64 + 64); }); for (size_t k = 0; k < m.z.size(); k++) if (m.z[k] == Meat::NONE) { m.z[k] = -3; m.a[k] = .05f; } bake(T_GUTS, 1); }
}
static void useDeco(int d) { g_isleDeco = d; if (d) makeFlesh(); }
// The shade of a pixel where the dirt is open, or -1 where it isn't. Called by dirtShade
static int fleshAt(int x, int y, bool wall) {
    float torn = (g_cloud[(y * 3 + 210) & DM][(x * 3 + 50) & DM] - 128) * .16f + (g_cloud[(y + 90) & DM][(x + 610) & DM] - 128) * .22f, a = g_cloud[(y / 3 + 130) & DM][(x / 4 + 330) & DM] + torn - 108; if (a < 0) return -1; if (a < 4 && !wall) return 0;
    float b = g_cloud[(y / 3 + 700) & DM][(x / 4 + 520) & DM] + torn * .8f; static const float EDGE[3] = { 112, 137, 158 }; int t = b < EDGE[0] ? T_MUSCLE : b < EDGE[1] ? T_WEB : b < EDGE[2] ? T_GUTS : T_FOLD; float seam = 99; for (float e : EDGE) seam = tmin(seam, fabsf(b - e));
    float v = (t == T_FOLD ? g_tile[t][(y & (FD - 1)) * FD + (x & (FD - 1))] : g_tile[t][(y & DM) * DT + (x & DM)]) / 200.f; v *= .62f + .58f * g_cloud[(y / 2 + 800) & DM][(x / 2 + 90) & DM] / 255.f; if (a < 16) v *= .45f + a * .034f; if (seam < 4) v *= .35f + seam * .16f;
    if (wall) return v * 1.5f - .34f > rough(x, y); if ((hash2(x + 7, y + 31) & 63) == 0) v -= .15f; return tclamp((int)floorf(v * 4.7f + rough(x, y) * .8f), 0, 4);
}

// ---- what lies in it ----
static Path wander(uint32_t& s, float x, float y, float a, float len, float r0, float r1, float curl, float home = 0, float z = 0, float rise = .05f) {   // home: how far it may get away from where it began
    Path p; float c = 0, hx0 = x, hy0 = y; for (float t = 0; t < len; t += .7f) { c = c * .965f + frange(s, -.03f, .03f) * curl; a += tclamp(c, -.17f, .17f); if (home > 0) { float hx = hx0 - x, hy = hy0 - y; if (hx * hx + hy * hy > home * home) a += .075f * (cosf(a) * hy - sinf(a) * hx > 0 ? 1 : -1); } x += cosf(a) * .7f; y += sinf(a) * .7f; p.push_back({ x, y, z + t * rise, lerpf(r0, r1, t / len), 0 }); } return p;
}
static void tree(Meat& m, uint32_t& s, float x, float y, float a, float len, float r, float z, int depth, int skin, float alb) {   // veins and roots: every branch may branch again
    Path p = wander(s, x, y, a, len, r, tmax(r * .3f, .6f), skin == SK_ROOT ? 1.3f : .9f, 0, z, 0); int n = depth > 0 ? 2 + xrand(s) % 3 : 0; for (int i = 0; i < n && p.size() > 12; i++) { size_t at = p.size() / 6 + xrand(s) % (p.size() * 3 / 4); const Node& q = p[at]; const Node& e = p[at - 1]; tree(m, s, q.x, q.y, atan2f(q.y - e.y, q.x - e.x) + frange(s, .35f, 1.15f) * (xrand(s) & 1 ? 1 : -1), len * frange(s, .35f, .7f), q.r * .78f, z - .3f, depth - 1, skin, alb); } m.tube(p, skin, alb);
}
static void muscle(Meat& m, uint32_t& s, float x, float y, float a, float len, float r, float z, float alb, float bow = 0) {   // a spindle between two tendons
    Path p; float l0 = frange(s, .12f, .24f), l1 = 1 - frange(s, .12f, .24f); for (float t = 0; t < len; t += .7f) { float u = t / len, e = a + bow * (u - .5f); x += cosf(e) * .7f; y += sinf(e) * .7f; p.push_back({ x, y, z, tmax(1.3f, r * powf(tmax(0.f, sinf(u * PI)), .85f)), sat((l0 - u) * 9 + .5f) + sat((u - l1) * 9 + .5f) }); } m.tube(p, SK_MEAT, alb, .62f);
}
static inline float dist2(float dx, float dy) { return dx * dx + dy * dy; }
static void ball3(Meat& m, float x, float y, float r, float z, float c, float bumps, float sd) { m.lump(x, y, r, r, 0, [&](float u, float v, float q, int X, int Y, float& up, float& a) { if (q > 1) return false; float n = bumps > 0 ? vnoise(X * .62f + sd, Y * .62f + sd, 61) - .5f : 0; up = z + sqrtf(1 - q) * r + n * bumps * 2; a = c * (1 + n * bumps); return true; }); }
// a pit with a ragged edge that something else lies in
static void pit(Meat& m, float x, float y, float rx, float ry, float ang, float deep, float sd) { m.lump(x, y, rx, ry, ang, [&](float u, float v, float q, int X, int Y, float& up, float& a) { float an = atan2f(v, u), e = sqrtf(q) * (1.1f - .36f * vnoise(cosf(an) * 2.2f + 20 + sd, sinf(an) * 2.2f + 20, 62)); if (e > 1) return false; float in = sat((1 - e) * 4.5f); up = -deep * in; a = in < .55f ? .62f : .17f; return true; }); }
static void vertebra(Meat& m, float x, float y, float a, float k, float z) {   // a: which way the spine runs; the body, two wings with a knob each, and the thorn in the middle
    float c = cosf(a), n = sinf(a); for (int e = -1; e <= 1; e += 2) { Path p; for (float t = 0; t <= 1; t += .07f) { float o = e * lerpf(2.5f, 8.4f, t) * k, l = (-1.6f * t) * k; p.push_back({ x + c * l - n * o, y + n * l + c * o, z + 1 + t, (1.1f + (t > .7f ? .8f : 0) + (t < .2f ? .5f : 0)) * k, 0 }); } m.tube(p, SK_BONE, 1.0f); }
    m.lump(x, y, 2.9f * k, 4.5f * k, a, [&](float u, float v, float q, int, int, float& up, float& b) { if (u * u * u * u + v * v > 1) return false; up = z + 3.4f * k * sqrtf(1 - v * v) + fabsf(u) * .9f; b = fabsf(u) > .80f ? .45f : .98f; return true; }); ball3(m, x - c * .6f * k, y - n * .6f * k, 1.35f * k, z + 3.6f * k, 1.1f, 0, 0);
}
static void spine(Meat& m, const Path& p, float k, float z) { float s = 99; for (size_t i = 1; i < p.size(); i++) { s += .7f; if (s < 6.6f * k) continue; s = 0; vertebra(m, p[i].x, p[i].y, atan2f(p[i].y - p[i - 1].y, p[i].x - p[i - 1].x), k, z); } }

enum { F_GUTS, F_BRAIN, F_MUSCLE, F_CARCASS, F_MAGGOTS, F_EGGS, F_VESSEL, F_CORD, F_SPINE, F_BIG, F_VEINS = F_BIG, F_ROOTS, F_LYMPH, F_GRUBS, F_KINDS };
struct Organ { int kind; float x, y, a; uint32_t s; };
static const float F_ROOM[F_BIG] = { 42, 40, 44, 60, 28, 26, 36, 40, 38 };
static void grub(Meat& m, uint32_t& s, float x, float y, float z) { float a = frange(s, 0, TAU), c = frange(s, -.34f, .34f), l = frange(s, 6.5f, 11), r = frange(s, 1.5f, 2.3f); Path p; for (float t = 0; t < l; t += .6f) { a += c * .6f; x += cosf(a) * .6f; y += sinf(a) * .6f; p.push_back({ x, y, z, r * sqrtf(sat(tmin(t + .6f, l - t) / 3.2f + .18f)), 0 }); } m.tube(p, SK_GRUB, 1.22f); }
static void grow(const Organ& g, Meat& m) {
    uint32_t s = g.s | 1; for (int i = 0; i < 4; i++) xrand(s); const float x = g.x, y = g.y, sd = (g.s & 1023) * .1f; const int R = g.kind == F_CORD || g.kind == F_ROOTS || g.kind == F_VEINS || g.kind == F_LYMPH ? 120 : g.kind == F_CARCASS ? 105 : g.kind == F_GRUBS ? 26 : 90;
    m.size((int)x - R, (int)y - R, 2 * R, 2 * R); int cover = 46; float wet = .34f; const float ca = cosf(g.a), sa = sinf(g.a);
    switch (g.kind) {
    case F_GUTS: {   // a belly that has come open: the thin gut in loops, the thick one around it, and a piece that hangs out
        float r = frange(s, 3.6f, 5.0f); pit(m, x, y, r * 7.5f, r * 6.2f, g.a, 6, sd); Path big = wander(s, x - r * 5, y + r * 3, -PI / 2 + frange(s, -.3f, .3f), r * 26, r * 1.45f, r * 1.25f, .5f, r * 5.5f, -3, .03f); m.tube(big, SK_GUT, .74f); m.tube(wander(s, x, y, frange(s, 0, TAU), r * frange(s, 46, 74), r, r * .85f, 1.5f, r * 4.2f, 0, .045f), SK_GUT, .96f);
        m.tube(wander(s, x + frange(s, -8, 8), y + r * 4, PI / 2 + frange(s, -.5f, .5f), frange(s, 30, 70), r * .95f, r * .6f, 1.6f, 0, 8, .05f), SK_GUT, .92f); for (int i = 0; i < 3; i++) tree(m, s, x + frange(s, -16, 16), y + frange(s, -14, 14), frange(s, 0, TAU), frange(s, 24, 44), 1.1f, 17, 1, SK_VEIN, .55f); break; }
    case F_BRAIN: {   // two halves, the small brain under them, and the cord with its nerves hanging down
        float r = frange(s, 21, 33), q0 = frange(s, .72f, .86f); int ox = xrand(s) % FD, oy = xrand(s) % FD; float e = g.a * .5f; float cx = x + sinf(e) * -r, cy = y + cosf(e) * r * q0; Path cord = wander(s, cx - (cx - x) * .2f, cy - (cy - y) * .2f, PI / 2 + e * -1.f, frange(s, 46, 84), 3.0f, 1.4f, .55f, 0, 0, 0);
        for (size_t i = 10; i + 4 < cord.size(); i += 6) for (int k = -1; k <= 1; k += 2) { float d = atan2f(cord[i].y - cord[i - 1].y, cord[i].x - cord[i - 1].x); m.tube(wander(s, cord[i].x, cord[i].y, d + k * frange(s, .5f, 1.0f), frange(s, 12, 34) , .95f, .6f, 1.2f, 0, -1, 0), SK_VEIN, .78f); } m.tube(cord, SK_GUT, .95f);
        m.lump(x - sinf(e) * r * .72f, y + cosf(e) * r * q0 * .74f, r * .58f, r * .36f, e, [&](float u, float v, float q, int X, int Y, float& up, float& a) { if (q > 1) return false; float f = sinf((v * 1.1f + u * u * .35f) * r * .36f * 2.3f); up = 1 + sqrtf(1 - q) * 6 + f * .8f; a = f < -.35f ? .36f : .80f; return true; });
        m.lump(x, y, r, r * q0, e, [&](float u, float v, float q, int X, int Y, float& up, float& a) { float n = vnoise(u * 2.3f + 20 + sd, v * 2.3f + 20, 63) - .5f; q *= 1 - n * .42f; if (q > 1) return false; float gap = u - .05f * sinf(v * 5 + sd), half_ = sat(fabsf(gap) * 3.1f); float d = sqrtf(1 - q), ux = asinf(tclamp(u, -1.f, 1.f)) * r * 1.02f, vy = asinf(tclamp(v, -1.f, 1.f)) * r * q0 * 1.02f; float f = g_foldH[(((int)floorf(vy) + oy) & (FD - 1)) * FD + (((int)floorf(ux) + ox) & (FD - 1))] / 255.f; up = 4 + d * r * .42f * (.62f + .38f * half_) + f * 4.2f; a = .30f + .78f * sat(f * 1.35f); if (fabsf(gap) * r < 1.3f) { up -= 4; a = .1f; } return true; });
        for (int i = 0; i < 4; i++) { float an = frange(s, 0, TAU); tree(m, s, x + cosf(an) * r * .7f, y + sinf(an) * r * .6f, an + PI + frange(s, -.8f, .8f), r * .9f, 1.0f, r * .42f + 9, 1, SK_VEIN, .42f); } cover = 34; wet = .42f; break; }
    case F_MUSCLE: {   // layers: deep ones that run across, and over them some that come together in one tendon
        float len = frange(s, 74, 112), across = g.a + frange(s, .8f, 1.5f) * (xrand(s) & 1 ? 1 : -1); for (int i = 0; i < 3; i++) { float o = (i - 1) * 13 + frange(s, -3, 3), l = len * frange(s, .7f, .9f); muscle(m, s, x - cosf(across) * l * .5f - sinf(across) * o, y - sinf(across) * l * .5f + cosf(across) * o, across + frange(s, -.15f, .15f), l, frange(s, 7, 10), -4, .66f, frange(s, -.3f, .3f)); }
        int n = 4 + xrand(s) % 3; float fan = frange(s, .35f, .75f), bow = frange(s, -.9f, .9f); len *= 1.3f; for (int i = 0; i < n; i++) { float u = i / (n - 1.f) - .5f + frange(s, -.1f, .1f), r = frange(s, 4.5f, 8.5f), slip = frange(s, -14, 14); float ox = x - ca * (len * .5f - slip) - sa * u * 17, oy = y - sa * (len * .5f - slip) + ca * u * 17; muscle(m, s, ox, oy, g.a, len * frange(s, .74f, 1.0f), r, 1 + (i * 5 % n) * 1.3f, frange(s, .80f, 1.02f), bow - 2 * u * fan); } cover = 78;
        tree(m, s, x - ca * 30, y - sa * 30, g.a + .2f, len * .7f, 1.5f, 19, 2, SK_VEIN, .92f); break; }
    case F_CARCASS: {   // somebody, opened from the neck to the hips
        const float k = frange(s, .82f, 1.08f), bend = frange(s, -5, 5); auto P = [&](float u, float v, float z, float r, float t = 0) { u += bend * sinf(v * .035f); return Node{ x + (u * ca - v * sa) * k, y + (u * sa + v * ca) * k, z, r * k, t }; };
        for (int e = -1; e <= 1; e += 2) {   // shoulders, arms that end somewhere, and what is left of the legs
            Node o = P(e * 15.f, -36, 0, 0), h = P(e * 8.f, 40, 0, 0); float arm = g.a + PI / 2 - e * frange(s, .35f, 1.2f); muscle(m, s, o.x, o.y, arm, 44 * k, 6.5f * k, -1, .80f, e * -.5f); muscle(m, s, o.x, o.y, arm - e * .22f, 38 * k, 5.2f * k, 1, .9f, e * -.4f); Path bone = wander(s, o.x + cosf(arm) * 34 * k, o.y + sinf(arm) * 34 * k, arm + e * .3f, 30 * k, 2.0f * k, 1.7f * k, .2f, 0, -1, 0); m.tube(bone, SK_BONE, .92f);
            float leg = g.a + PI / 2 - e * frange(s, .05f, .4f); muscle(m, s, h.x, h.y, leg, 52 * k, 8.5f * k, -2, .78f, e * .3f); muscle(m, s, h.x, h.y, leg + e * .16f, 46 * k, 6.f * k, 0, .9f, e * .2f); { Path n; for (float t = 0; t <= 1; t += .03f) n.push_back(P(e * lerpf(3, 11, t), lerpf(-58, -37, t), 1, 3.4f - 1.2f * sinf(t * PI), t > .8f || t < .15f ? 1.f : 0)); m.tube(n, SK_MEAT, .9f, .8f); } }
        { Node c = P(0, 0, 0, 0); m.lump(c.x, c.y, 29 * k, 47 * k, g.a, [&](float u, float v, float q, int X, int Y, float& up, float& a) { float an = atan2f(v, u), e = sqrtf(q) * (1.08f - .30f * vnoise(cosf(an) * 2.6f + 20 + sd, sinf(an) * 2.6f + 20, 64)) + (vnoise(cosf(an) * 11 + 40 + sd, sinf(an) * 11 + 40, 69) - .5f) * .17f; if (e > 1) return false; if (e < .76f) { up = -7; a = .14f; return true; } float f = vnoise(an * 15 + 60, e * 5, 65); up = 2.5f * sinf((e - .76f) / .24f * PI) + f * 2.4f; a = f < .34f ? .30f : .30f + .62f * f; return true; }); }   // the skin is laid back in folds
        { Path p; for (float v = -56; v <= 42; v += .7f) p.push_back(P(0, v, 0, 1)); spine(m, p, .80f * k, -5); }
        for (int e = -1; e <= 1; e += 2) { Node l = P(e * 10.5f, -18, 0, 0); m.lump(l.x, l.y, 8.4f * k, 15 * k, g.a + e * .12f, [&](float, float, float q, int X, int Y, float& up, float& a) { if (q > 1) return false; float n = vnoise(X * .45f + sd, Y * .45f, 66); up = -5 + sqrtf(1 - q) * 6 + n * 1.5f; a = n < .3f ? .26f : .58f; return true; }); }   // lungs
        { Node c = P(3, -12, 0, 0); ball3(m, c.x, c.y, 6.2f * k, -1, .82f, .5f, sd); tree(m, s, c.x, c.y - 4, g.a - PI / 2, 20, 2.0f, 4, 1, SK_VEIN, .9f); c = P(0, 23, 0, 0); m.tube(wander(s, c.x, c.y, frange(s, 0, TAU), 230 * k, 3.5f * k, 3.0f * k, 1.5f, 12 * k, -4, .04f), SK_GUT, .95f); m.tube(wander(s, c.x, c.y + 8, g.a + PI / 2 + frange(s, -1.3f, 1.3f), 64, 3.3f * k, 2.4f * k, 1.4f, 0, 6, .03f), SK_GUT, .92f); }
        for (int i = 0; i < 8; i++) for (int e = -1; e <= 1; e += 2) { float v = -39 + i * 6.6f, w = 21 * (.60f + .42f * sinf((i + 1.2f) / 8.6f * PI)), end = xrand(s) % 3 == 0 ? frange(s, .25f, .6f) : frange(s, .70f, .97f), off = frange(s, -1.3f, 1.3f), sag = frange(s, 8, 15); Path p; for (float t = 0; t < end; t += .02f) p.push_back(P(e * (3 + w * sinf(t * 2.35f)), v - 3 * sinf(t * 1.6f) + sag * t * t + off * t * 2, 2 + 11 * sinf(t * 2.2f), lerpf(1.75f, 1.15f, t))); m.tube(p, SK_BONE, .96f);
            if (i % 2 == 0 && end > .6f) { Path q; for (float t = .15f; t < .62f; t += .02f) q.push_back(P(e * (3 + w * sinf(t * 2.35f)), v + 3.3f - 3 * sinf(t * 1.6f) + sag * t * t, 9 * sinf(t * 2.2f), 2.3f, .25f)); m.tube(q, SK_MEAT, .66f, .5f); } }   // some of what was between them is still there
        cover = 40; break; }
    case F_MAGGOTS: {   // something rotten, and who lives in it
        float r = frange(s, 11, 20); pit(m, x, y, r * 1.35f, r, g.a * .4f, 7, sd); int n = (int)(r * r * .13f); for (int i = 0; i < n; i++) { float a = frange(s, 0, TAU), d = sqrtf(frand(s)) * .84f; grub(m, s, x + cosf(a) * d * r * 1.25f, y + sinf(a) * d * r * .92f, frange(s, -5, 2)); } for (int i = 0; i < 6; i++) { float a = frange(s, 0, TAU), d = frange(s, 1.15f, 1.9f); grub(m, s, x + cosf(a) * d * r * 1.25f, y + sinf(a) * d * r, 1); } cover = 24; wet = .25f; break; }
    case F_EGGS: {   // blisters, big and small, some with something in them
        float r = frange(s, 11, 18); pit(m, x, y, r * 1.5f, r * 1.1f, g.a * .5f, 6, sd); std::vector<Node> on; for (int t = 0; t < 260; t++) { float a = frange(s, 0, TAU), d = sqrtf(frand(s)) * .9f, q = t < 30 ? frange(s, 4.2f, 7.5f) : frange(s, 1.8f, 3.6f); Node o = { x + cosf(a) * d * r * 1.4f, y + sinf(a) * d * r, 0, q, 0 }; bool ok = true; for (auto& e : on) if (dist2(e.x - o.x, e.y - o.y) < (e.r + q) * (e.r + q) * .74f) ok = false; if (ok) on.push_back(o); }
        for (auto& o : on) { float z = frange(s, -6, -2); ball3(m, o.x, o.y, o.r, z, .88f, 0, 0); if (o.r > 4) { float q = o.r * .42f, e = frange(s, 0, TAU); m.lump(o.x + cosf(e) * o.r * .2f, o.y + sinf(e) * o.r * .2f, q, q * .8f, e, [&](float, float, float w, int, int, float& up, float& a) { if (w > 1) return false; up = z + o.r + .2f; a = w > .6f ? .5f : .22f; return true; }); tree(m, s, o.x - o.r * .7f, o.y + o.r * .3f, frange(s, -.9f, .2f), o.r * 1.5f, .7f, z + o.r * .9f, 1, SK_VEIN, .45f); } } wet = .55f; cover = 30; break; }
    case F_VESSEL: {   // an artery that was cut through, with everything that branches off it
        float r = frange(s, 5, 8.5f), a = g.a; Path p = wander(s, x, y, a, frange(s, 60, 90), r, r * .62f, .6f, 0, 4, 0); for (int i = 0; i < 4; i++) { const Node& q = p[p.size() / 5 + xrand(s) % (p.size() * 3 / 4)]; float d = a + frange(s, .6f, 1.4f) * (xrand(s) & 1 ? 1 : -1); tree(m, s, q.x, q.y, d, frange(s, 34, 62), r * .42f, 2, 2, SK_VEIN, .88f); } m.tube(p, SK_VEIN, .84f);
        m.lump(x, y, r * .58f, r * 1.12f, a, [&](float, float, float q, int, int, float& up, float& c) { if (q > 1) return false; up = 4 + r * 1.15f - (q < .56f ? 4 : 0); c = q < .56f ? .06f : 1.15f; return true; });
        float b = a + PI / 2; Path v = wander(s, x + cosf(b) * r * 1.9f, y + sinf(b) * r * 1.9f, a + frange(s, -.2f, .2f), 80, r * .55f, r * .4f, .7f, 0, 3, 0); m.tube(v, SK_VEIN, .68f); m.lump(v[0].x, v[0].y, r * .32f, r * .62f, a, [&](float, float, float q, int, int, float& up, float& c) { if (q > 1) return false; up = 4 + r * .6f - (q < .5f ? 2 : 0); c = q < .5f ? .06f : 1.05f; return true; }); break; }
    case F_CORD: {   // the afterbirth, and the cord that led to somebody
        float r = frange(s, 14, 21), a = frange(s, 0, TAU); m.lump(x, y, r, r * .84f, g.a, [&](float u, float v, float q, int X, int Y, float& up, float& c) { float an = atan2f(v, u), e = sqrtf(q) * (1.08f - .26f * vnoise(cosf(an) * 3 + 20 + sd, sinf(an) * 3 + 20, 67)); if (e > 1) return false; float n = vnoise(X * .28f + sd, Y * .28f, 68), l = fabsf(n * 2 - 1); up = sqrtf(1 - e * e) * 7 + (l < .13f ? -1.2f : .6f); c = l < .13f ? .30f : .62f; return true; });
        for (int i = 0, n = 7 + xrand(s) % 4; i < n; i++) tree(m, s, x, y, a + i * TAU / n + frange(s, -.2f, .2f), r * frange(s, .75f, .95f), 1.5f, 6.5f, 1, SK_VEIN, .98f); m.tube(wander(s, x, y, a, frange(s, 170, 300), frange(s, 3.1f, 4.1f), 3.0f, 1.55f, 62, 9, .03f), SK_CORD, 1.02f); cover = 38; wet = .45f; break; }
    case F_SPINE: { Path p = wander(s, x - ca * 42, y - sa * 42, g.a, 86, 1, 1, .7f); spine(m, p, frange(s, .85f, 1.25f), 2); for (int i = 0; i < 10; i++) { const Node& q = p[xrand(s) % p.size()]; m.tube(wander(s, q.x, q.y, g.a + PI / 2 * (i & 1 ? 1 : -1) + frange(s, -.5f, .5f), frange(s, 18, 46), 1.3f, .7f, 1.3f, 0, 0, 0), SK_VEIN, .74f); } cover = 62; wet = .1f; break; }
    case F_VEINS: tree(m, s, x, y, g.a, frange(s, 50, 105), frange(s, 1.3f, 2.7f), 3, 3, SK_VEIN, .74f); cover = 66; break;
    case F_ROOTS: tree(m, s, x, y, PI / 2 + frange(s, -.8f, .8f), frange(s, 50, 100), frange(s, 1.6f, 4.2f), 3, 3, SK_ROOT, .74f); cover = 40; wet = 0; break;
    case F_LYMPH: { Path p = wander(s, x, y, g.a, frange(s, 70, 130), 1.1f, .8f, 1.3f, 0, 1, 0); m.tube(p, SK_VEIN, .8f); for (size_t i = 6; i < p.size(); i += 12 + xrand(s) % 14) ball3(m, p[i].x, p[i].y, frange(s, 2.4f, 4.8f), 1, .84f, 1.1f, sd); cover = 52; break; }
    default: for (int i = 0, n = 3 + xrand(s) % 6; i < n; i++) grub(m, s, x + frange(s, -15, 15), y + frange(s, -11, 11), 0); cover = 0; wet = .2f; break;
    }
    m.shade(5, cover, wet);
}
// A face under the skin of it. Nothing is painted over anything: what is already there only gets darker where the sockets and the mouth
// sink in, and lighter over brow, nose and cheeks. So every fiber, fold and seam runs on across it, its outline is nowhere, it is warped
// like the flesh it is in, and in places it is gone. (face() in dirt.h lays a patch of plain dirt, which on this looked like a mask.)
static void fleshFace(int x, int y, float r, float ang) {
    if (g_headless) return; const uint32_t h = hash2(x, y); const float ew = .85f + (h & 7) * .05f, ey = .8f + (h >> 3 & 7) * .08f, mh = .7f + (h >> 6 & 7) * .12f, mx = ((h >> 9 & 7) - 3.5f) * .04f, droop = ((h >> 12 & 7) - 3.5f) * .05f;
    const float ca = cosf(ang), sa = sinf(ang); const int R = (int)(r * 1.6f); auto pit = [](float u, float v, float a, float b) { return sat(1.25f - u * u / (a * a) - v * v / (b * b)); };
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
        const int X = x + i, Y = y + j; const float wx = (g_cloud[(Y * 2 + 40) & DM][(X * 2 + 300) & DM] - 128) / 128.f, wy = (g_cloud[(Y * 2 + 500) & DM][(X * 2 + 77) & DM] - 128) / 128.f;
        const float u = (i * ca + j * sa) / r + wx * .10f, v = (-i * sa + j * ca) / r + wy * .10f, q = u * u * 1.9f + v * v * .8f; if (q > 1) continue;
        const float in = sat((1 - q) * 1.7f) * sat(.25f + 1.5f * g_cloud[(Y + 210) & DM][(X + 95) & DM] / 255.f), au = fabsf(u); float k = (.1f - u * .45f - v * .25f) * .5f;
        const float brow = fabsf(v + .42f - au * .30f); k += sat(1 - brow / .13f) * sat(1.6f - fabsf(au - .30f) * 6) * 1.2f; k -= sat(1 - fabsf(v + .64f + u * u * .5f) / .05f) * .6f;
        k += pit(au - .42f, v - .12f, .20f, .13f) * .8f + sat(1 - au / .08f) * sat((v + .28f) * 8) * sat((.14f - v) * 8) * 1.0f;   // cheeks and the ridge of the nose
        for (int e = -1; e <= 1; e += 2) if (v > 0 && v < .8f) k -= sat(1 - fabsf(u - e * (.31f + .05f * sinf(v * 9 + e))) / .05f) * .9f * sat(1.2f - v);   // what ran out of the eyes
        float sv = v + .16f + (u > 0 ? droop : -droop) + au * .12f; if (sv > 0) sv *= .62f;   // the sockets sag
        const float dark = tmax(tmax(pit(au - .30f, sv, .19f * ew, .15f * ey), pit(u - mx, v - .62f, .20f, .36f * mh)), pit(au - .10f, v - .16f, .06f, .05f) * .6f);
        const float now = groundShade(X, Y) * (1 - .9f * sat(dark * 1.3f) * in) + k * in; put(X, Y, tclamp((int)floorf(now + rough(X, Y) * .8f), 0, 5));
    }
}
// How many of each, for a place of 1920x795 pixels full of soil
static const short FLESH[F_KINDS] = { 24, 16, 18, 7, 20, 14, 13, 16, 5, 40, 46, 26, 34 };
static void buryFlesh(uint32_t s, const std::vector<Pt>& in) {
    g_dread.clear(); if (in.empty() || g_headless) return; const float share = in.size() * (float)(INSTEP * INSTEP) / (1920 * 795) * 1.3f; std::vector<Organ> todo, over; auto any = [&]() -> const Pt& { return in[xrand(s) % in.size()]; };
    for (int i = 0, n = (int)(13 * share + .5f); i < n; i++) { const Pt& p = any(); float r = frange(s, 20, 44); fleshFace((int)p.x, (int)p.y, r, frange(s, -.5f, .5f)); g_dread.push_back({ -1, p.x, p.y, r * .9f }); }
    for (int k : { F_ROOTS, F_LYMPH, F_VEINS }) for (int i = 0, n = (int)(FLESH[k] * share + .5f); i < n; i++) { const Pt& p = any(); (i % 5 == 0 ? over : todo).push_back({ k, p.x, p.y, frange(s, 0, TAU), xrand(s) }); }
    for (int k : { F_CARCASS, F_GUTS, F_MUSCLE, F_BRAIN, F_CORD, F_VESSEL, F_MAGGOTS, F_EGGS, F_SPINE }) for (int i = 0, n = (int)(FLESH[k] * share + .5f); i < n; i++) for (int t = 0; t < 30; t++) {
        const Pt& p = any(); bool ok = roomy((int)p.x, (int)p.y, F_ROOM[k] * .72f); for (auto& o : g_dread) if (ok && fabsf(o.y - p.y) < 130) { float dx = (float)gapX((int)o.x, (int)p.x), dy = o.y - p.y; if (sqrtf(dx * dx + dy * dy) < (o.r + F_ROOM[k]) * .88f) ok = false; } if (!ok) continue;
        float a = k == F_CARCASS || k == F_BRAIN ? frange(s, -.9f, .9f) : frange(s, 0, TAU); g_dread.push_back({ k, p.x, p.y, F_ROOM[k] }); todo.push_back({ k, p.x, p.y, a, xrand(s) }); break;
    }
    for (int i = 0, n = (int)(FLESH[F_GRUBS] * share + .5f); i < n; i++) { const Pt& p = any(); over.push_back({ F_GRUBS, p.x, p.y, 0, xrand(s) }); } todo.insert(todo.end(), over.begin(), over.end());
    static const int N = 24; std::vector<Meat> m(N); for (size_t at = 0; at < todo.size(); at += N) { int n = (int)tmin((size_t)N, todo.size() - at); par(n, [&](int i) { grow(todo[at + i], m[i]); }); for (int i = 0; i < n; i++) { m[i].lay(); const Organ& o = todo[at + i]; if (o.kind == F_CARCASS) bury(deadOne(0, SCREAMS, s), (int)(o.x + sinf(o.a) * 68), (int)(o.y - cosf(o.a) * 68), o.a + frange(s, -.35f, .35f), xrand(s) & 1, 5, 34, false); } }
    // and the starved ones, and arms that reach out of it
    for (int k = 0; k < 2; k++) for (int i = 0, n = (int)((k ? 9 : 8) * share + .5f); i < n; i++) for (int t = 0; t < 30; t++) { const Pt& p = any(); bool ok = roomy((int)p.x, (int)p.y, 28); for (auto& o : g_dread) if (ok && fabsf(o.y - p.y) < 130) { float dx = (float)gapX((int)o.x, (int)p.x), dy = o.y - p.y; if (sqrtf(dx * dx + dy * dy) < (o.r + 34) * .88f) ok = false; } if (!ok) continue; g_dread.push_back({ F_KINDS + k, p.x, p.y, 34 }); if (k) grasping((int)p.x, (int)p.y, s); else bury(deadOne(SCREAMS + GRIPS + REACHES, HUSKS, s), (int)p.x, (int)p.y, frange(s, -.7f, .7f), xrand(s) & 1, 5, 52, false); break; }
}
