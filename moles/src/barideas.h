#pragma once
// Six ideas for the health bar, as metal ornaments with legs on both sides. None of them is in the game yet: "bars" in obj\autotest
// makes the pictures. Everything is a solid with a height and a direction at every pixel, and is lit like metal at the end.
enum { MT_NONE, MT_IRON, MT_BRASS, MT_RUST, MT_VOID, MT_LIFE, MT_DEAD, MT_GLINT };
static const u32 METAL[3][8] = {
    { RAW(0x060409), RAW(0x120f17), RAW(0x221e29), RAW(0x37323f), RAW(0x554f5d), RAW(0x827c88), RAW(0xb9b4ba), RAW(0xf6f2f0) },
    { RAW(0x080405), RAW(0x1a100c), RAW(0x2f1f13), RAW(0x4a341d), RAW(0x6c502d), RAW(0x977648), RAW(0xc8a977), RAW(0xf8eac4) },
    { RAW(0x080304), RAW(0x1a0b0a), RAW(0x2e1410), RAW(0x472218), RAW(0x633626), RAW(0x86543e), RAW(0xb58a70), RAW(0xecd2bc) } };
struct Forge {
    static const int FW = 300, FH = 58; struct Px { float z, nx, ny, nz; u8 m; }; Px p[FH][FW];
    void clear() { for (auto& r : p) for (auto& q : r) q = { -99, 0, 0, 1, MT_NONE }; }
    void put(int x, int y, float z, float nx, float ny, float nz, int m) { if ((unsigned)x < FW && (unsigned)y < FH && z > p[y][x].z) { float l = 1 / sqrtf(nx * nx + ny * ny + nz * nz); p[y][x] = { z, nx * l, ny * l, nz * l, (u8)m }; } }
    // a rod that gets thinner. edge: ground like a blade, two flat sides that meet in a ridge
    void cone(float x0, float y0, float r0, float x1, float y1, float r1, float z, int m, bool edge = false) {
        float ex = x1 - x0, ey = y1 - y0, l2 = tmax(ex * ex + ey * ey, 1e-4f), l = sqrtf(l2), R = tmax(r0, r1) + 1;
        for (int y = (int)floorf(tmin(y0, y1) - R); y <= (int)ceilf(tmax(y0, y1) + R); y++) for (int x = (int)floorf(tmin(x0, x1) - R); x <= (int)ceilf(tmax(x0, x1) + R); x++) {
            float dx = x + .5f - x0, dy = y + .5f - y0, t = sat((dx * ex + dy * ey) / l2), r = tmax(lerpf(r0, r1, t), .56f); dx -= ex * t; dy -= ey * t; float d = sqrtf(dx * dx + dy * dy); if (d > r) continue;
            if (edge) { float s = (dx * -ey + dy * ex) > 0 ? .8f : -.8f; put(x, y, z + (r - d) * .6f, -ey / l * s, ex / l * s, .6f, m); } else put(x, y, z + sqrtf(r * r - d * d), dx, dy, sqrtf(r * r - d * d) + .05f, m); }
    }
    void hook(float ax, float ay, float bx, float by, float cx, float cy, float r0, float r1, float z, int m, bool edge = false) {
        float px = ax, py = ay, pr = r0; for (int i = 1; i <= 9; i++) { float t = i / 9.f, u = 1 - t, x = ax * u * u + bx * 2 * u * t + cx * t * t, y = ay * u * u + by * 2 * u * t + cy * t * t, r = lerpf(r0, r1, t); cone(px, py, pr, x, y, r, z, m, edge); px = x; py = y; pr = r; } }
    // a slab with convex corners and ground edges
    void plate(std::vector<std::pair<float, float>> c, float z, float bevel, int m, float bulge = 0) {
        float a = 0, x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; const int n = (int)c.size(); for (int i = 0; i < n; i++) { auto& p0 = c[i]; auto& p1 = c[(i + 1) % n]; a += p0.first * p1.second - p1.first * p0.second; x0 = tmin(x0, p0.first); x1 = tmax(x1, p0.first); y0 = tmin(y0, p0.second); y1 = tmax(y1, p0.second); } if (a < 0) std::reverse(c.begin(), c.end());
        for (int y = (int)floorf(y0); y <= (int)ceilf(y1); y++) for (int x = (int)floorf(x0); x <= (int)ceilf(x1); x++) {
            float best = 1e9f, nx = 0, ny = 0; for (int i = 0; i < n; i++) { auto& p0 = c[i]; auto& p1 = c[(i + 1) % n]; float ex = p1.first - p0.first, ey = p1.second - p0.second, l = sqrtf(ex * ex + ey * ey), d = (ex * (y + .5f - p0.second) - ey * (x + .5f - p0.first)) / l; if (d < best) { best = d; nx = ey / l; ny = -ex / l; } }
            if (best < 0) continue; if (best < bevel) put(x, y, z + best * .8f, nx * .8f, ny * .8f, .6f, m); else put(x, y, z + bevel * .8f, bulge * (x + .5f - (x0 + x1) / 2) / (x1 - x0), bulge * (y + .5f - (y0 + y1) / 2) / (y1 - y0) * 2, 1, m); }
    }
    void dome(float cx, float cy, float rx, float ry, float z, float high, int m) {
        for (int y = (int)floorf(cy - ry); y <= (int)ceilf(cy + ry); y++) for (int x = (int)floorf(cx - rx); x <= (int)ceilf(cx + rx); x++) { float u = (x + .5f - cx) / rx, v = (y + .5f - cy) / ry, d = u * u + v * v; if (d <= 1) put(x, y, z + high * sqrtf(1 - d), u, v, sqrtf(1 - d) + .05f, m); } }
    void draw(int ox, int oy, int slot, int seed) {
        const u32* S = HUE_PAL[slot];
        for (int y = 0; y < FH; y++) for (int x = 0; x < FW; x++) {
            const Px& q = p[y][x]; auto Z = [&](int i, int j) { return (unsigned)(x + i) < FW && (unsigned)(y + j) < FH ? p[y + j][x + i].z : -99.f; };
            if (!q.m) { if (Z(-1, 0) > -50 || Z(1, 0) > -50 || Z(0, -1) > -50 || Z(0, 1) > -50 || Z(-1, -1) > -50) pset(ox + x, oy + y, METAL[0][0]); continue; }
            float dif = tmax(0.f, q.nx * -.49f + q.ny * -.69f + q.nz * .53f), spec = powf(tmax(0.f, q.nx * -.28f + q.ny * -.40f + q.nz * .87f), 22), d = bayer8(x, y) / 64.f; bool dark = Z(-1, -1) > q.z + 1.3f || Z(0, -1) > q.z + 1.5f || Z(-2, -2) > q.z + 2.8f;
            if (q.m == MT_GLINT) { pset(ox + x, oy + y, S[0]); continue; }
            if (q.m == MT_VOID) { pset(ox + x, oy + y, METAL[0][dark ? 0 : q.ny > .5f ? 2 : 0]); continue; }
            if (q.m == MT_DEAD) { float n = vnoise(x / 2.5f, y / 2.5f, 31 + seed); pset(ox + x, oy + y, n > .72f ? S[5] : METAL[0][spec > .8f && !dark ? 3 : dark ? 0 : 1]); continue; }
            if (q.m == MT_LIFE) {   // like thick glass: a hard light where the lamp is, and glowing on the other side
                float in = tmax(0.f, q.nx * .45f + q.ny * .75f + .25f), v = 2.7f + 5.6f * in + (vnoise(x / 4.f, y / 2.6f, 77 + seed) - .5f) * 2.6f - (dark ? 2.6f : 0) - (q.nz < .35f ? 2.f : 0); u32 c = S[3 + tclamp((int)(v + d * .8f), 0, 8)]; if (spec > .93f && !dark) c = S[0]; pset(ox + x, oy + y, c); continue; }
            float v = 1.35f + 3.9f * dif + 3.3f * spec + (vnoise(x / 3.1f, y / 2.3f, 5 + seed) - .5f) * 1.7f; if (hash2(x * 7 + seed, y * 3) % 23 == 0) v -= 1.3f; if (q.ny > -.05f && q.ny < .35f && q.nz < .9f) v -= .7f; if (dark) v = tmin(v - 1.8f, 2.2f);
            int pal = q.m - MT_IRON; if (pal == 0 && vnoise(x / 6.f, y / 5.f, 91 + seed) > .66f && v < 4.5f) pal = 2; const float rim = q.nx * .45f + q.ny * .80f + q.nz * .1f;   // rust in the iron, and the red light of the sky from below
            if (rim > .8f && !dark) { pset(ox + x, oy + y, SPIDER_PAL[d < .5f ? 8 : 7]); continue; } pset(ox + x, oy + y, METAL[pal][tclamp((int)(v + d * .55f), 0, 7)]);
        }
    }
};
static float barR(int i, int k) { return (hash2(i * 31 + 7, k * 17 + 3) & 1023) / 1023.f; }
static const char* const BAR_NAME[6] = { "1 Tattoo", "2 Scythe spine", "3 Talons", "4 Reliquary", "5 Saw", "6 Nails" };
static const float BAR_CY = 29;
// life: 0 to 1. How wide it is comes back
static int barIdea(Forge& f, int kind, float life, float time) {
    f.clear(); const float cy = BAR_CY;
    if (kind == 0) {   // the drawing, straightened: plates with a window each, jointed legs with hooked ends. Dead plates have lost their legs
        const int N = 20; for (int i = N - 1; i >= 0; i--) {
            float x = 33 + i * 10.f, k = i < 3 ? .86f + i * .05f : i > 13 ? 1 - (i - 13) * .055f : 1, y = cy + sinf(i * .62f + time) * 1.3f, h = 8.6f * k, z = 20 - i * .25f; bool on = i < life * N - .01f;
            f.plate({ { x - 6, y - h * .55f }, { x - 2, y - h }, { x + 4, y - h }, { x + 7, y - h * .5f }, { x + 7, y + h * .5f }, { x + 4, y + h }, { x - 2, y + h }, { x - 6, y + h * .55f } }, z, 1.9f, MT_IRON);
            f.dome(x, y, 4.1f, h * .74f, z + 1.7f, .2f, MT_VOID); f.dome(x + .2f, y, 2.9f, h * .58f, z + 2, 1.4f, on ? MT_LIFE : MT_DEAD); if (on) f.hook(x - .2f, y - h * .42f, x - 2.2f, y - h * .3f, x - 1.8f, y + h * .05f, .3f, .3f, z + 4, MT_GLINT);
            for (int s = -1; s <= 1; s += 2) { float w = sinf(i * 1.1f + time * 5 + s) * 1.6f, l = k * (on ? 1 : .32f + barR(i, s + 2) * .2f), ax = x + 1, ay = y + s * h * .8f, bx = ax + 1 + w * .4f, by = ay + s * 6 * l, ex = bx + 6 * l + w, ey = by + s * 9.5f * l;
                f.cone(ax, ay, 1.9f, bx, by, 1.3f, 8, MT_IRON); if (on) { f.dome(bx, by, 1.9f, 1.9f, 9, 1.9f, MT_IRON); f.hook(bx, by, ex + 1, by + s * 3, ex, ey, 1.4f, .2f, 8, MT_IRON, true); } } }
        f.plate({ { 15, cy }, { 18, cy - 6 }, { 24, cy - 8.5f }, { 30, cy - 6 }, { 31, cy + 6 }, { 24, cy + 8.5f }, { 18, cy + 6 } }, 21, 2, MT_IRON); f.dome(23, cy, 4.6f, 5, 22.7f, .2f, MT_VOID); f.dome(23.4f, cy, 3.3f, 3.6f, 23, 1.6f, life > 0 ? MT_LIFE : MT_DEAD);
        for (int s = -1; s <= 1; s += 2) { f.hook(18, cy + s * 5, 4, cy + s * 12, 7, cy + s * 2.2f, 2.3f, .3f, 18, MT_IRON, true); f.hook(21, cy + s * 7, 12, cy + s * 27, 2, cy + s * 17, 1.2f, .3f, 12, MT_IRON); f.hook(228, cy + s * 3, 246, cy + s * 4, 258, cy + s * 15, 1.7f, .3f, 8, MT_IRON, true); } return 260;
    }
    if (kind == 1) {   // a spine: forged vertebrae with marrow between them and a pair of scythes on each
        const int N = 13; const float x0 = 20, step = 16, x1 = x0 + N * step; f.cone(x0, cy, 5, x1 - 6, cy, 4, 0, MT_DEAD); if (life > 0) f.cone(x0, cy, 6.6f, x0 + (x1 - 6 - x0) * life, cy, 6.6f - life * 1.6f, .2f, MT_LIFE);
        for (int i = 0; i < N; i++) { float x = x0 + i * step, t = i / (N - 1.f), k = 1 - fabsf(t - .35f) * .55f, b = barR(i, 1) * 2; bool on = i <= life * N;
            f.plate({ { x - 5, cy - 3 }, { x - 2, cy - 8 * k }, { x + 3, cy - 6 * k }, { x + 1, cy }, { x - 3, cy } }, 9, 1.6f, MT_IRON); f.plate({ { x - 5, cy + 3 }, { x - 2, cy + 8 * k }, { x + 3, cy + 6 * k }, { x + 1, cy }, { x - 3, cy } }, 9, 1.6f, MT_IRON); f.hook(x - 4, cy, x + 2, cy - 1, x + 7, cy, 1.9f, .2f, 11, MT_IRON, true);
            for (int s = -1; s <= 1; s += 2) { float l = (19 + b) * k * (on ? 1 : .36f); f.hook(x - 1, cy + s * 5, x + 1, cy + s * (6 + l), x + (on ? 19 * k : 5), cy + s * (5 + l * .93f), 3.2f, on ? .2f : 1.3f, 6 - i * .1f, MT_IRON, true); if (on) f.cone(x + 1, cy + s * (4 + l * .55f), 1.2f, x - 4, cy + s * (6 + l * .78f), .2f, 5, MT_IRON, true); } }
        f.hook(x1 - 10, cy, x1 + 10, cy - 5, x1 + 28, cy + 4, 4, .2f, 10, MT_IRON, true); f.hook(18, cy - 4, 2, cy - 12, 3, cy + 1, 3.4f, .2f, 12, MT_IRON, true); f.hook(18, cy + 4, 2, cy + 14, 6, cy + 3, 3, .2f, 12, MT_IRON, true); return 258;
    }
    if (kind == 2) {   // a tube of blood that iron claws have closed around
        const float a = 24, b = 232; f.cone(a, cy, 7.4f, b, cy, 7.4f, 0, MT_DEAD); if (life > 0) { const float e = a + (b - a) * life; f.cone(a, cy, 7.5f, e, cy, 7.5f, .2f, MT_LIFE); if (life < .97f) for (int i = 0; i < 5; i++) f.cone(e - 3, cy - 5.6f + i * 2.8f, 1.7f, e + 1 + barR(i, 50) * 9, cy - 5.6f + i * 2.8f, .4f, 6, MT_LIFE); }
        for (int s = -1; s <= 1; s += 2) { f.cone(a - 6, cy + s * 9.2f, 2.5f, b + 4, cy + s * 9.2f, 2.5f, 7, MT_IRON); for (int i = 0; i < 11; i++) { float x = a + 9 + i * 19 + (s > 0 ? 7 : 0), j = barR(i, s + 5) * 3; f.dome(x, cy + s * 9.5f, 4, 3.6f, 7.5f, 3.6f, MT_IRON); f.hook(x - 1, cy + s * 10, x + 6, cy + s * 5, x + 2 - j, cy - s * (1.5f + j * .6f), 2.7f, .2f, 9, MT_IRON, true); f.hook(x, cy + s * 11, x + 1, cy + s * 19, x + 9, cy + s * (22 + j), 2.4f, .2f, 6, MT_IRON, true); f.cone(x + 9, cy + s * 10, 1.6f, x + 12, cy + s * (15 + j * .5f), .2f, 6, MT_IRON, true); } }
        for (int e = 0; e < 2; e++) { float x = e ? b + 3 : a - 3, q = e ? 1.f : -1.f; f.plate({ { x - 5, cy - 12 }, { x + 5, cy - 12 }, { x + 7, cy }, { x + 5, cy + 12 }, { x - 5, cy + 12 }, { x - 7, cy } }, 11, 2.4f, MT_IRON); f.dome(x, cy, 3, 3, 13, 2.5f, MT_BRASS); f.cone(x + q * 5, cy, 3.6f, x + q * 19, cy, .2f, 9, MT_IRON, true); for (int s = -1; s <= 1; s += 2) { f.hook(x, cy + s * 10, x + q * 3, cy + s * 23, x + q * 15, cy + s * 23, 3.2f, .2f, 9, MT_IRON, true); f.cone(x + q * 4, cy + s * 7, 2, x + q * 13, cy + s * 11, .2f, 9, MT_IRON, true); } } return 256;
    }
    if (kind == 3) {   // an altar piece, the same to both sides: thorns that grow towards the middle. It empties from the ends inwards
        const float mid = 130, half = 108; for (int x = (int)(mid - half); x <= mid + half; x++) { float u = fabsf(x + .5f - mid) / half, r = 6.2f * sqrtf(tmax(0.f, 1 - u * u * .9f)); for (int y = (int)(cy - r); y <= cy + r; y++) { float v = (y + .5f - cy) / (r + .5f); if (fabsf(v) > 1) continue; bool on = u < life + (life < 1 ? (barR(y, x > mid ? 51 : 52) - .5f) * .07f : 0); f.put(x, y, on ? .3f : 0, 0, v, sqrtf(1 - v * v) + .05f, on ? MT_LIFE : MT_DEAD); } }
        for (int s = -1; s <= 1; s += 2) for (int q = -1; q <= 1; q += 2) {
            f.hook(mid, cy + s * 9, mid + q * 62, cy + s * 9.5f, mid + q * (half + 3), cy + s * 2, 2.6f, 1.8f, 7, MT_BRASS); f.hook(mid + q * 8, cy + s * 12, mid + q * 60, cy + s * 12, mid + q * 99, cy + s * 6.5f, 1.1f, .6f, 5, MT_IRON);
            for (int i = 0; i < 9; i++) { float x = 11 + i * 10.6f, u = x / half, k = 1 - u * .62f, r = 8.8f * (1 - u * u * .5f), X = mid + q * x; f.hook(X, cy + s * r, X + q * 1, cy + s * (r + 13 * k), X + q * 10 * k, cy + s * (r + 15.5f * k), 2.5f * k + .5f, .2f, 6, MT_IRON, true); if (i & 1) f.hook(X + q * 2, cy + s * (r + 3), X + q * 9, cy + s * (r + 7), X + q * 8, cy + s * (r + 1.5f), 1.2f, .3f, 4, MT_BRASS); f.dome(X, cy + s * r, 2.1f, 2.1f, 8.5f, 2, MT_IRON); if (i % 3 == 2) f.hook(X, cy + s * r, X + q * 1, cy + s * 2, X + q * 4, cy + s * .5f, 1.9f, .3f, 8, MT_BRASS); }
            f.hook(mid + q * (half + 2), cy, mid + q * (half + 12), cy + s * 12, mid + q * (half + 18), cy + s * 2, 2.6f, .3f, 8, MT_IRON, true); }
        for (int q = -1; q <= 1; q += 2) { f.cone(mid, cy + q * 5, 5.2f, mid, cy + q * 25, .3f, 11, MT_IRON, true); f.cone(mid + q * 3, cy, 4, mid + q * 20, cy, .3f, 11, MT_IRON, true); f.cone(mid + q * (half + 4), cy, 3, mid + q * (half + 20), cy, .2f, 10, MT_IRON, true); f.hook(mid + q * 4, cy - 12, mid + q * 10, cy - 15, mid + q * 9, cy - 21, 1.8f, .2f, 10, MT_BRASS); f.hook(mid + q * 4, cy + 12, mid + q * 10, cy + 15, mid + q * 9, cy + 21, 1.8f, .2f, 10, MT_BRASS); }
        f.plate({ { mid - 8, cy }, { mid, cy - 9 }, { mid + 8, cy }, { mid, cy + 9 } }, 14, 2.2f, MT_BRASS); f.dome(mid, cy, 4, 4.6f, 15.6f, .2f, MT_VOID); f.dome(mid, cy, 3, 3.6f, 16, 1.6f, life > 0 ? MT_LIFE : MT_DEAD); return 262;
    }
    if (kind == 4) {   // one slab of chipped steel with teeth on both edges, and blood in the groove of it
        const float a = 30, b = 236; for (int i = 0; i < 9; i++) { float x = a + i * 21, w = 22, k = 1 - i * .035f; f.plate({ { x, cy - 11 * k }, { x + w, cy - 11 * k + barR(i, 2) * 1.5f }, { x + w, cy + 11 * k - barR(i, 3) * 1.5f }, { x, cy + 11 * k } }, 2, 1.5f, MT_IRON, .3f); }
        for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 17; i++) { float x = a + 4 + i * 11.3f + (s > 0 ? 4 : 0), k = 1 - i * .018f, l = (8 + barR(i, 6 + s) * 7) * k, chip = barR(i, 11 + s) > .84f ? .45f : 1; f.cone(x, cy + s * 8 * k, 5.4f * k, x + 6 * chip, cy + s * (11 * k + l * chip), chip < 1 ? 1.6f : .2f, 3.2f, MT_IRON, true); }
        f.cone(b - 14, cy, 9, b + 24, cy + 2, .2f, 3, MT_IRON, true); f.cone(a + 6, cy, 6, b - 10, cy, 4.8f, 4.5f, MT_VOID);
        const float e = a + 7 + (b - a - 18) * life; f.cone(a + 7, cy, 4.3f, b - 11, cy, 3.3f, 7, MT_DEAD); if (life > 0) { f.cone(a + 7, cy, 4.4f, e, cy, 4.3f - life * .9f, 7.3f, MT_LIFE); if (life < .97f) for (int i = 0; i < 3; i++) f.cone(e - 2, cy - 2.4f + i * 2.4f, 1.4f, e + 2 + barR(i, 53) * 9, cy - 2.4f + i * 2.4f, .4f, 10.6f, MT_LIFE); for (int i = 0; i < 4; i++) { float x = a + 24 + i * 47 + barR(i, 21) * 14; if (x < e - 3) { float l = 9 + barR(i, 22) * 9; f.cone(x, cy + 3, 1.1f, x, cy + 3 + l, .7f, 9, MT_LIFE); f.dome(x, cy + 4 + l, 1.5f, 2.2f, 10, 1.5f, MT_LIFE); } } }
        f.plate({ { 17, cy - 15 }, { 33, cy - 13 }, { 31, cy }, { 33, cy + 13 }, { 17, cy + 15 }, { 20, cy } }, 11, 2.5f, MT_RUST); f.dome(26, cy - 8, 2.2f, 2.2f, 13, 2, MT_IRON); f.dome(26, cy + 8, 2.2f, 2.2f, 13, 2, MT_IRON); f.dome(26, cy, 2.2f, 2.2f, 13, 2, MT_IRON);
        for (int s = -1; s <= 1; s += 2) { f.hook(24, cy + s * 13, 20, cy + s * 23, 6, cy + s * 24, 3.3f, .2f, 9, MT_IRON, true); f.hook(20, cy + s * 4, 9, cy + s * 4, 3, cy + s * 11, 2.8f, .2f, 9, MT_IRON, true); } return 262;
    }
    // riveted plates with a slit each, and long crooked nails through them as legs. Where it is dead the nails are bent or gone
    const int N = 10; f.cone(16, cy, 3, 240, cy, 3, 0, MT_IRON);
    for (int i = N - 1; i >= 0; i--) { float x = 30 + i * 21.5f, k = 1 - fabsf(i - 4.f) * .03f, h = 11 * k, z = 12 - i * .3f, j = (barR(i, 1) - .5f) * 2; bool on = i < life * N - .01f;
        f.plate({ { x - 11, cy - h + 3 + j }, { x - 8, cy - h }, { x + 11, cy - h - j }, { x + 14, cy }, { x + 11, cy + h + j }, { x - 8, cy + h }, { x - 11, cy + h - 3 - j } }, z, 2, i % 3 == 1 ? MT_RUST : MT_IRON, .5f);
        f.plate({ { x - 7, cy - 1 }, { x - 3, cy - 4.2f }, { x + 7, cy - 4.6f }, { x + 11, cy }, { x + 7, cy + 4.6f }, { x - 3, cy + 4.2f }, { x - 7, cy + 1 } }, z + 1.8f, .1f, MT_VOID); f.cone(x - 3.5f, cy, 2.5f, x + 7.5f, cy, 2.6f, z + 1.2f, on ? MT_LIFE : MT_DEAD); f.hook(x + 1.5f, cy - 5, x + 2.5f, cy, x + 1.5f, cy + 5, 1.2f, 1.2f, z + 4, MT_IRON);
        for (int s = -1; s <= 1; s += 2) { f.dome(x - 6, cy + s * (h - 3.3f), 1.5f, 1.5f, z + 2, 1.4f, MT_IRON); for (int n = 0; n < 2; n++) { float X = x - 2 + n * 9, r = barR(i * 2 + n, 30 + s), l = 10 + r * 6, lean = (barR(i * 2 + n, 40 + s) - .25f) * 9; f.dome(X, cy + s * (h - 3), 2.5f, 1.9f, z + 2.4f, 1.9f, MT_IRON); if (on) f.cone(X, cy + s * h, 1.6f, X + lean, cy + s * (h + l), .2f, 4, r > .6f ? MT_RUST : MT_IRON); else if (n) f.hook(X, cy + s * h, X, cy + s * (h + 7), X + 7, cy + s * (h + 4), 1.5f, .3f, 4, MT_RUST); } } }
    for (int s = -1; s <= 1; s += 2) { f.hook(21, cy + s * 6, 6, cy + s * 9, 4, cy + s * 20, 3.2f, .2f, 9, MT_IRON, true); f.hook(21, cy + s * 2, 9, cy + s * 2, 2, cy + s * 7, 2.6f, .2f, 9, MT_IRON, true); f.hook(236, cy + s * 4, 250, cy + s * 4, 258, cy + s * 14, 2.8f, .2f, 9, MT_IRON, true); } return 260;
}
static void barIdeas() {
    static Forge f; rectFill(0, 0, W, H, SPIDER_PAL[5]);
    for (int k = 0; k < 6; k++) { int x = k % 2 * 320, y = k / 2 * 120; if (k % 4 == 1 || k % 4 == 2) rectFill(x, y, 320, 120, SPIDER_PAL[4]); text(x + 8, y + 3, BAR_NAME[k], TK(7)); barIdea(f, k, 1, 0); f.draw(x + 34, y + 8, 0, k * 13); barIdea(f, k, .45f, .4f); f.draw(x + 34, y + 62, 0, k * 13); }
    paintRest(); writePNG("test_results/03_bar_ideas.png", 0, 0, W, H, 3); for (int k = 0; k < 6; k++) writePNG(fmt("test_results/03_bar%d.png", k + 1).c_str(), k % 2 * 320, k / 2 * 120, 320, 120, 5);
    // the same in front of the game, in the colors of other players
    static u32 sheet[W * H]; isleNew(0); for (int k = 0; k < 6; k++) { g_camX = 500.f + k * 610; g_camY = 300.f + k * 170; g_shake = 0; drawWorld(k * 2.f); int w = barIdea(f, k, k & 1 ? .7f : 1, .2f); f.draw(4, 30, k, k * 13); text(w + 10, 53, k & 1 ? "70" : "100", TK(7)); paintRest(); for (int j = 0; j < 120; j++) memcpy(sheet + (k / 2 * 120 + j) * W + k % 2 * 320, FB + j * W, 320 * 4); }
    writePNG("test_results/03_bars_in_game.png", 0, 0, W, H, 3, sheet);
}
