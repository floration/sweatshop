#pragma once
// Lab tools, set A: PIXEL SOCIETIES. The pixels are little people with made-up social rules: they vote, gossip,
// pay tax, go on strike, hide, follow you, move house... See lab.h for the LabTool / LabCtx API and the helpers.

// ------------------------------------------------------------ shared helpers ------------------------------------------------------------
static inline int labA_d2(u32 a, u32 b) { int dr = (int)CR(a) - (int)CR(b), dg = (int)CG(a) - (int)CG(b), db = (int)CB(a) - (int)CB(b); return dr * dr + dg * dg + db * db; }
static inline void labA_hsv(u32 c, float& h, float& s, float& v) { rgb2hsv(CR(c), CG(c), CB(c), h, s, v); h *= 360.f; }   // h in degrees
static int labA_bin(u32 c, int bins) {   // hue group, plus dark / grey / white (bins .. bins + 2)
    float h, s, v; labA_hsv(c, h, s, v);
    if (v < .18f) return bins;
    if (s < .18f) return v > .7f ? bins + 2 : bins + 1;
    return tmin(bins - 1, (int)(h / 360.f * bins));
}
static inline u32 labA_grey(int l) { return lrgb(l, l, l); }
static inline float labA_smooth(float a, float b, float x) { float t = lclampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline u32 labA_satur(u32 c, float k) {   // scale saturation
    float h, s, v; labA_hsv(c, h, s, v); return lfromhsv(h, s * k, v, CA(c));
}

// sprites and walkers are drawn straight onto the layer and taken off again next frame ("overlay")
struct labA_Px { size_t i; u32 c, f; };
static std::vector<labA_Px> labA_ov;
static void labA_ovPut(int x, int y, u32 c, u32 f = 0) {
    if (!lin(x, y) || selAt(x, y) <= 0) return;
    size_t i = (size_t)y * g_doc.w + x; Layer& L = *g_act.L;
    labA_ov.push_back({ i, L.col[i], L.fx[i] });
    if (CA(c) >= 255) { L.col[i] = c; L.fx[i] = f; } else { L.col[i] = lmix(L.col[i], withA(c, 255), CA(c) / 255.f); }
    ltouch(x, y);
}
static void labA_ovClear() {
    if (labA_ov.empty() || !g_act.L) { labA_ov.clear(); return; }
    Layer& L = *g_act.L; int W = g_doc.w;
    for (size_t k = labA_ov.size(); k-- > 0;) { const labA_Px& p = labA_ov[k]; L.col[p.i] = p.c; L.fx[p.i] = p.f; ltouch((int)(p.i % W), (int)(p.i / W)); }
    labA_ov.clear();
}
// a tiny picture in the icon colour letters ('.' = clear), scale sc, top-left at (x, y)
static void labA_sprite(const char* const* rows, int n, int x, int y, int sc, bool ov, bool flip = false) {
    for (int r = 0; r < n; r++) {
        int len = (int)strlen(rows[r]);
        for (int k = 0; k < len; k++) {
            char ch = rows[r][flip ? len - 1 - k : k]; if (ch == '.') continue;
            u32 c = kitColor(ch); if (!c) continue;
            for (int yy = 0; yy < sc; yy++) for (int xx = 0; xx < sc; xx++) {
                int px = x + k * sc + xx, py = y + r * sc + yy;
                if (ov) labA_ovPut(px, py, c); else lset(px, py, c);
            }
        }
    }
}
// box means over a local window of the snapshot (summed-area table)
static std::vector<int> labA_sat; static int labA_sx0, labA_sy0, labA_sw, labA_sh;
static void labA_satBuild(int x0, int y0, int x1, int y1) {
    x0 = tmax(0, x0); y0 = tmax(0, y0); x1 = tmin(g_doc.w - 1, x1); y1 = tmin(g_doc.h - 1, y1);
    labA_sx0 = x0; labA_sy0 = y0; labA_sw = tmax(0, x1 - x0 + 1); labA_sh = tmax(0, y1 - y0 + 1);
    int SW = labA_sw + 1; labA_sat.assign((size_t)SW * (labA_sh + 1) * 3, 0);
    for (int y = 0; y < labA_sh; y++) {
        int rr = 0, rg = 0, rb = 0;
        for (int x = 0; x < labA_sw; x++) {
            u32 c = lsrc(x0 + x, y0 + y); rr += CR(c); rg += CG(c); rb += CB(c);
            size_t o = ((size_t)(y + 1) * SW + x + 1) * 3, u = ((size_t)y * SW + x + 1) * 3;
            labA_sat[o] = labA_sat[u] + rr; labA_sat[o + 1] = labA_sat[u + 1] + rg; labA_sat[o + 2] = labA_sat[u + 2] + rb;
        }
    }
}
static u32 labA_satMean(int x0, int y0, int x1, int y1) {   // inclusive, canvas coords
    x0 = lclampi(x0 - labA_sx0, 0, labA_sw - 1); x1 = lclampi(x1 - labA_sx0, 0, labA_sw - 1);
    y0 = lclampi(y0 - labA_sy0, 0, labA_sh - 1); y1 = lclampi(y1 - labA_sy0, 0, labA_sh - 1);
    int SW = labA_sw + 1, n = (x1 - x0 + 1) * (y1 - y0 + 1); if (n <= 0) return 0;
    auto at = [&](int x, int y, int ch) { return labA_sat[((size_t)y * SW + x) * 3 + ch]; };
    int v[3]; for (int ch = 0; ch < 3; ch++) v[ch] = at(x1 + 1, y1 + 1, ch) - at(x0, y1 + 1, ch) - at(x1 + 1, y0, ch) + at(x0, y0, ch);
    return lrgb(v[0] / n, v[1] / n, v[2] / n);
}
// scratch copies of a rectangle of the layer as it is now
static std::vector<u32> labA_bc, labA_bf; static int labA_bx0, labA_by0, labA_bw, labA_bh;
static void labA_grab(int x0, int y0, int x1, int y1) {
    labA_bx0 = x0; labA_by0 = y0; labA_bw = tmax(1, x1 - x0 + 1); labA_bh = tmax(1, y1 - y0 + 1);
    labA_bc.resize((size_t)labA_bw * labA_bh); labA_bf.resize(labA_bc.size());
    for (int y = 0; y < labA_bh; y++) for (int x = 0; x < labA_bw; x++) { size_t k = (size_t)y * labA_bw + x; labA_bc[k] = lget(x0 + x, y0 + y); labA_bf[k] = lgetfx(x0 + x, y0 + y); }
}
static inline size_t labA_bi(int x, int y) { return (size_t)lclampi(y - labA_by0, 0, labA_bh - 1) * labA_bw + lclampi(x - labA_bx0, 0, labA_bw - 1); }

// ------------------------------------------------------------ 1. Shoo ------------------------------------------------------------
// hold it over the picture: the pixels back away from the cursor and crowd up round the edge, leaving bare floor
static void labA_shooStep(LabCtx& c) {
    float R2 = c.r * 1.8f, push = c.r * (0.5f + 2.5f * c.str) * tmin(c.dt, 0.05f);
    int x0 = (int)floorf(c.x - R2) - 2, y0 = (int)floorf(c.y - R2) - 2, x1 = (int)ceilf(c.x + R2) + 2, y1 = (int)ceilf(c.y + R2) + 2;
    labA_grab(x0, y0, x1, y1);
    u32 sd = c.seed + c.step * 977u;
    ldisc(c.x, c.y, R2, [&](int x, int y, float d) {
        float dx = x + .5f - c.x, dy = y + .5f - c.y, rho = d * R2, th = atan2f(dy, dx);
        float rs = rho - push * (1.f - d);
        float jit = (1.f - d) > .05f ? 1.f : 0.f;
        rs += (lhash(x, y, sd) - .5f) * 1.3f * jit; th += (lhash(x, y, sd + 7) - .5f) * 0.09f * jit;
        if (rs < 0) { lpaint(x, y, 1.f, true); return; }
        float sx = c.x + cosf(th) * rs, sy = c.y + sinf(th) * rs; size_t k = labA_bi((int)floorf(sx), (int)floorf(sy));
        lsetfx(x, y, labA_bc[k], labA_bf[k]);
    });
}

// ------------------------------------------------------------ 2. Gerrymander ------------------------------------------------------------
static void labA_gerryStep(LabCtx& c) {
    int x0 = (int)fminf(c.sx, c.x), x1 = (int)fmaxf(c.sx, c.x), y0 = (int)fminf(c.sy, c.y), y1 = (int)fmaxf(c.sy, c.y);
    x0 = tmax(0, x0); y0 = tmax(0, y0); x1 = tmin(c.W - 1, x1); y1 = tmin(c.H - 1, y1);
    int w = x1 - x0 + 1, h = y1 - y0 + 1; if (w < 6 || h < 6) return;
    int n = 3 + (int)lroundf(c.str * 15.f); const int B = 15;
    float sxs[32], sys[32];
    for (int k = 0; k < n; k++) { sxs[k] = x0 + lrand() * w; sys[k] = y0 + lrand() * h; }
    float M = (float)tmax(w, h), warp = M * 0.38f, fq = 3.2f / M;
    std::vector<u8> lab((size_t)w * h);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float wx = x0 + x + (lfbm(x * fq, y * fq, c.seed) - .5f) * warp * 2, wy = y0 + y + (lfbm(x * fq, y * fq, c.seed + 9) - .5f) * warp * 2;
        int b = 0; float bd = 1e30f;
        for (int k = 0; k < n; k++) { float d = (wx - sxs[k]) * (wx - sxs[k]) + (wy - sys[k]) * (wy - sys[k]); if (d < bd) { bd = d; b = k; } }
        lab[(size_t)y * w + x] = (u8)b;
    }
    std::vector<int> votes(n * B, 0); std::vector<long long> sr(n * B, 0), sg(n * B, 0), sb(n * B, 0), cx(n, 0), cy(n, 0), cnt(n, 0);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int d = lab[(size_t)y * w + x]; u32 p = lsrc(x0 + x, y0 + y); int b = labA_bin(p, 12);
        votes[d * B + b]++; sr[d * B + b] += CR(p); sg[d * B + b] += CG(p); sb[d * B + b] += CB(p); cx[d] += x; cy[d] += y; cnt[d]++;
    }
    u32 win[32], second[32]; int winBin[32];
    for (int d = 0; d < n; d++) {
        int b = 0, b2 = -1; for (int k = 1; k < B; k++) if (votes[d * B + k] > votes[d * B + b]) b = k;
        for (int k = 0; k < B; k++) if (k != b && votes[d * B + k] > 0 && (b2 < 0 || votes[d * B + k] > votes[d * B + b2])) b2 = k;
        int v = tmax(1, votes[d * B + b]); win[d] = lrgb((int)(sr[d * B + b] / v), (int)(sg[d * B + b] / v), (int)(sb[d * B + b] / v)); winBin[d] = b;
        if (b2 < 0) second[d] = lmix(win[d], HEX(0xFFFFFF), .5f);
        else { int v2 = tmax(1, votes[d * B + b2]); second[d] = lrgb((int)(sr[d * B + b2] / v2), (int)(sg[d * B + b2] / v2), (int)(sb[d * B + b2] / v2)); }
    }
    int dot = tmax(3, (int)(M / 45)), sw = tmax(2, (int)(M / 60));
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        size_t i = (size_t)y * w + x; int d = lab[i]; int X = x0 + x, Y = y0 + y;
        bool edge = (x + 1 < w && lab[i + 1] != d) || (y + 1 < h && lab[i + w] != d) || x == 0 || y == 0 || x == w - 1 || y == h - 1;
        if (edge) { lset(X, Y, HEX(0x141414)); continue; }
        u32 p = lsrc(X, Y), o;
        if (c.variant == 1) o = lmix(p, win[d], .62f);
        else if (c.variant == 2) o = (((X + Y) / sw) & 1) ? win[d] : second[d];
        else o = win[d];
        if (c.variant != 1 && x % dot == dot / 2 && y % dot == dot / 2 && labA_bin(p, 12) != winBin[d]) { lcopy(X, Y, X, Y); continue; }   // the dissenters
        lset(X, Y, o);
    }
    // district labels
    for (int d = 0; d < n; d++) {
        if (cnt[d] < 120) continue;
        int lx = x0 + (int)(cx[d] / cnt[d]), ly = y0 + (int)(cy[d] / cnt[d]);
        char t[16]; snprintf(t, sizeof t, "D%d", d + 1); int tw = (int)strlen(t) * 4 - 1;
        lbox(lx - tw / 2 - 1, ly - 3, lx - tw / 2 + tw, ly + 3, [&](int X, int Y) { lset(X, Y, HEX(0xFFFFFF)); });
        ltext((float)(lx - tw / 2), (float)(ly - 2), 1.f, t, [&](int X, int Y) { lset(X, Y, HEX(0x141414)); });
    }
}

// ------------------------------------------------------------ 3. Rumour ------------------------------------------------------------
// click: a rumour spreads out from there through pixels who'll listen, its colour drifting with each retelling
static std::vector<short> labA_rg; static std::vector<int> labA_rf, labA_rn; static int labA_rx0, labA_ry0, labA_rw, labA_rh;
static float labA_racc, labA_rh0, labA_rs0;
static u32 labA_rumourCol(int g, int x, int y, u32 src, int variant, float str) {
    static const float drift[3] = { 0.5f, 1.6f, 3.5f };
    float h, s, v; labA_hsv(src, h, s, v);
    float hh = labA_rh0 + g * drift[lclampi(variant, 0, 2)] + (lhash(x, y, 77) - .5f) * 6.f;
    float a = .45f + .55f * str, ss = s + (labA_rs0 - s) * a, vv = tmax(v, .25f);
    if (variant == 2) { ss = lclampf(ss + g * 0.012f, 0, 1); vv = lclampf(vv + g * 0.005f, 0, 1); }
    return lmix(src, lfromhsv(hh, ss, vv, CA(src)), tmin(1.f, a * 1.3f));
}
static void labA_rumourStep(LabCtx& c) {
    int W = c.W, H = c.H; float R = c.r;
    if (c.step == 0) {
        labA_rx0 = tmax(0, (int)(c.x - R)); labA_ry0 = tmax(0, (int)(c.y - R));
        labA_rw = tmin(W, (int)(c.x + R) + 1) - labA_rx0; labA_rh = tmin(H, (int)(c.y + R) + 1) - labA_ry0;
        labA_ov.clear(); labA_rf.clear(); labA_rn.clear(); labA_racc = 0;
        if (labA_rw <= 0 || labA_rh <= 0) { c.done = true; return; }
        labA_rg.assign((size_t)labA_rw * labA_rh, -1);
        float h, s, v; labA_hsv(c.c1, h, s, v); if (s < .2f || v < .15f) { h = 320; s = .75f; } labA_rh0 = h; labA_rs0 = tmax(s, .55f);
        int px = (int)c.x - labA_rx0, py = (int)c.y - labA_ry0;
        if (px < 0 || py < 0 || px >= labA_rw || py >= labA_rh) { c.done = true; return; }
        labA_rg[(size_t)py * labA_rw + px] = 0; labA_rf.push_back(py * labA_rw + px);
        lset((int)c.x, (int)c.y, labA_rumourCol(0, (int)c.x, (int)c.y, lsrc((int)c.x, (int)c.y), c.variant, c.str));
    }
    labA_ovClear();
    labA_racc += R / 2.0f * tmin(c.dt, 0.05f);
    int thr = 34 * 34;
    while (labA_racc >= 1.f && !labA_rf.empty()) {
        labA_racc -= 1.f; labA_rn.clear();
        for (int f : labA_rf) {
            int fx = f % labA_rw, fy = f / labA_rw, g = labA_rg[f]; u32 fc = lsrc(labA_rx0 + fx, labA_ry0 + fy); bool keep = false;
            static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 };
            for (int k = 0; k < 4; k++) {
                int nx = fx + DX[k], ny = fy + DY[k]; if (nx < 0 || ny < 0 || nx >= labA_rw || ny >= labA_rh) continue;
                int ni = ny * labA_rw + nx; if (labA_rg[ni] >= 0) continue;
                int X = labA_rx0 + nx, Y = labA_ry0 + ny; float ddx = X + .5f - c.x, ddy = Y + .5f - c.y;
                float lim = R * (0.8f + 0.2f * lnoise(atan2f(ddy, ddx) * 2.f + 10, 0, c.seed));
                if (ddx * ddx + ddy * ddy > lim * lim) continue;
                u32 nc = lsrc(X, Y);
                if (labA_d2(nc, fc) > thr && lrand() > 0.015f) continue;   // won't listen (usually)
                if (lrand() < 0.55f) { labA_rg[ni] = (short)(g + 1); labA_rn.push_back(ni); lset(X, Y, labA_rumourCol(g + 1, X, Y, nc, c.variant, c.str)); }
                else keep = true;
            }
            if (keep) labA_rn.push_back(f);
        }
        labA_rf.swap(labA_rn);
    }
    if (labA_rf.empty()) { c.done = true; return; }
    for (int f : labA_rf) { int X = labA_rx0 + f % labA_rw, Y = labA_ry0 + f / labA_rw; labA_ovPut(X, Y, lmix(lget(X, Y), HEX(0xFFFFFF), .6f)); }
}
static void labA_ovEnd(LabCtx&) { labA_ovClear(); }

// ------------------------------------------------------------ 4. Support Group ------------------------------------------------------------
struct labA_Walker { float ox, oy, tx, ty, delay, dur, wob; u32 c, f; };
static std::vector<labA_Walker> labA_walk; static float labA_wT, labA_wEnd; static int labA_wsp;
static void labA_supportStep(LabCtx& c) {
    if (c.step == 0) {
        labA_walk.clear(); labA_wT = 0; labA_wEnd = 0; labA_ov.clear();
        float R = c.r; int x0 = (int)(c.sx - R) - 3, y0 = (int)(c.sy - R) - 3, x1 = (int)(c.sx + R) + 3, y1 = (int)(c.sy + R) + 3;
        labA_satBuild(x0, y0, x1, y1);
        struct S { int s, x, y; u32 m; }; std::vector<S> cand;
        ldisc(c.sx, c.sy, R, [&](int x, int y, float) {
            u32 m = labA_satMean(x - 2, y - 2, x + 2, y + 2); int s = labA_d2(lsrc(x, y), m); if (s > 28 * 28) cand.push_back({ s, x, y, m });
        });
        int N = (int)(3.14159f * R * R), K = lclampi((int)(N * (0.015f + 0.06f * c.str)), 6, 700); K = tmin(K, (int)cand.size());
        std::partial_sort(cand.begin(), cand.begin() + K, cand.end(), [](const S& a, const S& b) { return a.s > b.s; });
        cand.resize(K);
        if (K == 0) { c.done = true; return; }
        labA_wsp = tmax(1, (int)lroundf(c.r / 11.f)); int sp = labA_wsp;
        // the meeting: a round rug at the end of the line
        float s = sp * 0.7f, rr = s * sqrtf((float)K) + sp * 2.5f;
        lblendDot(c.x + 1, c.y + 1, rr + 1, HEX(0x000000), .3f);
        lblendDot(c.x, c.y, rr + 1, HEX(0x8C6A3C), 1.f); lblendDot(c.x, c.y, rr, HEX(0xF0E2C4), 1.f);
        const char* lbl = "SUPPORT GROUP"; float sc = rr > 40 ? 2.f : 1.f, tw = 13 * 4 * sc - sc;
        float ty = c.y - rr - 7 * sc; if (ty < 1) ty = c.y + rr + 3;
        lbox((int)(c.x - tw / 2) - 2, (int)ty - 2, (int)(c.x + tw / 2) + 2, (int)(ty + 5 * sc) + 1, [&](int X, int Y) { lset(X, Y, HEX(0xFFF6E0)); });
        ltext(c.x - tw / 2, ty, sc, lbl, [&](int X, int Y) { lset(X, Y, HEX(0x6A1040)); });
        std::vector<std::pair<float, int>> order; order.reserve(K);
        for (int i = 0; i < K; i++) { float h, ss, v; labA_hsv(lsrc(cand[i].x, cand[i].y), h, ss, v); order.push_back({ ss < .15f ? 400 + v : h, i }); }
        std::sort(order.begin(), order.end());
        for (int k = 0; k < K; k++) {
            const S& m = cand[order[k].second];
            lset(m.x, m.y, m.m);   // the gap closes over where they used to be
            float a = k * 2.39996f, r = s * sqrtf((float)k + .5f);
            labA_Walker w; w.ox = (float)m.x; w.oy = (float)m.y; w.tx = c.x + cosf(a) * r - sp * .5f; w.ty = c.y + sinf(a) * r - sp * .5f;
            float dist = sqrtf((w.tx - w.ox) * (w.tx - w.ox) + (w.ty - w.oy) * (w.ty - w.oy));
            w.delay = lrand() * 0.7f; w.dur = 0.6f + dist / (60.f + c.r * 3.f) * (0.8f + lrand() * 0.5f); w.wob = lrands() * 6.f;
            w.c = lsrc(m.x, m.y); w.f = lsrcfx(m.x, m.y); labA_walk.push_back(w); labA_wEnd = tmax(labA_wEnd, w.delay + w.dur);
        }
    }
    labA_ovClear(); labA_wT += tmin(c.dt, 0.05f);
    int sp = labA_wsp;
    for (auto& w : labA_walk) {
        float p = lclampf((labA_wT - w.delay) / w.dur, 0, 1);
        if (p <= 0) { labA_ovPut((int)w.ox, (int)w.oy, w.c, w.f); continue; }
        float e = p * p * (3 - 2 * p), dx = w.tx - w.ox, dy = w.ty - w.oy, L = sqrtf(dx * dx + dy * dy) + 1e-3f;
        float side = sinf(p * 3.14159f) * w.wob, hop = fabsf(sinf(p * 3.14159f * 7)) * (p < 1 ? 1.5f : 0);
        int X = (int)lroundf(w.ox + dx * e - dy / L * side), Y = (int)lroundf(w.oy + dy * e + dx / L * side - hop);
        for (int yy = 0; yy < sp; yy++) for (int xx = 0; xx < sp; xx++) labA_ovPut(X + xx, Y + yy, w.c, w.f);
    }
    if (labA_wT > labA_wEnd + 0.15f) c.done = true;
}
static void labA_supportEnd(LabCtx&) {
    labA_ovClear(); int sp = labA_wsp;
    for (auto& w : labA_walk) { int X = (int)lroundf(w.tx), Y = (int)lroundf(w.ty); for (int yy = 0; yy < sp; yy++) for (int xx = 0; xx < sp; xx++) lsetfx(X + xx, Y + yy, w.c, w.f); }
    labA_walk.clear();
}

// ------------------------------------------------------------ 5. Mediocrity ------------------------------------------------------------
static void labA_medioStep(LabCtx& c) {
    float R = c.r; int m = tmax(2, (int)(R / 4));
    labA_satBuild((int)(c.x - R) - m - 1, (int)(c.y - R) - m - 1, (int)(c.x + R) + m + 1, (int)(c.y + R) + m + 1);
    float thr = 14.f + 46.f * c.str;
    ldisc(c.x, c.y, R, [&](int x, int y, float d) {
        u32 s = lsrc(x, y), mn = labA_satMean(x - m, y - m, x + m, y + m);
        float mag = sqrtf((float)labA_d2(s, mn));
        u32 bland = lmix(mn, labA_grey(lluma(mn)), .6f);
        bland = lmix(bland, HEX(0xC8B9A0), .15f);   // a touch of beige
        float k = 1.9f + 1.5f * c.str;
        u32 odd = lrgb(CR(mn) + (int)((CR(s) - (int)CR(mn)) * k), CG(mn) + (int)((CG(s) - (int)CG(mn)) * k), CB(mn) + (int)((CB(s) - (int)CB(mn)) * k));
        odd = labA_satur(odd, 1.4f);
        float t = labA_smooth(thr * .7f, thr * 1.3f, mag);
        lblend(x, y, lmix(bland, odd, t), tmin(1.f, (1.f - d) * 4.f));
    });
}

// ------------------------------------------------------------ 6. Robin Hood ------------------------------------------------------------
struct labA_Rk { int l, x, y; float d; };
static std::vector<labA_Rk> labA_rk; static std::vector<int> labA_rnl;
static void labA_robinStep(LabCtx& c) {
    labA_rk.clear();
    long long sum = 0;
    ldisc(c.x, c.y, c.r, [&](int x, int y, float d) { int l = lluma(lget(x, y)); labA_rk.push_back({ l, x, y, d }); sum += l; });
    int N = (int)labA_rk.size(); if (N < 2) return;
    float mean = (float)sum / N;
    if (c.variant == 0) {
        std::sort(labA_rk.begin(), labA_rk.end(), [](const labA_Rk& a, const labA_Rk& b) { return a.l < b.l; });
        labA_rnl.resize(N);
        for (int i = 0; i < N; i++) { const labA_Rk& a = labA_rk[i]; const labA_Rk& b = labA_rk[N - 1 - i]; labA_rnl[i] = (int)lroundf(a.l + (b.l - a.l) * (0.1f + 0.9f * c.str)); }
        for (int i = 0; i < N; i++) {
            const labA_Rk& a = labA_rk[i]; float e = tmin(1.f, (1.f - a.d) * 3.f); int dl = (int)lroundf((labA_rnl[i] - a.l) * e); if (!dl) continue;
            u32 p = lget(a.x, a.y);
            if (dl > 0 && a.l < 40) p = lmix(p, HEX(0xE8C060), 0.25f);   // the poor get a little gold
            lset(a.x, a.y, lrgb(CR(p) + dl, CG(p) + dl, CB(p) + dl, CA(p)));
        }
    } else {   // trickle down: the rich get richer, and a thin trickle runs down from the top
        for (auto& a : labA_rk) {
            float e = tmin(1.f, (1.f - a.d) * 3.f); int dl = (int)lroundf((a.l - mean) * 0.25f * (0.4f + c.str) * e); u32 p = lget(a.x, a.y);
            lset(a.x, a.y, lrgb(CR(p) + dl, CG(p) + dl, CB(p) + dl, CA(p)));
            if (a.l > 170 && lrand() < 0.012f * (0.3f + c.str)) {
                int len = 3 + lrandi((int)(4 + c.r)); u32 tc = lmix(p, HEX(0xFFF0B0), .5f);
                for (int k = 1; k <= len; k++) lblend(a.x, a.y + k, tc, 0.7f * (1.f - (float)k / (len + 1)));
            }
        }
    }
}

// ------------------------------------------------------------ 7. Tax Collector ------------------------------------------------------------
static float labA_tx, labA_ty, labA_th, labA_tT; static double labA_tr, labA_tg, labA_tb, labA_tn; static std::vector<u8> labA_paid; static int labA_tface;
static const char* LABA_TAXMAN[] = { "..kkk..", "..kkk..", "..kkk..", ".kkkkk.", "..sss..", "..sks..", "..sss..", ".xxwxx.", "xxxwxxx", "s.xxx.s", "..xxx..", "..x.x..", "..x.x..", ".kk.kk." };
static u32 labA_taxCoin() {
    if (labA_tn < 1e-6) return HEX(0xE0B040);
    u32 c = lrgb((int)(labA_tr / labA_tn), (int)(labA_tg / labA_tn), (int)(labA_tb / labA_tn));
    return labA_satur(lmix(c, HEX(0xF0C040), .3f), 1.3f);
}
static void labA_taxStep(LabCtx& c) {
    int sc = tmax(2, (int)lroundf(c.r / 7.f));
    if (c.step == 0) {
        labA_tx = c.x; labA_ty = c.y; labA_th = lrand() * 6.2831853f; labA_tT = 0; labA_tr = labA_tg = labA_tb = labA_tn = 0;
        labA_paid.assign((size_t)c.W * c.H, 0); labA_ov.clear(); labA_tface = 1;
    }
    labA_ovClear();
    float dt = tmin(c.dt, 0.05f); labA_tT += dt;
    float v = 30.f + c.r * 1.4f;
    labA_th += (lnoise(labA_tT * 0.9f, 3, c.seed) - .5f) * 3.5f * dt;
    float nx = labA_tx + cosf(labA_th) * v * dt, ny = labA_ty + sinf(labA_th) * v * dt, mg = 6.f * sc;
    if (nx < mg || nx > c.W - mg) { labA_th = 3.14159f - labA_th; nx = lclampf(nx, mg, c.W - mg); }
    if (ny < mg * 2 || ny > c.H - mg) { labA_th = -labA_th; ny = lclampf(ny, mg * 2, c.H - mg); }
    if (fabsf(nx - labA_tx) > 0.01f) labA_tface = nx > labA_tx ? 1 : -1;
    labA_tx = nx; labA_ty = ny;
    float rate = 0.2f + 0.7f * c.str;
    ldisc(labA_tx, labA_ty, c.r, [&](int x, int y, float) {
        size_t i = (size_t)y * c.W + x; if (labA_paid[i]) return; labA_paid[i] = 1;
        u32 p = lget(x, y); int l = lluma(p); float pr = rate * (l / 255.f + .2f);   // the rich pay more
        u32 np = lmix(p, labA_grey((int)(l * .8f)), pr);
        labA_tr += CR(p) * pr; labA_tg += CG(p) * pr; labA_tb += CB(p) * pr; labA_tn += pr;
        lset(x, y, withA(np, CA(p)));
    });
    // the taxman and his sack
    int sw = 7 * sc, shh = 14 * sc, X = (int)labA_tx - sw / 2, Y = (int)labA_ty - shh + 2 * sc;
    float sr = tmin(c.r, sc * (1.5f + sqrtf((float)labA_tn) * 0.09f));
    float bx = labA_tx + labA_tface * (sw * .5f + sr + 1), by = labA_ty - sr * .6f;
    u32 coin = labA_taxCoin();
    ldisc(bx, by, sr + 1, [&](int x, int y, float) { labA_ovPut(x, y, HEX(0x000000)); });
    ldisc(bx, by, sr, [&](int x, int y, float d) { labA_ovPut(x, y, lmix(coin, HEX(0xFFFFFF), d < .4f ? .25f : 0.f)); });
    if (sr >= 4) ltext(bx - 1, by - 2, 1, "$", [&](int x, int y) { labA_ovPut(x, y, HEX(0x000000)); });
    labA_sprite(LABA_TAXMAN, 14, X, Y, sc, true, labA_tface < 0);
    if (labA_tT > 3.8f) c.done = true;
}
static void labA_taxEnd(LabCtx& c) {
    labA_ovClear(); if (labA_tn < 1e-6) return;
    u32 coin = labA_taxCoin(), dark = lmix(coin, HEX(0x000000), .45f), lite = lmix(coin, HEX(0xFFFFFF), .4f);
    int sc = tmax(2, (int)lroundf(c.r / 7.f)), n = lclampi((int)(sqrtf((float)labA_tn) * 0.5f), 3, 24);
    float cw = 3.5f * sc, ch = 1.2f * sc;
    for (int k = 0; k < n; k++) {
        int pile = k % 3; float px = labA_tx + (pile - 1) * (cw * 2 + 1), py = labA_ty - (k / 3) * (ch + 1) + (pile == 1 ? 0 : 1);
        lbox((int)(px - cw - 1), (int)(py - ch - 1), (int)(px + cw + 1), (int)(py + ch + 2), [&](int x, int y) {
            float dx = (x + .5f - px) / (cw + .5f), dy = (y + .5f - py) / (ch + .5f), dy2 = (y - .5f - py) / (ch + .5f);
            if (dx * dx + dy * dy <= 1.f) lset(x, y, dx * dx + dy * dy > .55f ? dark : lite);
            else if (dx * dx + dy2 * dy2 <= 1.f) lset(x, y, dark);
        });
    }
    labA_paid.clear(); labA_paid.shrink_to_fit();
}

// ------------------------------------------------------------ 8. Census ------------------------------------------------------------
static void labA_censusStep(LabCtx& c) {
    int x0 = (int)fminf(c.sx, c.x), x1 = (int)fmaxf(c.sx, c.x), y0 = (int)fminf(c.sy, c.y), y1 = (int)fmaxf(c.sy, c.y);
    x0 = tmax(0, x0); y0 = tmax(0, y0); x1 = tmin(c.W - 1, x1); y1 = tmin(c.H - 1, y1);
    int w = x1 - x0 + 1, h = y1 - y0 + 1; if (w < 8 || h < 12) return;
    const int G = 15;
    struct P { int g, l; int x, y; }; std::vector<P> px; px.reserve((size_t)w * h);
    int cnt[G] = {};
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { u32 p = lsrc(x, y); int g = labA_bin(p, 12); cnt[g]++; px.push_back({ g, lluma(p), x, y }); }
    std::sort(px.begin(), px.end(), [](const P& a, const P& b) { return a.g != b.g ? a.g < b.g : a.l < b.l; });
    int total = w * h, start[G + 1]; start[0] = 0; for (int g = 0; g < G; g++) start[g + 1] = start[g] + cnt[g];
    std::vector<int> groups; for (int g = 0; g < G; g++) if (cnt[g] > 0 && cnt[g] >= total / 400) groups.push_back(g);
    int lb = h >= 40 ? 9 : 2, gap = 1;
    while (!groups.empty() && (w - gap) / (int)groups.size() - gap < 3) {   // too many to fit: the smallest don't get counted
        int sm = 0; for (int k = 1; k < (int)groups.size(); k++) if (cnt[groups[k]] < cnt[groups[sm]]) sm = k; groups.erase(groups.begin() + sm);
    }
    int ng = (int)groups.size(); if (!ng) return;
    int cw = (w - gap) / ng - gap, used = ng * (cw + gap) + gap, ox = x0 + (w - used) / 2 + gap;
    int ha = h - lb - 9, mx = 0; for (int g : groups) mx = tmax(mx, cnt[g]);
    float sf = tmin(1.f, (float)ha * cw / mx);
    lbox(x0, y0, x1, y1, [&](int x, int y) { lpaint(x, y, 1.f, true); });   // fresh census form
    for (int k = 0; k < ng; k++) {
        int g = groups[k], n = tmax(1, (int)(cnt[g] * sf)), cx = ox + k * (cw + gap);
        for (int j = 0; j < n; j++) {
            const P& p = px[start[g] + (int)((long long)j * cnt[g] / n)];
            int row = j / cw, col = j % cw; lcopy(cx + col, y1 - 1 - row, p.x, p.y);
        }
        int top = y1 - 1 - (n + cw - 1) / cw;
        char t[16]; int pc = (int)lroundf(cnt[g] * 100.f / total);
        if (pc >= 1) { snprintf(t, sizeof t, "%d", pc); int tw = (int)strlen(t) * 4 - 1; if (tw <= cw + 2) ltext((float)(cx + (cw - tw) / 2), (float)(top - 6), 1.f, t, [&](int X, int Y) { if (Y > y0) lset(X, Y, HEX(0x303030)); }); }
    }
    lbox(x0, y1, x1, y1, [&](int x, int y) { lset(x, y, HEX(0x202020)); });
    if (lb > 2 && w >= 30) ltext((float)x0 + 2, (float)y0 + 2, 1.f, "CENSUS", [&](int X, int Y) { lset(X, Y, HEX(0x202020)); });
}

// ------------------------------------------------------------ 9. Moving Day (Schelling) ------------------------------------------------------------
static std::vector<u8> labA_grp; static std::vector<int> labA_unh;
static int labA_group(u32 p, int variant) {
    if (variant == 1) return lluma(p) * 4 / 256;
    if (variant == 2) return labA_bin(p, 6) * 2 + (lluma(p) > 128);
    return labA_bin(p, 6);
}
static void labA_movingStep(LabCtx& c) {
    float R = c.r; int x0 = tmax(0, (int)(c.x - R) - 2), y0 = tmax(0, (int)(c.y - R) - 2), x1 = tmin(c.W - 1, (int)(c.x + R) + 2), y1 = tmin(c.H - 1, (int)(c.y + R) + 2);
    int w = x1 - x0 + 1, h = y1 - y0 + 1; if (w < 3 || h < 3) return;
    labA_grp.resize((size_t)w * h);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) labA_grp[(size_t)y * w + x] = (u8)labA_group(lget(x0 + x, y0 + y), c.variant);
    float tol = 0.3f + 0.55f * c.str;
    auto same = [&](int x, int y, int g, int skipx, int skipy) {
        int n = 0, t = 0;
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
            if (!dx && !dy) continue;
            int X = x + dx, Y = y + dy; if (X < 0 || Y < 0 || X >= w || Y >= h || (X == skipx && Y == skipy)) continue;
            t++; if (labA_grp[(size_t)Y * w + X] == g) n++;
        }
        return t ? (float)n / t : 1.f;
    };
    // moving vans: a few households swap at random along the borders...
    int vans = (int)(3.14159f * R * R * 0.012f) + 1;
    for (int v = 0; v < vans; v++) {
        float a = lrand() * 6.2831853f, rr = sqrtf(lrand()) * R; int ax = (int)(c.x + cosf(a) * rr) - x0, ay = (int)(c.y + sinf(a) * rr) - y0;
        int bx = ax + lrandi(7) - 3, by = ay + lrandi(7) - 3;
        if (ax < 0 || ay < 0 || bx < 0 || by < 0 || ax >= w || bx >= w || ay >= h || by >= h) continue;
        size_t ia = (size_t)ay * w + ax, ib = (size_t)by * w + bx; if (labA_grp[ia] == labA_grp[ib]) continue;
        int AX = x0 + ax, AY = y0 + ay, BX = x0 + bx, BY = y0 + by;
        u32 ca = lget(AX, AY), fa = lgetfx(AX, AY), cb = lget(BX, BY), fb = lgetfx(BX, BY);
        lsetfx(AX, AY, cb, fb); lsetfx(BX, BY, ca, fa); std::swap(labA_grp[ia], labA_grp[ib]);
    }
    // ...then everyone unhappy with the neighbours trades houses with someone who'd rather live there
    int passes = 2 + (int)(c.str * 3);
    for (int pass = 0; pass < passes; pass++) {
        labA_unh.clear();
        ldisc(c.x, c.y, R, [&](int X, int Y, float) { int x = X - x0, y = Y - y0; if (same(x, y, labA_grp[(size_t)y * w + x], -9, -9) < tol) labA_unh.push_back(y * w + x); });
        int n = (int)labA_unh.size(); if (n < 2) return;
        for (int i = n - 1; i > 0; i--) std::swap(labA_unh[i], labA_unh[lrandi(i + 1)]);
        for (int i = 0; i + 1 < n; i += 2) {
            int a = labA_unh[i], b = labA_unh[i + 1], ax = a % w, ay = a / w, bx = b % w, by = b / w; int ga = labA_grp[a], gb = labA_grp[b];
            if (ga == gb) continue;
            float before = same(ax, ay, ga, -9, -9) + same(bx, by, gb, -9, -9), after = same(bx, by, ga, ax, ay) + same(ax, ay, gb, bx, by);
            if (after <= before) continue;
            int AX = x0 + ax, AY = y0 + ay, BX = x0 + bx, BY = y0 + by;
            u32 ca = lget(AX, AY), fa = lgetfx(AX, AY), cb = lget(BX, BY), fb = lgetfx(BX, BY);
            lsetfx(AX, AY, cb, fb); lsetfx(BX, BY, ca, fa); labA_grp[a] = (u8)gb; labA_grp[b] = (u8)ga;
        }
    }
}

// ------------------------------------------------------------ 10. Pied Piper ------------------------------------------------------------
static u32 labA_pipeCol; static std::vector<std::pair<float, int>> labA_pf; static std::vector<u8> labA_pm;
static void labA_piperBegin(LabCtx& c) { labA_pipeCol = lsrc((int)c.x, (int)c.y); }
static void labA_piperStep(LabCtx& c) {
    float R2 = c.r * 2.6f; int x0 = tmax(0, (int)(c.x - R2) - 1), y0 = tmax(0, (int)(c.y - R2) - 1), x1 = tmin(c.W - 1, (int)(c.x + R2) + 1), y1 = tmin(c.H - 1, (int)(c.y + R2) + 1);
    int w = x1 - x0 + 1, h = y1 - y0 + 1; if (w < 2 || h < 2) return;
    int tol = (int)(20 + 80 * c.str); tol *= tol;
    labA_pm.resize((size_t)w * h);
    int iters = w * h > 60000 ? 1 : 2 + (int)(c.str * 2);
    for (int it = 0; it < iters; it++) {
        labA_pf.clear();
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            bool f = labA_d2(lget(x0 + x, y0 + y), labA_pipeCol) < tol; labA_pm[(size_t)y * w + x] = f;
            if (f) { float dx = x0 + x + .5f - c.x, dy = y0 + y + .5f - c.y, d = dx * dx + dy * dy; if (d < R2 * R2) labA_pf.push_back({ d, y * w + x }); }
        }
        std::sort(labA_pf.begin(), labA_pf.end());
        for (auto& e : labA_pf) {
            if (e.first < 2.f) continue;
            int x = e.second % w, y = e.second / w; float dx = c.x - (x0 + x + .5f), dy = c.y - (y0 + y + .5f);
            int sx = dx > 0 ? 1 : -1, sy = dy > 0 ? 1 : -1; bool hor = lrand() * (fabsf(dx) + fabsf(dy)) < fabsf(dx);
            for (int tries = 0; tries < 2; tries++, hor = !hor) {
                int nx = x + (hor ? sx : 0), ny = y + (hor ? 0 : sy); if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
                size_t ni = (size_t)ny * w + nx; if (labA_pm[ni]) continue;
                int AX = x0 + x, AY = y0 + y, BX = x0 + nx, BY = y0 + ny;
                if (selAt(AX, AY) <= 0 || selAt(BX, BY) <= 0) continue;
                u32 ca = lget(AX, AY), fa = lgetfx(AX, AY), cb = lget(BX, BY), fb = lgetfx(BX, BY);
                lsetfx(AX, AY, cb, fb); lsetfx(BX, BY, ca, fa); labA_pm[ni] = 1; labA_pm[(size_t)y * w + x] = 0; break;
            }
        }
    }
}

// ------------------------------------------------------------ 11. Picket Line ------------------------------------------------------------
static void labA_picketStep(LabCtx& c) {
    int x0 = (int)fminf(c.sx, c.x), x1 = (int)fmaxf(c.sx, c.x), y0 = (int)fminf(c.sy, c.y), y1 = (int)fmaxf(c.sy, c.y);
    x0 = tmax(0, x0); y0 = tmax(0, y0); x1 = tmin(c.W - 1, x1); y1 = tmin(c.H - 1, y1);
    int w = x1 - x0 + 1, h = y1 - y0 + 1; if (w < 6 || h < 6) return;
    int ps = tmax(1, (int)lroundf(tmin(w, h) / 90.f));
    // lights off inside: everyone walked out
    lbox(x0, y0, x1, y1, [&](int x, int y) { u32 p = lsrc(x, y); lset(x, y, withA(lmix(labA_grey(lluma(p) / 2), HEX(0x101828), .55f), CA(p))); });
    if (w > 30 && h > 14) {   // a CLOSED sign on the door
        int tw = 6 * 4 - 1, bx = (x0 + x1) / 2 - tw / 2 - 2, by = (y0 + y1) / 2 - 4;
        lbox(bx, by, bx + tw + 3, by + 8, [&](int x, int y) { lset(x, y, HEX(0xFFFFFF)); });
        ltext((float)bx + 2, (float)by + 2, 1.f, "CLOSED", [&](int x, int y) { lset(x, y, HEX(0xC01010)); });
    }
    // the strikers: little people made of the pixels that worked there, standing round the outside
    float dens = 0.45f + 0.55f * c.str;
    auto person = [&](int px, int py, int ix, int iy) {   // feet at (px, py)
        if (lrand() > dens) return;
        u32 b = lsrc(lclampi(ix + lrandi(5) - 2, x0, x1), lclampi(iy + lrandi(5) - 2, y0, y1)), hd = lmix(b, HEX(0xFFE0C0), .5f);
        lbox(px, py - 3 * ps + 1, px + 2 * ps - 1, py, [&](int x, int y) { lset(x, y, b); });
        lbox(px, py - 5 * ps + 1, px + 2 * ps - 1, py - 3 * ps, [&](int x, int y) { lset(x, y, hd); });
        lset(px, py - 4 * ps, HEX(0x202020));
    };
    int step = 3 * ps, ph = 5 * ps + 1;
    for (int row = 0; row < 2; row++) {
        int off = row * ps + 2;
        for (int x = x0 - off - (row ? step / 2 : 0); x <= x1 + off; x += step) { int j = lrandi(2); person(x, y0 - 2 - row * (ph - 2) + j, x, y0 + 3); person(x, y1 + ph + 1 + row * (ph - 2) - j, x, y1 - 3); }
        for (int y = y0 + ph; y <= y1 + 2; y += 2 * ps + 1) { int j = lrandi(2); person(x0 - 2 * ps - 1 - row * (step + 1) - j, y, x0 + 3, y); person(x1 + 2 + row * (step + 1) + j, y, x1 - 3, y); }
    }
    // picket signs
    static const char* words[] = { "NO", "PAY", "FAIR", "NO", "UNION", "WHY" };
    auto sign = [&](int sx, int sy) {   // stick bottom at (sx, sy)
        const char* t = words[lrandi(6)]; int tw = (int)strlen(t) * 4 - 1, bw = tw + 3, sh = 5 * ps + 3;
        lbox(sx, sy - sh, sx, sy, [&](int x, int y) { lset(x, y, HEX(0x7A4A1A)); });
        int bx = sx - bw / 2, by = sy - sh - 8;
        lbox(bx - 1, by - 1, bx + bw, by + 7, [&](int x, int y) { lset(x, y, HEX(0x202020)); });
        lbox(bx, by, bx + bw - 1, by + 6, [&](int x, int y) { lset(x, y, HEX(0xFFFFFF)); });
        ltext((float)bx + 2, (float)by + 1, 1.f, t, [&](int x, int y) { lset(x, y, HEX(0xC01010)); });
    };
    int every = tmax(18, 26 * ps);
    for (int x = x0 + 6; x <= x1 - 4; x += every) { sign(x + lrandi(5), y0 - 3 - 5 * ps); sign(x + every / 2 + lrandi(5), y1 + 10 * ps + 3); }
}

// ------------------------------------------------------------ 12. House Swap ------------------------------------------------------------
static std::vector<u32> labA_hA, labA_hAf, labA_hB, labA_hBf; static std::vector<int> labA_hOff; static float labA_hT;
static void labA_swapStep(LabCtx& c) {
    float R = c.r;
    if (c.step == 0) {
        labA_hA.clear(); labA_hAf.clear(); labA_hB.clear(); labA_hBf.clear(); labA_hOff.clear(); labA_hT = 0; labA_ov.clear();
        int ir = (int)ceilf(R);
        for (int dy = -ir; dy <= ir; dy++) for (int dx = -ir; dx <= ir; dx++) {
            if (dx * dx + dy * dy > R * R) continue;
            labA_hOff.push_back(dx); labA_hOff.push_back(dy);
            int ax = (int)c.sx + dx, ay = (int)c.sy + dy, bx = (int)c.x + dx, by = (int)c.y + dy;
            labA_hA.push_back(lsrc(ax, ay)); labA_hAf.push_back(lsrcfx(ax, ay)); labA_hB.push_back(lsrc(bx, by)); labA_hBf.push_back(lsrcfx(bx, by));
        }
        // both houses stand empty while everyone moves
        u32 empty = lmix(c.c2, HEX(0x808080), .2f);
        for (size_t k = 0; k < labA_hA.size(); k++) {
            int dx = labA_hOff[k * 2], dy = labA_hOff[k * 2 + 1];
            lblend((int)c.sx + dx, (int)c.sy + dy, empty, .8f); lblend((int)c.x + dx, (int)c.y + dy, empty, .8f);
        }
    }
    labA_ovClear(); labA_hT += tmin(c.dt, 0.05f);
    float ax = c.sx, ay = c.sy, bx = c.x, by = c.y, dx = bx - ax, dy = by - ay, L = sqrtf(dx * dx + dy * dy) + 1e-3f, nx = -dy / L, ny = dx / L;
    float bulge = tmax(R * 1.2f, L * 0.3f), dur = 1.1f;
    bool any = false;
    for (size_t k = 0; k < labA_hA.size(); k++) {
        int ox = labA_hOff[k * 2], oy = labA_hOff[k * 2 + 1];
        float dl = lhash(ox, oy, c.seed) * 0.7f, p = lclampf((labA_hT - dl) / dur, 0, 1); if (p < 1) any = true;
        float e = p * p * (3 - 2 * p), s = sinf(e * 3.14159f) * bulge, hop = fabsf(sinf(e * 3.14159f * 6)) * 1.5f;
        labA_ovPut((int)lroundf(ax + ox + dx * e + nx * s), (int)lroundf(ay + oy + dy * e + ny * s - hop), labA_hA[k], labA_hAf[k]);
        labA_ovPut((int)lroundf(bx + ox - dx * e - nx * s), (int)lroundf(by + oy - dy * e - ny * s - hop), labA_hB[k], labA_hBf[k]);
    }
    if (!any) c.done = true;
}
static void labA_swapEnd(LabCtx& c) {
    labA_ovClear();
    for (size_t k = 0; k < labA_hA.size(); k++) { int ox = labA_hOff[k * 2], oy = labA_hOff[k * 2 + 1]; lsetfx((int)c.sx + ox, (int)c.sy + oy, labA_hB[k], labA_hBf[k]); }
    for (size_t k = 0; k < labA_hA.size(); k++) { int ox = labA_hOff[k * 2], oy = labA_hOff[k * 2 + 1]; lsetfx((int)c.x + ox, (int)c.y + oy, labA_hA[k], labA_hAf[k]); }
    labA_hA.clear(); labA_hB.clear(); labA_hAf.clear(); labA_hBf.clear(); labA_hOff.clear();
}

// ------------------------------------------------------------ 13. Shy ------------------------------------------------------------
static std::vector<int> labA_shyPix; static std::vector<u32> labA_shyC, labA_shyF; static float labA_shyDx, labA_shyDy, labA_shyT;
static void labA_shyStep(LabCtx& c) {
    int W = c.W, H = c.H;
    if (c.step == 0) {
        labA_shyPix.clear(); labA_shyC.clear(); labA_shyF.clear(); labA_shyT = 0; labA_ov.clear(); labA_shyDx = labA_shyDy = 0;
        int sx = lclampi((int)c.x, 0, W - 1), sy = lclampi((int)c.y, 0, H - 1); u32 seedc = lsrc(sx, sy);
        int tol = (int)(18 + 60 * c.str); tol *= tol;
        std::vector<u8> in((size_t)W * H, 0); std::vector<int> st; st.push_back(sy * W + sx); in[(size_t)sy * W + sx] = 1;
        int cap = tmin(W * H / 2, 400000), bx0 = sx, bx1 = sx, by0 = sy, by1 = sy; long long cx = 0, cy = 0;
        while (!st.empty() && (int)labA_shyPix.size() < cap) {
            int i = st.back(); st.pop_back(); labA_shyPix.push_back(i); int x = i % W, y = i / W; cx += x; cy += y;
            bx0 = tmin(bx0, x); bx1 = tmax(bx1, x); by0 = tmin(by0, y); by1 = tmax(by1, y);
            static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 };
            for (int k = 0; k < 4; k++) {
                int nx = x + DX[k], ny = y + DY[k]; if (nx < 0 || ny < 0 || nx >= W || ny >= H) continue;
                size_t ni = (size_t)ny * W + nx; if (in[ni] || selAt(nx, ny) <= 0) continue;
                if (labA_d2(lsrc(nx, ny), seedc) > tol) continue;
                in[ni] = 1; st.push_back((int)ni);
            }
        }
        for (int i : st) in[i] = 0;   // queued but never reached (over the cap)
        int n = (int)labA_shyPix.size(); if (n < 4) { c.done = true; return; }
        float mx = (float)cx / n, my = (float)cy / n;
        float dl = mx, dr = W - mx, dtp = my, db = H - my, best = tmin(tmin(dl, dr), tmin(dtp, db));
        int bw = bx1 - bx0 + 1, bh = by1 - by0 + 1, peekW = tmax(3, bw / 4), peekH = tmax(3, bh / 4);
        if (best == dl) labA_shyDx = (float)(peekW - 1 - bx1); else if (best == dr) labA_shyDx = (float)(W - peekW - bx0);
        else if (best == dtp) labA_shyDy = (float)(peekH - 1 - by1); else labA_shyDy = (float)(H - peekH - by0);
        for (int i : labA_shyPix) { int x = i % W, y = i / W; labA_shyC.push_back(lmix(lsrc(x, y), HEX(0xFF6090), .12f + .1f * c.str)); labA_shyF.push_back(lsrcfx(x, y)); }
        int bw2 = bx1 - bx0 + 1, bh2 = by1 - by0 + 1; std::vector<int> L((size_t)bw2 * bh2), Rr(L.size()), U(L.size()), D(L.size());
        auto inR = [&](int x, int y) { return x >= 0 && y >= 0 && x < W && y < H && in[(size_t)y * W + x]; };
        for (int y = by0; y <= by1; y++) {
            int last = bx0 - 1; for (int x = bx0; x <= bx1; x++) { if (!inR(x, y)) last = x; else L[(size_t)(y - by0) * bw2 + x - bx0] = last; }
            last = bx1 + 1; for (int x = bx1; x >= bx0; x--) { if (!inR(x, y)) last = x; else Rr[(size_t)(y - by0) * bw2 + x - bx0] = last; }
        }
        for (int x = bx0; x <= bx1; x++) {
            int last = by0 - 1; for (int y = by0; y <= by1; y++) { if (!inR(x, y)) last = y; else U[(size_t)(y - by0) * bw2 + x - bx0] = last; }
            last = by1 + 1; for (int y = by1; y >= by0; y--) { if (!inR(x, y)) last = y; else D[(size_t)(y - by0) * bw2 + x - bx0] = last; }
        }
        for (int i : labA_shyPix) {   // fill in where it was standing, from what's round it (row and column guesses)
            int x = i % W, y = i / W; size_t k = (size_t)(y - by0) * bw2 + x - bx0; int l = L[k], r = Rr[k], u = U[k], d = D[k];
            float acc[3] = { 0, 0, 0 }, wsum = 0;
            auto add = [&](int px, int py, float wgt) { if (px < 0 || py < 0 || px >= W || py >= H) return; u32 q = lsrc(px, py); acc[0] += CR(q) * wgt; acc[1] += CG(q) * wgt; acc[2] += CB(q) * wgt; wsum += wgt; };
            add(l, y, 1.f / (x - l)); add(r, y, 1.f / (r - x)); add(x, u, 1.f / (y - u)); add(x, d, 1.f / (d - y));
            if (wsum > 0) lset(x, y, lrgb((int)(acc[0] / wsum), (int)(acc[1] / wsum), (int)(acc[2] / wsum))); else lset(x, y, c.c2);
        }
    }
    labA_ovClear(); labA_shyT += tmin(c.dt, 0.05f);
    float p = lclampf(labA_shyT / 1.3f, 0, 1), t = p - 1, e = 1 + 2.4f * t * t * t + 1.4f * t * t;   // a dash, a little overshoot, then a peek back
    int ox = (int)lroundf(labA_shyDx * e), oy = (int)lroundf(labA_shyDy * e);
    if (p < 1) for (size_t k = 0; k < labA_shyPix.size(); k++) { int i = labA_shyPix[k]; labA_ovPut(i % W + ox, i / W + oy, labA_shyC[k], labA_shyF[k]); }
    if (p >= 1) c.done = true;
}
static void labA_shyEnd(LabCtx& c) {
    labA_ovClear(); int W = c.W, ox = (int)lroundf(labA_shyDx), oy = (int)lroundf(labA_shyDy);
    for (size_t k = 0; k < labA_shyPix.size(); k++) { int i = labA_shyPix[k]; lsetfx(i % W + ox, i / W + oy, labA_shyC[k], labA_shyF[k]); }
    labA_shyPix.clear(); labA_shyC.clear(); labA_shyF.clear();
}

// ------------------------------------------------------------ 14. Amnesia ------------------------------------------------------------
static void labA_amnesiaStep(LabCtx& c) {
    int cell = tmax(3, (int)(c.r / 2.5f)); float reach = c.r * 1.6f;
    ldisc(c.x, c.y, c.r, [&](int x, int y, float d) {
        int det = 0;
        for (int k = 1; k <= 2; k++) det = tmax(det, abs(lluma(lsrc(x + k, y)) - lluma(lsrc(x - k, y))) + abs(lluma(lsrc(x, y + k)) - lluma(lsrc(x, y - k))));
        float boring = 1.f - labA_smooth(10.f, 45.f, (float)det);
        int cx = (int)floorf((float)x / cell), cy = (int)floorf((float)y / cell);
        if (lhash(cx, cy, c.seed) > 0.35f + 0.6f * c.str) return;   // this bit is remembered fine
        float ox = (lhash(cx, cy, c.seed + 1) - .5f) * 2 * reach, oy = (lhash(cx, cy, c.seed + 2) - .5f) * 2 * reach, hs = (lhash(cx, cy, c.seed + 3) - .5f) * 90.f;
        u32 m = lsrc(x + (int)ox, y + (int)oy); float h, s, v; labA_hsv(m, h, s, v);
        u32 wrong = lfromhsv(h + hs, s * .75f, v); wrong = lmix(wrong, HEX(0xEDE6D6), .22f);
        lblend(x, y, wrong, boring * (0.55f + 0.45f * c.str) * tmin(1.f, (1.f - d) * 3.f));
    });
}

// ------------------------------------------------------------ 15. Echo Chamber ------------------------------------------------------------
static void labA_echoStep(LabCtx& c) {
    float R = c.r; int x0 = (int)(c.x - R) - 3, y0 = (int)(c.y - R) - 3, x1 = (int)(c.x + R) + 3, y1 = (int)(c.y + R) + 3;
    labA_grab(x0, y0, x1, y1);
    int T = (int)(26 + 40 * c.str); T *= T;
    ldisc(c.x, c.y, R, [&](int x, int y, float d) {
        u32 me = labA_bc[labA_bi(x, y)]; int ar = 0, ag = 0, ab = 0, an = 0, dr = 0, dg = 0, db = 0, dn = 0;
        for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) {
            u32 q = labA_bc[labA_bi(x + dx, y + dy)];
            if (labA_d2(q, me) < T) { ar += CR(q); ag += CG(q); ab += CB(q); an++; } else { dr += CR(q); dg += CG(q); db += CB(q); dn++; }
        }
        float r = (float)ar / an, g = (float)ag / an, b = (float)ab / an;
        if (dn) { float k = 0.25f; r += (r - (float)dr / dn) * k; g += (g - (float)dg / dn) * k; b += (b - (float)db / dn) * k; }
        u32 o = labA_satur(lrgb((int)lroundf(r), (int)lroundf(g), (int)lroundf(b)), 1.06f);
        lblend(x, y, o, tmin(1.f, (1.f - d) * 3.f));
    });
}

// ------------------------------------------------------------ 16. Hourglass ------------------------------------------------------------
static std::vector<u32> labA_gc, labA_gf; static std::vector<u8> labA_gin, labA_ghas; static int labA_gx0, labA_gy0, labA_gw, labA_gh, labA_gidle;
static void labA_hourStep(LabCtx& c) {
    float R = c.r; int neck = tmax(1, (int)(R / 9));
    if (c.step == 0) {
        labA_gidle = 0;
        labA_gx0 = (int)(c.x - R) - 1; labA_gy0 = (int)(c.y - 2 * R) - 1; labA_gw = (int)(2 * R) + 3; labA_gh = (int)(4 * R) + 3;
        size_t N = (size_t)labA_gw * labA_gh; labA_gc.assign(N, 0); labA_gf.assign(N, 0); labA_gin.assign(N, 0); labA_ghas.assign(N, 0);
        for (int y = 0; y < labA_gh; y++) for (int x = 0; x < labA_gw; x++) {
            float dy = labA_gy0 + y + .5f - c.y, dx = labA_gx0 + x + .5f - c.x, t = fabsf(dy) / (2 * R);
            if (t > 1) continue;
            float hw = neck * .5f + (R - neck * .5f) * powf(sinf(3.14159f * tmin(t, 1.f)), 0.6f);
            if (t > .85f) hw *= labA_smooth(1.f, .85f, t) * .4f + .6f;
            int X = labA_gx0 + x, Y = labA_gy0 + y;
            if (fabsf(dx) <= hw && lin(X, Y) && selAt(X, Y) > 0) labA_gin[(size_t)y * labA_gw + x] = 1;
        }
        // the glass is the edge of the shape; the sand is the top half of the picture
        std::vector<u8> wall(N, 0);
        for (int y = 0; y < labA_gh; y++) for (int x = 0; x < labA_gw; x++) {
            size_t i = (size_t)y * labA_gw + x; if (!labA_gin[i]) continue;
            bool e = x == 0 || y == 0 || x == labA_gw - 1 || y == labA_gh - 1 || !labA_gin[i - 1] || !labA_gin[i + 1] || !labA_gin[i - labA_gw] || !labA_gin[i + labA_gw];
            if (e && !(fabsf(labA_gy0 + y + .5f - c.y) < 1.5f)) wall[i] = 1;
        }
        for (size_t i = 0; i < N; i++) if (wall[i]) { labA_gin[i] = 0; int X = labA_gx0 + (int)(i % labA_gw), Y = labA_gy0 + (int)(i / labA_gw); lset(X, Y, HEX(0x506070)); }
        for (int y = 0; y < labA_gh; y++) for (int x = 0; x < labA_gw; x++) {
            size_t i = (size_t)y * labA_gw + x; if (!labA_gin[i]) continue; int X = labA_gx0 + x, Y = labA_gy0 + y;
            if (Y < c.y) { labA_ghas[i] = 1; labA_gc[i] = lsrc(X, Y); labA_gf[i] = lsrcfx(X, Y); }
        }
        int capH = tmax(2, (int)(R / 7)); u32 wood = HEX(0x8A5A2A), dk = HEX(0x4A2A0A);
        int ty = (int)(c.y - 2 * R), by = (int)(c.y + 2 * R);
        lbox((int)(c.x - R) - 3, ty - capH - 1, (int)(c.x + R) + 3, ty, [&](int X, int Y) { lset(X, Y, Y == ty - capH - 1 ? dk : wood); });
        lbox((int)(c.x - R) - 3, by, (int)(c.x + R) + 3, by + capH + 1, [&](int X, int Y) { lset(X, Y, Y == by + capH + 1 ? dk : wood); });
    }
    int sub = tmin(14, 2 + (int)(R / 5) * (1 + (int)(c.str * 2))), moved = 0;
    int w = labA_gw, h = labA_gh;
    for (int s = 0; s < sub; s++) {
        for (int y = h - 2; y >= 0; y--) {
            bool rev = lrand() < .5f;
            for (int k = 0; k < w; k++) {
                int x = rev ? w - 1 - k : k; size_t i = (size_t)y * w + x; if (!labA_ghas[i]) continue;
                size_t b = i + w; int to = -1;
                if (labA_gin[b] && !labA_ghas[b]) to = (int)b;
                else {
                    int d1 = lrand() < .5f ? -1 : 1;
                    for (int t = 0; t < 2 && to < 0; t++, d1 = -d1) { int nx = x + d1; if (nx < 0 || nx >= w) continue; size_t q = b + d1; if (labA_gin[q] && !labA_ghas[q] && labA_gin[i + d1]) to = (int)q; }
                }
                if (to >= 0) { labA_ghas[to] = 1; labA_gc[to] = labA_gc[i]; labA_gf[to] = labA_gf[i]; labA_ghas[i] = 0; moved++; }
            }
        }
    }
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        size_t i = (size_t)y * w + x; if (!labA_gin[i]) continue; int X = labA_gx0 + x, Y = labA_gy0 + y;
        if (labA_ghas[i]) lsetfx(X, Y, labA_gc[i], labA_gf[i]);
        else { u32 g = lmix(lmix(lsrc(X, Y), HEX(0xFFFFFF), .7f), HEX(0xB0D0E8), .25f); if ((x + 2 * y) % 11 == 0 && x < w / 2) g = lmix(g, HEX(0xFFFFFF), .6f); lset(X, Y, g); }
    }
    if (moved == 0) { if (++labA_gidle > 10) c.done = true; } else labA_gidle = 0;
}

// ------------------------------------------------------------ 17. Heavy Cloth ------------------------------------------------------------
static std::vector<float> labA_sag;
static void labA_clothStep(LabCtx& c) {
    float ax = c.sx, ay = c.sy, bx = c.x, by = c.y; if (ax > bx) { std::swap(ax, bx); std::swap(ay, by); }
    if (bx - ax < 4) return;
    int Lc = (int)(c.size * 2.2f), npeg = 2 + c.variant; float k = 0.15f + 1.6f * c.str;
    int xa = tmax(0, (int)ceilf(ax)), xb = tmin(c.W - 1, (int)floorf(bx)), nc = xb - xa + 1; if (nc < 2) return;
    labA_sag.assign(nc + 2, 0);
    auto hangAt = [&](int x) { float u = (x + .5f - ax) / (bx - ax); return powf(fabsf(sinf(3.14159f * u * (npeg - 1))), 0.7f); };
    for (int i = 0; i < nc; i++) {
        int x = xa + i; float ly = ay + (by - ay) * (x + .5f - ax) / (bx - ax), hg = hangAt(x), pos = 0;
        for (int j = 0; j < Lc; j++) pos += k * hg * (1.f - lluma(lsrc(x, (int)ly + j)) / 255.f);
        labA_sag[i + 1] = pos;
    }
    labA_sag[0] = labA_sag[1]; labA_sag[nc + 1] = labA_sag[nc];
    for (int i = 0; i < nc; i++) {
        int x = xa + i; float ly = ay + (by - ay) * (x + .5f - ax) / (bx - ax), hg = hangAt(x), pos = ly;
        float slope = (labA_sag[i + 2] - labA_sag[i]) * 0.5f;
        for (int j = 0; j < Lc; j++) {
            int ys = (int)ly + j; u32 s = lsrc(x, ys), f = lsrcfx(x, ys);
            float st = 1.f + k * hg * (1.f - lluma(s) / 255.f), np = pos + st, fr = (float)j / Lc;
            float shade = lclampf(slope * 0.12f * fr, -.35f, .35f);
            u32 o = shade > 0 ? lmix(s, HEX(0x000000), shade) : lmix(s, HEX(0xFFFFFF), -shade);
            for (int y = (int)floorf(pos); y < (int)floorf(np); y++) { if (y < (int)ly) continue; if (shade == 0) lsetfx(x, y, s, f); else lsetfx(x, y, withA(o, CA(s)), 0); }
            pos = np;
        }
        lset(x, (int)floorf(pos), lmix(lsrc(x, (int)ly + Lc - 1), HEX(0x000000), .4f));   // the hem
    }
    // the washing line and the pegs
    lpaintLine(ax, ay, bx, by, tmax(0.6f, c.size / 40.f), 1.f);
    int pw = tmax(2, (int)(c.size / 22)), ph = pw * 3;
    for (int p = 0; p < npeg; p++) {
        float u = (float)p / (npeg - 1), px = ax + (bx - ax) * u, py = ay + (by - ay) * u; px = lclampf(px, ax + pw, bx - pw);
        lbox((int)px - pw / 2 - 1, (int)py - ph / 2 - 1, (int)px - pw / 2 + pw, (int)py + ph / 2 + 1, [&](int x, int y) { lset(x, y, HEX(0x3A2410)); });
        lbox((int)px - pw / 2, (int)py - ph / 2, (int)px - pw / 2 + pw - 1, (int)py + ph / 2, [&](int x, int y) { lset(x, y, HEX(0xC89050)); });
    }
}

// ------------------------------------------------------------ 18. Pixel City ------------------------------------------------------------
static float labA_cityNext;
static void labA_cityBegin(LabCtx&) { labA_cityNext = -1; }
static void labA_cityStep(LabCtx& c) {
    float r = c.r; int bw = tmax(3, (int)lroundf(r * (0.5f + 0.5f * lrand())));
    if (c.dist < labA_cityNext) return;
    labA_cityNext = c.dist + bw * 0.8f;
    u32 col = lsrc((int)c.x, (int)c.y); int lum = lluma(col);
    int fh = tmax(2, (int)lroundf(r / 5)), floors = 2 + (int)(lum / 255.f * (6 + 40 * c.str)), hgt = floors * fh;
    int x0 = (int)c.x - bw / 2, x1 = x0 + bw - 1, yb = (int)(c.y + r * .5f), yt = yb - hgt;
    u32 body = lmix(col, HEX(0x000000), .12f), edge = lmix(col, HEX(0x000000), .5f), dark = lmix(col, HEX(0x000000), .6f);
    lbox(x0, yt, x1, yb, [&](int x, int y) {
        if (x == x0 || x == x1 || y == yt) { lset(x, y, edge); return; }
        int fy = (yb - y) % fh; bool win = fy >= 1 && (x - x0) % 2 == 0 && y > yt + 1 && y < yb - 1 && (fh == 2 || fy < fh - 1);
        if (win) { if (lhash(x, (yb - y) / fh, c.seed) < 0.55f) lpaint(x, y, 1.f); else lset(x, y, dark); } else lset(x, y, body);
    });
    if (floors > 12) {   // the penthouse gets an aerial with a red light
        int ax = (x0 + x1) / 2; for (int y = yt - fh * 2; y < yt; y++) lset(ax, y, edge); lset(ax, yt - fh * 2 - 1, HEX(0xFF2020));
    } else if (floors <= 3 && bw >= 5) {   // a shack gets a pointy roof
        for (int k = 0; k <= bw / 2; k++) for (int x = x0 + k; x <= x1 - k; x++) lset(x, yt - k - 1, (x == x0 + k || x == x1 - k) ? edge : lmix(col, HEX(0x803000), .4f));
    }
}

// ------------------------------------------------------------ 19. Wandering Tiles ------------------------------------------------------------
static float labA_tacc; static std::vector<int> labA_tl; static u32 labA_tlb[64 * 64], labA_tlbf[64 * 64];
static void labA_tilesBegin(LabCtx&) { labA_tacc = 0; }
static void labA_tilesStep(LabCtx& c) {
    int T = 3 + (int)(c.str * 13); float R = c.r;
    int tx0 = tmax(0, (int)((c.x - R) / T)), ty0 = tmax(0, (int)((c.y - R) / T)), tx1 = tmin(c.W / T - 1, (int)((c.x + R) / T)), ty1 = tmin(c.H / T - 1, (int)((c.y + R) / T));
    labA_tl.clear();
    for (int ty = ty0; ty <= ty1; ty++) for (int tx = tx0; tx <= tx1; tx++) { float dx = (tx + .5f) * T - c.x, dy = (ty + .5f) * T - c.y; if (dx * dx + dy * dy <= R * R) labA_tl.push_back(ty * 65536 + tx); }
    if (labA_tl.empty()) return;
    labA_tacc += labA_tl.size() * 5.f * tmin(c.dt, 0.05f) + 0.3f;
    while (labA_tacc >= 1) {
        labA_tacc -= 1;
        int t = labA_tl[lrandi((int)labA_tl.size())], tx = t % 65536, ty = t / 65536, d = lrandi(4);
        int nx = tx + (d == 0) - (d == 1), ny = ty + (d == 2) - (d == 3); if (nx < 0 || ny < 0 || nx >= c.W / T || ny >= c.H / T) continue;
        float ddx = (nx + .5f) * T - c.x, ddy = (ny + .5f) * T - c.y; if (ddx * ddx + ddy * ddy > R * R * 1.4f) continue;
        for (int y = 0; y < T; y++) for (int x = 0; x < T; x++) { labA_tlb[y * T + x] = lget(tx * T + x, ty * T + y); labA_tlbf[y * T + x] = lgetfx(tx * T + x, ty * T + y); }
        for (int y = 0; y < T; y++) for (int x = 0; x < T; x++) lsetfx(tx * T + x, ty * T + y, lget(nx * T + x, ny * T + y), lgetfx(nx * T + x, ny * T + y));
        for (int y = 0; y < T; y++) for (int x = 0; x < T; x++) lsetfx(nx * T + x, ny * T + y, labA_tlb[y * T + x], labA_tlbf[y * T + x]);
    }
}

// ------------------------------------------------------------ 20. Gentrify ------------------------------------------------------------
static std::vector<u8> labA_gm;
static void labA_gentBegin(LabCtx& c) { labA_gm.assign((size_t)c.W * c.H, 0); }
static void labA_gentEnd(LabCtx&) { labA_gm.clear(); labA_gm.shrink_to_fit(); }
static void labA_gentStep(LabCtx& c) {
    static const u32 PAL[3][7] = {
        { HEX(0xF2EFE9), HEX(0xC8BFB0), HEX(0x9CAF88), HEX(0xC67B5C), HEX(0x3C3F41), HEX(0xE8B4B8), HEX(0x5B7065) },
        { HEX(0xF5F0E6), HEX(0xE6DCCB), HEX(0xD2C4AE), HEX(0xB8A58C), HEX(0x8C7B66), HEX(0x5E5244), HEX(0xEDE3D0) },
        { HEX(0xF4F4F4), HEX(0xD9D9D9), HEX(0xB3B3B3), HEX(0x8C8C8C), HEX(0x5F5F5F), HEX(0x333333), HEX(0xC6C6C6) } };
    const u32* pal = PAL[lclampi(c.variant, 0, 2)];
    float R = c.r, inner = 0.7f; int cs = tmax(2, (int)(R / 5));
    if (labA_gm.size() != (size_t)c.W * c.H) labA_gm.assign((size_t)c.W * c.H, 0);
    ldisc(c.x, c.y, R, [&](int x, int y, float d) {
        size_t i = (size_t)y * c.W + x;
        if (d < inner) {
            int cx = (x / cs) * cs, cy = (y / cs) * cs; u32 a = lsrc(cx, cy), b = lsrc(cx + cs - 1, cy), e = lsrc(cx, cy + cs - 1), f = lsrc(cx + cs - 1, cy + cs - 1);
            int mr = (CR(a) + CR(b) + CR(e) + CR(f)) / 4, mg = (CG(a) + CG(b) + CG(e) + CG(f)) / 4, mb = (CB(a) + CB(b) + CB(e) + CB(f)) / 4;
            u32 m = lrgb(mr, mg, mb); int best = 0, bd = 1 << 30;
            for (int k = 0; k < 7; k++) { int dl = lluma(m) - lluma(pal[k]); int dd = labA_d2(m, pal[k]) / 3 + dl * dl * 2; if (dd < bd) { bd = dd; best = k; } }
            u32 o = pal[best]; if (cs >= 4 && (x % cs == 0 || y % cs == 0)) o = lmix(o, HEX(0xFFFFFF), .18f);
            lset(x, y, o); labA_gm[i] = 1;
        } else if (!labA_gm[i]) {   // the old residents get squeezed out to the edge
            float dx = x + .5f - c.x, dy = y + .5f - c.y, rho = d * R, rs = (rho - inner * R) / ((1 - inner) * R) * R * 0.95f;
            float k = rho > 0 ? rs / rho : 0; lcopy(x, y, (int)floorf(c.x + dx * k), (int)floorf(c.y + dy * k));
        }
    });
}

// ------------------------------------------------------------ the table ------------------------------------------------------------
static const LabTool LAB_TOOLS_A[] = {
    { "Shoo", "Hold the button down: the pixels back away from the cursor and crowd round the edge, leaving bare floor in your second colour. Strength sets how fast they scatter.",
      "f1,1,14,14,G O8,8,3,w o8,8,3,k p2,2,r p4,3,b p13,2,e p14,5,r p2,13,y p13,13,b p12,11,m p3,10,e p1,7,b p14,9,y p6,1,m p10,14,r p5,14,o p11,1,o",
      LK_HOLD, 0, nullptr, labA_shooStep, nullptr, nullptr, 40 },
    { "Gerrymander", "Drag a box: it's carved into badly drawn districts, each one painted the colour that won its election (a few dissenters still show). Strength sets how many districts.",
      "f1,1,14,14,w Q1,6,4,5,6,8,9,3,11,4,14,2,k Q6,8,5,12,8,14,k Q9,3,10,9,14,11,k f2,2,2,2,r f11,6,2,2,b f2,11,2,2,e f9,12,2,2,y r1,1,14,14,k",
      LK_BOX, 0, nullptr, labA_gerryStep, nullptr, "Winner Takes All|Swing Seats|Hung Parliament", 24 },
    { "Rumour", "Click to start a rumour in your colour: it spreads through pixels that will listen, and the story drifts a little with every retelling. The variant sets how wild it gets.",
      "E6,0,15,7,w e6,0,15,7,k t7,6,9,6,5,9,w l7,6,5,9,k l5,9,9,6,k O8,3,1,b O11,3,1,m O13,4,1,r O4,11,3,s o4,11,3,k p3,10,k p7,11,k",
      LK_CLICK, 6, nullptr, labA_rumourStep, labA_ovEnd, "Whisper|Gossip|Tabloid", 140 },
    { "Support Group", "Drag a line from a neighbourhood to a meeting place: the pixels that don't fit in walk out and sit down together in a circle at the end. Strength sets how many leave.",
      "E1,7,14,14,s e1,7,14,14,B p5,9,r p8,8,b p11,9,e p4,11,y p12,11,m p6,12,o p10,12,c p8,11,R f6,1,2,2,r f9,3,2,2,b f3,3,2,2,e",
      LK_LINE, 6, nullptr, labA_supportStep, labA_supportEnd, nullptr, 50 },
    { "Mediocrity", "Brush it on: average pixels go fully average and beige, the odd ones get even odder. Strength sets where average ends.",
      "f1,1,14,14,G f2,2,12,12,s f6,6,4,4,r r6,6,4,4,k p3,3,b p12,4,e p4,12,m",
      LK_BRUSH, 0, nullptr, labA_medioStep, nullptr, nullptr, 36 },
    { "Robin Hood", "Brush it on: the brightest pixels hand their brightness to the darkest (strength = how much; full turns rich and poor round). Trickle Down does the opposite, with a trickle.",
      "t1,9,14,9,6,1,e P1,9,14,9,6,1,k l2,8,13,8,E l9,4,15,0,r l9,5,15,1,R O4,13,2,y o4,13,2,k O11,13,2,y o11,13,2,k",
      LK_BRUSH, 0, nullptr, labA_robinStep, nullptr, "Robin Hood|Trickle Down", 30 },
    { "Tax Collector", "Click and the tax man sets off on his rounds: everyone he passes pays (the bright pay more), and he leaves a pile of coins made of what he took. Size sets his reach.",
      "f5,0,5,4,k f3,4,9,1,k f5,5,5,3,s p6,6,k p8,6,k f4,8,7,6,x f7,8,1,3,w f6,14,1,2,k f9,14,1,2,k O13,11,2,y o13,11,2,k",
      LK_CLICK, 5, nullptr, labA_taxStep, labA_taxEnd, nullptr, 22 },
    { "Census", "Drag a box: everyone in it lines up by colour into a bar chart of themselves, with the percentages on top.",
      "f1,1,14,14,w r1,1,14,14,k f3,9,2,5,r f6,4,2,10,b f9,7,2,7,e f12,11,2,3,y l2,14,14,14,k",
      LK_BOX, 0, nullptr, labA_censusStep, nullptr, nullptr, 24 },
    { "Moving Day", "Hold it over the picture: pixels unhappy with their neighbours swap houses until they live next to their own kind. Strength sets how fussy they are.",
      "f1,1,7,7,r f8,8,7,7,b f8,1,7,7,b f1,8,7,7,r p3,3,b p11,12,r p12,3,r p4,11,b r1,1,14,14,k",
      LK_HOLD, 0, nullptr, labA_movingStep, nullptr, "By Colour|By Brightness|Both", 40 },
    { "Pied Piper", "Press on a colour and hold: pixels of that colour come to you and follow you around, shoving the others aside. Strength sets how alike they must be.",
      "l1,14,10,5,B l2,14,11,5,B p4,11,k p6,9,k p8,7,k O11,4,1,k l12,0,12,4,k l12,0,14,1,k O13,10,1,r O14,13,1,r O10,13,1,r O7,14,1,r",
      LK_HOLD, 0, labA_piperBegin, labA_piperStep, nullptr, nullptr, 24 },
    { "Picket Line", "Drag a box: the pixels go on strike. The lights go off inside and they stand round the outside with picket signs. Strength sets the turnout.",
      "f2,8,12,7,x r2,8,12,7,k f4,1,8,5,w r4,1,8,5,k l8,6,8,9,B p6,3,r p7,3,r p9,3,r p10,3,r p1,13,r p0,12,s p15,13,b p15,12,s",
      LK_BOX, 0, nullptr, labA_picketStep, nullptr, nullptr, 24 },
    { "House Swap", "Drag a line between two spots: the two neighbourhoods pack up and walk past each other to move into each other's place. Size sets how big the houses are.",
      "t4,1,0,5,8,5,r P4,1,0,5,8,5,k f1,5,7,5,s r1,5,7,5,k t12,6,8,10,15,10,b P12,6,8,10,15,10,k f9,10,6,5,s r9,10,6,5,k Q5,12,7,14,k Q11,3,9,1,k",
      LK_LINE, 4, nullptr, labA_swapStep, labA_swapEnd, nullptr, 40 },
    { "Shy", "Click a shape: it blushes and dashes to the nearest edge of the picture, peeking back in. Strength sets how much of a shape counts as one.",
      "f9,1,6,14,G r9,1,6,14,k O8,8,5,y o8,8,5,k f9,2,6,13,G l9,1,9,15,k p5,7,k p5,10,p p6,10,p",
      LK_CLICK, 3, nullptr, labA_shyStep, labA_shyEnd, nullptr, 24 },
    { "Amnesia", "Brush it on: the boring bits are forgotten and remembered wrong (patches from nearby, in the wrong colour); the interesting bits are kept. Strength sets how much goes.",
      "O8,8,6,s o8,8,6,k f6,6,4,4,G Q6,5,7,4,9,4,10,5,10,6,8,8,8,9,k p8,11,k",
      LK_BRUSH, 0, nullptr, labA_amnesiaStep, nullptr, nullptr, 36 },
    { "Echo Chamber", "Brush it on (again and again): each pixel only listens to neighbours that agree with it, so the groups flatten out, get louder and drift apart.",
      "O8,8,7,G o8,8,7,k o8,8,4,g o8,8,2,k O8,8,1,r",
      LK_BRUSH, 0, nullptr, labA_echoStep, nullptr, nullptr, 28 },
    { "Hourglass", "Click: an hourglass appears there and the picture in its top half drains through the neck into a pile at the bottom. Size sets how big it is, strength how fast.",
      "f2,0,12,2,B f2,14,12,2,B t3,2,13,2,8,8,G P3,2,13,2,8,8,k t3,14,13,14,8,8,a P3,14,13,14,8,8,k t5,4,11,4,8,7,y t5,13,11,13,8,10,y l8,8,8,12,y",
      LK_CLICK, 8, nullptr, labA_hourStep, nullptr, nullptr, 50 },
    { "Heavy Cloth", "Drag a washing line: the picture below hangs from it like cloth, and the dark parts are heavy and sag. The variant sets how many pegs; strength how heavy.",
      "l0,2,15,2,k f2,2,12,6,b f3,8,10,3,b f5,11,6,2,b f7,13,2,1,b f2,1,2,3,B f12,1,2,3,B f6,5,4,4,n",
      LK_LINE, 0, nullptr, labA_clothStep, nullptr, "2 Pegs|3 Pegs|4 Pegs|5 Pegs", 50 },
    { "Pixel City", "Drag along: every pixel you pass becomes a building, and brightness buys floors. The lit windows are your paint. Strength sets how tall the rich can build.",
      "f1,8,3,7,g r1,8,3,7,k f4,2,4,13,G r4,2,4,13,k f8,6,3,9,g r8,6,3,9,k f11,10,4,5,B r11,10,4,5,k p5,4,y p6,6,y p5,8,y p9,8,y l6,0,6,2,k p6,0,r",
      LK_BRUSH, 0, labA_cityBegin, labA_cityStep, nullptr, nullptr, 20 },
    { "Wandering Tiles", "Hold it over the picture: the tiles grow legs and wander off, swapping places with their neighbours. Strength sets the tile size.",
      "f1,1,6,6,r f8,1,6,6,y f1,8,6,6,b f9,9,6,6,e r1,1,6,6,k r8,1,6,6,k r1,8,6,6,k r9,9,6,6,k p11,15,k p13,15,k",
      LK_HOLD, 0, labA_tilesBegin, labA_tilesStep, nullptr, nullptr, 40 },
    { "Gentrify", "Brush through a neighbourhood: it's done up in tasteful muted colours with clean lines, and the old residents get squeezed out to the sides.",
      "f1,1,14,14,r f3,3,10,10,q f5,5,3,3,e f8,5,3,3,s f5,8,3,3,s f8,8,3,3,g r3,3,10,10,k",
      LK_BRUSH, 0, labA_gentBegin, labA_gentStep, labA_gentEnd, "Sage|Beige|Landlord Grey", 30 },
};
