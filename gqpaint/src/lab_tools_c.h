#pragma once
// Lab tools, set C: living things, creatures, weather and growth. Most of them keep going after you let go
// (linger): step() keeps running every frame with held = false; state lives in labC_ statics, reset in begin().
// Moving creatures are drawn as "sprites": the pixels under them are saved first and put back at the start of the
// next frame (labC_unstash), so only the marks they leave behind stay. Order in a frame: unstash, paint the lasting
// marks, then draw the sprites again.

static const float labC_PI = 3.14159265f, labC_TAU = 6.2831853f;
struct labC_Saved { u32 i, c, f; };
static std::vector<labC_Saved> labC_stash;
static std::vector<u8> labC_mask, labC_mask2;   // canvas-sized scratch masks
static void labC_maskReset() { labC_mask.assign((size_t)g_doc.w * g_doc.h, 0); }
static inline u8& labC_m(int x, int y) { return labC_mask[(size_t)y * g_doc.w + x]; }
static void labC_unstash() {
    if (labC_stash.empty()) return;
    Layer& L = *g_act.L; int W = g_doc.w;
    for (int k = (int)labC_stash.size() - 1; k >= 0; k--) { const labC_Saved& s = labC_stash[k]; L.col[s.i] = s.c; L.fx[s.i] = s.f; ltouch((int)(s.i % W), (int)(s.i / W)); }
    labC_stash.clear();
}
static void labC_stashBegin() { labC_stash.clear(); labC_stash.reserve(16384); }
static inline void labC_save(int x, int y) { size_t i = (size_t)y * g_doc.w + x; Layer& L = *g_act.L; labC_stash.push_back({ (u32)i, L.col[i], L.fx[i] }); }
static inline void labC_sb(int x, int y, u32 c, float a) { if (!lin(x, y) || a <= 0) return; labC_save(x, y); lblend(x, y, c, a); }
static inline void labC_sp(int x, int y, float a, bool second = false) { if (!lin(x, y) || a <= 0) return; labC_save(x, y); lpaint(x, y, a, second); }
static inline void labC_sset(int x, int y, u32 c, u32 f) { if (!lin(x, y) || !CA(c)) return; labC_save(x, y); lsetfx(x, y, c, f); }
static void labC_sbDot(float cx, float cy, float r, u32 c, float a) { ldisc(cx, cy, r + .5f, [&](int x, int y, float d) { labC_sb(x, y, c, a * tmin(1.f, (1 - d) * (r + .5f))); }); }
static void labC_spDot(float cx, float cy, float r, float a, bool second = false) { ldisc(cx, cy, r + .5f, [&](int x, int y, float d) { labC_sp(x, y, a * tmin(1.f, (1 - d) * (r + .5f)), second); }); }
static void labC_sbLine(float x0, float y0, float x1, float y1, u32 c, float a) { lline(x0, y0, x1, y1, [&](float x, float y, float) { labC_sb((int)floorf(x), (int)floorf(y), c, a); }); }
static void labC_spLine(float x0, float y0, float x1, float y1, float a, bool second = false) { lline(x0, y0, x1, y1, [&](float x, float y, float) { labC_sp((int)floorf(x), (int)floorf(y), a, second); }); }
static void labC_pLine(float x0, float y0, float x1, float y1, float a, bool second = false) { lline(x0, y0, x1, y1, [&](float x, float y, float) { lpaint((int)floorf(x), (int)floorf(y), a, second); }); }
static void labC_bLine(float x0, float y0, float x1, float y1, u32 c, float a) { lline(x0, y0, x1, y1, [&](float x, float y, float) { lblend((int)floorf(x), (int)floorf(y), c, a); }); }
// f(x, y, u, v) for pixels of an ellipse turned by ang (u along, v across, both -1..1 at the rim)
template<class F> static void labC_ell(float cx, float cy, float ang, float a, float b, F f) {
    float ca = cosf(ang), sa = sinf(ang), R = tmax(a, b) + 1;
    lbox((int)floorf(cx - R), (int)floorf(cy - R), (int)ceilf(cx + R), (int)ceilf(cy + R), [&](int x, int y) {
        float dx = x + .5f - cx, dy = y + .5f - cy, u = (dx * ca + dy * sa) / tmax(a, .5f), v = (-dx * sa + dy * ca) / tmax(b, .5f);
        if (u * u + v * v <= 1.f) f(x, y, u, v);
    });
}
static inline float labC_lum(int x, int y) { return lluma(lsrc(x, y)) / 255.f; }
static inline float labC_edge(float fx, float fy) { int x = (int)fx, y = (int)fy; return fabsf(labC_lum(x + 2, y) - labC_lum(x - 2, y)) + fabsf(labC_lum(x, y + 2) - labC_lum(x, y - 2)); }
static inline float labC_wrap(float a) { a = fmodf(a, labC_TAU); if (a < 0) a += labC_TAU; return a; }
static inline float labC_adiff(float from, float to) { float d = labC_wrap(to - from); return d > labC_PI ? d - labC_TAU : d; }
static inline float labC_ease(float t) { t = lclampf(t, 0, 1); return t * t * (3 - 2 * t); }
static const u32 labC_K = RGBA(0, 0, 0);
static const u32 labC_Wh = RGBA(255, 255, 255);

// a wandering path from (x0, y0) to (x1, y1), resampled every 1 px
static std::vector<float> labC_pathX, labC_pathY;
static void labC_pathPush(float x, float y) {
    if (labC_pathX.empty()) { labC_pathX.push_back(x); labC_pathY.push_back(y); return; }
    float lx = labC_pathX.back(), ly = labC_pathY.back(), dx = x - lx, dy = y - ly, d = sqrtf(dx * dx + dy * dy);
    if (d < 1.f) return;
    float ux = dx / d, uy = dy / d;
    while (d >= 1.f) { lx += ux; ly += uy; d -= 1.f; labC_pathX.push_back(lx); labC_pathY.push_back(ly); }
}
static void labC_makePath(float x0, float y0, float x1, float y1, float wig, u32 seed) {
    labC_pathX.clear(); labC_pathY.clear();
    float dx = x1 - x0, dy = y1 - y0, L = sqrtf(dx * dx + dy * dy);
    if (L < 6) { float a = lrand() * labC_TAU; dx = cosf(a) * 90; dy = sinf(a) * 90; L = 90; }
    float nx = -dy / L, ny = dx / L; int n = (int)(L * 2) + 2;
    for (int i = 0; i <= n; i++) {
        float t = (float)i / n, env = sinf(t * labC_PI);
        float off = (lnoise(t * 2.5f, .5f, seed) - .5f) * 2.f * wig * L * env + (lnoise(t * L / 14.f, 3.5f, seed + 7) - .5f) * 7.f * env;
        labC_pathPush(x0 + dx * t + nx * off, y0 + dy * t + ny * off);
    }
}
static inline void labC_pathAt(float s, float& x, float& y, float& tx, float& ty) {
    int P = (int)labC_pathX.size(), i = lclampi((int)s, 0, P - 1), a = lclampi(i - 3, 0, P - 1), b = lclampi(i + 3, 0, P - 1);
    x = labC_pathX[i]; y = labC_pathY[i]; tx = labC_pathX[b] - labC_pathX[a]; ty = labC_pathY[b] - labC_pathY[a];
    float l = sqrtf(tx * tx + ty * ty); if (l < 1e-4f) { tx = 1; ty = 0; } else { tx /= l; ty /= l; }
}
static void labC_unstashEnd(LabCtx&) { labC_unstash(); }
static void labC_keepEnd(LabCtx&) { labC_stash.clear(); }

// ================================================================ 1. Ant Trail ================================================================
struct labC_Ant { float s, ps, delay, side; int has, done; u32 col[16], fx[16]; };
static labC_Ant labC_ants[80]; static int labC_antN, labC_antCs, labC_antPile; static float labC_antT, labC_antV; static bool labC_antGo;
static void labC_antDraw(float x, float y, float tx, float ty, float ph, const labC_Ant* a, int cs) {
    u32 K = RGBA(30, 18, 12); float nx = -ty, ny = tx;
    for (int l = -1; l <= 1; l++) for (int sd = -1; sd <= 1; sd += 2) {
        float sw = sinf(ph + l * 2.1f + (sd > 0 ? labC_PI : 0)) * 1.1f;
        labC_sbLine(x + tx * l * .5f, y + ty * l * .5f, x + tx * (l * 1.7f + sw) + nx * sd * 2.8f, y + ty * (l * 1.7f + sw) + ny * sd * 2.8f, K, .85f);
    }
    labC_sbDot(x - tx * 2.7f, y - ty * 2.7f, 1.5f, K, 1); labC_sbDot(x, y, .8f, K, 1); labC_sbDot(x + tx * 2.3f, y + ty * 2.3f, 1.1f, K, 1);
    if (a && a->has) {
        float cx = x + tx * (4.f + cs * .5f), cy = y + ty * (4.f + cs * .5f);
        for (int j = 0; j < cs * cs; j++) labC_sset((int)floorf(cx - cs * .5f) + j % cs, (int)floorf(cy - cs * .5f) + j / cs, withA(a->col[j], 255), a->fx[j]);
    } else {
        labC_sbLine(x + tx * 3, y + ty * 3, x + tx * 4.5f + nx * 1.5f, y + ty * 4.5f + ny * 1.5f, K, .8f);
        labC_sbLine(x + tx * 3, y + ty * 3, x + tx * 4.5f - nx * 1.5f, y + ty * 4.5f - ny * 1.5f, K, .8f);
    }
}
static void labC_antBegin(LabCtx&) { labC_antGo = false; labC_stashBegin(); }
static void labC_antStep(LabCtx& c) {
    if (!labC_antGo) {
        if (c.held) return;
        labC_makePath(c.sx, c.sy, c.x, c.y, .16f, c.seed);
        labC_antN = 10 + (int)(c.str * 60); labC_antCs = lclampi((int)(c.r / 5), 2, 4); labC_antPile = 0; labC_antT = 0;
        labC_antV = tmax(45.f, labC_pathX.size() / 2.8f);
        for (int k = 0; k < labC_antN; k++) { labC_Ant& a = labC_ants[k]; a.s = a.ps = -1; a.delay = k * 1.9f / labC_antN + lrand() * .05f; a.side = lrands() * 2.f; a.has = 0; a.done = 0; }
        labC_antGo = true;
    }
    labC_unstash(); labC_antT += c.dt;
    int P = (int)labC_pathX.size(), cs = labC_antCs; bool alive = false;
    for (int k = 0; k < labC_antN; k++) {
        labC_Ant& a = labC_ants[k]; if (a.done) continue; alive = true;
        float s = (labC_antT - a.delay) * labC_antV; if (s < 0) continue;
        if (!a.has) {   // bite a crumb out of the picture around the nest; the hole shows the second colour
            float ang = lrand() * labC_TAU, rr = sqrtf(lrand()) * tmax(3.f, c.r);
            int bx = (int)(c.sx + cosf(ang) * rr) - cs / 2, by = (int)(c.sy + sinf(ang) * rr) - cs / 2;
            for (int j = 0; j < cs * cs; j++) { int x = bx + j % cs, y = by + j / cs; a.col[j] = lget(x, y); a.fx[j] = lgetfx(x, y); lpaint(x, y, 1.f, true); }
            a.has = 1; a.ps = 0;
        }
        if (s >= P - 1) {   // home: drop the crumb on the pile
            float ang = labC_antPile * 2.39996f, rad = sqrtf((float)labC_antPile + 1) * cs * .8f; labC_antPile++;
            float ex, ey, tx, ty; labC_pathAt((float)P - 1, ex, ey, tx, ty);
            int bx = (int)(ex + cosf(ang) * rad) - cs / 2, by = (int)(ey + sinf(ang) * rad) - cs / 2;
            for (int j = 0; j < cs * cs; j++) if (CA(a.col[j])) lsetfx(bx + j % cs, by + j / cs, a.col[j], a.fx[j]);
            a.done = 1; continue;
        }
        for (int q = (int)a.ps + 1; q <= (int)s; q++) if (q % 3 == 0) {   // footprints in your paint
            float x, y, tx, ty; labC_pathAt((float)q, x, y, tx, ty); float o = a.side + (((q / 3) & 1) ? 1.6f : -1.6f);
            lpaint((int)floorf(x - ty * o), (int)floorf(y + tx * o), .5f);
        }
        a.ps = s;
        float x, y, tx, ty; labC_pathAt(s, x, y, tx, ty); x -= ty * a.side; y += tx * a.side;
        labC_antDraw(x, y, tx, ty, s * .9f, &a, cs);
    }
    if (!alive) c.done = true;
}

// ================================================================ 2. Termites ================================================================
struct labC_Bug { float x, y, a, vx, vy, life, acc, ph, s0, s1; int k, on, tgt, has; u32 col; float ax, ay, bx, by, dur, prog; };
static labC_Bug labC_bugs[96]; static int labC_bugN; static float labC_rr;
static void labC_termBegin(LabCtx& c) {
    labC_maskReset(); labC_stashBegin();
    labC_bugN = 3 + (int)(c.str * 13); labC_rr = tmax(1.5f, c.r * .3f);
    for (int i = 0; i < labC_bugN; i++) { labC_Bug& b = labC_bugs[i]; b = labC_Bug(); b.x = c.x; b.y = c.y; b.a = i * labC_TAU / labC_bugN + lrands() * .3f; b.life = 3.f + lrand() * .7f; b.on = 1; }
}
static void labC_termCarve(LabCtx& c, float cx, float cy) {
    float rr = labC_rr, ro = rr + 2.2f;
    ldisc(cx, cy, ro, [&](int x, int y, float d) {
        u8& m = labC_m(x, y); float dist = d * ro;
        if (dist < rr) {
            if (m == 2) return; m = 2;
            if (c.variant == 1) lerase(x, y, 1.f);
            else if (c.variant == 2) { lset(x, y, lmix(RGBA(225, 190, 140), RGBA(170, 120, 70), lhash(x, y, c.seed))); lpaint(x, y, .35f * lhash(x, y, c.seed + 3)); }
            else lpaint(x, y, 1.f);
        } else if (m == 0) { m = 1; lblend(x, y, RGBA(70, 40, 20), .6f); }
    });
}
static void labC_termStep(LabCtx& c) {
    labC_unstash();
    int W = c.W, H = c.H; float rr = labC_rr;
    for (int i = 0; i < labC_bugN; i++) {
        labC_Bug& b = labC_bugs[i]; if (!b.on) continue;
        b.life -= c.dt; if (b.life <= 0) { b.on = 0; continue; }
        b.acc += (32.f + 26.f * c.str) * c.dt;
        while (b.acc >= 1) {
            b.acc -= 1; b.a += lrands() * .3f;
            float la = rr * 2.2f + 2;
            auto eaten = [&](float a) { int x = (int)(b.x + cosf(a) * la), y = (int)(b.y + sinf(a) * la); return !lin(x, y) || labC_m(x, y) == 2; };
            if (eaten(b.a)) { float s = lrand() < .5f ? 1.f : -1.f; if (!eaten(b.a + .7f * s)) b.a += .7f * s; else if (!eaten(b.a - .7f * s)) b.a -= .7f * s; else b.a += .25f * s; }
            float nx = b.x + cosf(b.a), ny = b.y + sinf(b.a);
            if (nx < rr || nx > W - rr) { b.a = labC_PI - b.a; nx = b.x; }
            if (ny < rr || ny > H - rr) { b.a = -b.a; ny = b.y; }
            b.x = nx; b.y = ny; labC_termCarve(c, b.x, b.y);
        }
    }
    bool any = false;
    for (int i = 0; i < labC_bugN; i++) {
        labC_Bug& b = labC_bugs[i]; if (!b.on) continue; any = true;
        float tx = cosf(b.a), ty = sinf(b.a), s = tmax(1.f, rr * .55f);
        labC_sbDot(b.x - tx * s, b.y - ty * s, s, RGBA(240, 225, 185), 1);
        labC_sbDot(b.x + tx * s * .7f, b.y + ty * s * .7f, s * .75f, RGBA(150, 70, 25), 1);
        labC_sb((int)(b.x + tx * s * 1.8f - ty), (int)(b.y + ty * s * 1.8f + tx), labC_K, 1);
        labC_sb((int)(b.x + tx * s * 1.8f + ty), (int)(b.y + ty * s * 1.8f - tx), labC_K, 1);
    }
    if (!any) c.done = true;
}

// ================================================================ 3. Snake ================================================================
static const int labC_HN = 4096;
static float labC_hx[labC_HN], labC_hy[labC_HN]; static int labC_hHead, labC_hLen;
static float labC_snX, labC_snY, labC_snA, labC_snPh, labC_snAcc, labC_snBr, labC_snTongue; static int labC_snML;
static inline void labC_hPush(float x, float y) { labC_hHead = (labC_hHead + 1) % labC_HN; labC_hx[labC_hHead] = x; labC_hy[labC_hHead] = y; if (labC_hLen < labC_HN) labC_hLen++; }
static inline void labC_hAt(int k, float& x, float& y) { k = lclampi(k, 0, labC_hLen - 1); int i = (labC_hHead - k + labC_HN) % labC_HN; x = labC_hx[i]; y = labC_hy[i]; }
static void labC_snakeBegin(LabCtx& c) {
    labC_stashBegin(); labC_snX = c.x; labC_snY = c.y; labC_snA = lrand() * labC_TAU; labC_snPh = 0; labC_snAcc = 0; labC_snTongue = 0;
    labC_snBr = tmax(2.f, c.r * .5f); labC_snML = lclampi((int)(labC_snBr * 20 + 20), 30, labC_HN - 2);
    labC_hHead = 0; labC_hLen = 0;
    for (int i = 0; i < labC_snML; i++) labC_hPush(c.x - cosf(labC_snA) * (labC_snML - i) * .15f, c.y - sinf(labC_snA) * (labC_snML - i) * .15f);
}
static void labC_snakeStep(LabCtx& c) {
    labC_unstash();
    float br = labC_snBr, speed;
    if (c.held) {
        float dx = c.x - labC_snX, dy = c.y - labC_snY, d = sqrtf(dx * dx + dy * dy);
        speed = lclampf(d * 2.5f, 40.f, 170.f);
        if (d > br * 2) { float da = labC_adiff(labC_snA, atan2f(dy, dx)); labC_snA += lclampf(da, -5.f * c.dt, 5.f * c.dt); }
        else labC_snA += 3.f * c.dt;
    } else {
        speed = 100.f; labC_snA += (lnoise(c.t * .9f, 1.5f, c.seed) - .5f) * 6.f * c.dt;
        float m = br * 4, cx = c.W * .5f, cy = c.H * .5f;
        if (labC_snX < m || labC_snY < m || labC_snX > c.W - m || labC_snY > c.H - m) { float da = labC_adiff(labC_snA, atan2f(cy - labC_snY, cx - labC_snX)); labC_snA += lclampf(da, -4.f * c.dt, 4.f * c.dt); }
    }
    labC_snAcc += speed * c.dt;
    float tr = tmax(.7f, br * .35f), ta = .3f + .7f * c.str;
    while (labC_snAcc >= 1) {
        labC_snAcc -= 1; labC_snPh += .11f;
        float a = labC_snA + sinf(labC_snPh) * .75f;
        labC_snX += cosf(a); labC_snY += sinf(a); labC_hPush(labC_snX, labC_snY);
        float tx, ty; labC_hAt(labC_snML, tx, ty); lpaintDot(tx, ty, tr, ta * .55f);   // the trail it leaves behind its tail
    }
    // the body: dark outline, your paint, bands in the second colour, then the head
    int ML = tmin(labC_snML, labC_hLen - 1);
    auto wAt = [&](int k) { float f = (float)(ML - k) / ML; float w = br * (.25f + .75f * tmin(1.f, f / .55f)); if (k < br * 2.5f) w = br * 1.12f; return w; };
    for (int k = ML; k >= 0; k -= 2) { float x, y; labC_hAt(k, x, y); labC_sbDot(x, y, wAt(k) + 1.f, RGBA(20, 20, 20), .9f); }
    for (int k = ML; k >= 0; k -= 2) { float x, y; labC_hAt(k, x, y); labC_spDot(x, y, wAt(k), 1.f); }
    int band = tmax(5, (int)(br * 2.2f));
    for (int k = band * 2; k < ML - 3; k += band) {
        float x, y, x0, y0, x1, y1; labC_hAt(k, x, y); labC_hAt(k - 2, x0, y0); labC_hAt(k + 2, x1, y1);
        float tx = x0 - x1, ty = y0 - y1, l = sqrtf(tx * tx + ty * ty) + 1e-4f, w = wAt(k) * .9f; tx /= l; ty /= l;
        labC_spLine(x - ty * w, y + tx * w, x + ty * w, y - tx * w, .8f, true);
        labC_spLine(x - ty * w + tx, y + tx * w + ty, x + ty * w + tx, y - tx * w + ty, .8f, true);
    }
    float hx, hy, hx2, hy2; labC_hAt(0, hx, hy); labC_hAt(4, hx2, hy2);
    float tx = hx - hx2, ty = hy - hy2, l = sqrtf(tx * tx + ty * ty) + 1e-4f; tx /= l; ty /= l;
    float w = br * 1.12f;
    for (int sd = -1; sd <= 1; sd += 2) {
        float ex = hx + tx * w * .3f - ty * sd * w * .55f, ey = hy + ty * w * .3f + tx * sd * w * .55f;
        labC_sbDot(ex, ey, tmax(.6f, w * .28f), labC_Wh, 1); labC_sb((int)floorf(ex + tx * .5f), (int)floorf(ey + ty * .5f), labC_K, 1);
    }
    labC_snTongue += c.dt;
    if (fmodf(labC_snTongue, .6f) < .25f) {
        float bx = hx + tx * (w + 1), by = hy + ty * (w + 1), fx = bx + tx * (3 + w * .8f), fy = by + ty * (3 + w * .8f);
        labC_sbLine(bx, by, fx, fy, RGBA(220, 20, 30), 1);
        labC_sbLine(fx, fy, fx + tx * 2 - ty * 1.5f, fy + ty * 2 + tx * 1.5f, RGBA(220, 20, 30), 1);
        labC_sbLine(fx, fy, fx + tx * 2 + ty * 1.5f, fy + ty * 2 - tx * 1.5f, RGBA(220, 20, 30), 1);
    }
}
static void labC_snakeEnd(LabCtx& c) { if (c.variant == 1) labC_unstash(); else labC_stash.clear(); }

// ================================================================ 4. Ivy ================================================================
struct labC_Tip { float x, y, a, life, w, acc, k, sp, cx, cy; int gen, side, on, n; };
static labC_Tip labC_tips[400]; static int labC_tipN;
static labC_Tip* labC_addTip() { if (labC_tipN >= 400) return nullptr; labC_Tip& t = labC_tips[labC_tipN++]; t = labC_Tip(); t.on = 1; return &t; }
static void labC_leaf(float cx, float cy, float ang, float L, float Wd) {   // a pointed leaf from (cx, cy) along ang
    float ux = cosf(ang), uy = sinf(ang), mx = cx + ux * L, my = cy + uy * L;
    ldisc(mx, my, L + 1.5f, [&](int x, int y, float) {
        float dx = x + .5f - mx, dy = y + .5f - my, u = dx * ux + dy * uy, v = -dx * uy + dy * ux, t = (u + L) / (2 * L);
        if (t <= 0 || t >= 1) return;
        float hw = Wd * sinf(labC_PI * powf(t, .7f)), e = hw - fabsf(v); if (e < 0) return;
        lpaint(x, y, 1.f);
        if (e < 1.f) lblend(x, y, labC_K, .45f);
        else if (fabsf(v) < .55f && t > .08f && t < .85f) lblend(x, y, labC_K, .3f);
    });
}
static void labC_ivyBegin(LabCtx& c) {
    labC_tipN = 0; int n = 2 + (int)(c.str * 3);
    for (int i = 0; i < n; i++) { labC_Tip* t = labC_addTip(); t->x = c.x; t->y = c.y; t->a = i * labC_TAU / n + lrands() * .6f; t->life = 150 + lrand() * 110; t->w = tmax(.6f, c.r * .09f); t->side = 1; t->sp = 7 + lrand() * 4; }
}
static void labC_ivyStep(LabCtx& c) {
    float L = tmax(2.5f, c.r * .45f);
    for (int i = 0; i < labC_tipN; i++) {
        labC_Tip& t = labC_tips[i]; if (!t.on) continue;
        t.k += 48.f * c.dt;
        while (t.k >= 1 && t.on) {
            t.k -= 1;
            float best = 0, bs = -1e9f;
            for (int j = -2; j <= 2; j++) {
                float a = t.a + j * .22f, ex = t.x + cosf(a) * 4, ey = t.y + sinf(a) * 4;
                float s = labC_edge(ex, ey) * (.4f + 2.5f * c.str) - fabsf((float)j) * .06f + lrand() * .3f;
                if (ex < 2 || ey < 2 || ex > c.W - 3 || ey > c.H - 3) s -= 10;
                if (s > bs) { bs = s; best = j * .22f; }
            }
            t.a += best * .5f + lrands() * .05f;
            t.x += cosf(t.a); t.y += sinf(t.a);
            lpaintDot(t.x, t.y, t.w * (.5f + .5f * tmin(1.f, t.life / 60.f)), 1.f);
            t.acc += 1; t.life -= 1;
            if (c.variant == 1 && (int)t.acc % 6 == 3) {   // thorns
                float sd = (((int)t.n) & 1) ? 1.f : -1.f, nx = -sinf(t.a) * sd, ny = cosf(t.a) * sd;
                labC_pLine(t.x, t.y, t.x + nx * (2 + L * .35f) - cosf(t.a) * 1.5f, t.y + ny * (2 + L * .35f) - sinf(t.a) * 1.5f, 1.f);
            }
            if (t.acc >= t.sp) {
                t.acc = 0; t.side = -t.side; t.n++;
                float gl = L * (t.gen ? .75f : 1.f) * (.8f + .4f * lrand()), la = t.a + t.side * (.7f + lrand() * .5f);
                if (c.variant == 2 && t.n % 3 == 0) {
                    float fx = t.x + cosf(la) * gl, fy = t.y + sinf(la) * gl, pr = tmax(1.f, gl * .4f);
                    for (int p = 0; p < 5; p++) { float pa = p * labC_TAU / 5 + la; lpaintDot(fx + cosf(pa) * pr, fy + sinf(pa) * pr, pr * .85f, 1.f, true); }
                    for (int p = 0; p < 5; p++) { float pa = p * labC_TAU / 5 + la; lblendDot(fx + cosf(pa) * pr * 1.5f, fy + sinf(pa) * pr * 1.5f, pr * .3f, labC_K, .15f); }
                    lblendDot(fx, fy, pr * .55f, RGBA(250, 200, 30), 1.f);
                } else labC_leaf(t.x, t.y, la, gl, gl * .55f);
                t.sp = 7 + lrand() * 5;
            }
            if (t.gen < 3 && lrand() < .014f) {
                labC_Tip* b = labC_addTip();
                if (b) { b->x = t.x; b->y = t.y; b->a = t.a + (lrand() < .5f ? .9f : -.9f); b->life = t.life * .6f; b->w = t.w * .75f; b->gen = t.gen + 1; b->side = 1; b->sp = 8; }
            }
            if (t.life <= 0) {   // a curly tendril where it stops
                t.on = 0; float a = t.a, x = t.x, y = t.y, rad = 1.3f, sd = lrand() < .5f ? 1.f : -1.f;
                for (int q = 0; q < 26; q++) { a += sd * (.18f + q * .012f); float nx = x + cosf(a) * rad, ny = y + sinf(a) * rad; labC_pLine(x, y, nx, ny, .9f); x = nx; y = ny; rad *= .97f; }
            }
        }
    }
    bool any = false; for (int i = 0; i < labC_tipN; i++) if (labC_tips[i].on) any = true;
    if (!any) c.done = true;
}

// ================================================================ 5. Mold ================================================================
static std::vector<int> labC_front; static std::vector<float> labC_mdist;
static float labC_reach; static float labC_mcx, labC_mcy;
static int labC_moldVar;
static inline float labC_moldCost(int x, int y) { float l = labC_lum(x, y), food = labC_moldVar == 1 ? l : 1.f - l; return 1.f + 7.f * (1.f - food) * (1.f - food); }
static void labC_moldSeed(float x, float y, float d) {   // d: how much of its reach the colony has used getting here
    int ix = (int)x, iy = (int)y; if (!lin(ix, iy)) return; size_t i = (size_t)iy * g_doc.w + ix; u8& m = labC_mask[i];
    if (m >= 2) return; d += labC_moldCost(ix, iy); if (m == 1) { if (d < labC_mdist[i]) labC_mdist[i] = d; return; }
    m = 1; labC_mdist[i] = d; labC_front.push_back((int)i);
}
static void labC_moldBegin(LabCtx& c) {
    labC_maskReset(); labC_front.clear(); labC_front.reserve(1 << 16); labC_mdist.assign((size_t)c.W * c.H, 0.f); labC_moldVar = c.variant;
    labC_reach = tmax(8.f, c.r * 5.f); labC_mcx = c.x; labC_mcy = c.y;
    int n = 1 + (int)(c.str * 4);
    for (int i = 0; i < n; i++) { float a = lrand() * labC_TAU, d = i ? lrand() * c.r * .6f : 0; labC_moldSeed(c.x + cosf(a) * d, c.y + sinf(a) * d, 0); }
}
static void labC_moldStep(LabCtx& c) {
    int W = c.W, K = (int)((900 + 2600 * c.str) * c.dt * 60.f);
    for (int it = 0; it < K && !labC_front.empty(); it++) {
        int j = lrandi((int)labC_front.size()), p = labC_front[j];
        labC_front[j] = labC_front.back(); labC_front.pop_back();
        int x = p % W, y = p / W;
        float dx = x - labC_mcx, dy = y - labC_mcy, d = sqrtf(dx * dx + dy * dy);
        if (labC_mdist[p] > labC_reach * (.6f + .8f * lfbm(x * .025f, y * .025f, c.seed))) { labC_mask[p] = 3; continue; }
        float lum = labC_lum(x, y), food = c.variant == 1 ? lum : 1.f - lum;
        float pr = .1f + .9f * food * food;
        if (lrand() > pr) { labC_front.push_back(p); continue; }
        labC_mask[p] = 2;
        if (c.variant == 1) {   // lichen: crusty rosettes
            float ring = .5f + .5f * sinf(d * .55f + lnoise(x * .1f, y * .1f, c.seed) * 6.f);
            lpaint(x, y, .35f + .65f * ring);
            if (lhash(x, y, c.seed) < .05f) lblend(x, y, labC_Wh, .5f);
        } else {   // mold: fuzzy, with dark spores
            float n = lnoise(x * .3f, y * .3f, c.seed + 9);
            lpaint(x, y, .45f + .55f * n);
            float h = lhash(x, y, c.seed + 5);
            if (h < .035f) lblend(x, y, labC_K, .55f); else if (h > .993f) lblend(x, y, labC_Wh, .6f);
        }
        const int ox[4] = { 1, -1, 0, 0 }, oy[4] = { 0, 0, 1, -1 };
        for (int k = 0; k < 4; k++) labC_moldSeed((float)x + ox[k], (float)y + oy[k], labC_mdist[p]);
        if (lrand() < .02f) {   // a stray hypha
            float a = lrand() * labC_TAU, l = 3 + lrand() * 5;
            labC_pLine((float)x, (float)y, x + cosf(a) * l, y + sinf(a) * l, .35f);
        }
    }
    if (labC_front.empty()) c.done = true;
}

// ================================================================ 6. Frost ================================================================
static float labC_fx0, labC_fy0, labC_fSpeed;
static void labC_frostPut(LabCtx& c, float x, float y, int gen) {
    auto put = [&](float px, float py) { if (gen == 0) lpaintDot(px, py, .8f, 1.f); else lpaint((int)floorf(px), (int)floorf(py), gen == 1 ? .95f : .8f); };
    if (c.variant != 1) { put(x, y); return; }
    float dx = x - labC_fx0, dy = y - labC_fy0;
    for (int k = 0; k < 6; k++) { float a = k * labC_TAU / 6, ca = cosf(a), sa = sinf(a); put(labC_fx0 + dx * ca - dy * sa, labC_fy0 + dx * sa + dy * ca); }
}
static void labC_frostBegin(LabCtx& c) {
    labC_tipN = 0; labC_fx0 = c.x; labC_fy0 = c.y; float R = tmax(10.f, c.r);
    labC_fSpeed = R / 1.6f;
    if (c.variant == 1) { labC_Tip* t = labC_addTip(); t->x = c.x; t->y = c.y; t->a = -labC_PI / 2; t->life = R; t->sp = tmax(3.f, R / 9); }
    else if (c.variant == 2) {
        int n = 25 + (int)(c.str * 70);
        for (int i = 0; i < n; i++) { labC_Tip* t = labC_addTip(); if (!t) break; float a = lrand() * labC_TAU, d = sqrtf(lrand()) * R * .35f; t->x = c.x + cosf(a) * d; t->y = c.y + sinf(a) * d; t->a = a + lrands() * .5f; t->life = R * (.25f + .6f * lrand()) * (1 - d / R); t->gen = 1; t->sp = 4; t->k = 0; }
    } else {
        int n = 4 + (int)(c.str * 4);
        for (int i = 0; i < n; i++) { labC_Tip* t = labC_addTip(); t->x = c.x; t->y = c.y; t->a = i * labC_TAU / n + lrands() * .4f; t->life = R * (.7f + .3f * lrand()); t->sp = 4 + lrand() * 2; t->w = lrands() * .012f; }
    }
}
static void labC_frostStep(LabCtx& c) {
    int n0 = labC_tipN;
    for (int i = 0; i < n0; i++) {
        labC_Tip& t = labC_tips[i]; if (!t.on) continue;
        t.k += labC_fSpeed * c.dt * (t.gen ? 1.3f : 1.f);
        while (t.k >= 1 && t.on) {
            t.k -= 1; t.a += t.w; if (c.variant == 0) t.a += lrands() * .04f;
            t.x += cosf(t.a); t.y += sinf(t.a); t.life -= 1; t.acc += 1;
            labC_frostPut(c, t.x, t.y, t.gen);
            if (t.gen < (c.variant == 2 ? 2 : 3) && t.acc >= t.sp && t.life > 3) {
                t.acc = 0; t.side = -t.side; if (!t.side) t.side = 1;
                float ba = c.variant == 0 ? (1.f + lrands() * .1f) : 1.0472f, bl = t.life * (c.variant == 1 ? .42f : .5f * (.6f + .6f * lrand()));
                if (c.variant == 2) bl = 2 + lrand() * 3;
                for (int sd = -1; sd <= 1; sd += 2) {
                    if (c.variant == 0 && sd != t.side && lrand() < .5f) continue;
                    labC_Tip* b = labC_addTip(); if (!b) break;
                    b->x = t.x; b->y = t.y; b->a = t.a + sd * ba; b->life = bl; b->gen = t.gen + 1; b->sp = tmax(2.f, t.sp * .7f); b->w = c.variant == 0 ? -sd * .01f : 0; b->k = 0;
                }
            }
            if (t.life <= 0) { t.on = 0; if (c.variant != 1 && t.gen < 2) lblend((int)t.x, (int)t.y, labC_Wh, .7f); }
        }
    }
    bool any = false; for (int i = 0; i < labC_tipN; i++) if (labC_tips[i].on) any = true;
    if (!any) { if (c.variant == 1) lblendDot(labC_fx0, labC_fy0, 1.5f, labC_Wh, .9f); c.done = true; }
}

// ================================================================ 7. Shatter ================================================================
static const int labC_SR = 24, labC_SRING = 8;
static float labC_shA[labC_SR], labC_shLen[labC_SR], labC_shNode[labC_SR][labC_SRING]; static u8 labC_shSeg[labC_SR][labC_SRING];
static int labC_shN, labC_shM, labC_shRmax; static float labC_shR, labC_shT, labC_shCx, labC_shCy; static bool labC_shGo;
static std::vector<float> labC_shTab;   // [ray][rho] angle of each crack at each radius
static inline float labC_shAng(int k, float rho) { int r = lclampi((int)rho, 0, labC_shRmax - 1); return labC_shTab[(size_t)k * labC_shRmax + r]; }
static void labC_shPoint(int k, float rho, float& x, float& y) { float a = labC_shAng(k, rho); x = labC_shCx + cosf(a) * rho; y = labC_shCy + sinf(a) * rho; }
static void labC_shBegin(LabCtx& c) {
    labC_shGo = true; labC_shT = 0; labC_shCx = c.x; labC_shCy = c.y; labC_shR = tmax(15.f, c.r);
    float R = labC_shR; labC_shN = lclampi(7 + (int)(c.str * 12), 5, labC_SR); labC_shM = lclampi((int)(R / 22) + 2, 2, labC_SRING);
    int n = labC_shN; for (int k = 0; k < n; k++) labC_shA[k] = (k + .5f + lrands() * .3f) * labC_TAU / n;
    labC_shRmax = (int)(R * 1.7f) + 4; labC_shTab.assign((size_t)n * labC_shRmax, 0);
    for (int k = 0; k < n; k++) {
        labC_shLen[k] = R * (.75f + .55f * lrand()); if (lrand() < .3f) labC_shLen[k] = R * (1.2f + .45f * lrand());
        for (int r = 0; r < labC_shRmax; r++) {
            float dev = (lnoise(r * .06f, k * 7.3f, c.seed) - .5f) * 7.f + (lhash(r / 2, k, c.seed) - .5f) * 1.5f;
            labC_shTab[(size_t)k * labC_shRmax + r] = labC_shA[k] + dev / (r + 6.f) * tmin(1.f, r / 12.f);
        }
        for (int j = 0; j < labC_shM; j++) labC_shNode[k][j] = R * (j + 1) / (labC_shM + .6f) * (.85f + .3f * lrand());
    }
    for (int k = 0; k < n; k++) for (int j = 0; j < labC_shM; j++) {
        int k2 = (k + 1) % n; float a = labC_shNode[k][j], b = labC_shNode[k2][j];
        labC_shSeg[k][j] = (lrand() < .85f && a < labC_shLen[k] && b < labC_shLen[k2]) ? 1 : 0;
    }
    // move the shards: every cell between two cracks and two rings shifts a little and catches the light differently
    int D = (int)(R * 1.3f);
    lbox((int)c.x - D, (int)c.y - D, (int)c.x + D, (int)c.y + D, [&](int x, int y) {
        float dx = x + .5f - c.x, dy = y + .5f - c.y, rho = sqrtf(dx * dx + dy * dy); if (rho > D) return;
        float a = labC_wrap(atan2f(dy, dx)); int sk = 0; float bd = 1e9f;
        for (int k = 0; k < n; k++) { float d = labC_wrap(a - labC_shAng(k, rho)); if (d < bd) { bd = d; sk = k; } }
        int k2 = (sk + 1) % n; float span = labC_wrap(labC_shAng(k2, rho) - labC_shAng(sk, rho)); if (span < 1e-3f) span = 1e-3f;
        float t = bd / span; int ring = 0;
        for (int j = 0; j < labC_shM; j++) if (labC_shSeg[sk][j] && rho > labC_shNode[sk][j] + (labC_shNode[k2][j] - labC_shNode[sk][j]) * t) ring = j + 1;
        float reach = tmin(labC_shLen[sk], labC_shLen[k2]); if (rho > reach) return;
        float fall = 1.f - rho / (reach + 1), h1 = lhash(sk, ring, c.seed), h2 = lhash(ring, sk, c.seed + 1), sm = (1.f + 3.5f * c.str) * fall;
        int ox = (int)lroundf((h1 - .5f) * 2 * sm), oy = (int)lroundf((h2 - .5f) * 2 * sm);
        if (ox || oy) lcopy(x, y, x - ox, y - oy);
        float g = lhash(sk + 50, ring + 50, c.seed);
        if (g > .6f) lblend(x, y, labC_Wh, (g - .6f) * .5f * fall); else if (g < .2f) lblend(x, y, labC_K, (.2f - g) * .5f * fall);
    });
    lblendDot(c.x, c.y, tmax(2.f, R * .04f), labC_Wh, .85f);
}
static void labC_shCrack(float x0, float y0, float x1, float y1) {
    labC_pLine(x0, y0, x1, y1, 1.f);
    labC_bLine(x0 + 1, y0 + 1, x1 + 1, y1 + 1, labC_Wh, .55f);
}
static void labC_shStep(LabCtx& c) {
    if (c.held) return;
    float t0 = labC_shT; labC_shT += c.dt;
    float sp = labC_shR * 3.f, r0 = t0 * sp, r1 = labC_shT * sp;
    for (int k = 0; k < labC_shN; k++) {
        float a = tmin(r0, labC_shLen[k]), b = tmin(r1, labC_shLen[k]);
        for (float r = a; r < b; r += 1.f) { float x0, y0, x1, y1; labC_shPoint(k, r, x0, y0); labC_shPoint(k, r + 1, x1, y1); labC_shCrack(x0, y0, x1, y1); }
    }
    for (int k = 0; k < labC_shN; k++) for (int j = 0; j < labC_shM; j++) {
        if (!labC_shSeg[k][j]) continue; int k2 = (k + 1) % labC_shN;
        float need = tmax(labC_shNode[k][j], labC_shNode[k2][j]);
        if (need > r0 && need <= r1) {
            float a0 = labC_shAng(k, labC_shNode[k][j]), span = labC_wrap(labC_shAng(k2, labC_shNode[k2][j]) - a0);
            int steps = tmax(4, (int)(span * need)); float px = 0, py = 0;
            for (int s = 0; s <= steps; s++) {
                float t = (float)s / steps, rho = labC_shNode[k][j] + (labC_shNode[k2][j] - labC_shNode[k][j]) * t, a = a0 + span * t;
                float x = labC_shCx + cosf(a) * rho, y = labC_shCy + sinf(a) * rho;
                if (s) labC_shCrack(px, py, x, y); px = x; py = y;
            }
        }
    }
    if (labC_shT > 1.25f) c.done = true;
}

// ================================================================ 8. Drought ================================================================
static std::vector<std::vector<int>> labC_bk; static int labC_bkDone; static float labC_bkT;
static int labC_dx0, labC_dy0, labC_dx1, labC_dy1; static float labC_dS; static u32 labC_dSeed; static bool labC_dGo;
static inline void labC_dSeedAt(int i, int j, float S, u32 s, float& x, float& y) { x = (i + .5f + (lhash(i, j, s) - .5f) * .85f) * S; y = (j + .5f + (lhash(j, i, s + 3) - .5f) * .85f) * S; }
static void labC_voro(float x, float y, float S, u32 s, float& d1, float& d2, float& sx, float& sy, int& id) {
    int ci = (int)floorf(x / S), cj = (int)floorf(y / S); d1 = d2 = 1e9f;
    for (int j = cj - 1; j <= cj + 1; j++) for (int i = ci - 1; i <= ci + 1; i++) {
        float px, py; labC_dSeedAt(i, j, S, s, px, py); float d = sqrtf((px - x) * (px - x) + (py - y) * (py - y));
        if (d < d1) { d2 = d1; d1 = d; sx = px; sy = py; id = i * 7919 + j; } else if (d < d2) d2 = d;
    }
}
static void labC_dryBegin(LabCtx&) { labC_dGo = false; }
static void labC_dryStep(LabCtx& c) {
    const int NB = 120; const float DUR = 2.5f;
    if (!labC_dGo) {
        if (c.held) return;
        labC_dGo = true; labC_dx0 = lclampi((int)tmin(c.sx, c.x), 0, c.W - 1); labC_dx1 = lclampi((int)tmax(c.sx, c.x), 0, c.W - 1);
        labC_dy0 = lclampi((int)tmin(c.sy, c.y), 0, c.H - 1); labC_dy1 = lclampi((int)tmax(c.sy, c.y), 0, c.H - 1);
        labC_dS = tmax(8.f, c.size); labC_dSeed = c.seed; labC_bkDone = 0; labC_bkT = 0;
        labC_bk.resize(NB); for (auto& b : labC_bk) b.clear();
        float hw = tmax(1.f, (labC_dx1 - labC_dx0) * .5f), hh = tmax(1.f, (labC_dy1 - labC_dy0) * .5f);
        for (int y = labC_dy0; y <= labC_dy1; y++) for (int x = labC_dx0; x <= labC_dx1; x++) {
            float e = tmin(tmin((float)(x - labC_dx0), (float)(labC_dx1 - x)) / hw, tmin((float)(y - labC_dy0), (float)(labC_dy1 - y)) / hh);
            float T = (.7f * e + .45f * lfbm(x * .02f, y * .02f, c.seed)) / 1.0f;
            labC_bk[lclampi((int)(T * NB), 0, NB - 1)].push_back(y * c.W + x);
        }
    }
    labC_bkT += c.dt; int upto = lclampi((int)(labC_bkT / DUR * NB), 0, NB);
    float S = labC_dS, gap = .4f + c.str * 1.8f, cr = S * .5f;
    for (; labC_bkDone < upto; labC_bkDone++) for (int p : labC_bk[labC_bkDone]) {
        int x = p % c.W, y = p / c.W; float fx = x + .5f, fy = y + .5f, d1, d2, sx, sy; int id;
        labC_voro(fx, fy, S, labC_dSeed, d1, d2, sx, sy, id);
        float edge = (d2 - d1) * .5f, wob = (lnoise(fx * .3f, fy * .3f, labC_dSeed) - .5f) * 1.2f;
        if (edge + wob < gap) { lpaint(x, y, 1.f); if (edge + wob < gap * .5f) lblend(x, y, labC_K, .35f); continue; }
        float k = 1.f + (gap + 1.5f) / cr;                       // the clod shrinks towards its middle
        float srcx = sx + (fx - sx) * k, srcy = sy + (fy - sy) * k;
        lcopy(x, y, (int)floorf(srcx), (int)floorf(srcy));
        float e2 = edge + wob - gap;
        if (e2 < 3.f) lblend(x, y, labC_K, .32f * (1 - e2 / 3.f));  // curled, shadowed rims
        float hx = (fx - sx), hy = (fy - sy);
        if (e2 < 4.f && (hx + hy) < 0) lblend(x, y, labC_Wh, .18f * (1 - e2 / 4.f));
        float f1, f2, gx, gy; int fid; labC_voro(fx * 2.3f, fy * 2.3f, S, labC_dSeed + 11, f1, f2, gx, gy, fid);   // fine hairline cracks
        if ((f2 - f1) * .5f / 2.3f < .45f && lhash(fid, 3, labC_dSeed) < .45f) lpaint(x, y, .55f);
    }
    if (labC_bkDone >= NB) c.done = true;
}
static void labC_dryEnd(LabCtx&) { for (auto& b : labC_bk) { std::vector<int>().swap(b); } }

// ================================================================ 9. Wildfire ================================================================
static std::vector<int> labC_burn, labC_burn2; static float labC_wfAcc, labC_wfCx, labC_wfCy;
static inline float labC_fuel(int x, int y) {
    u32 s = lsrc(x, y); if (CA(s) < 20) return 0.f;
    int r = CR(s), g = CG(s), b = CB(s);
    if (b > r + 25 && b > g) return .07f;                 // water / sky does not burn
    return .3f + .7f * (r + g * .6f) / (255 * 1.6f);
}
static void labC_char(LabCtx& c, int x, int y) {
    float n = lnoise(x * .2f, y * .2f, c.seed);
    if (c.variant == 1) { lsetfx(x, y, lsrc(x, y), lsrcfx(x, y)); lerase(x, y, 1.f); float h = lhash(x, y, c.seed); if (h < .06f) lpaint(x, y, .8f); else if (h < .1f) lblend(x, y, RGBA(40, 30, 25), .8f); return; }
    lsetfx(x, y, lsrc(x, y), lsrcfx(x, y));
    lblend(x, y, RGBA(18, 12, 8), .65f + .3f * n);
    lpaint(x, y, c.variant == 2 ? .85f : .12f + .2f * n);
    float h = lhash(x, y, c.seed + 7);
    if (h < .012f) lblend(x, y, RGBA(255, 120, 20), .9f); else if (h > .99f) lblend(x, y, RGBA(200, 200, 190), .7f);
}
static void labC_fireBegin(LabCtx& c) {
    labC_maskReset(); labC_burn.clear(); labC_burn2.clear(); labC_burn.reserve(1 << 15); labC_burn2.reserve(1 << 15); labC_wfAcc = 0;
    labC_wfCx = c.x; labC_wfCy = c.y; labC_reach = tmax(10.f, c.size * 1.2f);
    ldisc(c.x, c.y, 2.5f, [&](int x, int y, float) { labC_m(x, y) = 12; labC_burn.push_back(y * c.W + x); });
}
static void labC_fireStep(LabCtx& c) {
    labC_wfAcc += c.dt * 60.f; int W = c.W;
    float spread = .22f + .5f * c.str;
    while (labC_wfAcc >= 1) {
        labC_wfAcc -= 1; labC_burn2.clear();
        for (int p : labC_burn) {
            int x = p % W, y = p / W; u8& m = labC_mask[p];
            const int ox[4] = { 1, -1, 0, 0 }, oy[4] = { 0, 0, -1, 1 }; const float wind[4] = { 1.f, 1.f, 1.6f, .55f };
            for (int k = 0; k < 4; k++) {
                int nx = x + ox[k], ny = y + oy[k]; if (!lin(nx, ny)) continue; u8& nm = labC_mask[(size_t)ny * W + nx]; if (nm) continue;
                float dx = nx - labC_wfCx, dy = ny - labC_wfCy;
                if (dx * dx + dy * dy > labC_reach * labC_reach * (.5f + .7f * lfbm(nx * .02f, ny * .02f, c.seed))) continue;
                if (lrand() < labC_fuel(nx, ny) * spread * wind[k]) { nm = (u8)(6 + lrandi(9)); labC_burn2.push_back(ny * W + nx); }
            }
            if (--m <= 1) { m = 1; labC_char(c, x, y); }
            else {
                labC_burn2.push_back(p);
                float h = (m - 2) / 13.f; u32 fl = lfromhsv(8 + 50 * h * h + lrand() * 8, .95f - .4f * h, 1.f);
                lsetfx(x, y, lsrc(x, y), lsrcfx(x, y)); lblend(x, y, fl, .9f);
            }
        }
        std::swap(labC_burn, labC_burn2);
        if (labC_burn.empty()) { c.done = true; break; }
    }
}
static void labC_fireEnd(LabCtx& c) { for (int p : labC_burn) labC_char(c, p % c.W, p / c.W); labC_burn.clear(); }

// ================================================================ 10. Rain ================================================================
struct labC_Drop { float x, y, vy, land, life, ph; int st, on; };
static labC_Drop labC_drops[700]; static int labC_dropN; static float labC_rainAcc, labC_rcx, labC_rcy, labC_rainFade;
static void labC_rainBegin(LabCtx& c) { labC_stashBegin(); labC_dropN = 0; labC_rainAcc = 0; labC_rcx = c.x; labC_rcy = c.y; labC_rainFade = 1; }
static void labC_rainStep(LabCtx& c) {
    labC_unstash();
    if (c.held) { labC_rcx = c.x; labC_rcy = c.y; } else { labC_rainFade -= c.dt / 1.2f; }
    float cw = tmax(6.f, c.r), cy = labC_rcy;
    if (labC_rainFade > 0) {
        labC_rainAcc += (25 + 170 * c.str) * c.dt * tmax(0.f, labC_rainFade);
        while (labC_rainAcc >= 1) {
            labC_rainAcc -= 1; int k = -1;
            for (int i = 0; i < labC_dropN; i++) if (!labC_drops[i].on) { k = i; break; }
            if (k < 0) { if (labC_dropN >= 700) break; k = labC_dropN++; }
            labC_Drop& d = labC_drops[k]; d.on = 1; d.st = 0; d.x = labC_rcx + lrands() * cw; d.y = cy + cw * .2f; d.vy = 240 + lrand() * 80;
            d.land = cy + cw * .4f + lrand() * tmin(c.H - cy, cw * 3.5f); d.life = .5f + lrand() * 1.3f; d.ph = lrand() * 9;
        }
    }
    for (int i = 0; i < labC_dropN; i++) {
        labC_Drop& d = labC_drops[i]; if (!d.on) continue;
        if (d.st == 0) {
            d.y += d.vy * c.dt;
            if (d.y >= d.land || d.y >= c.H - 1) {
                d.st = 1; d.vy = 25 + lrand() * 45;
                for (int s = 0; s < 3; s++) lpaint((int)(d.x + lrands() * 3), (int)(d.y + lrands() * 1.5f), .45f);   // splash
            }
        } else {   // running down the picture, dragging the paint with it
            float oy = d.y; d.y += d.vy * c.dt; d.life -= c.dt; d.ph += c.dt * 3;
            float nx = d.x + (lnoise(d.ph, (float)i, c.seed) - .5f) * .8f;
            for (int y = (int)oy + 1; y <= (int)d.y; y++) for (int dx = 0; dx <= 1; dx++) {
                int x = (int)nx + dx; if (!lin(x, y)) continue;
                u32 up = lget(x, y - 2), here = lget(x, y);
                if (c.variant == 1) { lsetfx(x, y, lmix(here, up, .6f), lgetfx(x, y - 2)); lblend(x, y, labC_Wh, .18f); lpaint(x, y, .12f); }
                else { lsetfx(x, y, lmix(here, up, .6f), lgetfx(x, y - 2)); if (dx == 0) lblend(x, y, labC_Wh, .1f); }
            }
            d.x = nx;
            if (d.life <= 0 || d.y >= c.H - 2) {   // it stops: a bead of your paint with a glint
                d.on = 0; lpaintDot(d.x + .5f, d.y, 1.4f, 1.f); lblend((int)d.x, (int)d.y - 1, labC_Wh, .85f);
                continue;
            }
        }
    }
    for (int i = 0; i < labC_dropN; i++) {
        labC_Drop& d = labC_drops[i]; if (!d.on) continue;
        if (d.st == 0) labC_spLine(d.x, d.y - 6, d.x, d.y, .75f);
        else { labC_spDot(d.x + .5f, d.y, 1.3f, 1.f); labC_sb((int)d.x, (int)d.y - 1, labC_Wh, .8f); }
    }
    if (labC_rainFade > 0) {   // the cloud
        float a = lclampf(labC_rainFade * 1.5f, 0, 1);
        for (int k = 0; k < 7; k++) {
            float ox = (k - 3) / 3.f * cw * .85f, rr = cw * (.32f + .2f * (1 - fabsf(ox) / cw)) + 2;
            labC_sbDot(labC_rcx + ox, cy - rr * .35f, rr + 1, RGBA(90, 90, 100), .9f * a);
        }
        for (int k = 0; k < 7; k++) {
            float ox = (k - 3) / 3.f * cw * .85f, rr = cw * (.32f + .2f * (1 - fabsf(ox) / cw)) + 2;
            labC_sbDot(labC_rcx + ox, cy - rr * .35f, rr, RGBA(200, 200, 210), .95f * a);
            labC_sbDot(labC_rcx + ox - rr * .25f, cy - rr * .6f, rr * .5f, RGBA(245, 245, 250), .9f * a);
        }
    }
    bool any = labC_rainFade > 0; for (int i = 0; i < labC_dropN && !any; i++) if (labC_drops[i].on) any = true;
    if (!any) c.done = true;
}
static void labC_rainEnd(LabCtx&) { labC_unstash(); }

// ================================================================ 11. Lightning ================================================================
struct labC_Pl { int s, n; float w, t0, sp; };
static std::vector<float> labC_lx, labC_ly; static labC_Pl labC_pl[64]; static int labC_plN;
static float labC_lT, labC_lBx, labC_lBy, labC_lLen; static int labC_lPhase;
static void labC_boltRec(float x0, float y0, float x1, float y1, float disp) {
    float dx = x1 - x0, dy = y1 - y0, L = sqrtf(dx * dx + dy * dy);
    if (L < 3.f) { labC_lx.push_back(x1); labC_ly.push_back(y1); return; }
    float mx = (x0 + x1) * .5f - dy / L * lrands() * disp, my = (y0 + y1) * .5f + dx / L * lrands() * disp;
    labC_boltRec(x0, y0, mx, my, disp * .55f); labC_boltRec(mx, my, x1, y1, disp * .55f);
}
static int labC_bolt(float x0, float y0, float x1, float y1, float w, float t0, float sp) {
    if (labC_plN >= 64) return -1;
    labC_Pl& p = labC_pl[labC_plN]; p.s = (int)labC_lx.size(); p.w = w; p.t0 = t0; p.sp = sp;
    labC_lx.push_back(x0); labC_ly.push_back(y0);
    float L = sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0)); labC_boltRec(x0, y0, x1, y1, L * .22f);
    p.n = (int)labC_lx.size() - p.s; return labC_plN++;
}
static void labC_lightBegin(LabCtx& c) {
    labC_stashBegin(); labC_lx.clear(); labC_ly.clear(); labC_plN = 0; labC_lT = 0; labC_lPhase = 0;
    float ax, ay, bx, by;
    if (c.variant == 1) { ax = c.x; ay = c.y; bx = c.x + lrands() * c.H * .15f; by = (float)c.H - 1; }
    else { bx = c.x; by = c.y; ax = c.x + lrands() * tmax(20.f, c.y) * .35f; ay = 0; }
    labC_lBx = bx; labC_lBy = by; labC_lLen = sqrtf((bx - ax) * (bx - ax) + (by - ay) * (by - ay));
    float w = tmax(.6f, c.r * .2f);
    labC_bolt(ax, ay, bx, by, w, 0, 1);
    int nb = 3 + (int)(c.str * 9);
    for (int b = 0; b < nb; b++) {
        labC_Pl m = labC_pl[0]; if (m.n < 8) break;
        int i = m.s + (int)((.1f + .7f * lrand()) * (m.n - 1)); float fx = labC_lx[i], fy = labC_ly[i];
        float tx = labC_lx[tmin(i + 3, m.s + m.n - 1)] - labC_lx[tmax(i - 3, m.s)], ty = labC_ly[tmin(i + 3, m.s + m.n - 1)] - labC_ly[tmax(i - 3, m.s)];
        float a = atan2f(ty, tx) + (lrand() < .5f ? 1 : -1) * (.35f + .6f * lrand()), rem = (1.f - (float)(i - m.s) / m.n) * labC_lLen;
        float l = rem * (.2f + .3f * lrand());
        int k = labC_bolt(fx, fy, fx + cosf(a) * l, fy + sinf(a) * l, w * .55f, (float)(i - m.s) / m.n, .4f);
        if (k >= 0 && lrand() < .5f) {
            labC_Pl q = labC_pl[k]; int j = q.s + q.n / 2; float a2 = a + lrands() * .9f, l2 = l * .4f;
            labC_bolt(labC_lx[j], labC_ly[j], labC_lx[j] + cosf(a2) * l2, labC_ly[j] + sinf(a2) * l2, w * .35f, q.t0 + .2f, .3f);
        }
    }
}
static void labC_lightStep(LabCtx& c) {
    labC_unstash(); labC_lT += c.dt;
    const float LEAD = .3f;
    if (labC_lT < LEAD) {   // the stepped leader feels its way down
        float p = labC_lT / LEAD; u32 lc = lmix(c.c1, labC_Wh, .75f);
        for (int k = 0; k < labC_plN; k++) {
            labC_Pl& q = labC_pl[k];
            for (int j = 1; j < q.n; j++) { float t = q.t0 + (float)j / q.n * q.sp; if (t > p) break; labC_sbLine(labC_lx[q.s + j - 1], labC_ly[q.s + j - 1], labC_lx[q.s + j], labC_ly[q.s + j], lc, .8f); }
        }
        return;
    }
    if (labC_lPhase == 0) {   // the strike: glow, your paint, a white-hot core, and a scorch where it hits
        labC_lPhase = 1; u32 gc = lmix(c.c1, labC_Wh, .55f);
        for (int k = 0; k < labC_plN; k++) {
            labC_Pl& q = labC_pl[k];
            for (int j = 1; j < q.n; j++) lblendLine(labC_lx[q.s + j - 1], labC_ly[q.s + j - 1], labC_lx[q.s + j], labC_ly[q.s + j], q.w * 2.5f + 1.5f, gc, .1f);
        }
        for (int k = 0; k < labC_plN; k++) {
            labC_Pl& q = labC_pl[k];
            for (int j = 1; j < q.n; j++) lpaintLine(labC_lx[q.s + j - 1], labC_ly[q.s + j - 1], labC_lx[q.s + j], labC_ly[q.s + j], q.w, 1.f);
            if (q.w > .7f) for (int j = 1; j < q.n; j++) lblendLine(labC_lx[q.s + j - 1], labC_ly[q.s + j - 1], labC_lx[q.s + j], labC_ly[q.s + j], q.w * .3f, labC_Wh, .9f);
        }
        float R = tmax(4.f, c.r * .6f);
        lblendDot(labC_lBx, labC_lBy, R, RGBA(30, 20, 15), .45f);
        for (int s = 0; s < 14; s++) { float a = lrand() * labC_TAU, l = R * (.8f + 1.2f * lrand()); lpaintLine(labC_lBx, labC_lBy, labC_lBx + cosf(a) * l, labC_lBy + sinf(a) * l, .5f, .7f); }
    }
    float ft = (labC_lT - LEAD) / .22f;
    if (ft < 1) {   // the flash lights up the neighbourhood for a moment
        float FR = tmin(180.f, labC_lLen * .6f + 20), mx = labC_lBx, my = labC_lBy - FR * .3f, fa = (1 - ft) * (fmodf(labC_lT, .1f) < .05f ? .6f : .35f);
        ldisc(mx, my, FR, [&](int x, int y, float d) { labC_sb(x, y, labC_Wh, fa * (1 - d) * (1 - d)); });
    }
    if (labC_lT > LEAD + .3f) c.done = true;
}

// ================================================================ 12. Fireworks ================================================================
struct labC_Spark { float x, y, vx, vy, age, life, al; int sec, kind, on; };
static labC_Spark labC_sk[1000]; static int labC_skN; static int labC_fwPh; static float labC_fwT, labC_fwX0, labC_fwY0, labC_fwX, labC_fwY, labC_fwPx, labC_fwPy;
static void labC_spark(float x, float y, float vx, float vy, float life, int sec, int kind, float al) {
    if (labC_skN >= 1000) return; labC_Spark& s = labC_sk[labC_skN++]; s.x = x; s.y = y; s.vx = vx; s.vy = vy; s.age = 0; s.life = life; s.sec = sec; s.kind = kind; s.on = 1; s.al = al;
}
static void labC_fwBegin(LabCtx& c) {
    labC_stashBegin(); labC_skN = 0; labC_fwPh = 0; labC_fwT = 0; labC_fwX = c.x; labC_fwY = c.y;
    labC_fwX0 = c.x + lrands() * 20; labC_fwY0 = (float)c.H + 2; labC_fwPx = labC_fwX0; labC_fwPy = labC_fwY0;
}
static void labC_fwStep(LabCtx& c) {
    labC_unstash(); labC_fwT += c.dt;
    if (labC_fwPh == 0) {
        float u = tmin(1.f, labC_fwT / .55f), e = 1 - (1 - u) * (1 - u);
        float x = labC_fwX0 + (labC_fwX - labC_fwX0) * e + sinf(u * 9) * 1.5f, y = labC_fwY0 + (labC_fwY - labC_fwY0) * e;
        lline(labC_fwPx, labC_fwPy, x, y, [&](float px, float py, float) { if (lrand() < .45f) lpaint((int)(px + lrands() * 1.5f), (int)(py + lrands() * 1.5f), .4f); });
        labC_fwPx = x; labC_fwPy = y;
        labC_sbDot(x, y, 1.6f, RGBA(255, 240, 200), 1);
        if (u >= 1) {   // bang
            labC_fwPh = 1; float v0 = tmax(30.f, c.r * 1.9f);
            int v = c.variant;
            if (v == 0) { int n = 50 + (int)(c.str * 110); for (int i = 0; i < n; i++) { float a = lrand() * labC_TAU, s = v0 * (.75f + .3f * sqrtf(lrand())); labC_spark(x, y, cosf(a) * s, sinf(a) * s, 1.f + .5f * lrand(), i & 1, 0, .9f); } }
            else if (v == 1) { int n = 40 + (int)(c.str * 80); for (int i = 0; i < n; i++) { float a = lrand() * labC_TAU, s = v0 * (.55f + .2f * lrand()); labC_spark(x, y, cosf(a) * s, sinf(a) * s - v0 * .15f, 2.2f + .6f * lrand(), 0, 1, .55f); } }
            else if (v == 2) { int n = 30 + (int)(c.str * 40); float tilt = lrand() * labC_PI, sq = .45f + .4f * lrand();
                for (int i = 0; i < n; i++) { float a = i * labC_TAU / n, ex = cosf(a), ey = sinf(a) * sq, rx = ex * cosf(tilt) - ey * sinf(tilt), ry = ex * sinf(tilt) + ey * cosf(tilt); labC_spark(x, y, rx * v0, ry * v0, 1.2f, 0, 0, .95f); labC_spark(x, y, rx * v0 * .45f, ry * v0 * .45f, 1.f, 1, 0, .9f); } }
            else { int n = 10 + (int)(c.str * 14); for (int i = 0; i < n; i++) { float a = i * labC_TAU / n + lrands() * .1f; labC_spark(x, y, cosf(a) * v0 * .8f, sinf(a) * v0 * .8f, 1.1f, 0, 3, .95f); } }
        }
        return;
    }
    if (labC_fwPh == 1 && labC_fwT < .7f) labC_sbDot(labC_fwX, labC_fwY, 6.f * (1 - (labC_fwT - .55f) / .15f) + 1, labC_Wh, .9f);
    bool any = false; int n0 = labC_skN;
    for (int i = 0; i < n0; i++) {
        labC_Spark& s = labC_sk[i]; if (!s.on) continue; any = true;
        float ox = s.x, oy = s.y, drag = s.kind == 1 ? .955f : .962f, g = s.kind == 1 ? 75.f : 45.f;
        float dr = powf(drag, c.dt * 60.f); s.vx *= dr; s.vy *= dr; s.vy += g * c.dt;
        s.x += s.vx * c.dt; s.y += s.vy * c.dt; s.age += c.dt;
        float f = 1 - s.age / s.life;
        if (s.age > .1f || s.kind == 4) lpaintLine(ox, oy, s.x, s.y, s.kind == 1 ? .5f : .6f, s.al * tmax(.15f, f), s.sec != 0);
        if (s.kind == 3 && s.age > s.life * .45f) {   // crossette: each star splits in four
            s.on = 0; float a = atan2f(s.vy, s.vx), sp = sqrtf(s.vx * s.vx + s.vy * s.vy) * .9f + 20;
            for (int k = 0; k < 4; k++) { float b = a + labC_PI / 4 + k * labC_PI / 2; labC_spark(s.x, s.y, cosf(b) * sp, sinf(b) * sp, .7f, 1, 4, .9f); }
            continue;
        }
        if (s.age >= s.life) { s.on = 0; lpaintDot(s.x, s.y, .9f, 1.f, s.sec != 0); continue; }
    }
    for (int i = 0; i < labC_skN; i++) { labC_Spark& s = labC_sk[i]; if (s.on) labC_sbDot(s.x, s.y, 1.1f, RGBA(255, 250, 225), lclampf(1.2f - s.age / s.life, 0, 1)); }
    if (!any && labC_fwPh == 1) c.done = true;
}

// ================================================================ 13. Coral ================================================================
static std::vector<float> labC_U, labC_V, labC_U2, labC_V2; static std::vector<u8> labC_cellDone; static int labC_cFrame; static float labC_cAcc;
static int labC_gw, labC_gh, labC_gcs, labC_bx0, labC_by0, labC_bx1, labC_by1; static bool labC_cGo;
static void labC_coralBegin(LabCtx&) { labC_cGo = false; labC_cFrame = 0; labC_cAcc = 0; }
static inline float labC_Vat(float gx, float gy) {   // bilinear V at grid coords
    gx = lclampf(gx, 0, labC_gw - 1.001f); gy = lclampf(gy, 0, labC_gh - 1.001f); int x0 = (int)gx, y0 = (int)gy; float u = gx - x0, v = gy - y0;
    const float* V = labC_V.data(); int w = labC_gw;
    return (V[y0 * w + x0] * (1 - u) + V[y0 * w + x0 + 1] * u) * (1 - v) + (V[(y0 + 1) * w + x0] * (1 - u) + V[(y0 + 1) * w + x0 + 1] * u) * v;
}
static void labC_coralRow(int y) {   // redraw one row of the box from the pattern as it is now
    int cs = labC_gcs;
    for (int x = labC_bx0; x <= labC_bx1; x++) {
        u8& m = labC_m(x, y);
        float v = labC_Vat((x - labC_bx0 + .5f) / cs - .5f + 1, (y - labC_by0 + .5f) / cs - .5f + 1);
        if (v < .22f) { if (m) { lsetfx(x, y, lsrc(x, y), lsrcfx(x, y)); m = 0; } continue; }
        lsetfx(x, y, lsrc(x, y), lsrcfx(x, y)); m = 1;
        lpaint(x, y, lclampf((v - .22f) * 25.f, 0, 1));
        if (v < .3f) lblend(x, y, labC_K, .35f); else if (v > .4f) lblend(x, y, labC_Wh, .25f);
    }
}
static void labC_coralStep(LabCtx& c) {
    static const float FK[4][2] = { { .0545f, .062f }, { .0367f, .0649f }, { .029f, .057f }, { .078f, .061f } };
    if (!labC_cGo) {
        if (c.held) return;
        labC_cGo = true; labC_maskReset();
        labC_bx0 = lclampi((int)tmin(c.sx, c.x), 0, c.W - 1); labC_bx1 = lclampi((int)tmax(c.sx, c.x), 0, c.W - 1);
        labC_by0 = lclampi((int)tmin(c.sy, c.y), 0, c.H - 1); labC_by1 = lclampi((int)tmax(c.sy, c.y), 0, c.H - 1);
        int bw = labC_bx1 - labC_bx0 + 1, bh = labC_by1 - labC_by0 + 1;
        labC_gcs = tmax(1, (int)lroundf(c.size / 8.f)); int big = tmax(bw, bh);
        if (big / labC_gcs > 170) labC_gcs = (big + 169) / 170;
        labC_gw = bw / labC_gcs + 2; labC_gh = bh / labC_gcs + 2;
        size_t N = (size_t)labC_gw * labC_gh; labC_U.assign(N, 1.f); labC_V.assign(N, 0.f); labC_U2 = labC_U; labC_V2 = labC_V; labC_cellDone.assign(N, 0);
        int ns = 2 + (int)(c.str * 10);
        for (int s = 0; s < ns; s++) {
            int sx = 3 + lrandi(tmax(1, labC_gw - 6)), sy = 3 + lrandi(tmax(1, labC_gh - 6));
            for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) { int gx = sx + x, gy = sy + y; if (gx < 1 || gy < 1 || gx >= labC_gw - 1 || gy >= labC_gh - 1) continue; size_t i = (size_t)gy * labC_gw + gx; labC_U[i] = .5f; labC_V[i] = .25f + lrand() * .2f; }
        }
    }
    float F = FK[c.variant][0], K = FK[c.variant][1]; int w = labC_gw, h = labC_gh;
    labC_cAcc += c.dt * 60.f * 16.f; int iters = (int)labC_cAcc; labC_cAcc -= iters; iters = tmin(iters, 64);
    for (int it = 0; it < iters; it++) {
        for (int y = 1; y < h - 1; y++) for (int x = 1; x < w - 1; x++) {
            int i = y * w + x; const float* U = labC_U.data(); const float* V = labC_V.data();
            float lu = (U[i - 1] + U[i + 1] + U[i - w] + U[i + w]) * .2f + (U[i - w - 1] + U[i - w + 1] + U[i + w - 1] + U[i + w + 1]) * .05f - U[i];
            float lv = (V[i - 1] + V[i + 1] + V[i - w] + V[i + w]) * .2f + (V[i - w - 1] + V[i - w + 1] + V[i + w - 1] + V[i + w + 1]) * .05f - V[i];
            float uvv = U[i] * V[i] * V[i];
            labC_U2[i] = U[i] + lu - uvv + F * (1 - U[i]); labC_V2[i] = V[i] + .5f * lv + uvv - (F + K) * V[i];
        }
        std::swap(labC_U, labC_U2); std::swap(labC_V, labC_V2);
        for (int x = 0; x < w; x++) { labC_U[x] = labC_U[w + x]; labC_V[x] = labC_V[w + x]; labC_U[(h - 1) * w + x] = labC_U[(h - 2) * w + x]; labC_V[(h - 1) * w + x] = labC_V[(h - 2) * w + x]; }
        for (int y = 0; y < h; y++) { labC_U[y * w] = labC_U[y * w + 1]; labC_V[y * w] = labC_V[y * w + 1]; labC_U[y * w + w - 1] = labC_U[y * w + w - 2]; labC_V[y * w + w - 1] = labC_V[y * w + w - 2]; }
    }
    { int step = lclampi((labC_bx1 - labC_bx0) * (labC_by1 - labC_by0) / 30000, 2, 16); for (int y = labC_by0 + labC_cFrame++ % step; y <= labC_by1; y += step) labC_coralRow(y); }
}
static void labC_coralEnd(LabCtx&) {
    if (labC_cGo) for (int y = labC_by0; y <= labC_by1; y++) labC_coralRow(y);
    std::vector<float>().swap(labC_U2); std::vector<float>().swap(labC_V2); }

// ================================================================ 14. Slime Mold ================================================================
struct labC_Agent { float x, y, a; };
static std::vector<labC_Agent> labC_ag; static std::vector<float> labC_T, labC_T2, labC_food; static bool labC_slGo; static float labC_slT; static int labC_slF;
static void labC_slimePaint(float amt) {   // the veins: wherever the trail is strong, some of your paint
    int w = labC_gw, h = labC_gh, cs = labC_gcs; size_t N = labC_T.size(); double sum = 0;
    for (size_t i = 0; i < N; i++) sum += tmax(0.f, labC_T[i] - labC_food[i] * 5.f);
    float thr = (float)(sum / N) * 2.f + .3f;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        size_t i = (size_t)y * w + x; float v = labC_T[i] - labC_food[i] * 5.f; if (v < thr) continue;
        float a = lclampf((v - thr) / (thr * .6f), 0, 1) * amt;
        for (int yy = 0; yy < cs; yy++) for (int xx = 0; xx < cs; xx++) lpaint(labC_bx0 + x * cs + xx, labC_by0 + y * cs + yy, a);
    }
}
static void labC_slimeBegin(LabCtx&) { labC_slGo = false; labC_slT = 0; labC_slF = 0; }
static void labC_slimeStep(LabCtx& c) {
    if (!labC_slGo) {
        if (c.held) return;
        labC_slGo = true;
        labC_bx0 = lclampi((int)tmin(c.sx, c.x), 0, c.W - 1); labC_bx1 = lclampi((int)tmax(c.sx, c.x), 0, c.W - 1);
        labC_by0 = lclampi((int)tmin(c.sy, c.y), 0, c.H - 1); labC_by1 = lclampi((int)tmax(c.sy, c.y), 0, c.H - 1);
        int bw = labC_bx1 - labC_bx0 + 1, bh = labC_by1 - labC_by0 + 1;
        labC_gcs = tmax(1, (int)ceilf(sqrtf((float)bw * bh / 40000.f)));
        labC_gw = tmax(4, bw / labC_gcs); labC_gh = tmax(4, bh / labC_gcs);
        size_t N = (size_t)labC_gw * labC_gh; labC_T.assign(N, 0); labC_T2.assign(N, 0); labC_food.assign(N, 0);
        float fmax = 0;
        for (int y = 0; y < labC_gh; y++) for (int x = 0; x < labC_gw; x++) {
            float l = labC_lum(labC_bx0 + x * labC_gcs, labC_by0 + y * labC_gcs); float f = tmax(0.f, l - .6f) / .4f; labC_food[(size_t)y * labC_gw + x] = f * f; fmax = tmax(fmax, f);
        }
        int n = (int)lclampf((float)N * (.04f + .08f * c.str), 400.f, 12000.f); labC_ag.resize(n); labC_mask2.assign(N, 0);
        float cx = labC_gw * .5f, cy = labC_gh * .5f;
        for (auto& a : labC_ag) {
            if (c.variant == 0) { a.x = lrand() * labC_gw; a.y = lrand() * labC_gh; a.a = lrand() * labC_TAU; }
            else { float r = sqrtf(lrand()) * tmin(cx, cy) * .4f, an = lrand() * labC_TAU; a.x = cx + cosf(an) * r; a.y = cy + sinf(an) * r; a.a = an; }
            labC_mask2[(size_t)(int)a.y * labC_gw + (int)a.x] = 1;
        }
    }
    int w = labC_gw, h = labC_gh; float SA = .55f, RA = .5f, SD = 6.f; labC_slT += c.dt; bool paint = labC_slT > .6f;
    auto T = [&](float x, float y) { int ix = (int)x, iy = (int)y; if (ix < 0 || iy < 0 || ix >= w || iy >= h) return -1.f; return labC_T[(size_t)iy * w + ix]; };
    for (int sub = 0; sub < 2; sub++) {
        for (auto& a : labC_ag) {
            float l = T(a.x + cosf(a.a - SA) * SD, a.y + sinf(a.a - SA) * SD), f = T(a.x + cosf(a.a) * SD, a.y + sinf(a.a) * SD), r = T(a.x + cosf(a.a + SA) * SD, a.y + sinf(a.a + SA) * SD);
            if (f >= l && f >= r) {} else if (l > r) a.a -= RA; else if (r > l) a.a += RA; else a.a += (lrand() < .5f ? RA : -RA);
            a.a += lrands() * .1f;
            float nx = a.x + cosf(a.a), ny = a.y + sinf(a.a);
            if (nx < 0 || ny < 0 || nx >= w || ny >= h) { a.a = lrand() * labC_TAU; continue; }
            u8& on = labC_mask2[(size_t)(int)ny * w + (int)nx]; u8& was = labC_mask2[(size_t)(int)a.y * w + (int)a.x];
            if (on && &on != &was) { a.a = lrand() * labC_TAU; continue; }   // someone is already there
            was = 0; on = 1;
            a.x = nx; a.y = ny; labC_T[(size_t)(int)ny * w + (int)nx] += 3.f;
        }
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            float s = 0; int n = 0;
            for (int dy = -1; dy <= 1; dy++) { int yy = y + dy; if (yy < 0 || yy >= h) continue; for (int dx = -1; dx <= 1; dx++) { int xx = x + dx; if (xx < 0 || xx >= w) continue; s += labC_T[(size_t)yy * w + xx]; n++; } }
            size_t i = (size_t)y * w + x; labC_T2[i] = (labC_T[i] * .4f + s / n * .6f) * .88f + labC_food[i] * .6f;
        }
        std::swap(labC_T, labC_T2);
    }
    if (paint && (labC_slF++ % 5) == 0) labC_slimePaint(.1f + .12f * c.str);
}
static void labC_slimeEnd(LabCtx&) {
    if (labC_slGo) labC_slimePaint(1.f); std::vector<labC_Agent>().swap(labC_ag); std::vector<float>().swap(labC_T2); std::vector<u8>().swap(labC_mask2); }

// ================================================================ 15. Snail ================================================================
static float labC_snlS, labC_snlV, labC_snlT; static int labC_snlDone; static bool labC_snlGo;
static void labC_snailBegin(LabCtx&) { labC_snlGo = false; labC_stashBegin(); }
static void labC_snailDraw(LabCtx& c, float x, float y, float tx, float ty, float bob, bool keep) {
    float S = tmax(4.f, c.r * .9f), nx = -ty, ny = tx; if (ny > 0) { nx = -nx; ny = -ny; }   // n points up-ish: the shell sits on top
    u32 skin = RGBA(205, 185, 140), dark = RGBA(60, 45, 30);
    auto B = [&](int x, int y, u32 col, float a) { if (keep) lblend(x, y, col, a); else labC_sb(x, y, col, a); };
    auto Pt = [&](int x, int y, float a) { if (keep) lpaint(x, y, a); else labC_sp(x, y, a); };
    float bl = S * (1.9f + .15f * bob), bw = S * .38f, bcx = x + tx * S * .35f, bcy = y + ty * S * .35f;
    float ang = atan2f(ty, tx);
    labC_ell(bcx, bcy, ang, bl + 1, bw + 1, [&](int px, int py, float, float) { B(px, py, dark, .9f); });
    labC_ell(bcx, bcy, ang, bl, bw, [&](int px, int py, float u, float v) { B(px, py, lmix(skin, labC_Wh, tmax(0.f, -v) * .3f), 1.f); });
    float hx = bcx + tx * bl * .9f, hy = bcy + ty * bl * .9f;
    for (int s = 0; s < 2; s++) {
        float ex = hx + nx * S * (.9f + .1f * bob) + tx * S * (.25f + s * .35f), ey = hy + ny * S * (.9f + .1f * bob) + ty * S * (.25f + s * .35f);
        lline(hx, hy, ex, ey, [&](float px, float py, float) { B((int)px, (int)py, dark, .9f); });
        ldisc(ex, ey, tmax(1.f, S * .14f), [&](int px, int py, float) { B(px, py, dark, 1.f); });
    }
    float sx = x + nx * S * .75f - tx * S * .2f, sy = y + ny * S * .75f - ty * S * .2f;
    ldisc(sx, sy, S + 1, [&](int px, int py, float) { B(px, py, dark, 1.f); });
    ldisc(sx, sy, S, [&](int px, int py, float d) { Pt(px, py, 1.f); if (d > .2f) B(px, py, labC_Wh, tmax(0.f, .25f - d * .2f)); });
    float px0 = sx, py0 = sy;
    for (float th = 0; th < 4.2f * labC_PI; th += .15f) {
        float rr = S * .95f * th / (4.2f * labC_PI), qx = sx + cosf(th + ang) * rr, qy = sy + sinf(th + ang) * rr;
        lline(px0, py0, qx, qy, [&](float ax, float ay, float) { B((int)ax, (int)ay, dark, .75f); }); px0 = qx; py0 = qy;
    }
}
static void labC_snailStep(LabCtx& c) {
    if (!labC_snlGo) {
        if (c.held) return;
        labC_snlGo = true; labC_makePath(c.sx, c.sy, c.x, c.y, .1f, c.seed); labC_maskReset();
        labC_snlS = 0; labC_snlDone = 0; labC_snlT = 0; labC_snlV = tmax(20.f, labC_pathX.size() / 4.8f);
    }
    labC_unstash(); labC_snlT += c.dt;
    int P = (int)labC_pathX.size(); float tw = tmax(2.f, c.r * .55f);
    float ns = tmin((float)(P - 1), labC_snlS + labC_snlV * c.dt * (.75f + .5f * fabsf(sinf(labC_snlT * 3.f))));
    for (int q = labC_snlDone; q <= (int)ns; q++) {   // the slime: magnifies a little, tinted by your paint, with a wet shine
        float px, py, tx, ty; labC_pathAt((float)q, px, py, tx, ty);
        ldisc(px, py, tw, [&](int x, int y, float d) {
            u8& m = labC_m(x, y); if (m) return; m = 1;
            float dx = x + .5f - px, dy = y + .5f - py;
            u32 s = lsample(px + dx * .8f, py + dy * .8f); lsetfx(x, y, s, lsrcfx((int)(px + dx * .8f), (int)(py + dy * .8f)));
            lpaint(x, y, .15f + .4f * c.str * (1 - d * .5f));
            float side = (dx * -tx + dy * -ty) * 0 + (-dx - dy);
            if (d > .45f && d < .8f && side > 0) lblend(x, y, labC_Wh, .45f);
            if (d > .85f) lblend(x, y, labC_K, .12f);
            if (lhash(x, y, c.seed) < .012f) lblend(x, y, labC_Wh, .9f);
        });
    }
    labC_snlDone = (int)ns + 1; labC_snlS = ns;
    float x, y, tx, ty; labC_pathAt(labC_snlS, x, y, tx, ty);
    labC_snailDraw(c, x, y, tx, ty, sinf(labC_snlT * 6.f), false);
    if (labC_snlS >= P - 1) c.done = true;
}
static void labC_snailEnd(LabCtx& c) {
    labC_unstash();
    if (!labC_snlGo || labC_pathX.empty()) return;
    float x, y, tx, ty; labC_pathAt(labC_snlS, x, y, tx, ty); labC_snailDraw(c, x, y, tx, ty, 0, true);
}

// ================================================================ 16. Moths ================================================================
struct labC_Moth { float x, y, vx, vy, ph, orb; };
static labC_Moth labC_mo[48]; static int labC_moN; static float labC_moTx, labC_moTy, labC_moS;
static void labC_mothDraw(float x, float y, float vx, float vy, float flap, bool keep) {
    float ang = atan2f(vy, vx), tx = cosf(ang), ty = sinf(ang), nx = -ty, ny = tx, ms = labC_moS, f = .35f + .65f * flap;
    auto B = [&](int px, int py, u32 col, float a) { if (keep) lblend(px, py, col, a); else labC_sb(px, py, col, a); };
    auto Pt = [&](int px, int py, float a) { if (keep) lpaint(px, py, a); else labC_sp(px, py, a); };
    for (int sd = -1; sd <= 1; sd += 2) {
        float wx = x + nx * sd * ms * .55f * f - tx * ms * .2f, wy = y + ny * sd * ms * .55f * f - ty * ms * .2f, wa = ang + sd * 1.25f;
        labC_ell(wx, wy, wa, ms * .62f * f + .8f, ms * .5f, [&](int px, int py, float u, float v) {
            Pt(px, py, 1.f);
            if (u * u + v * v > .6f) B(px, py, RGBA(50, 40, 30), .45f);
            float ex = u - .15f * sd, ey = v; if (ex * ex + ey * ey < .07f) B(px, py, RGBA(30, 25, 20), .7f);
        });
    }
    labC_ell(x, y, ang, ms * .55f + .5f, ms * .2f + .5f, [&](int px, int py, float, float) { B(px, py, RGBA(70, 55, 40), 1.f); });
    for (int sd = -1; sd <= 1; sd += 2) lline(x + tx * ms * .5f, y + ty * ms * .5f, x + tx * ms * .9f + nx * sd * ms * .35f, y + ty * ms * .9f + ny * sd * ms * .35f, [&](float px, float py, float) { B((int)px, (int)py, RGBA(50, 40, 30), .8f); });
}
static void labC_mothBegin(LabCtx& c) {
    labC_stashBegin(); labC_moS = tmax(3.f, c.r * .65f);
    labC_moN = 3 + (int)(c.str * 12);
    if (c.variant == 1) { labC_moTx = c.x; labC_moTy = c.y; }
    else {   // find the brightest patch of the picture
        int g = tmax(3, tmax(c.W, c.H) / 120); float best = -1;
        for (int y = g; y < c.H - g; y += g) for (int x = g; x < c.W - g; x += g) {
            float l = labC_lum(x, y) * 2 + labC_lum(x - g, y) + labC_lum(x + g, y) + labC_lum(x, y - g) + labC_lum(x, y + g) + lhash(x, y, c.seed) * .05f;
            if (CA(lsrc(x, y)) < 30) continue;
            if (l > best) { best = l; labC_moTx = (float)x; labC_moTy = (float)y; }
        }
        if (best < 0) { labC_moTx = c.W * .5f; labC_moTy = c.H * .5f; }
    }
    for (int i = 0; i < labC_moN; i++) {
        labC_Moth& m = labC_mo[i];
        if (c.variant == 1) { float a = lrand() * labC_TAU, R = tmax(c.W, c.H) * .45f; m.x = c.x + cosf(a) * R; m.y = c.y + sinf(a) * R; }
        else { m.x = c.x + lrands() * 6; m.y = c.y + lrands() * 6; }
        float a = lrand() * labC_TAU; m.vx = cosf(a) * 60; m.vy = sinf(a) * 60; m.ph = lrand() * 9; m.orb = lrand() < .5f ? 1.f : -1.f;
    }
}
static void labC_mothStep(LabCtx& c) {
    labC_unstash();
    for (int i = 0; i < labC_moN; i++) {
        labC_Moth& m = labC_mo[i];
        float dx = labC_moTx - m.x, dy = labC_moTy - m.y, d = sqrtf(dx * dx + dy * dy) + .01f;
        float orbit = d < 60 ? 1.f : .35f, pull = d < 15 ? -.5f : 1.f;
        float wx = dx / d * 75 * pull - dy / d * m.orb * 70 * orbit, wy = dy / d * 75 * pull + dx / d * m.orb * 70 * orbit;
        m.vx += (wx - m.vx) * tmin(1.f, c.dt * 2.5f) + lrands() * 500 * c.dt; m.vy += (wy - m.vy) * tmin(1.f, c.dt * 2.5f) + lrands() * 500 * c.dt;
        float sp = sqrtf(m.vx * m.vx + m.vy * m.vy); if (sp > 130) { m.vx *= 130 / sp; m.vy *= 130 / sp; }
        float ox = m.x, oy = m.y; m.x += m.vx * c.dt; m.y += m.vy * c.dt; m.ph += c.dt * 26;
        if (lrand() < .3f) m.orb = -m.orb * (lrand() < .1f ? 1 : -1);
        lline(ox, oy, m.x, m.y, [&](float px, float py, float) { if (lrand() < .5f) lpaint((int)(px + lrands() * labC_moS * .8f), (int)(py + lrands() * labC_moS * .8f), .16f + .2f * c.str); });   // wing dust
    }
    for (int i = 0; i < labC_moN; i++) { labC_Moth& m = labC_mo[i]; labC_mothDraw(m.x, m.y, m.vx, m.vy, fabsf(sinf(m.ph)), false); }
}
static void labC_mothEnd(LabCtx&) {   // they settle where they are, wings open
    labC_unstash();
    for (int i = 0; i < labC_moN; i++) { labC_Moth& m = labC_mo[i]; labC_mothDraw(m.x, m.y, m.vx, m.vy, 1.f, true); }
}

// ================================================================ 17. Bees ================================================================
struct labC_Bee { float ax, ay, bx, by, p, dur, hover, ph, dacc, x, y; int tgt, has; u32 col; };
static labC_Bee labC_be[24]; static int labC_beN; static float labC_flX[12], labC_flY[12]; static int labC_flN;
static void labC_beeGo(labC_Bee& b, float fromX, float fromY) {
    int t = b.tgt; if (labC_flN > 1) while (t == b.tgt) t = lrandi(labC_flN); else t = 0;
    b.tgt = t; b.ax = fromX; b.ay = fromY; b.bx = labC_flX[t] + lrands() * 3; b.by = labC_flY[t] + lrands() * 3; b.p = 0;
    float d = sqrtf((b.bx - b.ax) * (b.bx - b.ax) + (b.by - b.ay) * (b.by - b.ay)); b.dur = tmax(.25f, d / 120.f); b.hover = 0;
}
static void labC_beeBegin(LabCtx& c) {
    labC_stashBegin(); labC_flN = 0;
    float sc[400], sx[400], sy[400]; float reach = tmax(60.f, c.size * 4.f);
    for (int i = 0; i < 400; i++) {
        float a = lrand() * labC_TAU, d = sqrtf(lrand()) * reach; sx[i] = lclampf(c.x + cosf(a) * d, 2, c.W - 3.f); sy[i] = lclampf(c.y + sinf(a) * d, 2, c.H - 3.f);
        float h, s, v; lhsv(lsrc((int)sx[i], (int)sy[i]), h, s, v); sc[i] = s * v + lrand() * .1f;
    }
    for (int k = 0; k < 400 && labC_flN < 8; k++) {
        int bi = -1; float bs = -1; for (int i = 0; i < 400; i++) if (sc[i] > bs) { bs = sc[i]; bi = i; }
        if (bi < 0) break; sc[bi] = -2;
        bool ok = true; for (int j = 0; j < labC_flN; j++) if (fabsf(labC_flX[j] - sx[bi]) + fabsf(labC_flY[j] - sy[bi]) < reach * .3f) ok = false;
        if (ok) { labC_flX[labC_flN] = sx[bi]; labC_flY[labC_flN] = sy[bi]; labC_flN++; }
    }
    labC_beN = 2 + (int)(c.str * 8);
    for (int i = 0; i < labC_beN; i++) { labC_Bee& b = labC_be[i]; b = labC_Bee(); b.tgt = -1; b.x = c.x; b.y = c.y; b.ph = lrand() * 9; labC_beeGo(b, c.x, c.y); b.p = -lrand() * .8f; }
    // the hive: a little honeycomb in your paint
    float hr = tmax(2.5f, c.r * .3f);
    for (int k = 0; k < 7; k++) {
        float cx = c.x, cy = c.y; if (k) { float a = (k - 1) * labC_TAU / 6 + labC_PI / 6; cx += cosf(a) * hr * 1.75f; cy += sinf(a) * hr * 1.75f; }
        ldisc(cx, cy, hr, [&](int x, int y, float) { lpaint(x, y, .6f, true); });
        for (int s = 0; s < 6; s++) { float a0 = s * labC_TAU / 6, a1 = a0 + labC_TAU / 6; labC_pLine(cx + cosf(a0) * hr, cy + sinf(a0) * hr, cx + cosf(a1) * hr, cy + sinf(a1) * hr, 1.f); }
    }
}
static void labC_beeStep(LabCtx& c) {
    labC_unstash();
    for (int i = 0; i < labC_beN; i++) {
        labC_Bee& b = labC_be[i]; b.ph += c.dt * 40;
        if (b.p < 0) { b.p += c.dt; continue; }
        if (b.p < 1) {
            b.p = tmin(1.f, b.p + c.dt / b.dur);
            float dx = b.bx - b.ax, dy = b.by - b.ay, L = sqrtf(dx * dx + dy * dy) + .01f, nx = -dy / L, ny = dx / L, amp = tmin(14.f, L * .15f);
            float x = b.ax + dx * b.p + nx * sinf(b.p * labC_PI * 3 + i) * amp * sinf(b.p * labC_PI), y = b.ay + dy * b.p + ny * sinf(b.p * labC_PI * 3 + i) * amp * sinf(b.p * labC_PI);
            lline(b.x, b.y, x, y, [&](float px, float py, float) { b.dacc += .5f; if (fmodf(b.dacc, 6.f) < 2.5f) lpaint((int)px, (int)py, .7f); });   // dashed flight path
            b.x = x; b.y = y;
        } else {
            if (b.hover == 0) {   // arrived: leave the colour it carries, pick up this flower's
                if (b.has) for (int k = 0; k < 7; k++) { float a = lrand() * labC_TAU, d = lrand() * 6; lblendDot(b.bx + cosf(a) * d, b.by + sinf(a) * d, .8f + lrand() * 1.2f, b.col, .9f); }
                b.col = lsrc((int)b.bx, (int)b.by); b.has = 1;
            }
            b.hover += c.dt; b.x = b.bx + sinf(b.ph * .3f) * 2; b.y = b.by + cosf(b.ph * .23f) * 2;
            if (b.hover > .3f) labC_beeGo(b, b.x, b.y);
        }
    }
    for (int i = 0; i < labC_beN; i++) {
        labC_Bee& b = labC_be[i]; if (b.p < 0) continue;
        float ang = atan2f(b.by - b.ay, b.bx - b.ax), s = tmax(2.f, c.r * .25f);
        labC_ell(b.x, b.y, ang, s * 1.5f + 1, s + 1, [&](int x, int y, float, float) { labC_sb(x, y, RGBA(20, 15, 5), 1); });
        labC_ell(b.x, b.y, ang, s * 1.5f, s, [&](int x, int y, float u, float) { labC_sb(x, y, (fmodf((u + 1) * 2.2f, 1.f) < .45f) ? RGBA(25, 20, 10) : RGBA(250, 200, 30), 1); });
        if (b.has) labC_sbDot(b.x + cosf(ang + 2.5f) * s, b.y + sinf(ang + 2.5f) * s, s * .45f, b.col, 1);
        float fl = (sinf(b.ph) > 0) ? 1.f : .6f;
        for (int sd = -1; sd <= 1; sd += 2) labC_ell(b.x - sinf(ang) * sd * s * 1.3f * fl, b.y + cosf(ang) * sd * s * 1.3f * fl, ang + sd * 1.2f, s * .9f, s * .5f, [&](int x, int y, float, float) { labC_sb(x, y, RGBA(230, 245, 255), .75f); });
    }
}

// ================================================================ 18. Tide ================================================================
static std::vector<int> labC_lvl, labC_crest; static std::vector<u8> labC_wet, labC_lace;
static int labC_tNU, labC_tNV, labC_tDir, labC_tWave; static float labC_tT, labC_tH; static bool labC_tGo, labC_tRising;
static inline void labC_tideXY(int u, int v, int& x, int& y) {
    switch (labC_tDir) { case 0: x = labC_bx0 + u; y = labC_by1 - v; break; case 1: x = labC_bx0 + u; y = labC_by0 + v; break; case 2: x = labC_bx0 + v; y = labC_by0 + u; break; default: x = labC_bx1 - v; y = labC_by0 + u; }
}
static float labC_tideEnv(float t, int& wave, bool& rising) {
    const float S[3] = { 0, 1.75f, 3.6f }, R[3] = { .8f, .85f, 1.f }, F[3] = { .9f, 1.f, 1.3f }, P[3] = { .55f, .8f, 1.f };
    wave = -1; rising = false;
    for (int i = 0; i < 3; i++) {
        float a = t - S[i]; if (a < 0) break;
        if (a < R[i]) { wave = i; rising = true; return P[i] * sinf(labC_ease(a / R[i]) * labC_PI * .5f); }
        if (a < R[i] + F[i]) { wave = i; return P[i] * (1 - labC_ease((a - R[i]) / F[i])); }
    }
    return 0;
}
static void labC_tidePx(LabCtx& c, int u, int v, int level) {
    int x, y; labC_tideXY(u, v, x, y); if (!lin(x, y)) return;
    size_t k = (size_t)v * labC_tNU + u; bool under = v < level; int depth = level - v;
    if (under) labC_wet[k] = 1;
    if (under) { float o = sinf(v * .45f + u * .08f) * 1.2f; int sx2 = x, sy2 = y; if (labC_tDir < 2) sx2 = (int)lroundf(x + o); else sy2 = (int)lroundf(y + o); lsetfx(x, y, lsrc(sx2, sy2), lsrcfx(sx2, sy2)); }
    else lsetfx(x, y, lsrc(x, y), lsrcfx(x, y));
    if (labC_wet[k]) lblend(x, y, RGBA(30, 25, 20), .2f);
    if (labC_lace[k]) lpaint(x, y, labC_lace[k] / 255.f, true);
    if (under) {
        lpaint(x, y, .28f + .35f * lclampf(depth / 30.f, 0, 1));
        if (depth < 5) lblend(x, y, labC_Wh, (1 - depth / 5.f) * (.45f + .5f * lhash(u / 2, (int)(labC_tT * 8) + v / 2, c.seed)));
    }
}
static void labC_tideBegin(LabCtx&) { labC_tGo = false; }
static void labC_tideStep(LabCtx& c) {
    if (!labC_tGo) {
        if (c.held) return;
        labC_tGo = true; labC_tT = 0; labC_tDir = c.variant;
        labC_bx0 = lclampi((int)tmin(c.sx, c.x), 0, c.W - 1); labC_bx1 = lclampi((int)tmax(c.sx, c.x), 0, c.W - 1);
        labC_by0 = lclampi((int)tmin(c.sy, c.y), 0, c.H - 1); labC_by1 = lclampi((int)tmax(c.sy, c.y), 0, c.H - 1);
        int bw = labC_bx1 - labC_bx0 + 1, bh = labC_by1 - labC_by0 + 1;
        labC_tNU = labC_tDir < 2 ? bw : bh; labC_tNV = labC_tDir < 2 ? bh : bw;
        labC_lvl.assign(labC_tNU, 0); labC_crest.assign(labC_tNU, 0); labC_wet.assign((size_t)labC_tNU * labC_tNV, 0); labC_lace.assign((size_t)labC_tNU * labC_tNV, 0);
        labC_tH = labC_tNV * (.45f + .55f * c.str); labC_tWave = -1; labC_tRising = false;
    }
    labC_tT += c.dt; int wave; bool rising; float env = labC_tideEnv(labC_tT, wave, rising);
    if (labC_tRising && !rising && wave == labC_tWave) {   // the wave turned: lay a line of lace where it reached
        for (int u = 0; u < labC_tNU; u++) {
            int top = labC_lvl[u];
            for (int dv = -3; dv <= 1; dv++) {
                int v = top + dv; if (v < 0 || v >= labC_tNV) continue;
                float n = lnoise(u * .35f, v * .5f + wave * 9, c.seed + 4); float a = (dv == 0 || dv == -1) ? .9f : .5f; if (n < .45f) a *= .2f;
                u8& L = labC_lace[(size_t)v * labC_tNU + u]; L = (u8)tmax((int)L, (int)(a * 255));
            }
        }
    }
    labC_tRising = rising; labC_tWave = wave;
    for (int u = 0; u < labC_tNU; u++) {
        float h = env * labC_tH * (.85f + .15f * sinf(u * .045f + c.seed % 7) + .25f * (lnoise(u * .025f, labC_tT * .5f, c.seed) - .5f)) + 3.f * sinf(u * .11f - labC_tT * 4.f) * tmin(1.f, env * 4);
        int nl = lclampi((int)h, 0, labC_tNV), ol = labC_lvl[u];
        int lo = tmax(0, tmin(nl, ol) - 5), hi = tmin(labC_tNV - 1, tmax(nl, ol) + 1);
        if (nl == 0 && ol == 0) continue;
        for (int v = lo; v <= hi; v++) labC_tidePx(c, u, v, nl);
        labC_lvl[u] = nl;
    }
    if (labC_tT > 5.3f) c.done = true;
}
static void labC_tideEnd(LabCtx& c) {
    if (!labC_tGo) return;
    for (int u = 0; u < labC_tNU; u++) { int ol = labC_lvl[u]; if (ol > 0) for (int v = 0; v <= tmin(labC_tNV - 1, ol + 1); v++) labC_tidePx(c, u, v, 0); labC_lvl[u] = 0; }
    std::vector<u8>().swap(labC_wet); std::vector<u8>().swap(labC_lace);
}

// ================================================================ 19. Constellation ================================================================
static float labC_stX[24], labC_stY[24], labC_stL[24]; static int labC_stN, labC_edA[32], labC_edB[32], labC_edN, labC_stShown, labC_edDone; static float labC_stT, labC_edFrac; static bool labC_stGo, labC_stNamed;
static const char* labC_names[] = { "URSA BLOB", "THE TOASTER", "CANIS MEH", "THE BIG LADLE", "LESSER DUCK", "ORION'S SOCK", "THE SPOON", "CRAB OF NOTE",
    "THE LOST KEYS", "GREATER BIN", "THE BURNT TOAST", "SAGITTARIUS JR", "THE WOBBLE", "POOR GERALD", "THE KETTLE", "CASSIOPEIA'S CAT" };
static void labC_star(float x, float y, float b, float s) {
    float L = (3.f + 5.f * b) * s;
    lblendDot(x, y, L * .8f, labC_Wh, .25f);
    lpaintLine(x - L, y, x + L, y, .5f, 1.f); lpaintLine(x, y - L, x, y + L, .5f, 1.f);
    lpaintLine(x - L * .4f, y - L * .4f, x + L * .4f, y + L * .4f, .45f, .8f); lpaintLine(x - L * .4f, y + L * .4f, x + L * .4f, y - L * .4f, .45f, .8f);
    lpaintDot(x, y, (1.2f + 1.3f * b) * s, 1.f); lblendDot(x, y, .7f * s, labC_Wh, .95f);
}
static void labC_conBegin(LabCtx&) { labC_stGo = false; }
static void labC_conStep(LabCtx& c) {
    if (!labC_stGo) {
        if (c.held) return;
        labC_stGo = true; labC_stT = 0; labC_stShown = 0; labC_edDone = 0; labC_edFrac = 0; labC_stNamed = false;
        int x0 = lclampi((int)tmin(c.sx, c.x), 0, c.W - 1), x1 = lclampi((int)tmax(c.sx, c.x), 0, c.W - 1), y0 = lclampi((int)tmin(c.sy, c.y), 0, c.H - 1), y1 = lclampi((int)tmax(c.sy, c.y), 0, c.H - 1);
        labC_bx0 = x0; labC_by0 = y0; labC_bx1 = x1; labC_by1 = y1;
        int bw = x1 - x0 + 1, bh = y1 - y0 + 1, g = tmax(5, (int)(sqrtf((float)bw * bh) / 11)), gw = bw / g + 1, gh = bh / g + 1;
        std::vector<float> bl((size_t)gw * gh, -1); std::vector<int> bx((size_t)gw * gh), by((size_t)gw * gh);
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            int i = ((y - y0) / g) * gw + (x - x0) / g; float l = labC_lum(x, y) + lhash(x, y, c.seed) * .02f;
            if (l > bl[i]) { bl[i] = l; bx[i] = x; by[i] = y; }
        }
        struct Cand { float l; int x, y; }; std::vector<Cand> cand;
        for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) {
            float l = bl[j * gw + i]; if (l < 0) continue; bool mx = true;
            for (int dj = -1; dj <= 1; dj++) for (int di = -1; di <= 1; di++) { int ii = i + di, jj = j + dj; if ((di || dj) && ii >= 0 && jj >= 0 && ii < gw && jj < gh && bl[jj * gw + ii] > l) mx = false; }
            cand.push_back({ l + (mx ? 1.f : 0.f), bx[j * gw + i], by[j * gw + i] });
        }
        std::sort(cand.begin(), cand.end(), [](const Cand& a, const Cand& b) { return a.l > b.l; });
        int want = lclampi(5 + (int)(c.str * 12), 3, 20); labC_stN = 0;
        for (auto& k : cand) {
            if (labC_stN >= want) break; bool ok = true;
            for (int s = 0; s < labC_stN; s++) if (fabsf(labC_stX[s] - k.x) + fabsf(labC_stY[s] - k.y) < g * 1.2f) ok = false;
            if (ok) { labC_stX[labC_stN] = (float)k.x; labC_stY[labC_stN] = (float)k.y; labC_stL[labC_stN] = lclampf(k.l > 1 ? k.l - 1 : k.l, 0, 1); labC_stN++; }
        }
        // a minimum spanning tree joins them, in the order it grows
        bool in[24] = {}; in[0] = true; labC_edN = 0;
        for (int e = 1; e < labC_stN; e++) {
            float bd = 1e18f; int ba = 0, bb = 0;
            for (int a = 0; a < labC_stN; a++) if (in[a]) for (int b = 0; b < labC_stN; b++) if (!in[b]) { float d = (labC_stX[a] - labC_stX[b]) * (labC_stX[a] - labC_stX[b]) + (labC_stY[a] - labC_stY[b]) * (labC_stY[a] - labC_stY[b]); if (d < bd) { bd = d; ba = a; bb = b; } }
            in[bb] = true; labC_edA[labC_edN] = ba; labC_edB[labC_edN] = bb; labC_edN++;
        }
    }
    labC_stT += c.dt;
    float s = lclampf(sqrtf((float)(labC_bx1 - labC_bx0) * (labC_by1 - labC_by0)) / 160.f, .7f, 2.5f) * (c.size / 24.f);
    int show = lclampi((int)(labC_stT / .5f * labC_stN) + 1, 0, labC_stN);
    for (; labC_stShown < show; labC_stShown++) labC_star(labC_stX[labC_stShown], labC_stY[labC_stShown], labC_stL[labC_stShown], s);
    if (labC_stT > .5f && labC_edDone < labC_edN) {
        float per = 1.1f / tmax(1, labC_edN), prog = (labC_stT - .5f) / per;
        while (labC_edDone < labC_edN) {
            float target = tmin(1.f, prog - labC_edDone); if (target <= 0) break;
            int a = labC_edA[labC_edDone], b = labC_edB[labC_edDone];
            float dx = labC_stX[b] - labC_stX[a], dy = labC_stY[b] - labC_stY[a], L = sqrtf(dx * dx + dy * dy) + .01f, gap = tmin(L * .3f, 7.f * s), t0 = gap / L, t1 = 1 - gap / L;
            if (t1 > t0) {
                float f0 = t0 + (t1 - t0) * labC_edFrac, f1 = t0 + (t1 - t0) * target;
                if (f1 > f0) lpaintLine(labC_stX[a] + dx * f0, labC_stY[a] + dy * f0, labC_stX[a] + dx * f1, labC_stY[a] + dy * f1, .55f * s, 1.f);
            }
            labC_edFrac = target; if (target >= 1) { labC_edDone++; labC_edFrac = 0; } else break;
        }
    }
    if (labC_stT > 1.8f && !labC_stNamed) {
        labC_stNamed = true; const char* nm = labC_names[c.seed % (sizeof labC_names / sizeof labC_names[0])];
        float sc = tmax(1.f, floorf(s)), w = strlen(nm) * 4 * sc;
        float tx = lclampf(labC_bx0 + 3.f, 0, tmax(0.f, c.W - w - 1)), ty = lclampf(labC_by1 - 5 * sc - 3.f, 0, c.H - 5 * sc - 1);
        ltext(tx, ty, sc, nm, [&](int x, int y) { lpaint(x, y, 1.f); });
        c.done = true;
    }
}

// ================================================================ 20. Kraken ================================================================
struct labC_Tent { float a, curl, len, ph; };
static labC_Tent labC_tn[12]; static int labC_tnN; static float labC_krT, labC_krX, labC_krY, labC_krW;
static void labC_krDraw(LabCtx& c) {
    float grow = labC_ease(tmin(1.f, labC_krT / 2.4f)), wr = .5f + .5f * labC_ease(tmin(1.f, labC_krT / 1.f));
    u32 dark = RGBA(25, 10, 30);
    for (int i = 0; i < labC_tnN; i++) {
        labC_Tent& t = labC_tn[i]; float L = t.len * grow; if (L < 2) continue;
        float th = t.a, x = labC_krX, y = labC_krY; int n = (int)L;
        static float px[2048], py[2048], pa[2048]; n = tmin(n, 2047);
        for (int s = 0; s <= n; s++) {
            float u = (float)s / t.len;
            px[s] = x; py[s] = y; pa[s] = th;
            th += t.curl * (.004f + .09f * powf(u, 2.4f)) + .014f * sinf(labC_krT * 3.5f + s * .07f + t.ph) * (1 - u * .5f);
            x += cosf(th); y += sinf(th);
        }
        auto wAt = [&](int s) { float u = (float)s / tmax(1.f, L); return (labC_krW * powf(1 - u, .85f) + .7f) * wr; };
        for (int s = 0; s <= n; s += 2) labC_sbDot(px[s], py[s], wAt(s) + 1.f, dark, 1);
        for (int s = 0; s <= n; s += 2) labC_spDot(px[s], py[s], wAt(s), 1.f);
        float acc = 0;
        for (int s = 4; s < n - 2; s++) {   // suckers on the inside of the curl
            float w = wAt(s); acc += 1; if (w < 2.2f || acc < w * 1.4f) continue; acc = 0;
            float nx = -sinf(pa[s]) * t.curl, ny = cosf(pa[s]) * t.curl, cx = px[s] + nx * w * .5f, cy = py[s] + ny * w * .5f, r = w * .3f;
            labC_sbDot(cx, cy, r + .7f, dark, .8f); labC_spDot(cx, cy, r, 1.f, true);
        }
    }
    // the head on top: a dome in your paint with two big eyes
    float hw = labC_krW * 2.3f * wr, hh = labC_krW * 2.8f * wr, hy = labC_krY - hh * .45f;
    labC_ell(labC_krX, hy, -labC_PI / 2, hh + 1, hw + 1, [&](int x, int y, float, float) { labC_sb(x, y, dark, 1); });
    labC_ell(labC_krX, hy, -labC_PI / 2, hh, hw, [&](int x, int y, float u, float v) { labC_sp(x, y, 1.f); if (u > .3f && v < 0) labC_sb(x, y, labC_Wh, .25f * (u - .3f)); });
    for (int sd = -1; sd <= 1; sd += 2) {
        float ex = labC_krX + sd * hw * .45f, ey = labC_krY - hh * .15f, er = tmax(1.5f, labC_krW * .55f * wr);
        labC_sbDot(ex, ey, er + .8f, dark, 1); labC_sbDot(ex, ey, er, RGBA(255, 230, 120), 1);
        labC_ell(ex, ey, labC_PI / 2, er * .9f, tmax(.6f, er * .25f), [&](int x, int y, float, float) { labC_sb(x, y, labC_K, 1); });
    }
}
static void labC_krBegin(LabCtx& c) {
    labC_stashBegin(); labC_krT = 0; labC_krX = c.x; labC_krY = c.y; labC_krW = tmax(2.f, c.r * .5f);
    labC_tnN = lclampi(4 + (int)(c.str * 6), 3, 12);
    for (int i = 0; i < labC_tnN; i++) {
        labC_Tent& t = labC_tn[i]; float f = labC_tnN > 1 ? (float)i / (labC_tnN - 1) : .5f;
        t.a = -.35f + f * (labC_PI + .7f) + lrands() * .15f; t.curl = (f < .5f ? -1.f : 1.f) * (lrand() < .2f ? -1.f : 1.f);
        t.len = tmax(20.f, c.size * (3.f + 2.5f * lrand())); t.ph = lrand() * 9;
    }
}
static void labC_krStep(LabCtx& c) {
    labC_unstash(); labC_krT += c.dt;
    labC_krDraw(c);
    if (labC_krT > 3.f) c.done = true;
}

static const LabTool LAB_TOOLS_C[] = {
    { "Ant Trail", "Drag from the nest to where they should go: a column of ants marches along, biting crumbs out of the picture and piling them at the end, leaving footprints in your paint. Strength: how many ants.",
      "O3,10,3,k O7,10,1,k O11,9,2,k l6,11,4,14,k l7,11,7,14,k l8,11,10,14,k l6,9,4,6,k l7,9,7,6,k l8,9,10,6,k l12,7,13,4,k f11,1,4,3,o r11,1,4,3,k d0,15,15,15", LK_LINE, 6.f, labC_antBegin, labC_antStep, labC_unstashEnd, nullptr, 24 },
    { "Termites", "Click to let a colony loose: they chew winding tunnels through the picture, filled with your paint, and turn away from tunnels already eaten. Strength: how many; size: tunnel width.",
      "f0,1,16,14,s r0,1,16,14,B l2,4,7,4,B l7,4,9,7,B l9,7,13,7,B l2,5,7,5,B l7,5,9,8,B l9,8,13,8,B l5,10,5,13,B l6,10,6,13,B l13,7,13,11,B O13,11,1,w p13,12,B", LK_CLICK, 5.f, labC_termBegin, labC_termStep, labC_unstashEnd, "Paint tunnels|Eat holes|Sawdust", 16 },
    { "Snake", "Hold the button and a snake chases your cursor, slithering, its body in your paint with bands of the second colour; it leaves a trail and slithers on alone when you let go.",
      "Q2,13,5,14,8,12,6,9,3,7,4,4,8,3,11,4,k Q2,12,5,13,7,12,5,9,2,7,3,4,7,2,11,3,e O12,4,2,e o12,4,2,k p13,3,k l14,5,15,6,r", LK_HOLD, 3.f, labC_snakeBegin, labC_snakeStep, labC_snakeEnd, "Stays|Slithers off", 12 },
    { "Ivy", "Click to plant ivy: vines creep out and cling to the edges in the picture, sprouting leaves and curly tendrils in your paint. Strength: how hard they hug edges.",
      "Q1,15,3,11,4,7,7,4,11,2,14,1,E E4,9,8,13,e e4,9,8,13,E E1,4,5,8,e e1,4,5,8,E E8,4,12,8,e e8,4,12,8,E E10,0,14,3,e Q13,4,14,6,13,7,E", LK_CLICK, 5.f, labC_ivyBegin, labC_ivyStep, nullptr, "Ivy|Thorny|Flowering", 20 },
    { "Mold", "Click to start a colony: fuzzy mold spreads out in your paint, racing into the dark parts of the picture. Lichen grows on the light parts instead. Size: how far it reaches.",
      "O5,10,4,E O10,6,4,e O11,11,3,E p3,9,k p6,12,k p9,4,k p12,7,k p11,12,k p2,4,E p14,2,e p1,13,E p14,15,E p6,3,e", LK_CLICK, 5.f, labC_moldBegin, labC_moldStep, nullptr, "Mold (dark)|Lichen (light)", 64 },
    { "Frost", "Click and frost crystals grow outward from the spot like ferns on a cold window, in your paint. Size: how far they reach; strength: how many arms.",
      "l8,1,8,15,b l1,8,15,8,b l3,3,13,13,b l13,3,3,13,b l6,2,8,4,c l10,2,8,4,c l6,14,8,12,c l10,14,8,12,c l2,6,4,8,c l2,10,4,8,c l14,6,12,8,c l14,10,12,8,c", LK_CLICK, 4.f, labC_frostBegin, labC_frostStep, nullptr, "Fern|Snowflake|Needles", 120 },
    { "Shatter", "Click to crack the picture like glass: cracks race out from the impact, rings join them, and every shard slips a little. Size: how big; strength: how many cracks.",
      "f1,1,14,14,c r1,1,14,14,k l7,7,1,4,k l7,7,10,1,k l7,7,14,6,k l7,7,13,14,k l7,7,5,14,k l7,7,1,11,k Q4,6,6,3,9,4,11,7,10,10,6,11,4,9,4,6,k", LK_CLICK, 1.5f, labC_shBegin, labC_shStep, nullptr, nullptr, 160 },
    { "Drought", "Drag a box and the ground dries out: it cracks into curling clods, the cracks filled with your paint, drying in from the edges. Size: clod size; strength: how wide the cracks open.",
      "f0,0,16,16,s Q0,5,4,6,7,3,7,0,B Q4,6,5,11,1,12,B Q5,11,10,10,13,13,13,16,B Q7,3,12,5,16,4,B Q12,5,10,10,B l10,10,16,9,B", LK_BOX, 3.f, labC_dryBegin, labC_dryStep, labC_dryEnd, nullptr, 28 },
    { "Wildfire", "Click to start a fire: it spreads through the picture, faster upward and through warm colours, stops at water-blue, and leaves char tinted by your paint with glowing embers. Size: how far it can spread.",
      "t8,0,2,13,14,13,r t8,4,4,13,12,13,o t8,8,6,13,10,13,y P8,0,14,13,2,13,k f2,14,12,2,k", LK_CLICK, 6.f, labC_fireBegin, labC_fireStep, labC_fireEnd, "Char|Burn away|Scorch (paint)", 80 },
    { "Rain", "Hold a raincloud over the picture: drops of your paint fall, land and run down, dragging the colours below with them. Strength: how hard it rains; size: the cloud.",
      "O5,6,4,k O9,5,5,k O12,7,3,k f1,7,14,4,k O5,6,3,w O9,5,4,w O12,7,2,w f2,7,12,3,w l4,12,3,15,b l8,12,7,15,b l12,12,11,15,b", LK_HOLD, 2.5f, labC_rainBegin, labC_rainStep, labC_rainEnd, "Rain|Acid rain", 50 },
    { "Lightning", "Click where it should strike: a forked bolt crackles down from the sky in your paint with a white-hot core, flashes, and scorches the ground. Strength: how many forks.",
      "f0,0,16,16,n P10,0,3,8,7,8,4,15,13,6,9,6,12,0,k F9,4,y F6,11,y", LK_CLICK, 1.f, labC_lightBegin, labC_lightStep, labC_unstashEnd, "Sky to click|Click to ground", 10 },
    { "Fireworks", "Click where it should burst: a rocket climbs from the bottom and explodes into falling sparks that trail your paint (and the second colour). Size: how big the burst.",
      "f0,0,16,16,n l8,8,8,2,r l8,8,14,8,y l8,8,8,14,m l8,8,2,8,e l8,8,12,4,c l8,8,12,12,o l8,8,4,12,p l8,8,4,4,w p8,8,w", LK_CLICK, 3.5f, labC_fwBegin, labC_fwStep, labC_unstashEnd, "Peony|Willow|Ring|Crossette", 120 },
    { "Coral", "Drag a box and coral grows in it from a few seeds (a living reaction-diffusion pattern) in your paint. Variants grow spots, mazes or worms instead. Size: pattern scale.",
      "f0,0,16,16,C Q8,15,8,10,5,7,4,3,p Q8,10,11,7,12,3,p Q5,7,2,5,p Q11,7,14,6,p Q8,12,12,11,14,12,p O4,3,1,p O12,3,1,p O2,5,1,p O14,6,1,p", LK_BOX, 6.f, labC_coralBegin, labC_coralStep, labC_coralEnd, "Coral|Spots|Maze|Worms", 8 },
    { "Slime Mold", "Drag a box: a slime mold explores it and links the bright spots (its food) with a network of veins in your paint. It can also spread out from the middle of the box.",
      "f0,0,16,16,B Q2,3,5,6,8,7,12,4,y Q8,7,8,11,4,13,y Q8,11,13,13,y Q5,6,2,10,y O2,3,1,w O12,4,1,w O4,13,1,w O13,13,1,w O2,10,1,w", LK_BOX, 6.f, labC_slimeBegin, labC_slimeStep, labC_slimeEnd, "Everywhere|From the middle", 24 },
    { "Snail", "Drag a line and a snail slowly crawls along it, leaving a shiny slime trail tinted with your paint that magnifies the picture a little. Its shell is your paint too.",
      "l0,14,5,14,G l0,15,5,15,c f3,11,12,3,s r3,11,12,3,k O8,7,4,o o8,7,4,k Q8,7,9,6,10,7,9,9,7,9,6,7,7,5,k l13,11,14,7,k l14,11,15,8,k", LK_LINE, 6.f, labC_snailBegin, labC_snailStep, labC_snailEnd, nullptr, 22 },
    { "Moths", "Click to release moths: they flutter to the brightest part of the picture, circle it shedding wing dust in your paint, and settle there. Or call them to the click like a lamp.",
      "t7,6,0,1,2,10,s P7,6,0,1,2,10,k t8,6,15,1,13,10,s P8,6,15,1,13,10,k t7,9,3,14,7,13,s P7,9,3,14,7,13,k t8,9,12,14,8,13,s P8,9,12,14,8,13,k f7,4,2,10,B l7,4,5,1,k l8,4,10,1,k p4,6,B p11,6,B", LK_CLICK, 5.f, labC_mothBegin, labC_mothStep, labC_mothEnd, "To the light|To the click", 20 },
    { "Bees", "Click to set a hive down: bees fly dashed paths to the most colourful spots, carrying pollen colour from one flower to the next. Strength: how many bees.",
      "d0,14,6,8 E5,5,12,11,y e5,5,12,11,k l7,5,7,11,k l10,5,10,11,k E5,1,9,5,w e5,1,9,5,k E9,1,13,5,w e9,1,13,5,k p12,8,k", LK_CLICK, 6.f, labC_beeBegin, labC_beeStep, labC_unstashEnd, nullptr, 16 },
    { "Tide", "Drag a box for the beach: the tide washes in and out twice in your paint, wetting the picture and leaving lines of lace in the second colour. Strength: how high it comes.",
      "f0,0,16,16,s f0,9,16,7,b Q0,9,3,7,6,9,9,7,12,9,15,7,w l0,10,15,10,c Q0,5,4,4,8,5,12,4,16,5,w", LK_BOX, 6.f, labC_tideBegin, labC_tideStep, labC_tideEnd, "From below|From above|From the left|From the right", 24 },
    { "Constellation", "Drag a box over the picture: its brightest points become stars joined into a constellation in your paint, and it gets a name. Strength: how many stars.",
      "f0,0,16,16,n l2,12,6,9,c l6,9,10,10,c l10,10,13,4,c l6,9,7,3,c p2,12,w p6,9,w p10,10,w p13,4,w p7,3,w l1,12,3,12,y l2,11,2,13,y l12,4,14,4,y l13,3,13,5,y", LK_BOX, 2.5f, labC_conBegin, labC_conStep, nullptr, nullptr, 24 },
    { "Kraken", "Click and a kraken surfaces: its tentacles writhe out and curl up, in your paint with suckers in the second colour. Size: how big; strength: how many tentacles.",
      "E4,1,12,9,m e4,1,12,9,k O6,5,1,y O10,5,1,y p6,5,k p10,5,k Q5,9,3,12,1,12,1,10,m Q7,9,7,13,5,15,m Q9,9,9,13,11,15,m Q11,9,13,12,15,12,15,10,m", LK_CLICK, 3.f, labC_krBegin, labC_krStep, labC_keepEnd, nullptr, 24 },
};
