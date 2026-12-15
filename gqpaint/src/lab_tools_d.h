#pragma once
// Lab tools, set D: generative mark-making brushes and drawing instruments. See lab.h for the LabTool / LabCtx API.
// Most brushes here draw in "stroke space": every pixel near the stroke gets u (distance along the stroke) and
// v (signed distance across it, + is to the right of the direction of travel), so a pattern written as a function
// of (u, v) bends along any path. labD_field does the bookkeeping: each pixel keeps what it looked like before this
// stroke reached it, the nearest recent dab wins (so overlapping dabs never pile up), and when the stroke comes back
// over itself later it paints over its earlier self like real paint.

// ---------------------------------------------------------------- shared helpers ----------------------------------------------------------------
static const float labD_PI = 3.14159265f, labD_TAU = 6.2831853f;
static inline u32 labD_grey(int v) { return lrgb(v, v, v); }
static inline float labD_cov(float edge) { return lclampf(edge + .5f, 0.f, 1.f); }   // edge = how far inside (px)
static inline float labD_fract(float v) { return v - floorf(v); }
// signed distance from (pu, pv) to the segment a-b (sign = which side of the line)
static inline float labD_sd(float pu, float pv, float au, float av, float bu, float bv) {
    float du = bu - au, dv = bv - av, L2 = du * du + dv * dv, t = L2 > 0 ? lclampf(((pu - au) * du + (pv - av) * dv) / L2, 0.f, 1.f) : 0.f;
    float eu = pu - au - du * t, ev = pv - av - dv * t, d = sqrtf(eu * eu + ev * ev);
    return du * (pv - av) - dv * (pu - au) < 0 ? -d : d;
}
static inline float labD_segT(float pu, float pv, float au, float av, float bu, float bv) {
    float du = bu - au, dv = bv - av, L2 = du * du + dv * dv; return L2 > 0 ? lclampf(((pu - au) * du + (pv - av) * dv) / L2, 0.f, 1.f) : 0.f;
}
// approximate signed distance to an ellipse (negative inside)
static inline float labD_ell(float du, float dv, float a, float b) {
    float e = sqrtf((du / a) * (du / a) + (dv / b) * (dv / b)); if (e < 1e-4f) return -tmin(a, b);
    float gx = du / (a * a), gy = dv / (b * b), g = sqrtf(gx * gx + gy * gy) / e;
    return (e - 1.f) / tmax(g, 1e-4f);
}
// a round tube of the user's paint: o = signed offset from its centre line, hw = half width. Shaded like a wire.
// (shading stays under 1/3 so shader paint underneath survives)
static void labD_tube(int x, int y, float o, float hw, float a = 1.f, bool second = false, float gloss = 1.f) {
    float aa = labD_cov(hw - fabsf(o)) * a; if (aa <= 0) return;
    lpaint(x, y, aa, second);
    float q = lclampf(o / tmax(hw, .5f), -1.f, 1.f);
    float dk = tmax(0.f, fabsf(q) - .25f) / .75f; if (dk > 0) lblend(x, y, labD_grey(0), aa * .32f * dk);
    if (hw >= 1.f && gloss > 0) { float h = 1.f - fabsf(q + .35f) / .4f; if (h > 0) lblend(x, y, labD_grey(255), aa * h * .3f * gloss); }
}
// smoothed direction of travel
static float labD_dx = 1, labD_dy = 0;
static void labD_dirUpd(LabCtx& c, float k = .5f) {
    float dx = c.x - c.px, dy = c.y - c.py, L = sqrtf(dx * dx + dy * dy); if (L < 1e-3f) return;
    labD_dx += (dx / L - labD_dx) * k; labD_dy += (dy / L - labD_dy) * k; float n = sqrtf(labD_dx * labD_dx + labD_dy * labD_dy);
    if (n < 1e-3f) { labD_dx = dx / L; labD_dy = dy / L; } else { labD_dx /= n; labD_dy /= n; }
}
// stamp: f(x, y, lu, lv) for the pixels of a disc, in a frame rotated to (ax, ay) (lu forward, lv to the right)
template<class F> static void labD_stamp(float cx, float cy, float ax, float ay, float rad, F f) {
    ldisc(cx, cy, rad, [&](int x, int y, float) { float dx = x + .5f - cx, dy = y + .5f - cy; f(x, y, dx * ax + dy * ay, -dx * ay + dy * ax); });
}

// ---- the stroke field (see the top comment) ----
struct labD_P { int x, y; float u, v, d; };
struct labD_Tile { float d[4096]; u32 id[4096]; u32 bc[4096], bf[4096]; };
static std::vector<labD_Tile*> labD_tiles; static int labD_tcols = 0; static u32 labD_segId = 0;
static void labD_fFree() { for (auto* t : labD_tiles) delete t; labD_tiles.clear(); labD_segId = 0; }
static void labD_fBegin(LabCtx& c) {
    labD_fFree(); labD_tcols = (c.W + 63) / 64; labD_tiles.assign((size_t)labD_tcols * ((c.H + 63) / 64), nullptr);
    labD_dx = 1; labD_dy = 0;
}
static void labD_fEnd(LabCtx&) { labD_fFree(); }
template<class F> static void labD_field(LabCtx& c, float R, F f, bool rawU = false) {   // rawU: u runs on straight past the stroke's ends
    float dx = c.x - c.px, dy = c.y - c.py, L = sqrtf(dx * dx + dy * dy);
    if (L < 1e-3f || labD_tiles.empty()) return;
    float tx = dx / L, ty = dy / L, s0 = c.dist - L;
    labD_segId++; float sp = tmax(1.f, c.r / 3.f); u32 K = (u32)ceilf(2.f * R / sp) + 3;
    Layer& Ly = *g_act.L; int W = g_doc.w, H = g_doc.h;
    int x0 = tmax(0, (int)floorf(tmin(c.px, c.x) - R)), x1 = tmin(W - 1, (int)ceilf(tmax(c.px, c.x) + R));
    int y0 = tmax(0, (int)floorf(tmin(c.py, c.y) - R)), y1 = tmin(H - 1, (int)ceilf(tmax(c.py, c.y) + R));
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float qx = x + .5f - c.px, qy = y + .5f - c.py, al = qx * tx + qy * ty, t = lclampf(al, 0.f, L), ex = qx - tx * t, ey = qy - ty * t;
        float d = sqrtf(ex * ex + ey * ey); if (d > R) continue;
        float v = tx * qy - ty * qx < 0 ? -d : d;
        labD_Tile*& T = labD_tiles[(size_t)(y >> 6) * labD_tcols + (x >> 6)];
        if (!T) T = new labD_Tile();
        int k = (y & 63) * 64 + (x & 63); size_t i = (size_t)y * W + x;
        if (T->id[k] == 0 || T->id[k] + K < labD_segId) { T->bc[k] = Ly.col[i]; T->bf[k] = Ly.fx[i]; }
        else if (d >= T->d[k]) continue;
        T->d[k] = d; T->id[k] = labD_segId;
        Ly.col[i] = T->bc[k]; Ly.fx[i] = T->bf[k]; ltouch(x, y);
        f(labD_P{ x, y, s0 + (rawU ? al : t), v, d });
    }
}

// ---------------------------------------------------------------- 1. Twist Ribbon ----------------------------------------------------------------
static void labD_ribbonStep(LabCtx& c) {
    float W = c.r, per = c.r * (11.f - 8.f * c.str);
    labD_field(c, W * 1.5f + 2, [&](const labD_P& p) {
        float ph = p.u / per * labD_TAU, cs = cosf(ph);
        if (c.variant == 2) {   // candy: a barber-pole tube in both colours
            float hw = W * .7f, o = p.v; float aa = labD_cov(hw - fabsf(o)); if (aa <= 0) return;
            float st = labD_fract((p.u - o * 1.1f) / (W * 1.4f));
            lpaint(p.x, p.y, aa, st >= .5f);
            float q = o / hw; lblend(p.x, p.y, labD_grey(0), aa * .32f * q * q);
            float h = 1.f - fabsf(q + .4f) / .3f; if (h > 0) lblend(p.x, p.y, labD_grey(255), aa * h * .45f);
            return;
        }
        float off = 0, hw;
        if (c.variant == 1) { off = sinf(p.u / per * labD_PI * .6f) * W * .75f; cs = cosf(ph * .5f); hw = W * .55f * fabsf(cs) + .6f; }
        else hw = W * fabsf(cs) + .6f;
        float o = p.v - off, aa = labD_cov(hw - fabsf(o)); if (aa <= 0) return;
        bool back = cs < 0;
        lpaint(p.x, p.y, aa, back);
        lblend(p.x, p.y, labD_grey(0), aa * .3f * (1.f - fabsf(cs)));                          // darker where it turns away
        float e = hw - fabsf(o); if (e < 1.3f) lblend(p.x, p.y, labD_grey(0), aa * .5f * (1.f - e / 1.3f));   // edges
        float hpos = sinf(ph) * .45f * hw, hd = fabsf(o - hpos) / (hw * .22f + .6f);                      // sheen
        if (hd < 1) lblend(p.x, p.y, labD_grey(255), aa * (1 - hd) * .32f * fabsf(cs));
    });
}

// ---------------------------------------------------------------- 2. Bristle Brush ----------------------------------------------------------------
static const int labD_NB = 48;
static float labD_bOx[labD_NB], labD_bOy[labD_NB], labD_bX[labD_NB], labD_bY[labD_NB], labD_bInk[labD_NB], labD_bK[labD_NB], labD_bTh[labD_NB], labD_bDec[labD_NB];
static int labD_bN = 0;
static void labD_bristleBegin(LabCtx& c) {
    labD_bN = 12 + (int)(c.str * 36); if (labD_bN > labD_NB) labD_bN = labD_NB;
    labD_dx = 1; labD_dy = 0;
    for (int i = 0; i < labD_bN; i++) {
        float a = lrand() * labD_TAU, r = sqrtf(lrand());
        labD_bOx[i] = cosf(a) * r; labD_bOy[i] = sinf(a) * r;
        if (c.variant == 1 || c.variant == 3) { labD_bOx[i] = 0; labD_bOy[i] = (i + .5f) / labD_bN * 2.f - 1.f + lrands() * .03f; }
        labD_bInk[i] = c.variant == 2 ? .35f + lrand() * .5f : .8f + lrand() * .5f;
        labD_bK[i] = .3f + lrand() * .55f; labD_bTh[i] = .45f + lrand() * .5f;
        labD_bDec[i] = (c.variant == 2 ? 1.7f : 1.f) * (.6f + lrand() * .8f);
        labD_bX[i] = c.x; labD_bY[i] = c.y;
    }
}
static void labD_bristleStep(LabCtx& c) {
    labD_dirUpd(c, .35f);
    float nx = -labD_dy, ny = labD_dx;
    for (int i = 0; i < labD_bN; i++) {
        float tx, ty;
        if (c.variant == 1 || c.variant == 3) { tx = c.x + nx * labD_bOy[i] * c.r; ty = c.y + ny * labD_bOy[i] * c.r; }
        else { tx = c.x + labD_bOx[i] * c.r; ty = c.y + labD_bOy[i] * c.r; }
        float wob = c.r * .12f; tx += (lnoise(c.dist * .05f, i * 7.f, c.seed) - .5f) * wob; ty += (lnoise(i * 7.f, c.dist * .05f, c.seed + 3) - .5f) * wob;
        if (c.step == 0) { labD_bX[i] = tx; labD_bY[i] = ty; continue; }
        float k = c.variant == 1 || c.variant == 3 ? .85f : labD_bK[i];
        float ox = labD_bX[i], oy = labD_bY[i]; labD_bX[i] += (tx - ox) * k; labD_bY[i] += (ty - oy) * k;
        float sl = sqrtf((labD_bX[i] - ox) * (labD_bX[i] - ox) + (labD_bY[i] - oy) * (labD_bY[i] - oy));
        float ink = labD_bInk[i]; labD_bInk[i] -= sl * labD_bDec[i] / (c.r * 25.f + 60.f);
        if (ink <= 0) continue;
        if (ink < .45f && lhash(i, c.step, c.seed) > ink * 2.2f) continue;   // dry: skips
        bool sec = c.variant == 3 && labD_bOy[i] > lrands() * .25f;
        lpaintLine(ox, oy, labD_bX[i], labD_bY[i], labD_bTh[i], lclampf(ink, 0, 1) * .9f, sec);
    }
}

// ---------------------------------------------------------------- 3. Chain ----------------------------------------------------------------
static float labD_aX, labD_aY; static int labD_aK;
static void labD_chordBegin(LabCtx& c) { labD_aX = c.x; labD_aY = c.y; labD_aK = 0; labD_dx = 1; labD_dy = 0; }
// walk the stroke in straight chords of length P; f(ax, ay, bx, by, k) for each one
template<class F> static void labD_chords(LabCtx& c, float P, F f) {
    for (int guard = 0; guard < 64; guard++) {
        float dx = c.x - labD_aX, dy = c.y - labD_aY, L = sqrtf(dx * dx + dy * dy); if (L < P) return;
        float bx = labD_aX + dx / L * P, by = labD_aY + dy / L * P;
        f(labD_aX, labD_aY, bx, by, labD_aK); labD_aX = bx; labD_aY = by; labD_aK++;
    }
}
static void labD_chainStep(LabCtx& c) {
    float t = tmax(1.f, c.r * .13f), P = c.r * 1.25f + t * 2;
    labD_chords(c, P, [&](float ax, float ay, float bx, float by, int k) {
        float ux = (bx - ax) / P, uy = (by - ay) / P, mx = (ax + bx) * .5f, my = (ay + by) * .5f;
        float ea = P * .5f + t * 1.3f, eb = c.r * .42f;
        if ((k & 1) == 0) {   // a flat link: an oval ring
            labD_stamp(mx, my, ux, uy, ea + t + 2, [&](int x, int y, float lu, float lv) {
                float o = labD_ell(lu, lv, ea, eb); if (fabsf(o) > t + 1) return;
                lblend(x, y, labD_grey(0), labD_cov(t + 1.2f - fabsf(o - .8f)) * .25f);   // a little shadow
                labD_tube(x, y, -o, t);
            });
        } else {              // a link seen side-on: a bar with a dark slot
            labD_stamp(mx, my, ux, uy, ea + t + 2, [&](int x, int y, float lu, float lv) {
                float o = labD_sd(lu, lv, -ea + t, 0, ea - t, 0); if (fabsf(o) > t * 1.25f + 1) return;
                labD_tube(x, y, o, t * 1.25f);
                float s = labD_sd(lu, lv, -ea + t * 2.5f, 0, ea - t * 2.5f, 0);
                if (fabsf(lu) < ea - t * 2.2f) lblend(x, y, labD_grey(0), labD_cov(.45f - fabsf(s)) * .3f);
            });
        }
    });
}

// ---------------------------------------------------------------- 4. Sewing Machine ----------------------------------------------------------------
static void labD_thread(int x, int y, float o, float hw, float along) {
    labD_tube(x, y, o, hw);
    if (hw >= .9f && labD_fract((along + o * 1.2f) / (hw * 2.6f)) < .3f) lblend(x, y, labD_grey(0), labD_cov(hw - fabsf(o)) * .18f);   // the twist
}
static void labD_sewStep(LabCtx& c) {
    float P = tmax(4.f, c.r * (1.3f - .7f * c.str)), hw = tmax(.7f, c.r * .11f), A = c.r * .6f;
    labD_field(c, A + hw + 2, [&](const labD_P& p) {
        if (p.u <= 0) return;   // nothing behind the first stitch
        int k0 = (int)floorf(p.u / P);
        float best = 1e9f, hole = 1e9f; if (c.variant == 2) { P = tmax(P, A * 1.6f); k0 = (int)floorf(p.u / P); }
        auto seg = [&](float au, float av, float bu, float bv) {
            float o = labD_sd(p.u, p.v, au, av, bu, bv); if (fabsf(o) < fabsf(best)) best = o;
            hole = tmin(hole, tmin(hypotf(p.u - au, p.v - av), hypotf(p.u - bu, p.v - bv)));
        };
        if (c.variant == 0) {        // running stitch
            for (int k = k0 - 1; k <= k0 + 1; k++) seg(k * P + P * .12f, 0, k * P + P * .7f, 0);
        } else if (c.variant == 1) { // zigzag
            float Q = P * .5f; int j0 = (int)floorf(p.u / Q);
            for (int k = j0 - 1; k <= j0 + 1; k++) { float s = (k & 1) ? -1.f : 1.f; seg(k * Q, s * A, (k + 1) * Q, -s * A); }
        } else if (c.variant == 2) { // cross stitch: the top thread wins
            for (int k = k0 - 1; k <= k0 + 1; k++) {
                float m = P * .16f, a0 = k * P + m, a1 = (k + 1) * P - m, hA = A * .85f;
                float o1 = labD_sd(p.u, p.v, a0, -hA, a1, hA), o2 = labD_sd(p.u, p.v, a0, hA, a1, -hA);
                if (fabsf(o1) < hw + 1 && fabsf(o2) >= hw) { if (fabsf(o1) < fabsf(best)) best = o1; }
                if (fabsf(o2) < hw + 1) { if (fabsf(o2) < fabsf(best) || fabsf(o1) < hw + 1) best = o2; }
                float hs[4][2] = { { a0, -hA }, { a1, hA }, { a0, hA }, { a1, -hA } };
                for (auto& h : hs) hole = tmin(hole, hypotf(p.u - h[0], p.v - h[1]));
            }
        } else {                     // blanket stitch along an edge
            seg(p.u - P, A, p.u + P, A);
            for (int k = k0 - 1; k <= k0 + 1; k++) seg(k * P, A, k * P, -A);
        }
        if (hole < hw * 1.3f) lblend(p.x, p.y, labD_grey(0), labD_cov(hw * 1.1f - hole) * .3f);   // needle holes
        if (fabsf(best) < hw + 1) labD_thread(p.x, p.y, best, hw, p.u);
    });
}

// ---------------------------------------------------------------- 5. Zipper ----------------------------------------------------------------
static float labD_lastX, labD_lastY, labD_lastR;
static void labD_zipStep(LabCtx& c) {
    labD_dirUpd(c, .4f); labD_lastX = c.x; labD_lastY = c.y; labD_lastR = c.r;
    float W = c.r, p = tmax(3.f, W * .42f);
    labD_field(c, W + 1.5f, [&](const labD_P& q) {
        float av = fabsf(q.v), aa = labD_cov(W - av); if (aa <= 0) return;
        lpaint(q.x, q.y, aa, true);                                                         // the tape (other colour)
        lblend(q.x, q.y, labD_grey(0), aa * (((q.x + q.y) & 1) ? .07f : .02f));               // weave
        if (fabsf(av - W * .82f) < .6f && labD_fract(q.u / tmax(3.f, W * .45f)) < .55f) lblend(q.x, q.y, labD_grey(0), .35f);   // stitching
        lblend(q.x, q.y, labD_grey(0), labD_cov(.8f - fabsf(av - W + .5f)) * .3f);
        int k0 = (int)floorf(q.u / p);
        for (int k = k0 - 1; k <= k0 + 1; k++) {
            float s = (k & 1) ? 1.f : -1.f, lo = -s * W * .12f, hi = s * W * .56f, vc = (lo + hi) * .5f, hh = fabsf(hi - lo) * .5f;
            float hwU = p * .47f, rr = tmin(hwU, hh) * .55f;
            float du = fabsf(q.u - k * p) - (hwU - rr), dv = fabsf(q.v - vc) - (hh - rr);
            float sd = sqrtf(tmax(du, 0.f) * tmax(du, 0.f) + tmax(dv, 0.f) * tmax(dv, 0.f)) + tmin(tmax(du, dv), 0.f) - rr;
            if (sd > .5f) continue;
            float a = labD_cov(-sd); lpaint(q.x, q.y, a);
            float rel = (q.u - k * p) / hwU;
            lblend(q.x, q.y, labD_grey(0), a * (sd > -1.f ? .32f : .1f * fabsf(rel)));
            if (rel < -.1f && rel > -.6f && sd < -1.f) lblend(q.x, q.y, labD_grey(255), a * .3f);
        }
    });
}
static void labD_zipEnd(LabCtx& c) {
    if (c.dist > c.r * 1.5f) {   // the slider and its pull tab at the end of the stroke
        float W = labD_lastR, ax = labD_dx, ay = labD_dy, cx = labD_lastX - ax * W * .5f, cy = labD_lastY - ay * W * .5f;
        labD_stamp(cx, cy, ax, ay, W * 2.6f, [&](int x, int y, float lu, float lv) {
            // body: a rounded trapezoid, narrower at the back
            float hwid = W * (1.05f - .25f * lclampf((-lu + W * .7f) / (W * 1.4f), 0.f, 1.f));
            float dB = tmax(fabsf(lu) - W * .7f, fabsf(lv) - hwid);
            if (dB < .5f) { float a = labD_cov(-dB); labD_tube(x, y, lv / hwid * W * .6f, W * .6f, a); lblend(x, y, labD_grey(0), labD_cov(1.f - fabsf(dB + .5f)) * .4f); }
            // pull tab hanging back from the body
            float o = labD_sd(lu, lv, -W * .2f, 0, -W * 2.1f, 0), hwT = W * .32f;
            if (fabsf(o) < hwT + .5f && lu < -W * .4f) {
                float hole = labD_sd(lu, lv, -W * 1.4f, 0, -W * 1.9f, 0);
                if (fabsf(hole) > W * .12f) labD_tube(x, y, o, hwT);
                else lblend(x, y, labD_grey(0), .3f);
            }
        });
    }
    labD_fEnd(c);
}

// ---------------------------------------------------------------- 6. Tracks ----------------------------------------------------------------
static void labD_trackStep(LabCtx& c) {
    float W = c.r, op = .55f + .45f * c.str;
    labD_field(c, W + 1.5f, [&](const labD_P& p) {
        float grain = .78f + .22f * lhash(p.x, p.y, c.seed);
        if (c.variant == 0 || c.variant == 1) {   // car / tractor: two tyres
            bool tr = c.variant == 1; float cen = W * (tr ? .58f : .62f), hw = W * (tr ? .38f : .3f);
            float side = p.v < 0 ? -1.f : 1.f, ov = p.v - side * cen;
            float edge = hw + (lnoise(p.u * .3f, side, c.seed) - .5f) * 1.2f - fabsf(ov); if (edge < -.5f) return;
            float a = labD_cov(edge), per = W * (tr ? .75f : .42f);
            float f = labD_fract((p.u + fabsf(ov) * (tr ? 1.3f : .9f) + (tr && ov > 0 ? per * .5f : 0)) / per);
            bool lug = tr ? f < .32f : (f < .5f && fabsf(ov) > hw * .12f);
            lpaint(p.x, p.y, a * op * grain * (lug ? 1.f : tr ? .22f : .4f));
        } else if (c.variant == 2) {               // bike: one knobbly wobbly line
            float cen = sinf(p.u / (W * 7.f)) * W * .35f, hw = tmax(1.5f, W * .16f), ov = p.v - cen;
            float a = labD_cov(hw - fabsf(ov)); if (a <= 0) return;
            float per = tmax(2.5f, W * .25f), du = labD_fract(p.u / per) - .5f;
            bool knob = fabsf(du) < .3f && (((int)floorf(p.u / per) & 1) ? ov > 0 : ov <= 0);
            lpaint(p.x, p.y, a * op * grain * (knob ? 1.f : .45f));
        } else {                                   // train: sleepers and two rails
            float per = W * .8f, du = labD_fract(p.u / per) - .5f, rail = W * .58f, rw = tmax(.9f, W * .1f);
            float sl = labD_cov(tmin(per * .2f - fabsf(du) * per, W * .95f - fabsf(p.v)));
            if (lhash(p.x, p.y, c.seed + 9) < .25f) lpaint(p.x, p.y, .25f * op);   // ballast
            if (sl > 0) { lpaint(p.x, p.y, sl * .55f * op); if (labD_fract((p.v + lnoise(p.u, p.v * .1f, c.seed) * 3.f) / 2.3f) < .3f) lblend(p.x, p.y, labD_grey(0), sl * .15f); }
            float o = fabsf(p.v) - rail; if (fabsf(o) < rw + .5f) labD_tube(p.x, p.y, p.v < 0 ? -o : o, rw, op);
        }
    });
}

// ---------------------------------------------------------------- 7. Footprints ----------------------------------------------------------------
static inline float labD_ellCov(float du, float dv, float a, float b) { return labD_cov(-labD_ell(du, dv, a, b)); }
static void labD_footStep(LabCtx& c) {
    float fl = c.r * 1.5f, P = c.r * (c.variant == 2 ? 1.9f : 2.3f);
    labD_chords(c, P, [&](float ax, float ay, float bx, float by, int k) {
        float ux = (bx - ax) / P, uy = (by - ay) / P, side = (k & 1) ? 1.f : -1.f;
        float toe = side * .12f, ca = cosf(toe), sa = sinf(toe), fx = ux * ca - uy * sa, fy = ux * sa + uy * ca;   // toes point a bit outwards
        float cx = (ax + bx) * .5f - uy * side * c.r * .55f, cy = (ay + by) * .5f + ux * side * c.r * .55f;
        labD_stamp(cx, cy, fx, fy, fl * .75f + 2, [&](int x, int y, float lu, float lv0) {
            float lv = lv0 * side;   // + = the outer side of this foot
            float a = 0;
            if (c.variant == 0) {        // bare foot
                a = tmax(a, labD_ellCov(lu + fl * .3f, lv - fl * .01f, fl * .19f, fl * .16f));
                a = tmax(a, labD_ellCov(lu - fl * .12f, lv - fl * .01f, fl * .21f, fl * .2f));
                a = tmax(a, labD_ellCov(lu + fl * .06f, lv - fl * .08f, fl * .3f, fl * .1f));
                static const float T[5][3] = { { .43f, -.13f, .085f }, { .41f, -.01f, .06f }, { .37f, .07f, .053f }, { .32f, .14f, .047f }, { .26f, .2f, .042f } };
                for (auto& t : T) a = tmax(a, labD_ellCov(lu - fl * t[0], lv - fl * t[1], fl * t[2] * 1.15f, fl * t[2]));
            } else if (c.variant == 1) { // boot with tread
                float s = tmax(labD_ellCov(lu - fl * .12f, lv, fl * .3f, fl * .19f), labD_ellCov(lu + fl * .02f, lv - fl * .03f, fl * .22f, fl * .16f));
                float h = labD_ellCov(lu + fl * .33f, lv, fl * .14f, fl * .155f);
                if (lu < -fl * .17f) s = 0;
                a = tmax(s, h);
                float g = labD_fract(lu / (fl * .1f) + (lv > 0 ? .5f : 0)); if (g < .35f && a > .9f && fabsf(lv) > fl * .025f) a *= .15f;
            } else if (c.variant == 2) { // bird
                const float L = fl * .48f, th = tmax(.7f, fl * .045f);
                float angs[3] = { -.6f, 0.f, .6f };
                for (float an : angs) a = tmax(a, labD_cov(th - fabsf(labD_sd(lu, lv, -fl * .05f, 0, -fl * .05f + cosf(an) * L, sinf(an) * L))));
                a = tmax(a, labD_cov(th - fabsf(labD_sd(lu, lv, -fl * .05f, 0, -fl * .3f, 0))));
            } else {                     // paw
                a = tmax(a, labD_ellCov(lu + fl * .12f, lv, fl * .17f, fl * .21f));
                a = tmax(a, labD_ellCov(lu + fl * .22f, lv - fl * .1f, fl * .09f, fl * .11f));
                a = tmax(a, labD_ellCov(lu + fl * .22f, lv + fl * .1f, fl * .09f, fl * .11f));
                static const float T[4][2] = { { .13f, -.23f }, { .26f, -.085f }, { .26f, .085f }, { .13f, .23f } };
                for (auto& t : T) a = tmax(a, labD_ellCov(lu - fl * t[0], lv - fl * t[1], fl * .1f, fl * .08f));
            }
            if (a > 0) lpaint(x, y, a * (.72f + .28f * lhash(x, y, c.seed)) * (.6f + .4f * c.str));
        });
    });
}

// ---------------------------------------------------------------- 8. Web Shading (after mr.doob's harmony) ----------------------------------------------------------------
static std::vector<float> labD_pts;
static void labD_webBegin(LabCtx&) { labD_pts.clear(); labD_pts.reserve(8192); }
static void labD_webStep(LabCtx& c) {
    float thr = c.r * 6.f, thr2 = thr * thr;
    int n = (int)labD_pts.size() / 2;
    if (n > 0) lpaintLine(labD_pts[n * 2 - 2], labD_pts[n * 2 - 1], c.x, c.y, .5f, .9f);
    int drawn = 0, cap = 40 + (int)(c.str * 80);
    for (int i = n - 1; i >= 0 && drawn < cap; i--) {
        float px = labD_pts[i * 2], py = labD_pts[i * 2 + 1], dx = px - c.x, dy = py - c.y, d2 = dx * dx + dy * dy;
        if (d2 >= thr2 || d2 < 1) continue;
        float k = d2 / thr2;
        if (c.variant == 0) {        // sketchy
            if (lrand() > 1.f - k) continue;
            lpaintLine(c.x + dx * .3f, c.y + dy * .3f, px - dx * .3f, py - dy * .3f, .4f, .16f + .2f * c.str);
        } else if (c.variant == 1) { // web: every neighbour
            lpaintLine(c.x, c.y, px, py, .4f, .08f + .12f * c.str);
        } else if (c.variant == 2) { // fur
            if (lrand() > 1.f - k) continue;
            lpaintLine(c.x + dx * .5f, c.y + dy * .5f, c.x - dx * .5f, c.y - dy * .5f, .4f, .14f + .2f * c.str);
        } else {                     // shaded: nearer = darker
            lpaintLine(c.x, c.y, px, py, .4f, (1.f - k) * (.12f + .18f * c.str));
        }
        drawn++;
    }
    if (labD_pts.size() < 200000) { labD_pts.push_back(c.x); labD_pts.push_back(c.y); }
}

// ---------------------------------------------------------------- 9. Spirograph ----------------------------------------------------------------
struct labD_Spiro { float rg, d, sc, tot; bool outside, second; };
static labD_Spiro labD_sp[2]; static int labD_spN = 0; static float labD_spDone = 0, labD_spCx, labD_spCy;
static int labD_gcd(int a, int b) { while (b) { int t = a % b; a = b; b = t; } return a; }
static void labD_spPt(const labD_Spiro& s, float th, float& x, float& y) {
    float rg = s.rg;
    if (!s.outside) { float k = (1 - rg) / rg; x = (1 - rg) * cosf(th) + s.d * cosf(k * th); y = (1 - rg) * sinf(th) - s.d * sinf(k * th); }
    else { float k = (1 + rg) / rg; x = (1 + rg) * cosf(th) - s.d * cosf(k * th); y = (1 + rg) * sinf(th) - s.d * sinf(k * th); }
    x = labD_spCx + x * s.sc; y = labD_spCy + y * s.sc;
}
static void labD_spiroBegin(LabCtx& c) {
    static const int G[] = { 84, 80, 66, 64, 63, 60, 56, 54, 52, 45, 42, 40, 32, 30, 28 };   // on a 144-tooth ring
    const int RT = 144; labD_spCx = c.x; labD_spCy = c.y; labD_spDone = 0;
    labD_spN = c.variant == 2 ? 2 : 1;
    for (int i = 0; i < labD_spN; i++) {
        labD_Spiro& s = labD_sp[i];
        int g = G[lrandi(15)]; s.outside = c.variant == 1 || (c.variant == 3 && lrand() < .4f);
        if (c.variant == 2 && i == 1) { g = G[lrandi(6) + 9]; s.outside = false; }
        if (s.outside) g = tmin(g, 45);
        s.rg = (float)g / RT; s.d = s.rg * (.5f + .9f * c.str) * (c.variant == 3 ? .6f + lrand() * .7f : 1.f);
        s.tot = labD_TAU * (float)(g / labD_gcd(RT, g));
        float ext = s.outside ? 1 + 2 * s.rg : (1 - s.rg) + s.d; s.sc = c.r / ext * (i == 1 ? .62f : 1.f);
        s.second = i == 1;
    }
}
static void labD_spiroDraw(float upto) {   // upto 0..1 of the whole drawing
    for (int i = 0; i < labD_spN; i++) {
        const labD_Spiro& s = labD_sp[i]; float t0 = labD_spDone * s.tot, t1 = upto * s.tot;
        float spd = s.sc * ((s.outside ? 1 + s.rg : 1 - s.rg) + s.d * (s.outside ? (1 + s.rg) / s.rg : (1 - s.rg) / s.rg));   // max px per radian
        float dth = 1.2f / tmax(spd, 1.f);
        float px, py; labD_spPt(s, t0, px, py);
        for (float th = t0 + dth; th <= t1 + dth * .5f; th += dth) { float x, y; labD_spPt(s, tmin(th, t1), x, y); lpaintLine(px, py, x, y, .55f, 1.f, s.second); px = x; py = y; }
    }
    labD_spDone = upto;
}
static void labD_spiroStep(LabCtx& c) { if (!c.held) { float f = tmin(1.f, c.t / 2.2f); labD_spiroDraw(f); if (f >= 1) c.done = true; } }
static void labD_spiroEnd(LabCtx&) { if (labD_spDone < 1) labD_spiroDraw(1); }

// ---------------------------------------------------------------- 10. String Art ----------------------------------------------------------------
static bool labD_saPend = false; static float labD_saA[4];
static void labD_nail(float x, float y, float r) {
    lblendDot(x + .6f, y + .6f, r, labD_grey(0), .3f); lblendDot(x, y, r, labD_grey(150), 1.f); lblendDot(x - r * .3f, y - r * .3f, r * .45f, labD_grey(235), .9f);
}
static void labD_stringStep(LabCtx& c) {
    float dx = c.x - c.sx, dy = c.y - c.sy, L = sqrtf(dx * dx + dy * dy); if (L < 4) return;
    float spc = 10.f - 7.f * c.str, nr = tmax(1.f, c.r * .08f), th = .45f, al = .7f;
    if (c.variant == 3) {   // two drags: nails, then strings between the two rows
        int n = lclampi((int)(L / spc), 3, 200);
        if (!labD_saPend) {
            for (int i = 0; i <= n; i++) { float t = (float)i / n; labD_nail(c.sx + dx * t, c.sy + dy * t, nr); }
            labD_saA[0] = c.sx; labD_saA[1] = c.sy; labD_saA[2] = c.x; labD_saA[3] = c.y; labD_saPend = true; return;
        }
        float La = hypotf(labD_saA[2] - labD_saA[0], labD_saA[3] - labD_saA[1]); n = lclampi((int)(tmax(L, La) / spc), 3, 200);
        for (int i = 0; i <= n; i++) {
            float t = (float)i / n, ax = labD_saA[0] + (labD_saA[2] - labD_saA[0]) * t, ay = labD_saA[1] + (labD_saA[3] - labD_saA[1]) * t;
            lpaintLine(ax, ay, c.sx + dx * (1 - t), c.sy + dy * (1 - t), th, al);
        }
        for (int i = 0; i <= n; i++) { float t = (float)i / n; labD_nail(c.sx + dx * t, c.sy + dy * t, nr); labD_nail(labD_saA[0] + (labD_saA[2] - labD_saA[0]) * t, labD_saA[1] + (labD_saA[3] - labD_saA[1]) * t, nr); }
        labD_saPend = false; return;
    }
    float cx = (c.sx + c.x) * .5f, cy = (c.sy + c.y) * .5f, R = L * .5f, a0 = atan2f(dy, dx) + labD_PI;
    int n = lclampi((int)(labD_TAU * R / spc), 24, 360);
    auto P = [&](int i, float& x, float& y) { float a = a0 + labD_TAU * (i % n) / n; x = cx + cosf(a) * R; y = cy + sinf(a) * R; };
    for (int i = 0; i < n; i++) {
        int j = c.variant == 0 ? i * 2 : c.variant == 1 ? i * 3 : i + (n * 3) / 8;
        float x0, y0, x1, y1; P(i, x0, y0); P(j % n, x1, y1);
        lpaintLine(x0, y0, x1, y1, th, al, c.variant == 2 && (i & 1));
    }
    for (int i = 0; i < n; i++) { float x, y; P(i, x, y); labD_nail(x, y, nr); }
}

// ---------------------------------------------------------------- 11. Barbed Wire ----------------------------------------------------------------
static void labD_barbStep(LabCtx& c) {
    float t = tmax(.8f, c.r * .1f), A = tmax(1.5f, c.r * .17f), Ph = tmax(6.f, c.r * 1.1f), P = c.r * (4.5f - 2.5f * c.str), bl = c.r * .92f;
    labD_field(c, c.r + 1.5f, [&](const labD_P& p) {
        float ph = p.u / Ph * labD_TAU, y1 = A * sinf(ph), z1 = cosf(ph), sl = A * labD_TAU / Ph * cosf(ph), nrm = sqrtf(1 + sl * sl);
        float o1 = (p.v - y1) / nrm, o2 = (p.v + y1) / nrm;
        float oB = z1 > 0 ? o2 : o1, oF = z1 > 0 ? o1 : o2;
        if (fabsf(oB) < t + .5f) { labD_tube(p.x, p.y, oB, t); lblend(p.x, p.y, labD_grey(0), labD_cov(t - fabsf(oB)) * .2f); }
        if (fabsf(oF) < t + .5f) labD_tube(p.x, p.y, oF, t);
        // barbs: two sharp wires crossing the strands, wrapped twice
        int k = (int)floorf(p.u / P); float ub = (k + .5f) * P, du = p.u - ub;
        if (fabsf(du) < c.r) {
            float bw = c.r * .32f;
            for (int s = 0; s < 2; s++) {
                float sg = s ? -1.f : 1.f, tt = labD_segT(du, p.v, -bw, -bl * sg, bw, bl * sg);
                float o = labD_sd(du, p.v, -bw, -bl * sg, bw, bl * sg), hw = t * (1.05f - .85f * fabsf(tt * 2 - 1));
                if (fabsf(o) < hw + .5f) labD_tube(p.x, p.y, o, hw);
            }
            for (int w = -1; w <= 1; w += 2) { float o = du - w * t * 1.3f; if (fabsf(p.v) < A + t * 1.8f && fabsf(o) < t * .9f + .5f) labD_tube(p.x, p.y, o, t * .9f); }
        }
    });
}

// ---------------------------------------------------------------- 12. Neon Tube ----------------------------------------------------------------
static void labD_neonStep(LabCtx& c) {
    float R = c.r, hw = tmax(1.2f, c.r * .16f);
    labD_field(c, R, [&](const labD_P& p) {
        if (c.variant == 1) lblend(p.x, p.y, labD_grey(10), .8f * sqrtf(lclampf(1.f - p.d / R, 0.f, 1.f)) + .1f);   // a dark wall behind it
        int nt = c.variant == 2 ? 2 : 1;
        for (int k = 0; k < nt; k++) {
            float off = nt == 2 ? (k ? 1.f : -1.f) * hw * 2.2f : 0.f, d = fabsf(p.v - off);
            u32 col = k ? c.c2 : c.c1, glow = lmix(col, labD_grey(255), .25f);
            float g = expf(-(d / (R * .42f)) * (d / (R * .42f))) * (.45f + .45f * c.str) + .18f * (1.f - d / R) * c.str;
            if (g > 0) lblend(p.x, p.y, glow, lclampf(g, 0.f, 1.f));
        }
        for (int k = 0; k < nt; k++) {
            float off = nt == 2 ? (k ? 1.f : -1.f) * hw * 2.2f : 0.f, d = fabsf(p.v - off);
            float aa = labD_cov(hw - d); if (aa <= 0) continue;
            lpaint(p.x, p.y, aa, k == 1);
            lblend(p.x, p.y, labD_grey(255), aa * .85f * lclampf(1.f - d / (hw * .7f), 0.f, 1.f));
        }
    });
}

// ---------------------------------------------------------------- 13. Sumi Ink ----------------------------------------------------------------
static float labD_inkT, labD_inkD, labD_inkSpd, labD_inkW0;
static void labD_inkBegin(LabCtx& c) { labD_fBegin(c); labD_inkT = 0; labD_inkD = 0; labD_inkSpd = 0; labD_inkW0 = -1; }
static void labD_inkStep(LabCtx& c) {
    if (c.t > labD_inkT + 1e-4f) { float s = (c.dist - labD_inkD) / (c.t - labD_inkT); labD_inkSpd += (s - labD_inkSpd) * .35f; labD_inkT = c.t; labD_inkD = c.dist; }
    float w1 = c.r * lclampf(1.25f - labD_inkSpd / 900.f, .3f, 1.15f) * lclampf(.45f + c.dist / (c.r * 3.f), 0.f, 1.f);
    if (labD_inkW0 < 0) labD_inkW0 = w1;
    float w0 = labD_inkW0; labD_inkW0 = w1;
    float L = hypotf(c.x - c.px, c.y - c.py), s0 = c.dist - L;
    float Ldry = c.r * (c.variant == 1 ? 13.f : 26.f) * (.4f + c.str * 1.6f);
    labD_field(c, tmax(w0, w1) * (c.variant == 2 ? 1.6f : 1.f) + 1.5f, [&](const labD_P& p) {
        float t = L > 0 ? lclampf((p.u - s0) / L, 0.f, 1.f) : 1.f, w = w0 + (w1 - w0) * t;
        float ink = lclampf(1.15f - p.u / Ldry, 0.f, 1.f), vn = p.v / tmax(w, .5f);
        float rough = .9f + .12f * (lnoise(p.u * .35f, vn * 2.f, c.seed) - .5f) * 2.f;
        float edge = (rough - fabsf(vn)) * w;
        if (c.variant == 2) {   // wet: the ink bleeds into the paper
            float bl = (1.55f - fabsf(vn)) * w * (.6f + .5f * lfbm(p.x * .15f, p.y * .15f, c.seed));
            if (bl > 0) lpaint(p.x, p.y, lclampf(bl / (w * .5f), 0.f, 1.f) * .28f);
        }
        float a = labD_cov(edge); if (a <= 0) return;
        float streak = lnoise(vn * 7.f, p.u * .012f, c.seed + 5) * .7f + lnoise(vn * 19.f, p.u * .03f, c.seed + 6) * .3f;
        float dry = (1.f - ink) * 1.25f;
        if (streak < dry) a *= lclampf((streak - dry) * 6.f + 1.f, 0.f, 1.f);
        lpaint(p.x, p.y, a * (.82f + .18f * ink));
    });
}

// ---------------------------------------------------------------- 14. Ballpoint Scribble ----------------------------------------------------------------
static void labD_pen(float& lx, float& ly, bool& down, float x, float y, float a) {
    if (down) lpaintLine(lx, ly, x, y, .55f, a);
    lx = x; ly = y; down = true;
}
static void labD_zigzag(LabCtx& c, float x0, float y0, float x1, float y1, float ang, float sp, float bowK, float jitA) {
    float ax = cosf(ang), ay = sinf(ang), nx = -ay, ny = ax, cx = (x0 + x1) * .5f, cy = (y0 + y1) * .5f;
    float hx = (x1 - x0) * .5f, hy = (y1 - y0) * .5f, ext = fabsf(nx) * hx + fabsf(ny) * hy;
    int nl = (int)(2 * ext / sp); float lx = 0, ly = 0; bool down = false, fw = true; float s = 0;
    for (int k = 0; k <= nl; k++) {
        float o = -ext + (k + .5f) * sp + lrands() * sp * jitA, ox = cx + nx * o, oy = cy + ny * o;
        float tl = -1e9f, th = 1e9f;   // clip the line (ox, oy) + a t to the box
        if (fabsf(ax) > 1e-5f) { float t0 = (x0 - ox) / ax, t1 = (x1 - ox) / ax; tl = tmax(tl, tmin(t0, t1)); th = tmin(th, tmax(t0, t1)); } else if (ox < x0 || ox > x1) continue;
        if (fabsf(ay) > 1e-5f) { float t0 = (y0 - oy) / ay, t1 = (y1 - oy) / ay; tl = tmax(tl, tmin(t0, t1)); th = tmin(th, tmax(t0, t1)); } else if (oy < y0 || oy > y1) continue;
        if (th - tl < 1) continue;
        tl += lrand() * 2.5f; th -= lrand() * 2.5f; float bow = lrands() * bowK;
        float ta = fw ? tl : th, tb = fw ? th : tl, len = fabsf(tb - ta);
        int n = (int)(len / 2) + 1;
        for (int i = 0; i <= n; i++) {
            float f = (float)i / n, t = ta + (tb - ta) * f, b = sinf(f * labD_PI) * bow;
            s += 2; labD_pen(lx, ly, down, ox + ax * t + nx * b, oy + ay * t + ny * b, .5f + .45f * lnoise(s * .015f, k * .1f, c.seed));
        }
        fw = !fw;
    }
}
static void labD_scribbleStep(LabCtx& c) {
    float x0 = tmin(c.sx, c.x), x1 = tmax(c.sx, c.x), y0 = tmin(c.sy, c.y), y1 = tmax(c.sy, c.y);
    if (x1 - x0 < 3 || y1 - y0 < 3) return;
    float sp = 1.3f + (1.f - c.str) * 4.5f, ang = (-58.f + lrands() * 8.f) * labD_PI / 180.f;
    if (c.variant == 0) labD_zigzag(c, x0, y0, x1, y1, ang, sp, sp * .7f, .25f);
    else if (c.variant == 2) { labD_zigzag(c, x0, y0, x1, y1, ang, sp * 1.4f, sp * .7f, .25f); labD_zigzag(c, x0, y0, x1, y1, ang + 1.45f, sp * 1.4f, sp * .7f, .25f); }
    else if (c.variant == 3) { for (int i = 0; i < 4; i++) labD_zigzag(c, x0, y0, x1, y1, lrand() * labD_PI, sp * 3.2f, sp * 4.f, .8f); }
    else {   // loops: a curly pen running back and forth in rows
        float lr = 2.f + (1.f - c.str) * 4.f + tmin(x1 - x0, y1 - y0) * .02f, rs = lr * 1.25f;
        float lx = 0, ly = 0; bool down = false, fw = true; float th = 0, s = 0;
        for (float ry = y0 + lr; ry <= y1 - lr + .01f; ry += rs) {
            float bx = fw ? x0 + lr : x1 - lr, ex = fw ? x1 - lr : x0 + lr, dir = fw ? 1.f : -1.f;
            for (float x = bx; dir * (ex - x) >= 0; x += dir * .7f) {
                th += .7f / (lr * .55f); s += 1;
                float px = x - cosf(th) * lr * dir, py = ry + sinf(th) * lr * .9f + (lnoise(s * .02f, ry, c.seed) - .5f) * lr;
                labD_pen(lx, ly, down, lclampf(px, x0, x1), lclampf(py, y0, y1), .5f + .45f * lnoise(s * .01f, 3.f, c.seed));
            }
            fw = !fw;
        }
    }
}

// ---------------------------------------------------------------- 15. Secret Code ----------------------------------------------------------------
static const char* labD_msgs[] = { "HELLO WORLD", "SOS", "I AM NOT A LINE", "HELP IM STUCK IN A PAINT PROGRAM", "DRINK MORE WATER", "THIS IS NOT A SECRET",
    "MEET ME BEHIND THE FLASK", "BEEP BEEP", "THE CAT DID IT", "DO NOT READ THIS", "UNDO UNDO UNDO", "PIXELS HAVE FEELINGS" };
static const char* labD_morse[26] = { ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--.." };
static const u8 labD_braille[26] = { 1, 3, 9, 25, 17, 11, 27, 19, 10, 26, 5, 7, 13, 29, 21, 15, 31, 23, 14, 30, 37, 39, 58, 45, 61, 53 };
static std::vector<u8> labD_units;   // morse / barcode: on-off units; braille: one 6-dot cell per char; binary: bits (2 = gap)
static std::vector<int> labD_runA, labD_runB;
static std::string labD_msg;
static void labD_codeBegin(LabCtx& c) {
    labD_fBegin(c); labD_msg = labD_msgs[lrandi((int)(sizeof labD_msgs / sizeof labD_msgs[0]))]; labD_msg += "  ";
    labD_units.clear();
    if (c.variant == 0) {
        for (char ch : labD_msg) {
            if (ch == ' ') { for (int i = 0; i < 4; i++) labD_units.push_back(0); continue; }
            for (const char* m = labD_morse[ch - 'A']; *m; m++) { int n = *m == '-' ? 3 : 1; for (int i = 0; i < n; i++) labD_units.push_back(1); labD_units.push_back(0); }
            labD_units.push_back(0); labD_units.push_back(0);
        }
    } else if (c.variant == 1) {
        for (char ch : labD_msg) labD_units.push_back(ch == ' ' ? 0 : labD_braille[ch - 'A']);
    } else if (c.variant == 2) {
        for (char ch : labD_msg) { for (int b = 7; b >= 0; b--) labD_units.push_back((ch >> b) & 1); labD_units.push_back(2); }
    } else {   // barcode: guard, then each bit as a thin or thick bar
        auto bars = [&](int w, int gap) { for (int i = 0; i < w; i++) labD_units.push_back(1); for (int i = 0; i < gap; i++) labD_units.push_back(0); };
        bars(1, 1); bars(1, 1);
        for (char ch : labD_msg) { if (ch == ' ') continue; for (int b = 6; b >= 0; b--) bars((ch >> b) & 1 ? 3 : 1, 1 + ((b + ch) % 2)); }
        bars(1, 1); bars(1, 6);
    }
    int n = (int)labD_units.size(); labD_runA.assign(n, 0); labD_runB.assign(n, 0);
    for (int i = 0; i < n; ) { int j = i; while (j < n && labD_units[j] == labD_units[i]) j++; for (int k = i; k < j; k++) { labD_runA[k] = i; labD_runB[k] = j; } i = j; }
}
static void labD_codeStep(LabCtx& c) {
    int n = (int)labD_units.size(); if (!n) return;
    if (c.variant == 0) {
        float hw = tmax(1.2f, c.r * .3f), U = hw * 2;
        labD_field(c, hw + 1.5f, [&](const labD_P& p) {
            int gi = (int)floorf(p.u / U), cyc = (int)floorf((float)gi / n), i = gi - cyc * n; if (!labD_units[i]) return;
            float base = (float)cyc * n * U, a = base + labD_runA[i] * U + hw, b = base + labD_runB[i] * U - hw;
            float o = labD_sd(p.u, p.v, a, 0, b, 0); lpaint(p.x, p.y, labD_cov(hw - fabsf(o)));
        });
    } else if (c.variant == 1) {
        float q = tmax(3.f, c.r * .55f), cw = q * 2.5f, dr = q * .38f;
        labD_field(c, q + dr + 2, [&](const labD_P& p) {
            int gi = (int)floorf(p.u / cw), i = ((gi % n) + n) % n; int m = labD_units[i]; if (!m) return;
            float lu = p.u - gi * cw - q * .75f;
            for (int d = 0; d < 6; d++) if (m >> d & 1) {
                float du = lu - (d >= 3 ? q : 0), dv = p.v - (d % 3 - 1) * q, dd = sqrtf(du * du + dv * dv);
                if (dd > dr + 1.5f) continue;
                lblend(p.x, p.y, labD_grey(0), labD_cov(dr + .8f - hypotf(du - .7f, dv - .7f)) * .25f);
                float a = labD_cov(dr - dd); if (a <= 0) continue;
                lpaint(p.x, p.y, a);
                float h = 1.f - hypotf(du + dr * .35f, dv + dr * .35f) / (dr * .6f); if (h > 0) lblend(p.x, p.y, labD_grey(255), a * h * .5f);
                if (du + dv > dr * .6f) lblend(p.x, p.y, labD_grey(0), a * .25f);
            }
        });
    } else if (c.variant == 2) {
        float s = tmax(1.f, c.r * .2f);
        static const int G[2][5] = { { 7, 5, 5, 5, 7 }, { 2, 6, 2, 2, 7 } };
        labD_field(c, 2.6f * s + 1, [&](const labD_P& p) {
            int col = (int)floorf(p.u / s), gi = (int)floorf(col / 4.f), cc = col - gi * 4, row = (int)floorf((p.v + 2.5f * s) / s);
            if (cc == 3 || row < 0 || row > 4) return;
            int i = ((gi % n) + n) % n; if (labD_units[i] == 2) return;
            if (G[labD_units[i]][row] >> (2 - cc) & 1) lpaint(p.x, p.y, 1.f);
        });
    } else {
        float m = tmax(1.f, c.r * .13f), hh = c.r * .9f;
        labD_field(c, hh + 1.5f, [&](const labD_P& p) {
            int gi = (int)floorf(p.u / m), i = ((gi % n) + n) % n; if (!labD_units[i]) return;
            bool guard = labD_runA[i] < 4 || labD_runA[i] >= n - 8;
            float a = labD_cov((guard ? hh : hh * .82f) - fabsf(p.v)); if (a > 0) lpaint(p.x, p.y, a);
        });
    }
}

// ---------------------------------------------------------------- 16. DNA Helix ----------------------------------------------------------------
static void labD_dnaStep(LabCtx& c) {
    float A = c.r * .72f, P = c.r * (5.5f - 3.f * c.str), tw0 = tmax(1.f, c.r * .13f), off = 2.3f, rw = tmax(.8f, c.r * .075f);
    static const u32 BASE[4] = { 0xE05046u, 0xF0C83Cu, 0x46AA5Au, 0x4678E6u };   // A T G C
    labD_field(c, A + tw0 * 1.3f + 1.5f, [&](const labD_P& p) {
        float k = labD_TAU / P, ph = p.u * k;
        float y[2] = { A * sinf(ph), A * sinf(ph + off) }, z[2] = { cosf(ph), cosf(ph + off) }, sl[2] = { A * k * cosf(ph), A * k * cosf(ph + off) };
        int back = z[0] < z[1] ? 0 : 1, fr = 1 - back;
        auto strand = [&](int s, float dark) {
            float tw = tw0 * (.85f + .25f * z[s]), o = (p.v - y[s]) / sqrtf(1 + sl[s] * sl[s]);
            if (fabsf(o) < tw + .5f) { labD_tube(p.x, p.y, o, tw); if (dark > 0) lblend(p.x, p.y, labD_grey(0), labD_cov(tw - fabsf(o)) * dark); }
        };
        strand(back, .3f);
        // rungs: base pairs, ten per turn
        float rp = P / 10.f; int ri = (int)floorf(p.u / rp); float ru = (ri + .5f) * rp, du = p.u - ru;
        if (fabsf(du) < rw + .5f) {
            float rph = ru * k, ya = A * sinf(rph), yb = A * sinf(rph + off), lo = tmin(ya, yb), hi = tmax(ya, yb);
            if (p.v > lo && p.v < hi && hi - lo > 2) {
                int b0 = (int)(lhash(ri, 7, c.seed) * 3.999f), b1 = b0 ^ 1;   // A-T, G-C
                bool nearA = fabsf(p.v - ya) < fabsf(p.v - yb);
                u32 bc = BASE[nearA ? b0 : b1];
                float a = labD_cov(rw - fabsf(du));
                lblend(p.x, p.y, lrgb(bc >> 16 & 255, bc >> 8 & 255, bc & 255), a);
                float q = du / rw; lblend(p.x, p.y, labD_grey(0), a * .3f * q * q);
            }
        }
        strand(fr, 0);
    });
}

// ---------------------------------------------------------------- 17. Heartbeat ----------------------------------------------------------------
static inline float labD_g(float x, float m, float s) { float d = (x - m) / s; return expf(-d * d); }
static float labD_ekg(float x) {
    x = labD_fract(x);
    return .13f * labD_g(x, .18f, .035f) - .12f * labD_g(x, .33f, .012f) + 1.f * labD_g(x, .36f, .014f) - .32f * labD_g(x, .39f, .013f) + .28f * labD_g(x, .6f, .05f);
}
static void labD_beatStep(LabCtx& c) {
    float A = c.r * .95f, hw = tmax(.8f, c.r * .075f), P = c.r * (6.f - 3.5f * c.str);
    labD_field(c, c.r + 1.5f, [&](const labD_P& p) {
        if (c.variant == 1) {   // sound: a mirrored bar waveform
            float bp = tmax(3.f, c.r * .3f); int k = (int)floorf(p.u / bp); float du = p.u - (k + .5f) * bp;
            float env = lnoise(k * .22f, 1.f, c.seed); env = env * env * 2.2f * (.35f + .65f * lhash(k, 5, c.seed)) + .03f;
            float h = A * lclampf(env, .04f, 1.f), bw = bp * .33f;
            float dd = tmax(fabsf(du) - bw, fabsf(p.v) - h), a = labD_cov(-dd);
            if (fabsf(p.v) < .6f) a = tmax(a, .5f);
            if (a > 0) lpaint(p.x, p.y, a);
            return;
        }
        float f, fp; const float h = .5f;
        if (c.variant == 0) {
            float g = P / 5;
            if (labD_fract(p.u / g) < 1.f / g || labD_fract((p.v + 1000.f) / g) < 1.f / g) lpaint(p.x, p.y, .12f);   // graph paper
            f = -A * labD_ekg(p.u / P); fp = (-A * labD_ekg((p.u + h) / P) + A * labD_ekg((p.u - h) / P)) / (2 * h);
        } else {   // seismograph: quiet, then a quake
            auto sz = [&](float u) { float amp = .06f + 1.3f * tmax(0.f, lnoise(u / (c.r * 9.f), 2.f, c.seed) - .45f);
                return (lnoise(u * .45f, 0.f, c.seed + 1) - .5f + (lnoise(u * 1.3f, 9.f, c.seed + 2) - .5f) * .6f) * 2.f * amp * A; };
            f = sz(p.u); fp = (sz(p.u + h) - sz(p.u - h)) / (2 * h);
        }
        float o = (p.v - f) / sqrtf(1 + fp * fp), w = c.variant == 2 ? hw * .8f : hw;
        float a = labD_cov(w - fabsf(o)); if (a > 0) lpaint(p.x, p.y, a);
    }, true);
}

// ---------------------------------------------------------------- 18. Gibberish (fake handwriting) ----------------------------------------------------------------
struct labD_Gl { const char* pts; float w; };
static const labD_Gl labD_glyphs[] = {
    { "0,-.25 .55,-.6 .5,-1 .15,-.7 .25,-.05 .75,-.25", .75f },                                   // e
    { "0,-.3 .45,-1.4 .45,-2.1 .15,-1.6 .25,-.05 .75,-.25", .75f },                               // l
    { "0,-.2 .2,-1 .2,0 .35,-.85 .6,-.95 .65,0 .9,-.25", .9f },                                    // n
    { "0,-.2 .15,-1 .15,0 .3,-.85 .45,-.95 .5,0 .65,-.85 .85,-.95 .9,0 1.15,-.25", 1.15f },        // m
    { "0,-.3 .3,-1 .55,-.55 .35,-.02 .12,-.5 .4,-1 .8,-.85", .8f },                                // o
    { ".55,-.85 .25,-1 .05,-.45 .3,0 .55,-.5 .6,-1 .6,-.1 .85,-.2", .85f },                        // a
    { "0,-.3 .12,-1 .15,-.15 .4,0 .55,-1 .58,-.1 .85,-.25", .85f },                                // u
    { "0,-.3 .25,-1 .25,-.05 .5,-.25", .5f },                                                      // i
    { "0,-.3 .3,-1.8 .25,-.1 .6,-.25", .6f },                                                      // t
    { ".55,-.85 .25,-1 .05,-.5 .3,-.1 .55,-.6 .6,-1 .55,.6 .3,1.4 .1,1 .4,.2 .85,-.2", .85f },     // g
    { "0,-.3 .4,-1 .25,-.6 .6,-.2 .25,0 .1,-.1 .7,-.25", .7f },                                    // s
    { "0,-.2 .25,-1 .45,-.8 .55,-.95 .55,-.05 .8,-.25", .8f },                                     // r
    { ".55,-.85 .25,-1 .05,-.45 .3,0 .55,-.5 .62,-2 .6,-.1 .85,-.2", .85f },                       // d
    { "0,-.3 .3,-1.6 .25,-2.1 .1,-1.6 .12,0 .3,-.85 .55,-.9 .6,0 .85,-.25", .85f },                // h
};
static std::vector<float> labD_hU, labD_hX, labD_hY;   // the stroke so far (u, x, y)
static std::vector<float> labD_wp;                     // control points of the word being written (local u, v)
static std::vector<float> labD_marks;                  // i dots and t bars for the current word (u0, v0, u1, v1)
static float labD_genU; static int labD_wDrawn, labD_wLeft;
static void labD_gibBegin(LabCtx& c) {
    labD_hU.clear(); labD_hX.clear(); labD_hY.clear(); labD_wp.clear(); labD_marks.clear();
    labD_hU.push_back(0); labD_hX.push_back(c.x); labD_hY.push_back(c.y);
    labD_genU = c.r * .2f; labD_wDrawn = 0; labD_wLeft = 0;
}
static void labD_gibMap(float u, float v, float& x, float& y) {   // stroke space -> canvas
    int n = (int)labD_hU.size();
    if (n < 2) { x = labD_hX[0] + u; y = labD_hY[0] + v; return; }
    u = lclampf(u, 0.f, labD_hU[n - 1]);
    int i = n - 1; while (i > 1 && labD_hU[i - 1] > u) i--;
    float u0 = labD_hU[i - 1], u1 = labD_hU[i], t = u1 > u0 ? (u - u0) / (u1 - u0) : 0;
    float bx = labD_hX[i - 1] + (labD_hX[i] - labD_hX[i - 1]) * t, by = labD_hY[i - 1] + (labD_hY[i] - labD_hY[i - 1]) * t;
    // tangent over a wider window so the writing doesn't kink at every dab
    int a = i - 1, b = i; while (a > 0 && labD_hU[a] > u - 6) a--; while (b < n - 1 && labD_hU[b] < u + 6) b++;
    float tx = labD_hX[b] - labD_hX[a], ty = labD_hY[b] - labD_hY[a], tl = sqrtf(tx * tx + ty * ty); if (tl < 1e-3f) { tx = 1; ty = 0; tl = 1; }
    tx /= tl; ty /= tl; x = bx - ty * v; y = by + tx * v;
}
static void labD_gibCurve(int upto, float pr) {   // draw the word's Catmull-Rom curve up to control point upto
    int n = (int)labD_wp.size() / 2;
    auto P = [&](int i, float& u, float& v) { i = lclampi(i, 0, n - 1); u = labD_wp[i * 2]; v = labD_wp[i * 2 + 1]; };
    for (int s = labD_wDrawn; s < upto && s < n - 1; s++) {
        float u0, v0, u1, v1, u2, v2, u3, v3; P(s - 1, u0, v0); P(s, u1, v1); P(s + 1, u2, v2); P(s + 2, u3, v3);
        int m = (int)(hypotf(u2 - u1, v2 - v1) / 1.2f) + 2; float lx, ly; labD_gibMap(u1, v1, lx, ly);
        for (int j = 1; j <= m; j++) {
            float t = (float)j / m, t2 = t * t, t3 = t2 * t;
            float u = .5f * (2 * u1 + (-u0 + u2) * t + (2 * u0 - 5 * u1 + 4 * u2 - u3) * t2 + (-u0 + 3 * u1 - 3 * u2 + u3) * t3);
            float v = .5f * (2 * v1 + (-v0 + v2) * t + (2 * v0 - 5 * v1 + 4 * v2 - v3) * t2 + (-v0 + 3 * v1 - 3 * v2 + v3) * t3);
            float x, y; labD_gibMap(u, v, x, y); lpaintLine(lx, ly, x, y, pr, 1.f); lx = x; ly = y;
        }
        labD_wDrawn = s + 1;
    }
}
static void labD_gibFinishWord(float pr) {
    labD_gibCurve(1 << 30, pr);
    for (size_t i = 0; i + 3 < labD_marks.size(); i += 4) { float ax, ay, bx, by; labD_gibMap(labD_marks[i], labD_marks[i + 1], ax, ay); labD_gibMap(labD_marks[i + 2], labD_marks[i + 3], bx, by); lpaintLine(ax, ay, bx, by, pr * 1.1f, 1.f); }
    labD_wp.clear(); labD_marks.clear(); labD_wDrawn = 0;
}
static void labD_gibParams(LabCtx& c, float& h, float& xs, float& ys, float& slant, float& jit, float& pr) {
    h = c.r * .42f; xs = 1.f; ys = 1.f; slant = .3f; jit = .07f + (1.f - c.str) * .1f; pr = tmax(.55f, c.r * .045f);
    if (c.variant == 1) { slant = .5f; jit += .12f; h *= 1.15f; }
    if (c.variant == 2) { h *= .5f; pr = tmax(.5f, pr * .7f); }
    if (c.variant == 3) { xs = 1.9f; ys = .4f; jit += .05f; }
}
static void labD_gibGen(LabCtx& c, float limit) {
    float h, xs, ys, slant, jit, pr; labD_gibParams(c, h, xs, ys, slant, jit, pr);
    float base = h * .5f;
    while (labD_genU + h * 2.4f * xs < limit) {
        if (labD_wLeft == 0) {   // between words: lift the pen
            if (!labD_wp.empty()) labD_gibFinishWord(pr);
            labD_genU += h * (.7f + lrand() * .5f) * xs; labD_wLeft = 2 + lrandi(6); continue;
        }
        int gi = lrandi((int)(sizeof labD_glyphs / sizeof labD_glyphs[0])); const labD_Gl& G = labD_glyphs[gi];
        float gw = G.w * h * xs * (.9f + lrand() * .25f);
        for (const char* q = G.pts; *q; ) {
            char* e; float px = strtof(q, &e); q = e; if (*q == ',') q++; float py = strtof(q, &e); q = e; while (*q == ' ') q++;
            float u = labD_genU + px * h * xs - py * ys * h * slant + lrands() * jit * h, v = base + (py * ys + lrands() * jit) * h;
            labD_wp.push_back(u); labD_wp.push_back(v);
        }
        if (gi == 7) { float u = labD_genU + .25f * h * xs + 1.65f * ys * h * slant, v = base - 1.65f * ys * h; labD_marks.push_back(u); labD_marks.push_back(v); labD_marks.push_back(u + .3f); labD_marks.push_back(v); }
        if (gi == 8) { float u = labD_genU + .05f * h * xs + 1.25f * ys * h * slant, v = base - 1.25f * ys * h; labD_marks.push_back(u); labD_marks.push_back(v); labD_marks.push_back(u + .6f * h * xs); labD_marks.push_back(v - .05f * h); }
        labD_genU += gw; labD_wLeft--;
        labD_gibCurve((int)labD_wp.size() / 2 - 3, pr);
    }
}
static void labD_gibStep(LabCtx& c) {
    if (c.step > 0 && c.dist > labD_hU.back() + .01f) { labD_hU.push_back(c.dist); labD_hX.push_back(c.x); labD_hY.push_back(c.y); }
    labD_gibGen(c, c.dist - c.r * .6f);
}
static void labD_gibEnd(LabCtx& c) {
    float h, xs, ys, slant, jit, pr; labD_gibParams(c, h, xs, ys, slant, jit, pr);
    if (labD_wLeft > 1) labD_wLeft = 1;
    labD_gibGen(c, c.dist + h * 1.5f);
    if (!labD_wp.empty()) labD_gibFinishWord(pr);
}

// ---------------------------------------------------------------- 19. Hatching ----------------------------------------------------------------
static void labD_hatchStep(LabCtx& c) {
    float R = c.r, sp = 2.6f + (1.f - c.str) * 5.f;
    labD_field(c, R + 1, [&](const labD_P& p) {
        float grain = .65f + .35f * lhash(p.x, p.y, c.seed);
        if (c.variant <= 1) {
            float cov = 0;
            for (int fam = 0; fam <= c.variant; fam++) {
                float s = fam ? -1.f : 1.f, q = (p.u + s * p.v * .9f) / sp; int k = (int)floorf(q + .5f);
                float o = (q - k) * sp * .74f;
                float reach = R * (.6f + .4f * lhash(k, fam, c.seed)), jit = (lhash(k, fam + 7, c.seed) - .5f) * R * .3f;
                float e = tmin(.6f - fabsf(o), (reach - fabsf(p.v - jit)) * .35f);
                cov = tmax(cov, labD_cov(e) * (.65f + .35f * lhash(k, fam + 3, c.seed)));
            }
            if (cov > 0) lpaint(p.x, p.y, cov * grain);
        } else if (c.variant == 2) {   // engraving: lines along the stroke, as thick as the picture underneath is dark
            float q = p.v / sp; int k = (int)floorf(q + .5f); float o = (q - k) * sp;
            float dark = 1.f - lluma(lsrc(p.x, p.y)) / 255.f, hw = sp * .5f * (dark * .95f + .08f);
            float a = labD_cov(hw - fabsf(o)) * labD_cov(R - p.d); if (a > 0) lpaint(p.x, p.y, a);
        } else {                       // stipple: dots on a jittered grid, thinning out at the edges
            float cs = tmax(3.f, sp * .9f); int gx = (int)floorf(p.x / cs), gy = (int)floorf(p.y / cs);
            float dx = (gx + .3f + .4f * lhash(gx, gy, 11)) * cs, dy = (gy + .3f + .4f * lhash(gx, gy, 12)) * cs;
            float dens = (.35f + .65f * c.str) * (1.f - (p.d / R) * (p.d / R));
            if (lhash(gx, gy, 13) > dens) return;
            float dr = tmax(.7f, cs * .22f), a = labD_cov(dr - hypotf(p.x + .5f - dx, p.y + .5f - dy)); if (a > 0) lpaint(p.x, p.y, a);
        }
    }, true);
}

// ---------------------------------------------------------------- 20. Cut Here ----------------------------------------------------------------
static void labD_cutStep(LabCtx& c) {
    float dx = c.x - c.sx, dy = c.y - c.sy, L = sqrtf(dx * dx + dy * dy); if (L < 4) return;
    float ax = dx / L, ay = dy / L, s = c.r, hw = tmax(.6f, c.r * .07f);
    // the cut line
    float u0 = s * 1.35f, dl = tmax(3.f, c.r * .5f);
    if (c.variant == 0) {
        for (float u = u0; u < L; u += dl * 1.6f) { float e = tmin(L, u + dl); lpaintLine(c.sx + ax * u, c.sy + ay * u, c.sx + ax * e, c.sy + ay * e, hw, 1.f); }
    } else if (c.variant == 1) {
        for (float u = u0; u < L; u += hw * 5.f) lpaintDot(c.sx + ax * u, c.sy + ay * u, hw * 1.2f, 1.f);
    } else {   // real holes punched out of the layer
        float hr = tmax(1.f, c.r * .1f);
        for (float u = u0; u < L; u += hr * 3.2f) ldisc(c.sx + ax * u, c.sy + ay * u, hr + .5f, [&](int x, int y, float d) { lerase(x, y, tmin(1.f, (1.f - d) * (hr + .5f))); });
    }
    // "CUT HERE" above the line, kept the right way up
    float ts = tmax(1.f, roundf(c.r * .12f)); const char* txt = "CUT HERE"; const int nch = 8; float tw = nch * 4 * ts - ts;
    float tax = ax, tay = ay; if (ax < -.01f) { tax = -ax; tay = -ay; }
    float mu = u0 + (L - u0) * .5f, mx = c.sx + ax * mu, my = c.sy + ay * mu;
    float nx = -tay, ny = tax, gap = hw + 2 + 2.5f * ts;
    if (L - u0 > tw + 4) {
        int rows[nch][5]; for (int i = 0; i < nch; i++) if (!lglyph(txt[i], rows[i])) for (int r = 0; r < 5; r++) rows[i][r] = 0;
        float cx = mx - nx * gap, cy = my - ny * gap;   // the text's centre
        labD_stamp(cx, cy, tax, tay, tw * .5f + 6 * ts, [&](int x, int y, float lu, float lv) {
            float tu = lu + tw * .5f, tv = lv + 2.5f * ts; if (tu < 0 || tv < 0) return;
            int col = (int)(tu / ts), row = (int)(tv / ts), ch = col / 4, cc = col % 4; if (ch >= nch || cc == 3 || row > 4) return;
            if (rows[ch][row] >> (2 - cc) & 1) lpaint(x, y, 1.f);
        });
    }
    // the scissors at the start, blades towards the line
    float px = c.sx + ax * s * .55f, py = c.sy + ay * s * .55f;
    labD_stamp(px, py, ax, ay, s * 1.1f, [&](int x, int y, float lu, float lv) {
        for (int b = -1; b <= 1; b += 2) {   // handles: rings in your paint
            float rr = s * .22f, th = tmax(.9f, s * .07f), o = hypotf(lu + s * .55f, lv - b * s * .27f) - rr;
            if (fabsf(o) < th + .5f) labD_tube(x, y, o, th);
            float so = labD_sd(lu, lv, -s * .38f, b * s * .17f, 0, 0); if (fabsf(so) < th + .5f && lu < -s * .05f) labD_tube(x, y, so, th);
        }
        for (int b = -1; b <= 1; b += 2) {   // blades: steel
            float tt = labD_segT(lu, lv, 0, 0, s * .85f, b * s * .2f), o = labD_sd(lu, lv, 0, 0, s * .85f, b * s * .2f), bw = s * .1f * (1.f - tt * .85f) + .4f;
            float a = labD_cov(bw - fabsf(o)); if (a <= 0 || lu < -1) continue;
            lblend(x, y, labD_grey(165), a); lblend(x, y, labD_grey(o * b > 0 ? 40 : 245), a * .45f * (fabsf(o) > bw * .5f ? 1.f : 0.f));
        }
        float pv = hypotf(lu, lv); if (pv < s * .07f + .8f) lblend(x, y, labD_grey(40), labD_cov(s * .07f + .3f - pv));
    });
}

// ---------------------------------------------------------------- the table ----------------------------------------------------------------
static const LabTool LAB_TOOLS_D[] = {
    { "Twist Ribbon", "Drag to lay a ribbon that twists over and over, front in one colour and back in the other. Strength winds it tighter.",
      "t0,3,0,12,7,8,r P0,3,0,12,7,8,k t15,3,15,12,8,8,c P15,3,15,12,8,8,k l2,6,2,9,w", LK_BRUSH, 0, labD_fBegin, labD_ribbonStep, labD_fEnd, "Twist|Flutter|Candy", 24 },
    { "Bristle Brush", "Drag to paint with a hairy brush: every bristle trails on its own and runs dry. Strength adds bristles; Two Tone loads both colours.",
      "f9,1,5,6,B r9,1,5,6,k f8,7,7,2,G r8,7,7,2,k l9,9,3,14,k l10,9,6,15,k l11,9,9,15,k l12,9,12,15,k l9,10,2,12,b l10,10,5,14,b", LK_BRUSH, 0, labD_bristleBegin, labD_bristleStep, nullptr, "Hairy|Fan|Dry|Two Tone", 24 },
    { "Chain", "Drag to lay a chain of real links along the path, flat and side-on in turn. Size sets the link size.",
      "e0,5,7,10,k e1,6,6,9,x f5,7,6,2,k l6,7,10,7,g e9,5,15,10,k e10,6,14,9,x", LK_BRUSH, 0, labD_chordBegin, labD_chainStep, nullptr, nullptr, 24 },
    { "Sewing Machine", "Drag to sew thread stitches along the path, with needle holes. Strength makes the stitches shorter.",
      "f6,0,4,7,G r6,0,4,7,k l8,7,8,11,k f1,13,3,1,r f6,13,3,1,r f11,13,3,1,r l8,11,8,13,g", LK_BRUSH, 0, labD_fBegin, labD_sewStep, labD_fEnd, "Running|Zigzag|Cross|Blanket", 24 },
    { "Zipper", "Drag to sew in a zipper: teeth in your colour on tape in the other colour, with the slider where you let go.",
      "f2,0,4,16,G f10,0,4,16,G l6,1,10,1,x l6,3,10,3,x l6,5,10,5,x l6,7,10,7,x f5,9,6,4,x f7,13,2,3,x", LK_BRUSH, 0, labD_fBegin, labD_zipStep, labD_zipEnd, nullptr, 28 },
    { "Tracks", "Drag to leave tracks: car tyres, tractor lugs, a bike's wobbly line or train tracks. Strength sets how muddy.",
      "f2,0,4,16,x f10,0,4,16,x l2,2,4,1,G l2,6,4,5,G l2,10,4,9,G l2,14,4,13,G l10,2,12,1,G l10,6,12,5,G l10,10,12,9,G l10,14,12,13,G", LK_BRUSH, 0, labD_fBegin, labD_trackStep, labD_fEnd, "Car|Tractor|Bike|Train", 24 },
    { "Footprints", "Drag to walk: footprints step along the path, left and right in turn. Pick bare feet, boots, a bird or a dog.",
      "E1,9,5,15,B p1,7,B p3,7,B p5,8,B E10,3,14,9,B p10,1,B p12,1,B p14,2,B", LK_BRUSH, 0, labD_chordBegin, labD_footStep, nullptr, "Bare Feet|Boots|Bird|Paw", 24 },
    { "Web Shading", "Drag to sketch: fine lines reach back to the earlier points nearby, so going over an area shades it. Size sets how far they reach.",
      "l1,14,14,1,k l1,10,8,2,g l3,14,13,3,g l1,12,12,1,g l5,14,14,6,g l1,8,4,2,g l7,14,14,10,g", LK_BRUSH, 0, labD_webBegin, labD_webStep, nullptr, "Sketchy|Web|Fur|Shaded", 20 },
    { "Spirograph", "Click and a spirograph gear draws its pattern there, as wide as the size. Strength moves the pen hole further out.",
      "o8,8,7,g e2,5,14,11,b e5,2,11,14,b o8,8,3,r", LK_CLICK, 3.f, labD_spiroBegin, labD_spiroStep, labD_spiroEnd, "Inside|Outside|Double|Random", 110 },
    { "String Art", "Drag a line across a ring of nails and thread is wound between them. Two Lines: drag one line, then another, and the strings join them.",
      "o8,8,6,G l2,8,11,3,r l2,8,11,13,r l5,3,14,8,r l5,13,14,8,r l8,2,8,14,r O8,2,1,k O2,8,1,k O14,8,1,k O8,14,1,k", LK_LINE, 0, nullptr, labD_stringStep, nullptr, "Cardioid|Nephroid|Star|Two Lines", 24 },
    { "Barbed Wire", "Drag to string barbed wire: two twisted strands with sharp barbs. Strength puts the barbs closer together.",
      "Q0,9,3,7,6,9,9,7,12,9,15,7,x Q0,7,3,9,6,7,9,9,12,7,15,9,g l3,3,7,13,k l7,3,3,13,k l10,3,14,13,k l14,3,10,13,k", LK_BRUSH, 0, labD_fBegin, labD_barbStep, labD_fEnd, nullptr, 24 },
    { "Neon Tube", "Drag to bend a glowing neon tube in your colour. Strength sets the glow; Dark Wall darkens behind it; Double uses both colours.",
      "f0,0,16,16,x Q2,12,2,4,6,4,6,12,10,12,10,4,14,4,m Q2,11,2,5,5,5,5,11,9,11,9,5,13,5,p", LK_BRUSH, 0, labD_fBegin, labD_neonStep, labD_fEnd, "Glow|Dark Wall|Double", 24 },
    { "Sumi Ink", "Drag to paint with an ink brush: fast strokes go thin, and it runs dry into streaks. Strength is how much ink it holds.",
      "l12,1,7,8,B l13,2,8,9,B t6,8,9,10,5,13,k Q1,14,4,13,7,14,10,13,14,14,k", LK_BRUSH, 0, labD_inkBegin, labD_inkStep, labD_fEnd, "Ink|Dry Brush|Wet", 28 },
    { "Ballpoint Scribble", "Drag a box and it gets coloured in with fast ballpoint scribbles. Strength packs the lines closer.",
      "Q2,13,6,2,4,13,9,2,7,13,12,2,10,13,14,4,b l12,1,15,4,k f13,0,2,2,b", LK_BOX, 0, nullptr, labD_scribbleStep, nullptr, "Zigzag|Loops|Crosshatch|Messy", 20 },
    { "Secret Code", "Drag to write a hidden message along the path in Morse, Braille, binary or a barcode. Every stroke says something.",
      "f1,7,2,2,k f4,7,5,2,k f10,7,2,2,k f13,7,2,2,k O3,12,1,b O7,12,1,b O11,12,1,b p2,3,k p4,3,k p8,3,k", LK_BRUSH, 0, labD_codeBegin, labD_codeStep, labD_fEnd, "Morse|Braille|Binary|Barcode", 20 },
    { "DNA Helix", "Drag to draw a double helix with coloured base pairs. Strength twists it tighter.",
      "Q1,3,4,5,8,8,12,11,15,13,b Q1,13,4,11,8,8,12,5,15,3,k l4,5,4,11,r l6,6,6,10,e l10,6,10,10,y l12,5,12,11,b", LK_BRUSH, 0, labD_fBegin, labD_dnaStep, labD_fEnd, nullptr, 26 },
    { "Heartbeat", "Drag to draw a heart monitor trace, a sound wave or a seismograph along the path. Strength speeds the beat.",
      "f0,0,16,16,x Q0,9,4,9,5,8,6,9,7,2,8,13,9,9,11,9,12,7,13,9,15,9,e", LK_BRUSH, 0, labD_fBegin, labD_beatStep, labD_fEnd, "EKG|Sound|Seismograph", 24 },
    { "Gibberish", "Drag and a pen writes joined-up handwriting along the path. It looks like words. It is not words.",
      "Q1,10,3,6,3,10,5,8,6,9,7,4,6,3,6,10,8,8,9,10,11,6,11,10,13,8,15,9,k l2,12,14,12,u", LK_BRUSH, 0, labD_gibBegin, labD_gibStep, labD_gibEnd, "Cursive|Scrawl|Tiny|Doctor", 30 },
    { "Hatching", "Drag to shade with hatching that follows your stroke. Engrave makes lines as thick as the picture underneath is dark.",
      "l1,6,6,1,k l1,10,10,1,k l1,14,14,1,k l5,14,14,5,k l9,14,14,9,k", LK_BRUSH, 0, labD_fBegin, labD_hatchStep, labD_fEnd, "Hatch|Crosshatch|Engrave|Stipple", 24 },
    { "Cut Here", "Drag a line to get a dashed cut-here line with scissors and a label. Holes punches real holes through the layer.",
      "o2,4,2,r o2,11,2,r l4,5,10,9,x l4,10,10,6,x l11,8,12,8,k l14,8,15,8,k", LK_LINE, 0, nullptr, labD_cutStep, nullptr, "Dashes|Dots|Holes", 36 },
};
