#pragma once
// Lab tools, set K: MATHS MACHINES. Cellular automata, fractals, chaos and tilings, run on (and coloured by) the
// picture: Game of Life, Langton's ant, Julia sets, the chaos game, strange attractors, Penrose and Truchet tiles...
// See lab.h for the LabTool / LabCtx API and the helpers.

// ------------------------------------------------------------ shared helpers ------------------------------------------------------------
static inline float labK_smooth(float a, float b, float x) { float t = lclampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static u32 labK_hue(u32 base, float dh) {   // a bright relative of the user's colour, hue turned by dh degrees
    float h, s, v; lhsv(base, h, s, v); if (s < .15f) { h = 210; s = .75f; }
    return lfromhsv(h + dh, tmax(s, .65f), tmax(v, .85f));
}
static u32 labK_bright(u32 c, float lift) {   // the same hue, lifted towards full brightness
    float h, s, v; lhsv(c, h, s, v); return lfromhsv(h, lclampf(s * 1.15f, 0, 1), v + (1 - v) * lift);
}
// a grid of cells over the canvas (or a box of it), shared by the automata
static std::vector<u8> labK_g, labK_g2, labK_disp; static std::vector<u32> labK_h;
static int labK_gw = 0, labK_gh = 0, labK_gx0 = 0, labK_gy0 = 0, labK_cs = 2;
static float labK_acc = 0;

// ------------------------------------------------------------ 1. Life Box ------------------------------------------------------------
// drag a box: the picture's dark parts become living cells (in your paint) and the Game of Life runs for a few seconds;
// cells that ever lived leave a faint ghost. Variants: Conway, HighLife, Day & Night, Brian's Brain
static std::vector<u8> labK_ever;
static void labK_lifeDraw(int gx, int gy, int code) {
    int cs = labK_cs, X0 = labK_gx0 + gx * cs, Y0 = labK_gy0 + gy * cs; bool gap = cs >= 4;
    for (int j = 0; j < cs; j++) for (int i = 0; i < cs; i++) {
        int x = X0 + i, y = Y0 + j; lcopy(x, y, x, y);
        bool edge = gap && (i == cs - 1 || j == cs - 1);
        int s = code & 3;
        if (s == 1) lpaint(x, y, edge ? .35f : 1.f);
        else if (s == 2) lpaint(x, y, edge ? .2f : .5f, true);
        else if (code & 4) lpaint(x, y, .17f);
    }
}
static void labK_lifeStep(LabCtx& c) {
    int gw = labK_gw, gh = labK_gh;
    if (c.step == 0) {
        int x0 = (int)fminf(c.sx, c.x), x1 = (int)fmaxf(c.sx, c.x), y0 = (int)fminf(c.sy, c.y), y1 = (int)fmaxf(c.sy, c.y);
        x0 = tmax(0, x0); y0 = tmax(0, y0); x1 = tmin(c.W - 1, x1); y1 = tmin(c.H - 1, y1);
        labK_cs = tmax(2, (int)c.size); int cs = labK_cs;
        gw = labK_gw = (x1 - x0 + 1) / cs; gh = labK_gh = (y1 - y0 + 1) / cs;
        labK_gx0 = x0 + ((x1 - x0 + 1) - gw * cs) / 2; labK_gy0 = y0 + ((y1 - y0 + 1) - gh * cs) / 2;
        if (gw < 3 || gh < 3) { c.done = true; return; }
        labK_g.assign((size_t)gw * gh, 0); labK_g2.assign(labK_g.size(), 0); labK_ever.assign(labK_g.size(), 0); labK_disp.assign(labK_g.size(), 0);
        // seed: cells darker than the box's average (plus a stir of noise, more with strength) start alive
        std::vector<u8> lum(labK_g.size()); long long sum = 0;
        for (int gy = 0; gy < gh; gy++) for (int gx = 0; gx < gw; gx++) {
            int X = labK_gx0 + gx * cs + cs / 2, Y = labK_gy0 + gy * cs + cs / 2; int l = lluma(lsrc(X, Y));
            lum[(size_t)gy * gw + gx] = (u8)l; sum += l;
        }
        float mean = (float)sum / lum.size(), amp = 60.f + 220.f * c.str;
        for (size_t k = 0; k < lum.size(); k++) {
            int gx = (int)(k % gw), gy = (int)(k / gw);
            bool alive = lum[k] + (lhash(gx, gy, c.seed) - .5f) * amp < mean && lhash(gx, gy, c.seed + 5) < .72f;
            labK_g[k] = alive ? 1 : 0; if (alive) labK_ever[k] = 1;
        }
        labK_acc = 0;
    } else {
        if (gw < 3) { c.done = true; return; }
        float rate = 12.f; labK_acc += c.dt * rate; int gens = (int)labK_acc; labK_acc -= gens;
        int bm, sm;
        switch (c.variant) { case 1: bm = (1 << 3) | (1 << 6); sm = (1 << 2) | (1 << 3); break;
            case 2: bm = (1 << 3) | (1 << 6) | (1 << 7) | (1 << 8); sm = (1 << 3) | (1 << 4) | (1 << 6) | (1 << 7) | (1 << 8); break;
            default: bm = 1 << 3; sm = (1 << 2) | (1 << 3); }
        for (int g = 0; g < gens; g++) {
            for (int gy = 0; gy < gh; gy++) for (int gx = 0; gx < gw; gx++) {
                int n = 0;
                for (int dy = -1; dy <= 1; dy++) { int yy = gy + dy; if (yy < 0 || yy >= gh) continue;
                    for (int dx = -1; dx <= 1; dx++) { int xx = gx + dx; if ((dx | dy) == 0 || xx < 0 || xx >= gw) continue; n += labK_g[(size_t)yy * gw + xx] == 1; } }
                size_t k = (size_t)gy * gw + gx; u8 s = labK_g[k], o;
                if (c.variant == 3) o = s == 1 ? 2 : s == 2 ? 0 : (n == 2 ? 1 : 0);   // Brian's Brain: firing -> refractory -> off
                else o = s ? ((sm >> n) & 1) : ((bm >> n) & 1);
                labK_g2[k] = o; if (o == 1) labK_ever[k] = 1;
            }
            labK_g.swap(labK_g2);
        }
    }
    for (int gy = 0; gy < gh; gy++) for (int gx = 0; gx < gw; gx++) {
        size_t k = (size_t)gy * gw + gx; int code = labK_g[k] | (labK_ever[k] ? 4 : 0);
        if (c.step == 0 ? code != 0 : code != labK_disp[k]) { labK_lifeDraw(gx, gy, code); labK_disp[k] = (u8)code; }
    }
}

// ------------------------------------------------------------ 2. Langton's Ant ------------------------------------------------------------
// click: an ant (or a colony) walks the picture's grid turning by the colour it stands on and flipping it; after
// a while of chaos the classic ant builds its highway. The multi-colour turmites grow symmetric or triangular shapes
struct labK_Ant { int x, y, d; bool on; };
static labK_Ant labK_ants[4]; static int labK_nAnts = 0, labK_nst = 2; static char labK_rule[16]; static u32 labK_cols[16];
static void labK_antCell(int gx, int gy) {
    int cs = labK_cs, s = labK_g[(size_t)gy * labK_gw + gx];
    for (int j = 0; j < cs; j++) for (int i = 0; i < cs; i++) {
        int x = gx * cs + i, y = gy * cs + j; lcopy(x, y, x, y);
        if (s == 1) lpaint(x, y, 1.f); else if (s > 1) lblend(x, y, labK_cols[s], 1.f);
    }
}
static void labK_antMark(int gx, int gy) {
    int cs = labK_cs;
    for (int j = 0; j < cs; j++) for (int i = 0; i < cs; i++) lset(gx * cs + i, gy * cs + j, (i + j) & 1 ? HEX(0xFF2020) : HEX(0x200000));
}
static void labK_antBegin(LabCtx& c) {
    labK_cs = tmax(1, (int)c.size); labK_gw = (c.W + labK_cs - 1) / labK_cs; labK_gh = (c.H + labK_cs - 1) / labK_cs;
    labK_g.assign((size_t)labK_gw * labK_gh, 0);
    const char* rules[4] = { "RL", "LLRR", "RRLLLRLLLRRR", "RL" };
    strcpy(labK_rule, rules[c.variant & 3]); labK_nst = (int)strlen(labK_rule);
    for (int s = 0; s < 16; s++) labK_cols[s] = labK_hue(c.c1, 360.f * s / labK_nst + 25.f);
    int gx = lclampi((int)(c.x / labK_cs), 0, labK_gw - 1), gy = lclampi((int)(c.y / labK_cs), 0, labK_gh - 1);
    if (c.variant == 3) { labK_nAnts = 4; for (int k = 0; k < 4; k++) labK_ants[k] = { lclampi(gx + (k == 1 ? 6 : k == 3 ? -6 : 0), 0, labK_gw - 1), lclampi(gy + (k == 0 ? -6 : k == 2 ? 6 : 0), 0, labK_gh - 1), (k + 1) & 3, true }; }
    else { labK_nAnts = 1; labK_ants[0] = { gx, gy, 0, true }; }
    labK_acc = 0;
}
static void labK_antStep(LabCtx& c) {
    static const int DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 };
    for (int a = 0; a < labK_nAnts; a++) if (labK_ants[a].on) labK_antCell(labK_ants[a].x, labK_ants[a].y);   // take the ants off
    float rate = (300.f + 1000.f * c.t) * (0.35f + 1.3f * c.str);
    labK_acc += rate * tmin(c.dt, 0.05f); int n = (int)labK_acc; labK_acc -= n; if (c.step == 0) n = 1;
    int alive = 0;
    for (int a = 0; a < labK_nAnts; a++) {
        labK_Ant& A = labK_ants[a];
        for (int i = 0; i < n && A.on; i++) {
            size_t k = (size_t)A.y * labK_gw + A.x; int s = labK_g[k]; char t = labK_rule[s];
            A.d = (A.d + (t == 'R' ? 1 : t == 'L' ? 3 : t == 'U' ? 2 : 0)) & 3;
            labK_g[k] = (u8)((s + 1) % labK_nst); labK_antCell(A.x, A.y);
            A.x += DX[A.d]; A.y += DY[A.d];
            if (A.x < 0 || A.y < 0 || A.x >= labK_gw || A.y >= labK_gh) A.on = false;
        }
        if (A.on) alive++;
    }
    if (!alive) { c.done = true; return; }
    if (c.held || c.t < 5.9f) for (int a = 0; a < labK_nAnts; a++) if (labK_ants[a].on) labK_antMark(labK_ants[a].x, labK_ants[a].y);
}
static void labK_antEnd(LabCtx&) { for (int a = 0; a < labK_nAnts; a++) if (labK_ants[a].on) labK_antCell(labK_ants[a].x, labK_ants[a].y); }

// ------------------------------------------------------------ 3. Julia Click ------------------------------------------------------------
// click: the Julia set belonging to that spot blooms out from the click. Which way and how far the click is from the
// middle of the canvas picks c (walking round the edge of the Mandelbrot set's main cardioid), so every spot differs
static float labK_jcx, labK_jcy, labK_jR, labK_jDone, labK_jre, labK_jim; static int labK_jMax; static u32 labK_pal[64]; static float labK_jHue;
static void labK_juliaStep(LabCtx& c) {
    if (c.step == 0) {
        labK_jcx = c.x; labK_jcy = c.y; labK_jR = tmax(8.f, c.r); labK_jDone = -1;
        float dx = c.x - c.W * .5f, dy = c.y - c.H * .5f, th = atan2f(dy, dx);
        float d = sqrtf(dx * dx + dy * dy) / tmax(1.f, sqrtf((float)c.W * c.W + (float)c.H * c.H) * .5f);
        float sc = 0.955f + 0.11f * d;
        float re = cosf(th) * .5f - cosf(2 * th) * .25f, im = sinf(th) * .5f - sinf(2 * th) * .25f;
        labK_jre = re * sc; labK_jim = im * sc; labK_jMax = 50 + (int)(c.str * 250);
        // palette: the picture's colours around the click, sorted dark to light, brightness spread out
        u32 cols[64]; int lum[64];
        for (int k = 0; k < 64; k++) {
            float a = k * 2.399963f, rr = labK_jR * sqrtf((k + .5f) / 64.f) * 1.1f;
            cols[k] = lsrc((int)(c.x + cosf(a) * rr), (int)(c.y + sinf(a) * rr)); lum[k] = lluma(cols[k]);
        }
        for (int i = 1; i < 64; i++) for (int j = i; j > 0 && lum[j] < lum[j - 1]; j--) { std::swap(lum[j], lum[j - 1]); std::swap(cols[j], cols[j - 1]); }
        for (int k = 0; k < 64; k++) { float h, s, v; lhsv(cols[k], h, s, v); labK_pal[k] = lfromhsv(h, lclampf(s * 1.2f + .1f, 0, 1), .08f + .92f * k / 63.f); }
        float h, s, v; lhsv(c.c1, h, s, v); labK_jHue = s < .15f ? 200.f : h;
    }
    float cre = labK_jre, cim = labK_jim;
    float R = labK_jR, prog = lclampf(c.t / 0.9f, 0, 1); prog = 1 - (1 - prog) * (1 - prog);
    float rr = c.step == 0 ? R * .08f : R * prog; if (c.t >= 0.9f) rr = R + 1;
    float r0 = labK_jDone; labK_jDone = rr;
    float view = 1.75f / R; int M = labK_jMax;
    ldisc(labK_jcx, labK_jcy, tmin(rr, R), [&](int x, int y, float dd) {
        float dist = dd * tmin(rr, R); if (dist <= r0) return;
        float zx = (x + .5f - labK_jcx) * view, zy = (y + .5f - labK_jcy) * view, dzx = 1, dzy = 0; int it = 0; float m2 = zx * zx + zy * zy;
        for (; it < M && m2 < 256.f; it++) {
            float ndx = 2 * (zx * dzx - zy * dzy), ndy = 2 * (zx * dzy + zy * dzx); dzx = ndx; dzy = ndy;
            float nx = zx * zx - zy * zy + cre; zy = 2 * zx * zy + cim; zx = nx; m2 = zx * zx + zy * zy;
        }
        float edgeA = lclampf((R - dist) / 2.5f, 0, 1); if (edgeA <= 0) return;
        bool inside = it >= M;
        float mu = inside ? (float)M : it + 1 - log2f(tmax(1e-6f, logf(m2) * .5f / logf(2.f)));
        float de = inside ? 0 : .5f * sqrtf(m2) * logf(m2) * .5f / tmax(1e-9f, sqrtf(dzx * dzx + dzy * dzy)) / view;   // distance to the set, px
        if (c.variant == 0) {
            if (inside) { lpaint(x, y, edgeA); return; }
            float t = .5f - .5f * cosf(mu * .32f); u32 col = labK_pal[lclampi((int)(t * 63.f), 0, 63)];
            col = lmix(col, HEX(0xFFFFFF), labK_smooth(2.f, 0.f, de) * .55f);
            lblend(x, y, col, edgeA);
        } else if (c.variant == 1) {   // ink drawing over the picture
            lblend(x, y, HEX(0xFFFFFF), .35f * edgeA);
            if (inside) { lpaint(x, y, .3f * edgeA); return; }
            float ink = lclampf(1.3f - de, 0, 1) + .25f * labK_smooth(M * .15f, (float)M, mu);
            lpaint(x, y, lclampf(ink, 0, 1) * edgeA);
        } else {   // neon
            u32 bg = lmix(lsrc(x, y), HEX(0x000000), .85f);
            if (inside) { lblend(x, y, HEX(0x000000), edgeA); return; }
            float glow = expf(-de / 2.5f) + .15f * expf(-de / 25.f);
            u32 col = lmix(bg, lfromhsv(labK_jHue + mu * 9.f, .8f, 1.f), lclampf(glow, 0, 1));
            if (de < .6f) col = lmix(col, HEX(0xFFFFFF), .6f);
            lblend(x, y, col, edgeA);
        }
    });
    if (rr > R) c.done = true;
}

// ------------------------------------------------------------ 4. Chaos Game ------------------------------------------------------------
// drag a box: a dot hops halfway towards a random corner, again and again, and a fractal condenses out of the noise
// (Sierpinski triangle, a square lattice, a pentaflake, or Barnsley's fern in your paint)
static float labK_cx0, labK_cy0, labK_cw, labK_ch, labK_px, labK_py; static int labK_last; static u32 labK_pcol; static float labK_vx[5], labK_vy[5]; static u32 labK_vc[5];
static void labK_chaosStep(LabCtx& c) {
    if (c.step == 0) {
        float x0 = fminf(c.sx, c.x), x1 = fmaxf(c.sx, c.x), y0 = fminf(c.sy, c.y), y1 = fmaxf(c.sy, c.y);
        labK_cx0 = x0; labK_cy0 = y0; labK_cw = x1 - x0; labK_ch = y1 - y0;
        if (labK_cw < 8 || labK_ch < 8) { c.done = true; return; }
        lbox((int)x0, (int)y0, (int)x1, (int)y1, [&](int x, int y) { lblend(x, y, c.c2, .3f + .6f * c.str); });
        int nv = c.variant == 0 ? 3 : c.variant == 1 ? 4 : 5;
        float cx = x0 + labK_cw / 2, cy = y0 + labK_ch / 2;
        if (c.variant == 0) { labK_vx[0] = cx; labK_vy[0] = y0; labK_vx[1] = x0; labK_vy[1] = y1; labK_vx[2] = x1; labK_vy[2] = y1; }
        else if (c.variant == 1) { labK_vx[0] = x0; labK_vy[0] = y0; labK_vx[1] = x1; labK_vy[1] = y0; labK_vx[2] = x1; labK_vy[2] = y1; labK_vx[3] = x0; labK_vy[3] = y1; }
        else { float R = fminf(labK_cw, labK_ch) * .52f; for (int k = 0; k < 5; k++) { float a = -1.5707963f + k * 1.2566371f; labK_vx[k] = cx + cosf(a) * R; labK_vy[k] = cy + sinf(a) * R * 1.0f + R * .08f; } }
        for (int k = 0; k < nv; k++) labK_vc[k] = labK_hue(c.c1, 360.f * k / nv);
        labK_px = cx; labK_py = cy; labK_last = -1; labK_pcol = labK_vc[0];
        return;
    }
    float area = labK_cw * labK_ch; int n = (int)(area * 2.2f * tmin(c.dt, 0.05f) / 2.6f) + 20;
    if (c.variant == 3) {   // Barnsley fern, fitted to the box
        float s = fminf(labK_cw / 5.2f, labK_ch / 10.3f), ox = labK_cx0 + labK_cw / 2 - .25f * s, oy = labK_cy0 + labK_ch / 2 + 5.f * s;
        n = n * 2;
        for (int i = 0; i < n; i++) {
            float r = lrand(), x = labK_px, y = labK_py, nx, ny;
            if (r < .01f) { nx = 0; ny = .16f * y; } else if (r < .86f) { nx = .85f * x + .04f * y; ny = -.04f * x + .85f * y + 1.6f; }
            else if (r < .93f) { nx = .2f * x - .26f * y; ny = .23f * x + .22f * y + 1.6f; } else { nx = -.15f * x + .28f * y; ny = .26f * x + .24f * y + .44f; }
            labK_px = nx; labK_py = ny; if (c.step < 2 && i < 20) continue;
            lpaint((int)(ox + nx * s), (int)(oy - ny * s), .45f);
        }
        return;
    }
    int nv = c.variant == 0 ? 3 : c.variant == 1 ? 4 : 5; float ratio = c.variant == 2 ? .382f : .5f;
    for (int i = 0; i < n; i++) {
        int k = lrandi(nv);
        if (c.variant == 1 && k == labK_last) k = (k + 1 + lrandi(nv - 1)) % nv;
        labK_last = k;
        labK_px = labK_vx[k] + (labK_px - labK_vx[k]) * ratio; labK_py = labK_vy[k] + (labK_py - labK_vy[k]) * ratio;
        labK_pcol = lmix(labK_pcol, labK_vc[k], .5f);
        lblend((int)labK_px, (int)labK_py, labK_pcol, .55f);
    }
}

// ------------------------------------------------------------ 5. Fractal Wire ------------------------------------------------------------
// drag a line: a fractal curve unfolds along it segment by segment in your paint: Heighway dragon, Koch curve,
// Hilbert curve or Levy C curve. Strength = how many folds
static std::vector<float> labK_pts; static int labK_drawn = 0;
static void labK_dragon(float ax, float ay, float bx, float by, int d, float sg, bool levy) {
    if (d == 0) { labK_pts.push_back(bx); labK_pts.push_back(by); return; }
    float mx = (ax + bx) * .5f - (by - ay) * .5f * sg, my = (ay + by) * .5f + (bx - ax) * .5f * sg;
    labK_dragon(ax, ay, mx, my, d - 1, levy ? sg : 1.f, levy); labK_dragon(mx, my, bx, by, d - 1, levy ? sg : -1.f, levy);
}
static void labK_koch(float ax, float ay, float bx, float by, int d) {
    if (d == 0) { labK_pts.push_back(bx); labK_pts.push_back(by); return; }
    float dx = (bx - ax) / 3, dy = (by - ay) / 3, p1x = ax + dx, p1y = ay + dy, p3x = ax + 2 * dx, p3y = ay + 2 * dy;
    float p2x = (ax + bx) * .5f + dy * .8660254f, p2y = (ay + by) * .5f - dx * .8660254f;
    labK_koch(ax, ay, p1x, p1y, d - 1); labK_koch(p1x, p1y, p2x, p2y, d - 1); labK_koch(p2x, p2y, p3x, p3y, d - 1); labK_koch(p3x, p3y, bx, by, d - 1);
}
static void labK_hilbertXY(int n, int d, int& x, int& y) {
    x = y = 0;
    for (int s = 1, t = d; s < n; s *= 2, t /= 4) {
        int rx = 1 & (t / 2), ry = 1 & (t ^ rx);
        if (ry == 0) { if (rx == 1) { x = s - 1 - x; y = s - 1 - y; } std::swap(x, y); }
        x += s * rx; y += s * ry;
    }
}
static void labK_wireStep(LabCtx& c) {
    if (c.step == 0) {
        labK_pts.clear(); labK_drawn = 0;
        float ax = c.sx, ay = c.sy, bx = c.x, by = c.y, L = sqrtf((bx - ax) * (bx - ax) + (by - ay) * (by - ay));
        if (L < 6) { c.done = true; return; }
        float minSeg = tmax(2.5f, c.r * 1.6f + 1.f); int drop = (int)lroundf((1 - c.str) * 3.f);
        labK_pts.push_back(ax); labK_pts.push_back(ay);
        if (c.variant == 0 || c.variant == 3) {
            int dmax = lclampi((int)floorf(2.f * log2f(L / minSeg)), 1, 16), d = tmax(1, dmax - drop);
            labK_dragon(ax, ay, bx, by, d, 1.f, c.variant == 3);
        } else if (c.variant == 1) {
            int dmax = lclampi((int)floorf(logf(L / minSeg) / logf(3.f)), 1, 7), d = tmax(1, dmax - drop / 2);
            labK_koch(ax, ay, bx, by, d);
        } else {
            int dmax = lclampi((int)floorf(log2f(L / minSeg)), 1, 8), d = tmax(1, dmax - drop / 2), n = 1 << d;
            float ux = (bx - ax) / L, uy = (by - ay) / L, vx = uy, vy = -ux;   // v: to the left of the drag
            labK_pts.clear();
            for (int k = 0; k < n * n; k++) {
                int gx, gy; labK_hilbertXY(n, k, gx, gy);
                float fx = (gx + .5f) / n * L, fy = (gy + .5f) / n * L;
                labK_pts.push_back(ax + ux * fx + vx * fy); labK_pts.push_back(ay + uy * fx + vy * fy);
            }
        }
        return;
    }
    int S = (int)labK_pts.size() / 2 - 1; if (S <= 0) { c.done = true; return; }
    float T = 1.7f, prog = lclampf(c.t / T, 0, 1); int upto = (int)ceilf(S * prog);
    for (; labK_drawn < upto; labK_drawn++) {
        const float* p = &labK_pts[(size_t)labK_drawn * 2];
        lpaintLine(p[0], p[1], p[2], p[3], tmax(.5f, c.r * .5f), 1.f);
    }
    if (labK_drawn >= S) c.done = true;
}

// ------------------------------------------------------------ 6. Attractor ------------------------------------------------------------
// drag a box: it goes dark and a strange attractor (Clifford, De Jong or the Lorenz butterfly) traces itself in, glowing
// in the picture's own colours. Every use picks a different one. Strength = how dark the box goes
static double labK_ax, labK_ay, labK_az, labK_P[4]; static float labK_bx0, labK_by0, labK_bx1, labK_by1, labK_ox, labK_oy, labK_sc, labK_lx, labK_ly;
static inline void labK_attrIter(int v, double& x, double& y, double& z) {
    const double* P = labK_P;
    if (v == 0) { double nx = sin(P[0] * y) + P[2] * cos(P[0] * x), ny = sin(P[1] * x) + P[3] * cos(P[1] * y); x = nx; y = ny; }
    else if (v == 1) { double nx = sin(P[0] * y) - cos(P[1] * x), ny = sin(P[2] * x) - cos(P[3] * y); x = nx; y = ny; }
    else { const double s = 10, r = 28, b = 8.0 / 3, h = .005; for (int k = 0; k < 2; k++) { double dx = s * (y - x), dy = x * (r - z) - y, dz = x * y - b * z; x += dx * h; y += dy * h; z += dz * h; } }
}
static inline void labK_attrProj(int v, double x, double y, double z, float& px, float& py) {
    if (v == 2) { px = (float)x; py = (float)-z; } else { px = (float)x; py = (float)y; }
}
static void labK_attrStep(LabCtx& c) {
    int v = c.variant;
    if (c.step == 0) {
        float x0 = fminf(c.sx, c.x), x1 = fmaxf(c.sx, c.x), y0 = fminf(c.sy, c.y), y1 = fmaxf(c.sy, c.y);
        labK_bx0 = x0; labK_by0 = y0; labK_bx1 = x1; labK_by1 = y1;
        if (x1 - x0 < 8 || y1 - y0 < 8) { c.done = true; return; }
        lbox((int)x0, (int)y0, (int)x1, (int)y1, [&](int x, int y) { lblend(x, y, HEX(0x05040A), .55f + .4f * c.str); });
        static const double CL[6][4] = { { -1.4, 1.6, 1.0, .7 }, { 1.6, -.6, -1.2, 1.6 }, { 1.7, 1.7, .06, 1.2 }, { 1.3, -1.3, -1.8, -1.9 }, { -1.7, 1.3, -.1, -1.21 }, { -1.8, -2.0, -.5, -.9 } };
        static const double DJ[6][4] = { { 1.4, -2.3, 2.4, -2.1 }, { 2.01, -2.53, 1.61, -.33 }, { -2.7, -.09, -.86, -2.2 }, { -2.24, .43, -.65, -2.43 }, { 1.641, 1.902, .316, 1.525 }, { -2.0, -2.0, -1.2, 2.0 } };
        int pick = (int)(c.seed % 6);
        for (int k = 0; k < 4; k++) labK_P[k] = v == 0 ? CL[pick][k] : DJ[pick][k];
        labK_ax = .1; labK_ay = .1; labK_az = v == 2 ? 20 : 0;
        if (v == 2) { labK_ax = 1; labK_ay = 1; labK_az = 1; }
        // find the bounds, then fit them into the box
        float mnx = 1e9f, mny = 1e9f, mxx = -1e9f, mxy = -1e9f; double x = labK_ax, y = labK_ay, z = labK_az;
        for (int i = 0; i < 30000; i++) { labK_attrIter(v, x, y, z); if (i < 300) continue; float px, py; labK_attrProj(v, x, y, z, px, py); mnx = fminf(mnx, px); mxx = fmaxf(mxx, px); mny = fminf(mny, py); mxy = fmaxf(mxy, py); }
        labK_ax = x; labK_ay = y; labK_az = z;
        float bw = (x1 - x0) * .92f, bh = (y1 - y0) * .92f; labK_sc = fminf(bw / tmax(1e-3f, mxx - mnx), bh / tmax(1e-3f, mxy - mny));
        labK_ox = (x0 + x1) * .5f - (mnx + mxx) * .5f * labK_sc; labK_oy = (y0 + y1) * .5f - (mny + mxy) * .5f * labK_sc;
        labK_lx = -1e9f;
        return;
    }
    float area = (labK_bx1 - labK_bx0) * (labK_by1 - labK_by0); double x = labK_ax, y = labK_ay, z = labK_az;
    if (v == 2) {   // Lorenz: a pen trace
        int n = (int)(9000 * tmin(c.dt, 0.05f) / 2.4f * 1.f) + 30;
        for (int i = 0; i < n; i++) {
            labK_attrIter(v, x, y, z); float px, py; labK_attrProj(v, x, y, z, px, py); px = labK_ox + px * labK_sc; py = labK_oy + py * labK_sc;
            if (labK_lx > -1e8f) {
                u32 col = labK_bright(lsrc((int)px, (int)py), .75f);
                col = lmix(col, labK_hue(c.c1, (float)z * 4.f), .35f);
                lblendLine(labK_lx, labK_ly, px, py, .55f, col, .55f);
            }
            labK_lx = px; labK_ly = py;
        }
    } else {
        int n = (int)(area * 7.f * tmin(c.dt, 0.05f) / 2.4f) + 50; float lx = labK_lx, ly = labK_ly;
        for (int i = 0; i < n; i++) {
            labK_attrIter(v, x, y, z); float px, py; labK_attrProj(v, x, y, z, px, py); px = labK_ox + px * labK_sc; py = labK_oy + py * labK_sc;
            int X = (int)px, Y = (int)py;
            if (X >= labK_bx0 && Y >= labK_by0 && X <= labK_bx1 && Y <= labK_by1) {
                u32 col = labK_bright(lsrc((int)(lx > -1e8f ? lx : px), (int)(lx > -1e8f ? ly : py)), .7f);
                lblend(X, Y, col, .16f);
            }
            lx = px; ly = py;
        }
        labK_lx = lx; labK_ly = ly;
    }
    labK_ax = x; labK_ay = y; labK_az = z;
}

// ------------------------------------------------------------ 7. Penrose Floor ------------------------------------------------------------
// drag a box: it's re-laid as a Penrose rhomb tiling (never repeats), each tile the picture's average colour under it,
// thick tiles a shade lighter than thin ones, grouted in your paint. Strength = smaller tiles
struct labK_Tri { int col; float ax, ay, bx, by, cx, cy; };
static void labK_penroseStep(LabCtx& c) {
    int x0 = (int)fminf(c.sx, c.x), x1 = (int)fmaxf(c.sx, c.x), y0 = (int)fminf(c.sy, c.y), y1 = (int)fmaxf(c.sy, c.y);
    x0 = tmax(0, x0); y0 = tmax(0, y0); x1 = tmin(c.W - 1, x1); y1 = tmin(c.H - 1, y1);
    int w = x1 - x0 + 1, h = y1 - y0 + 1; if (w < 8 || h < 8) return;
    const float PHI = 1.6180340f; float cx = x0 + w * .5f, cy = y0 + h * .5f, R = sqrtf((float)w * w + (float)h * h) * .5f + 2;
    float edge = 7.f + 45.f * (1 - c.str); int n = lclampi((int)ceilf(logf(R / edge) / logf(PHI)), 1, 13);
    std::vector<labK_Tri> tri, nt; float rot = lhash(1, 2, c.seed) * 6.2831853f;
    for (int i = 0; i < 10; i++) {
        float a1 = (2 * i - 1) * 3.14159265f / 10 + rot, a2 = (2 * i + 1) * 3.14159265f / 10 + rot;
        float bx = cx + cosf(a1) * R * 1.3f, by = cy + sinf(a1) * R * 1.3f, ccx = cx + cosf(a2) * R * 1.3f, ccy = cy + sinf(a2) * R * 1.3f;
        if (i & 1) { std::swap(bx, ccx); std::swap(by, ccy); }
        tri.push_back({ 0, cx, cy, bx, by, ccx, ccy });
    }
    for (int it = 0; it < n; it++) {
        nt.clear();
        for (auto& t : tri) {
            float mnx = fminf(t.ax, fminf(t.bx, t.cx)), mxx = fmaxf(t.ax, fmaxf(t.bx, t.cx)), mny = fminf(t.ay, fminf(t.by, t.cy)), mxy = fmaxf(t.ay, fmaxf(t.by, t.cy));
            if (mxx < x0 - 1 || mnx > x1 + 1 || mxy < y0 - 1 || mny > y1 + 1) continue;
            if (t.col == 0) {
                float px = t.ax + (t.bx - t.ax) / PHI, py = t.ay + (t.by - t.ay) / PHI;
                nt.push_back({ 0, t.cx, t.cy, px, py, t.bx, t.by }); nt.push_back({ 1, px, py, t.cx, t.cy, t.ax, t.ay });
            } else {
                float qx = t.bx + (t.ax - t.bx) / PHI, qy = t.by + (t.ay - t.by) / PHI, rx = t.bx + (t.cx - t.bx) / PHI, ry = t.by + (t.cy - t.by) / PHI;
                nt.push_back({ 1, rx, ry, t.cx, t.cy, t.ax, t.ay }); nt.push_back({ 1, qx, qy, rx, ry, t.bx, t.by }); nt.push_back({ 0, rx, ry, qx, qy, t.ax, t.ay });
            }
        }
        tri.swap(nt);
    }
    // the two halves of a rhomb share their base (B, C): give them one id
    std::vector<std::pair<long long, int>> keys; keys.reserve(tri.size());
    for (size_t i = 0; i < tri.size(); i++) { auto& t = tri[i]; long long kx = (long long)lroundf((t.bx + t.cx) * 4.f), ky = (long long)lroundf((t.by + t.cy) * 4.f); keys.push_back({ (kx + 100000) * 1000003LL + ky, (int)i }); }
    std::sort(keys.begin(), keys.end());
    std::vector<int> rid(tri.size()); int nr = 0;
    for (size_t k = 0; k < keys.size(); k++) { if (k == 0 || keys[k].first != keys[k - 1].first) nr++; rid[keys[k].second] = nr - 1; }
    std::vector<int> id((size_t)w * h, -1); std::vector<long long> sr(nr, 0), sg(nr, 0), sb(nr, 0), sn(nr, 0); std::vector<u8> kind(nr, 0);
    for (size_t i = 0; i < tri.size(); i++) {
        auto& t = tri[i]; int r = rid[i]; kind[r] = (u8)t.col;
        int bx0 = tmax(x0, (int)floorf(fminf(t.ax, fminf(t.bx, t.cx)))), bx1 = tmin(x1, (int)ceilf(fmaxf(t.ax, fmaxf(t.bx, t.cx))));
        int by0 = tmax(y0, (int)floorf(fminf(t.ay, fminf(t.by, t.cy)))), by1 = tmin(y1, (int)ceilf(fmaxf(t.ay, fmaxf(t.by, t.cy))));
        float area = (t.bx - t.ax) * (t.cy - t.ay) - (t.by - t.ay) * (t.cx - t.ax); if (fabsf(area) < 1e-6f) continue; float sgn = area > 0 ? 1.f : -1.f;
        for (int y = by0; y <= by1; y++) for (int x = bx0; x <= bx1; x++) {
            float px = x + .5f, py = y + .5f;
            float e0 = ((t.bx - t.ax) * (py - t.ay) - (t.by - t.ay) * (px - t.ax)) * sgn, e1 = ((t.cx - t.bx) * (py - t.by) - (t.cy - t.by) * (px - t.bx)) * sgn, e2 = ((t.ax - t.cx) * (py - t.cy) - (t.ay - t.cy) * (px - t.cx)) * sgn;
            if (e0 < -.01f || e1 < -.01f || e2 < -.01f) continue;
            size_t k = (size_t)(y - y0) * w + (x - x0); if (id[k] >= 0) continue; id[k] = r;
            u32 p = lsrc(x, y); sr[r] += CR(p); sg[r] += CG(p); sb[r] += CB(p); sn[r]++;
        }
    }
    int lw = edge > 22 ? 2 : 1;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        size_t k = (size_t)(y - y0) * w + (x - x0); int r = id[k]; if (r < 0) continue;
        bool grout = false;
        for (int d = 1; d <= lw && !grout; d++) {
            if (x + d <= x1 && id[k + d] >= 0 && id[k + d] != r) grout = true;
            if (y + d <= y1 && id[k + (size_t)d * w] >= 0 && id[k + (size_t)d * w] != r) grout = true;
            if (d < lw && x - d >= x0 && id[k - d] >= 0 && id[k - d] != r) grout = true;
        }
        long long nn = tmax(1LL, sn[r]); u32 m = lrgb((int)(sr[r] / nn), (int)(sg[r] / nn), (int)(sb[r] / nn));
        if (c.variant == 2) { if (grout) lpaint(x, y, 1.f); continue; }
        u32 tile = kind[r] ? lmix(m, HEX(0xFFFFFF), .14f) : lmix(m, HEX(0x000000), .22f);
        float sheen = (lhash(r, 3, c.seed) - .5f) * .1f; tile = sheen > 0 ? lmix(tile, HEX(0xFFFFFF), sheen) : lmix(tile, HEX(0x000000), -sheen);
        lset(x, y, tile);
        if (c.variant == 1 && kind[r] == 0) lpaint(x, y, 1.f);
        if (grout) lpaint(x, y, 1.f, c.variant == 1);
    }
}

// ------------------------------------------------------------ 8. Truchet ------------------------------------------------------------
// brush: the picture under it turns into Truchet tiles in your paint: quarter-circle arcs that join into endless
// two-colour loops, a 10 PRINT diagonal maze, or triangles. Strength = tile size. Tiles stay aligned between strokes
static void labK_truBegin(LabCtx& c) {
    labK_cs = 8 + (int)lroundf(c.str * 32.f); labK_gw = c.W / labK_cs + 2; labK_gh = c.H / labK_cs + 2;
    labK_g.assign((size_t)labK_gw * labK_gh, 0);
}
static void labK_truTile(LabCtx& c, int gx, int gy) {
    int cs = labK_cs; u32 sd = 0x5EED + (u32)c.variant * 101u + (u32)cs * 7u;
    int o = lhash(gx, gy, sd) < .5f ? 0 : 1, o4 = (int)(lhash(gx, gy, sd + 3) * 4) & 3, par = (gx + gy) & 1;
    float lw = tmax(1.2f, cs * .13f);
    for (int j = 0; j < cs; j++) for (int i = 0; i < cs; i++) {
        int x = gx * cs + i, y = gy * cs + j; if (!lin(x, y)) continue;
        float u = (i + .5f) / cs, v = (j + .5f) / cs, a = 0;
        if (c.variant == 0) {
            float d0 = o == 0 ? sqrtf(u * u + v * v) : sqrtf((1 - u) * (1 - u) + v * v);
            float d1 = o == 0 ? sqrtf((1 - u) * (1 - u) + (1 - v) * (1 - v)) : sqrtf(u * u + (1 - v) * (1 - v));
            float cov = lclampf((.5f - fminf(d0, d1)) * cs + .5f, 0, 1);
            a = ((par ^ o) == 0) ? cov : 1 - cov;
        } else if (c.variant == 1) {
            float d = (o == 0 ? fabsf(u - v) : fabsf(u + v - 1)) * .70710678f * cs;
            a = lclampf(lw * .5f - d + .5f, 0, 1);
        } else {
            float s = (o4 & 1) ? (u - v) : (u + v - 1); if (o4 & 2) s = -s;
            a = lclampf(s * cs * .70710678f + .5f, 0, 1);
        }
        lcopy(x, y, x, y); if (a > 0) lpaint(x, y, a);
    }
}
static void labK_truStep(LabCtx& c) {
    int cs = labK_cs; float reach = c.r + cs * .3f;
    int gx0 = tmax(0, (int)floorf((c.x - reach) / cs)), gx1 = tmin(labK_gw - 1, (int)floorf((c.x + reach) / cs));
    int gy0 = tmax(0, (int)floorf((c.y - reach) / cs)), gy1 = tmin(labK_gh - 1, (int)floorf((c.y + reach) / cs));
    for (int gy = gy0; gy <= gy1; gy++) for (int gx = gx0; gx <= gx1; gx++) {
        size_t k = (size_t)gy * labK_gw + gx; if (labK_g[k]) continue;
        float dx = (gx + .5f) * cs - c.x, dy = (gy + .5f) * cs - c.y; if (dx * dx + dy * dy > reach * reach) continue;
        labK_g[k] = 1; labK_truTile(c, gx, gy);
    }
}

// ------------------------------------------------------------ 9. Apollonian ------------------------------------------------------------
// click: a circle fills with ever smaller circles, each touching three others (an Apollonian gasket), biggest first.
// Each bubble takes the picture's colour under it, or magnifies it, or it's just rings. Strength = how small they go
struct labK_Circ { double k, x, y; };
static std::vector<labK_Circ> labK_circ; static size_t labK_cDone = 0; static float labK_cR, labK_cMin;
static void labK_circDraw(LabCtx& c, const labK_Circ& C) {
    float rad = (float)(1.0 / C.k), cx = (float)C.x, cy = (float)C.y, w = lclampf(rad * .09f, .8f, 3.5f);
    u32 mean = 0;
    if (c.variant == 0) {
        int r = 0, g = 0, b = 0;
        for (int k = 0; k < 9; k++) { float a = k * 2.399963f, rr = rad * .65f * sqrtf((k + .5f) / 9.f); u32 p = lsrc((int)(cx + cosf(a) * rr), (int)(cy + sinf(a) * rr)); r += CR(p); g += CG(p); b += CB(p); }
        mean = lrgb(r / 9, g / 9, b / 9);
    }
    ldisc(cx, cy, rad + .5f, [&](int x, int y, float d) {
        float dist = d * (rad + .5f), cov = lclampf(rad - dist + .5f, 0, 1); if (cov <= 0) return;
        float ring = lclampf(dist - (rad - w) + .5f, 0, 1) * cov;
        if (c.variant == 0) {
            float sh = (x + .5f - cx + y + .5f - cy) / tmax(1.f, rad) * -.5f;   // light from the top left
            u32 col = sh > 0 ? lmix(mean, HEX(0xFFFFFF), sh * .35f) : lmix(mean, HEX(0x000000), -sh * .3f);
            lblend(x, y, col, cov);
        } else if (c.variant == 1) {
            float fx = cx + (x + .5f - cx) * .55f, fy = cy + (y + .5f - cy) * .55f; u32 col = lsample(fx, fy);
            float hx = x + .5f - (cx - rad * .38f), hy = y + .5f - (cy - rad * .38f), hl = expf(-(hx * hx + hy * hy) / tmax(1.f, rad * rad * .03f));
            col = lmix(col, HEX(0xFFFFFF), hl * .8f + (dist / rad) * (dist / rad) * .25f);
            lblend(x, y, col, cov);
        }
        if (ring > 0) lpaint(x, y, ring);
    });
}
static void labK_apolStep(LabCtx& c) {
    if (c.step == 0) {
        float R = tmax(6.f, c.r); labK_cR = R; labK_cMin = 0.9f + (1 - c.str) * 5.f; labK_cDone = 0; labK_circ.clear();
        double cx = c.x, cy = c.y, r1 = R / (1 + 2 / sqrt(3.0)), a0 = lhash(4, 5, c.seed) * 6.2831853;
        labK_circ.push_back({ -1.0 / R, cx, cy });
        for (int i = 0; i < 3; i++) { double a = a0 + i * 2.0943951; labK_circ.push_back({ 1.0 / r1, cx + cos(a) * (R - r1), cy + sin(a) * (R - r1) }); }
        struct Q { int a, b, c, o; }; std::vector<Q> q; size_t qi = 0;
        q.push_back({ 1, 2, 3, 0 }); q.push_back({ 0, 1, 2, 3 }); q.push_back({ 0, 2, 3, 1 }); q.push_back({ 0, 3, 1, 2 });
        while (qi < q.size() && labK_circ.size() < 6000) {
            Q t = q[qi++]; const labK_Circ A = labK_circ[t.a], B = labK_circ[t.b], C = labK_circ[t.c], O = labK_circ[t.o];
            double k = 2 * (A.k + B.k + C.k) - O.k; if (k <= 0 || 1.0 / k < labK_cMin) continue;
            double x = (2 * (A.k * A.x + B.k * B.x + C.k * C.x) - O.k * O.x) / k, y = (2 * (A.k * A.y + B.k * B.y + C.k * C.y) - O.k * O.y) / k;
            int e = (int)labK_circ.size(); labK_circ.push_back({ k, x, y });
            q.push_back({ t.a, t.b, e, t.c }); q.push_back({ t.b, t.c, e, t.a }); q.push_back({ t.c, t.a, e, t.b });
        }
        std::sort(labK_circ.begin() + 1, labK_circ.end(), [](const labK_Circ& a, const labK_Circ& b) { return a.k < b.k; });
        if (c.variant != 2) ldisc(c.x, c.y, R, [&](int x, int y, float d) { lblend(x, y, HEX(0x101018), .7f * lclampf((1 - d) * R, 0, 1)); });
        ldisc(c.x, c.y, R + 1.5f, [&](int x, int y, float d) { float dist = d * (R + 1.5f); lpaint(x, y, lclampf(1.5f - fabsf(dist - R), 0, 1)); });
        labK_cDone = 1; return;
    }
    float T = 1.6f, thr = labK_cR * powf(labK_cMin * .9f / labK_cR, lclampf(c.t / T, 0, 1));
    while (labK_cDone < labK_circ.size() && 1.0 / labK_circ[labK_cDone].k >= thr) labK_circDraw(c, labK_circ[labK_cDone++]);
    if (labK_cDone >= labK_circ.size()) c.done = true;
}

// ------------------------------------------------------------ 10. Sandpile ------------------------------------------------------------
// hold to pour sand on one spot: any pile of four topples, one grain to each neighbour, and the abelian sandpile
// grows its square mandala in your paint (or in four colours). Hold longer for a bigger one. Strength = pouring speed
static int labK_bb[4]; static bool labK_unstable = false;
static void labK_sandBegin(LabCtx& c) {
    labK_cs = tmax(1, (int)c.size); labK_gw = (c.W + labK_cs - 1) / labK_cs; labK_gh = (c.H + labK_cs - 1) / labK_cs;
    labK_h.assign((size_t)labK_gw * labK_gh, 0); labK_disp.assign(labK_h.size(), 0);
    labK_bb[0] = labK_gw; labK_bb[1] = labK_gh; labK_bb[2] = -1; labK_bb[3] = -1; labK_acc = 0; labK_unstable = false;
    float h, s, v; lhsv(c.c1, h, s, v); if (s < .15f) h = 30;
    labK_cols[1] = lfromhsv(h + 180, .55f, .95f); labK_cols[2] = lfromhsv(h + 90, .75f, .9f); labK_cols[3] = lfromhsv(h, .9f, .75f);
}
static void labK_sandStep(LabCtx& c) {
    int gw = labK_gw, gh = labK_gh;
    if (c.held) {
        float rate = (2000.f + 7000.f * c.t) * (0.25f + 1.5f * c.str);
        labK_acc += rate * tmin(c.dt, 0.05f); int n = (int)labK_acc; labK_acc -= n;
        int gx = (int)(c.x / labK_cs), gy = (int)(c.y / labK_cs);
        if (n > 0 && gx >= 0 && gy >= 0 && gx < gw && gy < gh) {
            labK_h[(size_t)gy * gw + gx] += n; labK_unstable = true;
            labK_bb[0] = tmin(labK_bb[0], gx); labK_bb[1] = tmin(labK_bb[1], gy); labK_bb[2] = tmax(labK_bb[2], gx); labK_bb[3] = tmax(labK_bb[3], gy);
        }
    }
    if (labK_bb[2] < 0) return;
    long long budget = 3000000;
    while (labK_unstable && budget > 0) {
        labK_unstable = false; int nb[4] = { labK_bb[0], labK_bb[1], labK_bb[2], labK_bb[3] };
        for (int y = labK_bb[1]; y <= labK_bb[3]; y++) {
            u32* row = &labK_h[(size_t)y * gw];
            for (int x = labK_bb[0]; x <= labK_bb[2]; x++) {
                u32 hh = row[x]; if (hh < 4) continue;
                u32 q = hh >> 2; row[x] = hh & 3; labK_unstable = true;
                if (x > 0) { row[x - 1] += q; if (x - 1 < nb[0]) nb[0] = x - 1; }
                if (x + 1 < gw) { row[x + 1] += q; if (x + 1 > nb[2]) nb[2] = x + 1; }
                if (y > 0) { row[x - gw] += q; if (y - 1 < nb[1]) nb[1] = y - 1; }
                if (y + 1 < gh) { row[x + gw] += q; if (y + 1 > nb[3]) nb[3] = y + 1; }
            }
        }
        budget -= (long long)(labK_bb[2] - labK_bb[0] + 1) * (labK_bb[3] - labK_bb[1] + 1);
        for (int k = 0; k < 4; k++) labK_bb[k] = nb[k];
    }
    int cs = labK_cs;
    for (int gy = labK_bb[1]; gy <= labK_bb[3]; gy++) for (int gx = labK_bb[0]; gx <= labK_bb[2]; gx++) {
        size_t k = (size_t)gy * gw + gx; int v = (int)tmin(labK_h[k], 3u); if (v == labK_disp[k]) continue; labK_disp[k] = (u8)v;
        for (int j = 0; j < cs; j++) for (int i = 0; i < cs; i++) {
            int x = gx * cs + i, y = gy * cs + j; lcopy(x, y, x, y);
            if (!v) continue;
            if (c.variant == 0) lpaint(x, y, v == 1 ? .3f : v == 2 ? .62f : 1.f); else lblend(x, y, labK_cols[v], 1.f);
        }
    }
    if (!c.held && !labK_unstable) c.done = true;
}

// ------------------------------------------------------------ the table ------------------------------------------------------------
static const LabTool LAB_TOOLS_K[] = {
    { "Life Box", "Drag a box: its dark parts come alive as cells in your paint and the Game of Life plays out, leaving ghosts. Size = cell size, strength stirs in randomness.",
      "f1,1,14,14,w r1,1,14,14,k f7,3,3,3,E f10,7,3,3,E f3,11,3,3,E f7,11,3,3,E f10,11,3,3,E", LK_BOX, 6.f, nullptr, labK_lifeStep, nullptr, "Conway|HighLife|Day & Night|Brian's Brain", 4 },
    { "Langton's Ant", "Click to set an ant loose: it turns by the colour it stands on and flips it, until order appears. Variants are many-coloured turmites and a colony of four. Strength = speed, size = cell size.",
      "f1,1,14,14,w f1,1,5,5,k f6,6,5,5,k f11,1,4,5,k f1,11,5,4,k f11,11,4,4,k E7,3,10,6,R E7,6,10,10,R E7,10,10,14,R l5,5,12,5,k l5,9,12,9,k l5,12,12,12,k", LK_CLICK, 6.f, labK_antBegin, labK_antStep, labK_antEnd, "Classic|Symmetric|Triangle|Colony", 3 },
    { "Julia Click", "Click and a Julia set blooms there. The spot you click picks the set (which way and how far from the middle), so every spot is different. Strength = detail, size = how big.",
      "f0,0,16,16,k O8,8,3,m O3,10,2,m O13,6,2,m O1,12,1,c O15,4,1,c O6,6,1,y O10,10,1,y p8,8,w", LK_CLICK, 1.f, nullptr, labK_juliaStep, nullptr, "Picture Colours|Ink|Neon", 130 },
    { "Chaos Game", "Drag a box: a dot hops part-way to a random corner over and over, and a fractal condenses out of the noise. Strength fades the picture first.",
      "t8,1,1,14,15,14,b t4,8,12,8,8,14,w t6,5,10,5,8,8,w t2,11,6,11,4,14,w t10,11,14,11,12,14,w P8,1,1,14,15,14,n", LK_BOX, 2.6f, nullptr, labK_chaosStep, nullptr, "Sierpinski|Square|Pentaflake|Fern", 0 },
    { "Fractal Wire", "Drag a line and a fractal curve unfolds along it in your paint: dragon, Koch, Hilbert or Levy C. Strength = how many folds, size = line width.",
      "Q2,13,2,9,6,9,6,13,10,13,10,9,14,9,14,13,n Q2,9,2,5,6,5,6,1,10,1,10,5,14,5,14,9,n", LK_LINE, 2.f, nullptr, labK_wireStep, nullptr, "Dragon|Koch|Hilbert|Levy C", 2 },
    { "Attractor", "Drag a box: it goes dark and a strange attractor traces itself in, glowing in the picture's colours. A different one every time. Strength = how dark the box goes.",
      "f0,0,16,16,k e1,4,8,12,c e8,4,15,12,y e3,6,7,10,m e9,6,13,10,o p8,8,w", LK_BOX, 2.4f, nullptr, labK_attrStep, nullptr, "Clifford|De Jong|Lorenz", 0 },
    { "Penrose Floor", "Drag a box to re-lay it as a Penrose tiling that never repeats, each rhomb the picture's colour under it, grouted in your paint. Strength = smaller tiles.",
      "f0,0,16,16,G P8,8,3,4,8,0,13,4,k F8,4,s P8,8,13,4,15,10,k F12,7,B P8,8,15,10,9,15,k F11,11,s P8,8,9,15,2,13,k F6,12,B P8,8,2,13,3,4,k F4,9,s", LK_BOX, 0, nullptr, labK_penroseStep, nullptr, "Floor|Paint Thin|Grout Only", 0 },
    { "Truchet", "Brush the picture into Truchet tiles in your paint: arcs that join into endless loops, a diagonal maze, or triangles. Strength = tile size; tiles line up between strokes.",
      "f1,1,14,14,b O1,1,7,y O15,15,7,y C8,8,9 f0,0,16,1,. r1,1,14,14,k", LK_BRUSH, 0, labK_truBegin, labK_truStep, nullptr, "Arcs|Maze|Triangles", 50 },
    { "Apollonian", "Click: a circle fills with ever smaller circles, each touching three others, biggest first. Each one takes the picture's colour, magnifies it, or is just a ring. Strength = how small they go.",
      "O8,8,7,k O8,4,3,c O11,10,3,y O5,10,3,m O8,8,1,w O8,1,1,w O13,5,1,w O3,5,1,w", LK_CLICK, 2.f, nullptr, labK_apolStep, nullptr, "Picture|Bubbles|Rings", 160 },
    { "Sandpile", "Hold to pour sand: every heap of four topples onto its neighbours, and a square mandala grows in your paint. Hold longer for a bigger one. Strength = pouring speed.",
      "P8,1,15,8,8,15,1,8,k F8,8,b P8,4,12,8,8,12,4,8,c F8,8,c O8,8,2,y p8,8,r", LK_HOLD, 4.f, labK_sandBegin, labK_sandStep, nullptr, "Your Paint|Four Colours", 2 },
};
