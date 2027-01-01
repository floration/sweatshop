#pragma once
// Giant carrots and mushrooms. Each is drawn on a small canvas of its own (shaded from the upper left, colors dithered
// along a ramp, ink outline) and then stamped into the ground as solid pixels.
// theme 1 also keeps which way every pixel above the ground faces, for moonlight.h: x, y and how open it lies, a byte each. 0: unknown
static int g_lith = 480; static Grid<u32, (size_t)WWMAX * 3840> g_nrm;   // for the rows above g_lith
static inline u32 packN(float nx, float ny, float ao) { return (u32)tclamp((int)(nx * 127 + 128.5f), 0, 255) << 16 | (u32)tclamp((int)(ny * 127 + 128.5f), 0, 255) << 8 | (u32)tclamp((int)(ao * 255), 1, 255); }
struct Canvas {
    int w, h; std::vector<u32> c, n; std::vector<u8> lay;
    Canvas(int W_, int H_) : w(W_), h(H_), c(W_ * H_, 0), n(W_ * H_, 0), lay(W_ * H_, 0) {}
    void face(int x, int y, u32 v) { if (in(x, y)) n[y * w + x] = v; }
    bool in(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
    void set(int x, int y, u32 col, int l) { if (in(x, y)) { c[y * w + x] = col; lay[y * w + x] = (u8)l; } }
    // every empty pixel touching one of layer l becomes the outline
    void outline(int l, u32 col) {
        std::vector<int> add; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            if (c[y * w + x]) continue; bool t = false; for (int s = 0; s < 4; s++) { int u = x + (s == 0) - (s == 1), v = y + (s == 2) - (s == 3); if (in(u, v) && c[v * w + u] && lay[v * w + u] == l) t = true; }
            if (t) add.push_back(y * w + x);
        }
        for (int i : add) { c[i] = col; lay[i] = (u8)l; }
    }
    void stamp(int x0, int y0, bool standing) const {
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (c[y * w + x]) {
            int u = wrapX(x + x0), v = y + y0; if ((unsigned)u >= (unsigned)WW || (unsigned)v >= (unsigned)WH) continue;
            if (standing && v >= g_surf[u] + (int)(hash2(u, 8) & 1)) continue;   // the grass grows in front of its foot
            g_solid.set(u, v); if (g_headless) continue; g_hard.r[v][(u >> 6) + 1] &= ~(1ull << (u & 63)); g_col[v][u] = c[y * w + x]; g_lay[v][u] = lay[y * w + x]; if (v < g_lith) g_nrm[v][u] = n[y * w + x];
        }
    }
};
static std::vector<int> g_plants;   // where they stand, for the self-test's pictures

// x, y: the crown, where the leaves come out
static void giantCarrot(int x, int y, int len, int w, uint32_t& s) {
    static const u32 LEAF[5] = { SEA, TEAL, GREEN, MINT, YELLOW }, BODY[7] = { PURPLE, ROSE, PEACH, PEACH, PEACH, CREAM, YELLOW };
    g_plants.push_back(x); const int CX = 48, CY = 46; Canvas a(97, CY + len + 14);
    // feathery fronds, the outer ones first so the middle ones lie on top
    static const int ORDER[7] = { 0, 6, 1, 5, 2, 4, 3 };
    for (int o = 0; o < 7; o++) {
        int k = ORDER[o] - 3; float an = -PI / 2 + k * 0.17f + frange(s, -0.06f, 0.06f), l = 41 - abs(k) * 3.0f + frand(s) * 5, px = CX + k * 1.2f, py = CY + 2.f, tone = o < 2 ? 0.12f : o < 4 ? 0.28f : 0.42f;
        for (float t = 0; t < l; t += 1) {
            px += cosf(an); py += sinf(an); an += k * 0.0006f * t; float u = t / l; int ix = (int)floorf(px), iy = (int)floorf(py);
            if (u > 0.36f && (int)t % 5 == 0) for (int side = -1; side <= 1; side += 2) {   // a pair of leaflets
                float b = an + side * (0.95f - u * 0.4f), ll = (1 - u) * 11 + 2;
                for (float q = 0; q < ll; q += 0.5f) { float r = 1.05f * sinf((q / ll * 0.7f + 0.2f) * PI) + 0.2f, cx = px + cosf(b) * q, cy = py + sinf(b) * q;
                    for (int j = (int)floorf(cy - r); j <= (int)ceilf(cy + r); j++) for (int i = (int)floorf(cx - r); i <= (int)ceilf(cx + r); i++) if ((i - cx) * (i - cx) + (j - cy) * (j - cy) <= r * r) a.set(i, j, ramp(LEAF, 5, tone + u * 0.22f + q / ll * 0.16f + (j < cy ? 0.14f : -0.08f), i, j), L_GRASS); }
            }
            u32 stem = ramp(LEAF, 5, tone + 0.25f, ix, iy); a.set(ix, iy, stem, L_GRASS); a.set(ix + 1, iy, ramp(LEAF, 5, tone, ix + 1, iy), L_GRASS); if (u < 0.3f) a.set(ix - 1, iy, stem, L_GRASS);
        }
    }
    a.outline(L_GRASS, SLATE);
    // the root: round shoulders, a long taper with a few bulges, creases that wrap around it
    struct Crease { float j; int side; float l; }; std::vector<Crease> cr; for (float j = 7; j < len - 6; j += frange(s, 4, 8)) cr.push_back({ j, xrand(s) & 1 ? 1 : -1, frange(s, 0.35f, 1.05f) });
    float ph = frange(s, 0, TAU), bend = frange(s, -6, 6);
    for (int j = 0; j < len; j++) {
        float t = j / (float)len, h = w * sqrtf(tmin(1.f, (j + 0.6f) / 7.f)) * powf(1 - t, 0.62f) * (1 + 0.05f * sinf(t * 17 + ph)), mid = CX + bend * t * t + sinf(t * 5 + ph) * t * 1.6f; h = tmax(h, 0.6f);
        for (int i = (int)ceilf(mid - h); i <= (int)floorf(mid + h); i++) {
            float u = (i - mid) / tmax(h, 1.f), v = 0.10f + 0.88f * (sqrtf(tmax(0.f, 1 - u * u)) * 0.62f - u * 0.50f) - t * 0.06f;
            for (auto& c : cr) { float jj = j - c.j - (1 - u * u) * 2.2f; bool on = c.side > 0 ? u > 1 - c.l : u < -1 + c.l; if (!on) continue; if (fabsf(jj) < 0.5f) v -= 0.42f; else if (jj >= 0.5f && jj < 1.5f) v += 0.14f; }
            if (j < 3) v -= 0.12f;
            a.set(i, CY + j, ramp(BODY, 7, v, i, CY + j), L_PLANT);
        }
        if (j > 12 && j < len - 8 && (xrand(s) & 7) == 0) { int side = xrand(s) & 1 ? 1 : -1, n = 2 + xrand(s) % 3; for (int q = 0; q < n; q++) a.set((int)(mid + side * (h + q)), CY + j + q / 2, PEACH, L_PLANT); }   // root hairs
    }
    a.outline(L_PLANT, INK); a.stamp(x - CX, y - CY, false);
}

// kind 0: round and spotted, 1: a tall bell, 2: wide and flat. lean: how far the cap sits to the side
static void giantMushroom(int x, int y, int h, int cap, int kind, float lean, uint32_t& s) {
    static const u32 STEM[6] = { PURPLE, ROSE, PEACH, CREAM, CREAM, WHITE }, GILL[4] = { GRAPE, PURPLE, ROSE, PEACH }, SPOT[4] = { ORCHID, PEACH, CREAM, WHITE };
    static const u32 CAP[3][7] = { { GRAPE, PURPLE, ORCHID, ROSE, PINK, PINK, CREAM }, { SLATE, NAVY, SEA, TEAL, GREEN, MINT, YELLOW }, { GRAPE, PURPLE, ROSE, PEACH, PEACH, CREAM, YELLOW } };
    float dome = cap * (kind == 0 ? 0.86f : kind == 1 ? 1.25f : 0.55f), rim = cap * (kind == 2 ? 0.16f : 0.22f), sw = 2.6f + cap * 0.13f;
    int CX = cap + 14, BY = (int)(h + dome) + 6; Canvas a(CX * 2 + 1, BY + 18); float tx = CX + lean;
    // the stem: a bulb at the foot, slightly bent, in shadow under the cap
    for (int j = -16; j <= h; j++) {
        float t = tclamp(j / (float)h, 0.f, 1.f), mid = CX + lean * t * t, hw = sw + powf(1 - t, 3) * (2 + cap * 0.1f) + (t > 0.85f ? (t - 0.85f) * 9 : 0);
        for (int i = (int)ceilf(mid - hw); i <= (int)floorf(mid + hw); i++) {
            float u = (i - mid) / hw, v = 0.3f + 0.7f * (sqrtf(tmax(0.f, 1 - u * u)) * 0.72f - u * 0.6f) - (t > 0.72f ? (t - 0.72f) * 1.9f : 0); if ((hash2(i - (int)mid, j / 7) & 7) == 0) v -= 0.16f;
            a.set(i, BY - j, ramp(STEM, 6, v, i, BY - j), L_PLANT);
        }
    }
    // the skirt around it
    if (kind != 1) { float t = 0.66f, mid = CX + lean * t * t, hw = sw + cap * 0.17f; int y0 = BY - (int)(h * t);
        for (int i = (int)ceilf(mid - hw); i <= (int)floorf(mid + hw); i++) { float u = (i - mid) / hw, dr = sqrtf(tmax(0.f, 1 - u * u)) * cap * 0.10f; int bot = (int)(2 + dr + (((i + 64) % 4) < 2)); for (int j = (int)(dr * 0.4f) - 1; j <= bot; j++) a.set(i, y0 + j, j == bot ? ROSE : ramp(STEM, 6, 0.86f - (u + 1) * 0.28f - j * 0.03f, i, y0 + j), L_PLANT); } }
    // the underside, seen a little from below: gills running in to the stem
    int ty = BY - h;
    for (int j = (int)-rim; j <= (int)rim; j++) for (int i = -cap; i <= cap; i++) {
        float u = i / (cap * 0.96f), q = j / rim; if (u * u + q * q > 1) continue; if (q > 0 && fabsf((float)i) < sw + 1 && u * u + q * q < 0.35f) continue;
        float an = atan2f(q, u); int g = (int)floorf(an * (cap * 0.55f)); a.set((int)tx + i, ty + j, ramp(GILL, 4, (g & 1 ? 0.75f : 0.35f) - u * 0.2f + q * 0.18f, (int)tx + i, ty + j), L_PLANT);
    }
    // the cap: a dome lit like a ball, with spots that lie on its surface
    struct V { float x, y, z, r; }; std::vector<V> sp;
    if (kind != 1) for (int t = 0; t < 200 && sp.size() < 13; t++) { float an = frange(s, 0, TAU), z = frange(s, 0.02f, 0.98f), q = sqrtf(1 - z * z); V v = { cosf(an) * q, sinf(an) * q, z, frange(s, 0.15f, 0.27f) }; if (v.y > 0.05f) continue; bool ok = true; for (auto& o : sp) if (v.x * o.x + v.y * o.y + v.z * o.z > cosf(v.r + o.r + 0.13f)) ok = false; if (ok) sp.push_back(v); }
    for (int j = (int)-dome - 1; j <= 0; j++) for (int i = -cap; i <= cap; i++) {
        float u = i / (cap + 0.5f); if (j > -rim * sqrtf(tmax(0.f, 1 - u * u)) * 0.75f + 1) continue;
        float nx = u, ny = j / dome; if (kind == 1) { float k = -ny; nx = u / tmax(0.12f, 0.30f + 0.70f * powf(1 - k, 0.55f)); if (k > 0.98f) nx = u * 5; }
        float r2 = nx * nx + (kind == 1 ? 0 : ny * ny); if (r2 > 1 || ny < -1) continue; float yy = kind == 1 ? ny * 0.55f : ny, nz = sqrtf(tmax(0.f, 1 - tmin(1.f, nx * nx + yy * yy)));
        float d = nx * -0.50f + yy * -0.62f + nz * 0.60f, v = 0.16f + 0.74f * tmax(0.f, d) + (d > 0.965f ? 0.16f : 0); int X = (int)tx + i, Y = ty + j;
        if (kind == 1 && ((int)floorf(asinf(tclamp(nx, -1.f, 1.f)) * 5 + 40) & 1)) v -= 0.10f;   // the bell is ribbed
        if (j > -rim * sqrtf(tmax(0.f, 1 - u * u)) * 0.75f - 1) v -= 0.22f;
        u32 c = ramp(CAP[kind], 7, v, X, Y);
        for (auto& o : sp) { float k = nx * o.x + ny * o.y + nz * o.z; if (k > cosf(o.r)) { c = ramp(SPOT, 4, 0.18f + 0.95f * d, X, Y); break; } if (k > cosf(o.r + 0.07f) && ny > o.y) c = ramp(CAP[kind], 7, v - 0.24f, X, Y); }
        a.set(X, Y, c, L_PLANT);
    }
    a.outline(L_PLANT, INK); a.stamp(x - CX, y - BY, true);
}
