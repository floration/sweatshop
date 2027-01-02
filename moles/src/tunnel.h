#pragma once
// The picture behind the main menu: a look down a throat of flesh that never ends. It is a row of rings of meat, each one a layer
// of its own: they come closer and pass, they squeeze one after the other, and each shifts with the mouse by as much as it is near.
// Every ring is made of something else (tunKind): fat folded lobes with cracked swellings, plated tentacles whose tips hang into the
// opening, ribs of bone with a spine, a wreath of balls full of pustules, half shut eyes that weep long straight drips, thin veined
// limbs with hands that reach into the opening, and stitched tubes with patches and cut ends. Each kind is a height (tunH) that is lit
// from the upper left, so every fold has its own crest of light and its own dark crease.
// The light is where we are: the rings in front are the brightest, every ring behind is darker than the one before it by the same
// share, so the steps get finer and finer until the far end is black. Nothing waits there. We fly down the throat, and it winds: the
// rings lie along a path that bends to all sides (tunPath) and each is turned against the next, so the far end swings behind the walls.
// Only the reds and bones of SPIDER_PAL, dithered, with stains and grit on everything. Made 24 times a second at most and kept in between.
static u32 g_tunnel[W * H]; static float g_tunMX = 0, g_tunMY = 0; static double g_tunAt = -9;
enum { TRA = 512, THANDS = 7, TCAPS = 13, TDRIPS = 14 };
struct TRing { int id, kind, nh, nd; float z, cx, cy, rot, fog, hz, lo, hi, lx, ly, sp[2], rad[TRA + 2], lf[TRA + 2], fa[3], fs[3], fo[3], sx[3], sl[3], hc[THANDS][TCAPS][6], hb[THANDS][3], dr[TDRIPS][3]; int ft[3]; u32 fh[3]; };
static inline float th01(u32 h) { return (h & 0xFFFF) / 65535.f; }
static float tunN1(float x, int K, u32 seed) { int i = (int)floorf(x); float f = x - i; f = f * f * (3 - 2 * f); int a = ((i % K) + K) % K, b = (a + 1) % K; return lerpf(th01(hash2(a, (int)seed)), th01(hash2(b, (int)seed)), f); }
static float tunN2(float x, float y, int K, u32 seed) { int j = (int)floorf(y); float g = y - j; g = g * g * (3 - 2 * g); return lerpf(tunN1(x, K, seed + j * 131), tunN1(x, K, seed + (j + 1) * 131), g); }
static inline float tfr(float x) { return x - floorf(x); }
static inline float tbump(float f, float p) { return powf(tmax(0.f, sinf(PI * f)), p); }
static inline int tmod(int i, int n) { return ((i % n) + n) % n; }
enum { TF_NONE, TF_EYE, TF_MOUTH };
enum { TK_LOBES, TK_SEGS, TK_RIBS, TK_PUST, TK_EYES, TK_ARMS, TK_STITCH, TKINDS };
static int tunKind(int id) { static const int ORDER[TKINDS] = { TK_LOBES, TK_RIBS, TK_EYES, TK_SEGS, TK_PUST, TK_ARMS, TK_STITCH }; return ORDER[tmod(id, TKINDS)]; }
// How far the wall of a ring stands out at a place (a: around, 0 to 1; V: into the depth, 1 is the width of a ring), what it is made
// of there (alb: how pale) and whether it is bone or pus (mk)
static float tunH(const TRing& q, float time, float a, float V, float& alb, int& mk) {
    const int S = q.id * 13; alb = 1; mk = 0;
    switch (q.kind) {
    case TK_LOBES: {   // fat folds that lie across, swollen in places, and the swollen skin is cracked
        const float w1 = tunN2(a * 7, V * .9f + q.id, 7, S + 1), w2 = tunN2(a * 21, V * 2, 21, S + 2), s = V * 1.3f + w1 * 1.3f + w2 * .3f; const int band = (int)floorf(s);
        const float fold = tbump(s - band, .45f), sw = tunN2(a * 21 + band * 5.3f, band * .7f, 21, S + 3); float h = fold * (.4f + .6f * sw) + .07f * tunN2(a * 63, V * 6, 63, S + 4);
        if (sw > .5f && fold > .55f) { const float cr = fabsf(tunN2(a * 42, V * 5 + band, 42, S + 5) - .5f); if (cr < .03f) { alb = .3f; h -= .1f; } else alb = 1.15f; }
        return h; }
    case TK_SEGS: {   // tentacles that run into the depth, each one a row of plates
        const int N = 16 + (q.id * 5 & 7); const float c = a * N + (tunN2(a * 7, V * 1.1f, 7, S + 1) - .5f) * 1.8f; const int i = (int)floorf(c); const float ff = c - i, g = th01(hash2(tmod(i, N), S + 2));
        const float sv = V * (1.9f + 1.8f * g) + g * 9, sf = sv - floorf(sv); if (sf < .1f || ff < .07f || ff > .93f) alb = .45f; else alb = .8f + .45f * g;
        return tbump(ff, .55f) * (.42f + .58f * tbump(sf, .35f)); }
    case TK_RIBS: {   // ribs of bone that go around and bend towards a spine, dark meat with veins between them
        if (V < 0) { alb = 1.5f; mk = 1; return .75f; }   // one of the thin teeth that stand into the opening
        float du = 99; for (float sp : q.sp) { float d = fabsf(a - sp); d = tmin(d, fabsf(1 - d)); du = tmin(du, d * 21); }
        const float rv = V * 3.3f + .7f * tunN2(a * 7, 1, 7, S + 1) - .6f * expf(-du * .7f), rf = rv - floorf(rv); float h = 0;
        if (rf < .6f) { h = tbump(rf / .6f, .7f) * (tfr(a * 90 + floorf(rv) * .37f) < .14f ? .7f : 1.f); alb = 1.3f; mk = 1; }
        else { alb = .45f; if (fabsf(tunN2(a * 35, V * 4, 35, S + 3) - .5f) < .035f) { alb = 1.1f; h = .3f; } }
        if (du < .8f) { const float vert = tbump(tfr(V * 4.4f), .5f) * sqrtf(1 - du * du / .64f); if (.3f + .7f * vert > h) { h = .3f + .7f * vert; alb = 1.4f; mk = 1; } }
        return h; }
    case TK_PUST: {   // balls of different sizes that crowd each other, covered in pale pustules
        const int N = 15 + (q.id * 3 & 3) * 2; const float gu = a * N, gv = V * (N / 21.f); float best = 0, bx = 0, by = 0; u32 bh = 0;
        for (int dj = -1; dj <= 1; dj++) for (int di = -1; di <= 1; di++) { const int ci = (int)floorf(gu) + di, cj = (int)floorf(gv) + dj; const u32 hs = hash2(tmod(ci, N) + cj * 57, S + 1);
            const float rr = .45f + .32f * th01(hs), ox = gu - (ci + .5f + (th01(hs >> 8) - .5f) * .5f), oy = gv - (cj + .5f + (th01(hs >> 14) - .5f) * .5f), d2 = (ox * ox + oy * oy) / (rr * rr);
            if (d2 < 1) { const float hh = sqrtf(1 - d2) * (.6f + .4f * th01(hs >> 4)); if (hh > best) { best = hh; bx = ox / rr; by = oy / rr; bh = hs; } } }
        if (best <= 0) { alb = .3f; return 0; }
        const float lx = bx * 7.5f, ly = by * 7.5f; const int ix = (int)floorf(lx), iy = (int)floorf(ly); const u32 hd = hash2(ix + (int)(bh & 1023), iy + (int)(bh >> 10 & 1023));
        if (hd % 5 < 3) { const float ox = lx - ix - .3f - .4f * th01(hd >> 9), oy = ly - iy - .3f - .4f * th01(hd >> 14); if (ox * ox + oy * oy < .05f + .09f * th01(hd >> 3)) { alb = 1.75f; mk = 2; return best + .05f; } }
        alb = .85f; return best; }
    case TK_EYES: {   // heavy folds, and between them eyes under a lid that hangs halfway down
        float h = .22f * tunN2(a * 21, V * 2.5f, 21, S + 1) + .3f * tbump(tfr(V * 1.5f + tunN2(a * 7, V, 7, S + 2) * 1.6f), .6f); alb = .8f;
        const int N = 10 + (q.id & 3), i = (int)floorf(a * N), row = (int)floorf(V / 1.25f); const u32 hs = hash2(tmod(i, N) + row * 71, S + 3); if (hs % 5 == 0 || (row && hs % 3 == 1)) return h;
        const float size = .6f + .35f * th01(hs >> 3), hw = 21.f / N * .5f * size, ac = (i + .5f + (th01(hs >> 9) - .5f) * .2f) / N, vc = row * 1.25f + .5f + (th01(hs >> 15) - .5f) * .3f;
        const float eu = (a - ac) * 21 / hw; float ev = (V - vc) / hw; if (sinf(ac * TAU - q.rot) < 0) ev = -ev;
        if (fabsf(eu) > 1.3f || fabsf(ev) > 1.1f) return h;
        const float e = 1 - eu * eu, ph = time * (.25f + .2f * th01(hs >> 5)) + th01(hs >> 11) * 9, bl = ph - floorf(ph), lid = (bl < .05f ? .5f : (hs >> 20 & 3) == 0 ? .2f : -.06f) * e;
        if (e > 0 && ev > -.62f * e && ev < .5f * e) {
            if (ev < lid) { alb = 1.05f; return .45f + .5f * sat((ev + .62f * e) / (lid + .62f * e + .01f)); }
            const float du = eu - q.lx, dv = ev - .2f - q.ly, p = sqrtf(du * du + dv * dv);
            if (p < .13f) alb = .02f; else if (p < .3f) alb = .35f; else if (ev < lid + .12f) alb = .4f; else { alb = 1.5f; mk = 3; }
            return .5f; }
        if (e > 0 && ev > 0 && ev < .5f * e + .16f) { alb = 1.5f; return .7f; }
        alb = .55f; return h * .7f; }
    case TK_ARMS: {   // thin limbs with knuckles that lie along the wall, and veins that wind over them
        const int N = 26 + (q.id & 3) * 4; const float c = a * N + (tunN2(a * 7, V * 1.3f, 7, S + 1) - .5f) * 2.4f; const int i = (int)floorf(c); const float ff = c - i, g = th01(hash2(tmod(i, N), S + 2));
        float h = tbump(ff, 1.5f) * (.5f + .5f * tbump(tfr(V * (3 + 3 * g) + g * 5), 3.f)) * (.45f + .55f * g); alb = .75f;
        const float ve = fabsf(tunN2(a * 21, V * 3 + 2, 21, S + 3) - .5f); if (ve < .035f) { h = tmax(h, .6f * (1 - ve / .035f)); alb = 1.05f; }
        return h; }
    default: {   // fat tubes that wind around, sewn together from pieces: seams with stitches, patches, and ends that were cut and are hollow
        const int N = 8 + (q.id & 3); const float c = a * N + V * (q.id & 4 ? .8f : -.8f) + (tunN2(a * 7, V * .8f, 7, S + 1) - .5f) * 1.3f; const int i = (int)floorf(c), im = tmod(i, N); const float ff = c - i, g = th01(hash2(im, S + 2));
        const float sv = V * 1.7f + g * 5; const int si = (int)floorf(sv); const float sf = sv - si; const u32 hs = hash2(im + si * 31, S + 3);
        float h = tbump(ff, .5f) * .85f + .05f * sinf(ff * PI * 9 + tunN2(a * 21, V * 2, 21, S + 4) * 4);
        alb = (hs & 3) == 0 ? .55f : (hs & 3) == 1 ? 1.2f : .9f;
        if ((hs >> 4) % 6 == 0) { const float d = sqrtf((ff - .5f) * (ff - .5f) / .09f + (sf - .5f) * (sf - .5f) / .12f); if (d < .72f) { alb = .08f; return 0; } if (d < 1) { alb = 1.4f; return 1; } }
        if (sf < .08f) { h *= .75f; alb = tfr(ff * 9) < .45f ? 1.9f : .4f; if (alb > 1) mk = 2; }
        else if ((hs & 3) == 0 && (fabsf(ff - .24f) < .03f || fabsf(ff - .76f) < .03f)) { alb = tfr(sf * 7) < .5f ? 1.9f : .4f; if (alb > 1) mk = 2; }
        else if ((hs >> 8 & 3) == 0 && fabsf(ff - .5f) < .028f) { alb = tfr(sf * 7) < .5f ? 1.8f : .4f; if (alb > 1) mk = 2; }
        return h; }
    }
}
// where the middle of the throat is at a depth, in pixels at depth 1, and which way it runs there
static void tunPath(float w, float& x, float& y, float& dx, float& dy) {
    x = 70 * sinf(w * .5f) + 40 * sinf(w * 1.07f + 1.7f); y = 38 * cosf(w * .43f + .6f) + 24 * sinf(w * .89f + 4);
    dx = 35 * cosf(w * .5f) + 42.8f * cosf(w * 1.07f + 1.7f); dy = -16.34f * sinf(w * .43f + .6f) + 21.36f * cosf(w * .89f + 4);
}
static void makeTunnel(float time, float mx, float my) {
    const float DZ = .3f, ZN = .2f, ZF = 5.6f, R0 = 112, WIDE = 1.25f, flow = time * .2f; float camX, camY, camDX, camDY; tunPath(flow, camX, camY, camDX, camDY);
    static TRing ring[20]; int n = 0;
    for (int i = (int)ceilf((ZN + flow) / DZ); n < 20; i++) {
        const float z = i * DZ - flow; if (z > ZF) break; TRing& r = ring[n++]; r.id = i; r.z = z; r.kind = tunKind(i); r.nh = r.nd = 0; const int S = i * 13;
        const float sq = 1 + .06f * sinf(time * 1.1f - i * .85f) + .03f * sinf(time * 2.3f + i * 1.7f), w = i * DZ; float px, py, pdx, pdy; tunPath(w, px, py, pdx, pdy);
        // we look along the throat where we are, so what is near stays in the middle and what is far swings out with every bend
        r.cx = W / 2 - mx * 5.5f / z + (px - camX - camDX * z) / z; r.cy = H / 2 - my * 4 / z + (py - camY - camDY * z) / z; r.rot = .55f * sinf(w * .45f + 1) + .3f * sinf(w * 1.1f) + .35f * sinf(time * .21f);
        r.lx = tclamp(mx * .3f, -.3f, .3f); r.ly = tclamp(my * .12f, -.12f, .12f); r.sp[0] = th01(hash2(i, 31)); r.sp[1] = tfr(r.sp[0] + .4f + .2f * th01(hash2(i, 32)));
        // the light: all of it in front, and every ring behind has six sevenths of the one before it, down to nearly nothing
        r.fog = .05f + .95f * expf(-(z - ZN) * .52f); r.hz = 0;
        // the edge of the opening belongs to what the ring is made of: tips of tentacles, thin teeth of bone, round balls
        for (int a = 0; a < TRA + 2; a++) { const float t = (a % TRA) / (float)TRA; float m = .82f + .32f * tunN1(t * 5, 5, i * 7 + 1) + .12f * tunN1(t * 13, 13, i * 7 + 2) + .04f * sinf(t * TAU * 3 + time * .8f + i); r.lf[a] = 1;
            switch (r.kind) {
            case TK_LOBES: m *= .92f + .18f * tunN1(t * 9, 9, i * 7 + 3); break;
            case TK_SEGS: { const int N = 16 + (i * 5 & 7); const float c = t * N + (tunN2(t * 7, 0, 7, S + 1) - .5f) * 1.8f; const int ii = (int)floorf(c); const u32 hl = hash2(tmod(ii, N), S + 6); r.lf[a] = 1 - ((hl & 3) == 0 ? .42f : .08f + .2f * th01(hl >> 2)) * tbump(c - ii, 1.6f); m *= r.lf[a]; break; }
            case TK_RIBS: { const float c = t * 46; const int ii = (int)floorf(c); const u32 hl = hash2(ii, S + 6); if (hl & 3) { r.lf[a] = 1 - (.05f + .24f * th01(hl >> 2)) * tmax(0.f, 1 - fabsf(c - ii - .5f) * 4.5f); m *= r.lf[a]; } break; }
            case TK_PUST: { const int N = 15 + (i * 3 & 3) * 2; m *= 1 - .12f * tbump(tfr(t * N), .5f); break; }
            case TK_STITCH: { const int N = 8 + (i & 3); m *= 1 - .13f * tbump(tfr(t * N + (tunN2(t * 7, 0, 7, S + 1) - .5f) * 1.3f), .5f); break; }
            default: break; }
            r.rad[a] = R0 / z * sq * m; }
        r.lo = 1e9f; r.hi = 0; for (float v : r.rad) { r.lo = tmin(r.lo, v); r.hi = tmax(r.hi, v); }
        for (int j = 0; j < 3; j++) {
            u32 h = hash2(i, 40 + j); r.fh[j] = h; int k = h % 7; r.ft[j] = TF_NONE;
            if (k < 3 && (r.kind == TK_LOBES || r.kind == TK_STITCH)) r.ft[j] = TF_MOUTH; if (k < 2 && (r.kind == TK_SEGS || r.kind == TK_PUST)) r.ft[j] = TF_EYE;
            r.fa[j] = j * TAU / 3 + th01(h >> 8) * 1.5f; r.fs[j] = (r.ft[j] == TF_EYE ? .15f : .2f) + .09f * th01(h >> 13);
            const float ph = time * (.35f + .3f * th01(h >> 5)) + th01(h >> 3) * 9;
            if (r.ft[j] == TF_EYE) { float bl = ph * .4f - floorf(ph * .4f); r.fo[j] = bl < .04f ? .08f : bl < .08f ? .45f : (h >> 20 & 3) == 0 ? .4f : .85f; }
            else r.fo[j] = .5f + .5f * sinf(ph * 1.6f) * (.6f + .4f * sinf(ph * .37f));
            u32 g = hash2(i, 60 + j); r.sx[j] = th01(g) * 1.5f - .75f; r.sl[j] = (g >> 16 & 3) && (r.kind == TK_LOBES || r.kind == TK_PUST || r.kind == TK_STITCH || r.kind == TK_SEGS) ? .2f + .75f * th01(g >> 7) : 0;
        }
        if (r.kind == TK_EYES) {   // what the eyes weep: long straight drips that fall down the picture, across the opening too
            const int N = 10 + (i & 3);
            for (int c = 0; c < N && r.nd < TDRIPS; c++) { const u32 hs = hash2(c, S + 3); if (hs % 5 == 0) continue;
                const float size = .6f + .35f * th01(hs >> 3), hw = 21.f / N * .5f * size, ac = (c + .5f + (th01(hs >> 9) - .5f) * .2f) / N, vc = .5f + (th01(hs >> 15) - .5f) * .3f, R = r.rad[(int)(ac * TRA) % TRA], rr = R * expf(vc / 3.34f);
                float* d = r.dr[r.nd++]; d[0] = r.cx + cosf(ac * TAU - r.rot) * rr * WIDE; d[1] = r.cy + sinf(ac * TAU - r.rot) * rr + hw / 3.34f * rr * .4f; d[2] = r.hi * (.25f + 1.1f * th01(hs >> 17)) * (.3f + .7f * tfr(time * .06f + th01(hs >> 7))); }
        }
        if (r.kind == TK_ARMS) for (int j = 0; j < THANDS; j++) {   // arms that grow out of the edge and reach into the opening, with long thin fingers
            const u32 h = hash2(i, 80 + j); if ((h & 7) == 0) continue; float (*C)[6] = r.hc[r.nh]; int c = 0;
            auto cap = [&](float xa, float ya, float xb, float yb, float wa, float wb) { float* q = C[c++]; q[0] = xa; q[1] = ya; q[2] = xb; q[3] = yb; q[4] = wa; q[5] = wb; };
            const float th = (j + th01(h >> 3) * .7f) / THANDS * TAU, rb = r.rad[(int)(th / TAU * TRA) % TRA] / r.hi + .07f;
            const float ths = th - r.rot, a1 = ths + PI + (th01(h >> 9) - .5f) * 1.1f + .22f * sinf(time * .5f + j * 1.9f + i), L1 = .15f + .13f * th01(h >> 13), a2 = a1 + (th01(h >> 17) - .5f) * 1.5f + .3f * sinf(time * .7f + j * 2.3f), L2 = L1 * (.8f + .3f * th01(h >> 21));
            const float x0 = cosf(ths) * rb, y0 = sinf(ths) * rb, x1 = x0 + cosf(a1) * L1, y1 = y0 + sinf(a1) * L1, x2 = x1 + cosf(a2) * L2, y2 = y1 + sinf(a2) * L2, px = x2 + cosf(a2) * .045f, py = y2 + sinf(a2) * .045f;
            cap(x0, y0, x1, y1, .04f, .024f); cap(x1, y1, x2, y2, .027f, .017f); cap(x2, y2, px, py, .021f, .026f);
            const float spread = .3f * (.75f + .35f * sinf(time * .9f + j * 3)), turn = h >> 25 & 1 ? 1.f : -1.f;
            for (int f = 0; f < 5; f++) { const float fa = a2 + (f - 2) * spread, fl = (f == 0 ? .07f : .11f + .07f * th01(hash2((int)h, f))) * .55f, curl = (.35f + .3f * sinf(time * 1.3f + f + j * 1.7f)) * turn;
                const float ax = px + cosf(fa) * fl, ay = py + sinf(fa) * fl; cap(px, py, ax, ay, .011f, .008f); cap(ax, ay, ax + cosf(fa + curl) * fl, ay + sinf(fa + curl) * fl, .008f, .004f); }
            float* bb = r.hb[r.nh++]; bb[0] = x1; bb[1] = y1; bb[2] = tmax(L1, L2 + .26f) + .07f;
        }
    }
    const float beat = powf(.5f + .5f * sinf(time * 4.4f), 6) + .5f * powf(.5f + .5f * sinf(time * 4.4f - .9f), 6);
    const float HAZE = .30f + .10f * beat;   // what the far end glows in
    par(H / 20, [&](int part) { for (int y = part * 20; y < part * 20 + 20; y++) for (int x = 0; x < W; x++) {
        float v = -1; int bone = 0;
        for (int k = 0; k < n && v < 0; k++) {
            const TRing& q = ring[k]; const float dx = (x + .5f - q.cx) / WIDE, dy = y + .5f - q.cy, r = sqrtf(dx * dx + dy * dy); float ang = 0, R = q.hi, lf = 1;
            if (r >= q.lo) { ang = atan2f(dy, dx) + q.rot; if (ang < 0) ang += TAU; if (ang >= TAU) ang -= TAU; const float fa = ang / TAU * TRA; const int ia = tmin((int)fa, (int)TRA); R = lerpf(q.rad[ia], q.rad[ia + 1], fa - ia); lf = lerpf(q.lf[ia], q.lf[ia + 1], fa - ia); }
            // a drip from one of its eyes
            float drip = -1; for (int j = 0; j < q.nd; j++) { const float* d = q.dr[j]; const float wd = q.hi > 160 ? 1.3f : .7f, ox = x + .5f - d[0], oy = y + .5f - d[1]; if (oy > 0 && oy < d[2] && fabsf(ox) < wd) drip = .5f + .3f * oy / d[2]; else if (ox * ox + (oy - d[2]) * (oy - d[2]) < (wd + .8f) * (wd + .8f)) drip = .95f; }
            if (r < R) {   // through its opening: only a thread of slime, a drip or a hand can be in the way
                if (drip >= 0) { v = lerpf(drip * q.fog, HAZE, q.hz); break; }
                const float px = dx / q.hi, py = dy / q.hi;
                for (int j = 0; j < q.nh && v < 0; j++) {
                    const float* bb = q.hb[j]; if ((px - bb[0]) * (px - bb[0]) + (py - bb[1]) * (py - bb[1]) > bb[2] * bb[2]) continue;
                    for (int c = 0; c < TCAPS; c++) { const float* C = q.hc[j][c]; const float vx = C[2] - C[0], vy = C[3] - C[1], wx = px - C[0], wy = py - C[1], tt = sat((wx * vx + wy * vy) / (vx * vx + vy * vy + 1e-9f)), ox = wx - vx * tt, oy = wy - vy * tt, wd = tmax(lerpf(C[4], C[5], tt), .55f / q.hi), d = sqrtf(ox * ox + oy * oy);
                        if (d >= wd) continue; const float lit = .5f + .5f * (ox * -.6f + oy * -.8f) / tmax(d, 1e-5f) * sat(d / wd * 1.5f); float b = .09f + .4f * lit; if ((tt < .12f || tt > .88f) && lit > .55f) b += .3f; if (d > wd * .72f && lit < .45f) b *= .35f;
                        v = lerpf(tmin(1.f, b * 1.75f) * q.fog, HAZE, q.hz); break; }
                }
                if (v >= 0) break;
                if (fabsf(px) < .85f) for (int j = 0; j < 3; j++) {
                    if (q.sl[j] <= 0) continue; const float top = -sqrtf(tmax(0.f, 1 - q.sx[j] * q.sx[j])), pr = (py - top) / q.sl[j]; if (pr < -.2f || pr > 1.08f) continue;
                    const float x0 = q.sx[j] + sinf(time * .7f + q.id * 1.3f + j * 2) * .035f * sat(pr) + sinf(pr * 5 + time + j) * .012f, w = tmax(.9f / q.hi, .011f) * (1 + 2.2f * (1 - sat(pr)) * (1 - sat(pr))), d = fabsf(px - x0);
                    const float drop = sqrtf((px - x0) * (px - x0) + (py - top - q.sl[j]) * (py - top - q.sl[j]));
                    if ((pr <= 1 && d < w) || drop < w * 2.6f) { v = lerpf((px < x0 ? .5f : .26f) * q.fog, HAZE, q.hz); break; }
                }
                continue;
            }
            // along the wall in the same measure as around it, so that nothing on it is stretched however near the ring is
            const float V0 = tmin(7.f, logf(r / R) * 3.34f), V = V0 + logf(lf) * 3.34f, t = sat(V0 /V / tmin(4.f, 3.34f * logf(q.z / tmax(q.z - DZ, .1f)))), a01 = ang / TAU, cs = dx / r, sn = dy / r; const int S = q.id * 13;
            // what the ring is made of, lit from the upper left: the slope of its height towards the light makes the crest of every fold bright and leaves its far side dark
            float alb, al2; int mk, m2; const float h = tunH(q, time, a01, V, alb, mk), lu = (.6f * sn - .8f * cs) * (.07f / 21), lv = (-.6f * cs - .8f * sn) * .07f;
            const float slope = (tunH(q, time, a01 - lu, V - lv, al2, m2) - tunH(q, time, a01 + lu, V + lv, al2, m2)) * 2.2f;
            float b = .10f + .40f * h + tclamp(slope, -.4f, .6f) * .8f; if (slope > .3f && h > .4f) b += .22f; b = tmax(b, .02f) * alb;
            // each ring lies in the shadow of the one before it, and its lip is only bright on the side of the light
            const float side = .5f + .5f * cosf(ang - q.rot - 4.07f); b *= (t < .04f ? .55f + .7f * side : lerpf(1.f, .22f, powf(t, 1.1f))) * (.6f + .5f * side);
            // dirt: big stains, and grit that sits on the flesh and moves with it
            b *= .62f + .6f * tunN2(a01 * 6 + q.id, t * 1.6f + q.id * .37f, 6, S + 11); { const u32 g = hash2((int)(a01 * 360) + q.id * 977, (int)(V * 46)); if ((g & 7) == 0) b *= .5f; else if ((g & 15) == 1) b = b * 1.25f + .03f; }
            const bool mid = q.fog > .38f;   // only in the light anything is pale
            for (int j = 0; j < 3; j++) {
                if (q.ft[j] == TF_NONE) continue; const float u = wrapAngle(ang - q.fa[j]) / q.fs[j], w = (V - .6f) / .48f; if (fabsf(u) > 1.4f || fabsf(w) > 1.3f) continue; const float o = q.fo[j];
                if (q.ft[j] == TF_EYE) {
                    const float e = 1 - u * u; if (e <= 0) continue; const float half = o * e * .8f;
                    // an eye deep between two folds: bloodshot and dull, the upper fold throws its shadow on it
                    if (fabsf(w) < half) { const float du = u - tclamp(mx * .3f, -.3f, .3f), dw = w - tclamp(my * .25f, -.25f, .25f), p = sqrtf(du * du + dw * dw), shut = sat((w + half) / tmax(.05f, half * .9f)), red = tunN2(u * 9 + 30, w * 9 + 30, 64, q.fh[j]);
                        b = p < .17f ? 0 : p < .23f ? .10f : p < .5f ? (.30f + .30f * tunN1(atan2f(dw, du) * 3 + 20, 19, q.fh[j])) * (.55f + .45f * sat((p - .23f) * 6)) : .16f + .16f * h + (red > .62f ? -.1f : .06f); b *= .35f + .65f * shut; mk = 0; if (p < .4f && du < -.2f && dw < -.2f && p > .33f && mid && ((x + y) & 1)) bone = 2; }
                    else if (fabsf(w) < half + .22f) b = w < 0 ? b * 1.2f + .05f : b * .55f; else if (fabsf(w) < half + .34f) b *= w < 0 ? .5f : .8f;
                } else {
                    // a maw: long thin teeth of different lengths all around, dirty ones
                    const float ry = .35f + .75f * o, p = sqrtf(u * u / .2f + w * w / (ry * ry));
                    if (p < 1) { mk = 0; float sa = atan2f(w / ry, u / .45f) / TAU * 19; const int ti = (int)floorf(sa); float saw = fabsf(sa - ti - .5f) * 2; const float len = (.25f + .6f * th01(hash2(ti, (int)q.fh[j]))) * tmin(1.f, o * 2.5f); if (saw < .7f && p > 1 - len * (1 - saw / .7f)) { const float root = sat((1 - p) / tmax(.05f, len)), dirty = th01(hash2(ti * 7 + (int)(root * 5), (int)q.fh[j] + 3)); b = (.34f + .4f * root) * (1 - .5f * saw) * (.6f + .5f * dirty); } else b = p < .55f ? 0 : .05f; }
                    else if (p < 1.25f) b = b * (.7f + .6f * side) + .03f; else if (p < 1.45f) b *= .55f;
                }
            }
            const float lum = tmin(1.f, tmax(0.f, b) * 1.75f) * q.fog; v = lerpf(lum, HAZE, q.hz);
            // bone, pus and the white of an eye: pale where the light is on them, dithered into the flesh where it isn't
            if (mk == 2 && mid) { if (lum > .8f && ((x + y) & 1)) bone = 2; }
            else if (mk && mid) { if (lum > .97f || (lum > .8f && ((x + y) & 1))) bone = 1; else if (lum > .58f || (lum > .42f && ((x + y) & 1))) bone = 2; }
            if (!mid) bone = 0;
            if (drip >= 0) { v = lerpf(drip * q.fog, HAZE, q.hz); bone = 0; }
        }
        u32 c;
        if (v < 0) v = 0;   // the end of it: nothing
        if (bone) c = SPIDER_PAL[bone]; else c = ramp(SPIDER_PAL + 3, 9, tmin(v, .999f), x, y, 1.25f);
        g_tunnel[y * W + x] = c;
    } });
}
// into the picture; in: the mouse, each way from -1 to 1
static void drawTunnel(double time, float mx, float my) {
    if (fabs(time - g_tunAt) >= 1 / 24.) { const float k = g_tunAt < 0 ? 1 : .18f; g_tunMX += (mx - g_tunMX) * k; g_tunMY += (my - g_tunMY) * k; g_tunAt = time; makeTunnel((float)time, g_tunMX, g_tunMY); }
    memcpy(FB, g_tunnel, sizeof g_tunnel);
}
