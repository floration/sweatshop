// levels2.h - chapters IV to VII (benches 30 to 65). Included by levels.h, after its helpers.
// Every movable part is declared together with where it belongs, so a bench is written as one function: put down the
// parts, pose() the solution, let the traced light say where the eyes go and how bright they are, then unpose().
// S_auto plays the recorded solution back for the self-test, stage by stage.
#pragma once

struct Sol { int oi; v2 pos; float ang, level; int liquid, stage; };
static std::vector<Sol> g_sol; static std::vector<Obj> g_keep;

static void begin2() { g_sol.clear(); g_keep.clear(); }
static void sol(int oi, v2 p, float angDeg, int stage = 0, float level = -1, int liquid = -1) { Sol s; s.oi = oi; s.pos = p; s.ang = angDeg * DEG; s.level = level; s.liquid = liquid; s.stage = stage; g_sol.push_back(s); }
// stage < 0 applies every stage in order; skip leaves one recorded move out (the self-test's "is this part needed" check)
static void applySol(World& w, int stage, int skip = -1) {
    for (int k = 0; k < (int)g_sol.size(); k++) { const Sol& s = g_sol[k]; if (k == skip || (stage >= 0 && s.stage != stage)) continue;
        Obj& o = w.objs[s.oi]; o.pos = s.pos; o.ang = s.ang; if (s.level >= 0) o.level = s.level; if (s.liquid >= 0) o.liquid = o.mat = s.liquid; }
}
static int solStages() { int n = 1; for (auto& s : g_sol) n = tmax(n, s.stage + 1); return n; }
static int S_auto(World& w, int st) { applySol(w, st); return st + 1 < solStages(); }
static void pose(World& w) { g_keep = w.objs; applySol(w, -1); }
static void unpose(World& w) { for (size_t i = 0; i < g_keep.size(); i++) w.objs[i] = g_keep[i]; }

// a movable part: where it starts, where it belongs
static int part(World& w, Obj o, float sx, float sy, v2 p, float angDeg, int stage = 0) {
    o.pos = P(sx, sy); int i = addo(w, mv(o, 1, 1, 31, 16.4f, true)); sol(i, p, angDeg, stage); return i;
}
static Obj mir(float L = 2.0f) { return mkRect(0, 0, L, 0.16f, 0, MT_MIRROR); }
static Obj pane(float L = 2.0f) { return mkRect(0, 0, L, 0.1f, 0, MT_SPLIT); }
static float turnDeg(v2 from, v2 p, v2 to) { return mirrorAng(norm(p - from), norm(to - p)) / DEG; }
static void ground(World& w, float y = 17.2f) { addo(w, mkWall(0, y, 32, 18)); }
static int gate(World& w, float x, float y, float len, bool relay = false) { Obj s = mkRect(x, y, len, 0.5f, 90, MT_WALL); s.kind = K_SHUTTER; if (relay) s.flags |= F_RELAY; return addo(w, s); }
static void linkTo(World& w, int oi, int key) { w.objs[oi].link = key; if (oi < (int)g_keep.size()) g_keep[oi].link = key; }

static bool crossXLast(const std::vector<v2>& p, float x, v2& out) {
    bool f = false; for (size_t i = 0; i + 1 < p.size(); i++) { float a = p[i].x - x, b = p[i + 1].x - x; if ((a <= 0) != (b <= 0)) { out = lerpv(p[i], p[i + 1], a / (a - b)); f = true; } } return f;
}
static std::vector<v2> beam(World& w, int lamp, float lam = 0, float off = 0) {
    w.build(); const Obj& o = w.objs[lamp]; v2 d = dirOf(o.ang); return w.path(o.pos + perp(d) * off, d, lam > 0 ? lam : (o.lam > 0 ? o.lam : 550));
}
// these are called between pose() and unpose(): the eye asks for `frac` of what it sees in the solved bench
static int eyeAt(World& w, v2 p, int need, float frac, int flags = 0, float pr = 0.4f) {
    Obj s = mkSensor(p.x, p.y, need, 1, flags); s.pr = pr; int i = addo(w, s); calib(w, i, frac); w.objs[i].thr = tmax(w.objs[i].thr, 0.02f);
    if (flags & F_GENTLE) w.objs[i].thrHi = w.objs[i].thr / frac * 1.4f; return i;
}
static v2 onBeam(World& w, int lamp, char axis, float val, float lam = 0, float off = 0) { std::vector<v2> p = beam(w, lamp, lam, off); v2 e = p.back(); if (axis == 'x') crossXLast(p, val, e); else crossYLast(p, val, e); return e; }
static int eyeOn(World& w, int lamp, char axis, float val, int need, float frac, int flags = 0, float pr = 0.4f) { return eyeAt(w, onBeam(w, lamp, axis, val), need, frac, flags, pr); }
// finds the height at which a lens at x heats `target` most, and records it as the move for that stage
static float fit(World& w, int lens, float x, float y0, float y1, int target, int stage) {
    bestPlace(w, lens, P(x, y0), P(x, y1), 90, target, 90, 90, 1); sol(lens, w.objs[lens].pos, 90, stage); return probeLux(w, target);
}
static c3 rgbAt(World& w, int si) { settle(w); w.build(); View v = { 0, 0, 1, 0, false }; std::vector<c3> pv; w.traceAll(v, nullptr, pv); c3 c = pv[w.objs[si].probe]; unglow(w); return c; }
static void setBright(World& w, int lamp, float b) { w.objs[lamp].bright = b; g_keep[lamp].bright = b; }

// ================================================================ IV. TIDES
static void B_bubble(World& w) {
    begin2(); ground(w); addo(w, mkTank(16, 17.2f, 26, 11, 8.5f, MT_WATER)); int L = addo(w, mkLamp(16, 0.6f, 90, L_BEAM, 1.0f, 3));
    Obj b; b.kind = K_BALL; b.mat = MT_AIR; b.a = 0.9f; b.pos = P(6, 15); int bi = addo(w, mv(b, 4.2f, 9.9f, 27.8f, 16, false)); sol(bi, P(16, 11.2f), 0);
    pose(w); v2 a = onBeam(w, L, 'y', 16.2f, 0, 0.36f), c = onBeam(w, L, 'y', 16.2f, 0, -0.36f); eyeAt(w, a, NEED_ANY, 0.4f); eyeAt(w, c, NEED_ANY, 0.4f); unpose(w);
}
static void B_sidestep(World& w) {
    begin2(); ground(w); int A = addo(w, mkLamp(0.6f, 5, 0, L_LASER, 0, 6, 640)), B = addo(w, mkLamp(31.4f, 11.5f, 180, L_LASER, 0, 6, 532));
    Obj bl = mkRect(0, 0, 3.6f, 3.6f, 0, MT_GLASS); part(w, bl, 6, 14.6f, P(11, 5), 38); part(w, bl, 12, 14.6f, P(21, 11.5f), 38);
    pose(w); v2 a = onBeam(w, A, 'x', 27), b = onBeam(w, B, 'x', 5); eyeAt(w, a, NEED_RED, 0.5f); eyeAt(w, b, NEED_GREEN, 0.5f);
    addo(w, mkWall(23.4f, a.y - 1.3f, 29, a.y - 0.6f)); addo(w, mkWall(23.4f, a.y + 0.6f, 29, a.y + 1.3f)); addo(w, mkWall(3, b.y - 1.3f, 8.6f, b.y - 0.6f)); addo(w, mkWall(3, b.y + 0.6f, 8.6f, b.y + 1.3f)); unpose(w);
}
static void B_deepfocus(World& w) {
    begin2(); ground(w); Obj t = mkTank(16, 17.2f, 14, 8.3f, 1.0f, MT_WATER); t.flags |= F_LEVEL; t.lmin = 0.4f; t.lmax = 7.5f; int ti = addo(w, t);
    addo(w, mkLamp(16, 0.6f, 90, L_BEAM, 3, 0.8f)); addo(w, mkLens(16, 8.2f, 90, 4, 1.0f)); sol(ti, t.pos, 0, 0, 7.2f);
    pose(w); v2 f = focusOf(w, P(15.2f, 0.6f), P(16.8f, 0.6f), 90, 550, 3); eyeAt(w, f, NEED_ANY, 0.7f, 0, 0.3f); unpose(w);
}
static void B_upside(World& w) {
    begin2(); ground(w); addo(w, mkTank(16, 17.2f, 22, 14, 12.8f, MT_WATER)); addo(w, mkLamp(16, 0.6f, 90, L_BEAM, 3.4f, 0.6f));
    Obj fat = mkLens(8.5f, 9, 90, 4.4f, 1.3f, 1), pin = mkLens(23.5f, 9, 90, 4.4f, 0.6f, -1); fat.mat = pin.mat = MT_AIR;
    addo(w, mv(fat, 7.6f, 6, 24.4f, 15, true)); int p = addo(w, mv(pin, 7.6f, 6, 24.4f, 15, true));
    pose(w); int e = addo(w, mkSensor(16, 16.2f, NEED_ANY, 1)); float b = fit(w, p, 16, 6, 12.5f, e, 0); w.objs[e].thr = b * 0.65f; unpose(w);
}
static void B_twotanks(World& w) {
    begin2(); ground(w, 16.5f); Obj t = mkTank(9, 16.5f, 10, 6.5f, 2.0f, MT_WATER); t.flags |= F_LEVEL | F_SWAP; t.lmin = 0.4f; t.lmax = 6; int a = addo(w, t);
    t.pos.x = 23; t.liquid = t.mat = MT_OIL; int b = addo(w, t); int A = addo(w, mkLamp(3, 1.6f, 58, L_BEAM, 0.8f, 2.5f)), B = addo(w, mkLamp(29, 1.6f, 122, L_LASER, 0, 6, 450));
    sol(a, P(9, 16.5f), 0, 0, 5, MT_OIL); sol(b, P(23, 16.5f), 0, 0, 4.5f, MT_WATER);
    pose(w); eyeOn(w, A, 'y', 16.05f, NEED_YELLOW, 0.5f); eyeOn(w, B, 'y', 16.05f, NEED_BLUE, 0.5f); unpose(w);
}
static void B_overwall(World& w) {
    begin2(); ground(w); addo(w, mkTank(16, 17.2f, 31.6f, 9, 7.2f, MT_WATER)); int L = addo(w, mkLamp(1.4f, 15.4f, 0, L_LASER, 0, 6, 640)); addo(w, mkWall(19.6f, 12, 20.4f, 17.2f));
    v2 m = P(11.5f, 15.4f); part(w, mir(), 6, 4, m, turnDeg(P(1, 15.4f), m, m + dirOf(-38 * DEG)));
    pose(w); eyeOn(w, L, 'y', 15.4f, NEED_RED, 0.45f); unpose(w);
}
static void B_twofish(World& w) {
    begin2(); ground(w, 16.5f); Obj t = mkTank(20, 16.5f, 18, 4.5f, 3, MT_WATER); t.flags |= F_STIR; addo(w, t); int L = addo(w, mkLamp(0.6f, 4, 0, L_BEAM, 1.8f, 2.4f));
    v2 s = P(15, 4), m = P(24.5f, 4); part(w, pane(3), 4, 14.5f, s, turnDeg(P(0, 4), s, P(16, 14))); part(w, mir(3), 8, 14.5f, m, turnDeg(P(0, 4), m, P(25.5f, 14)));
    pose(w); v2 a = P(16.2f, 15.8f), b = onBeam(w, L, 'y', 15.8f); eyeAt(w, a, NEED_ANY, 0.3f, F_SHIMMER, 0.35f); eyeAt(w, b, NEED_ANY, 0.3f, F_SHIMMER, 0.35f); unpose(w);
}
static void B_glacier(World& w) {
    begin2(); ground(w, 16.5f); addo(w, mkLamp(24, 0.5f, 90, L_BEAM, 10, 0.7f)); addo(w, mkWall(19.8f, 10, 22.2f, 10.6f)); addo(w, mkWall(25.8f, 10, 28.2f, 10.6f));
    int ti = addo(w, mkTank(12, 16.5f, 8, 6, 0, MT_WATER)), ic[2]; for (int k = 0; k < 2; k++) { Obj i = mkIce(21 + k * 6.0f, 10, 2, 1.6f, 1.4f); i.link = ti; i.waterPerMelt = 2.4f; ic[k] = addo(w, i); }
    int L = addo(w, mkLamp(1, 5, 40, L_LASER, 0, 6, 532)); int ln = addo(w, mv(mkLens(17, 5, 90, 3.4f, 0.9f), 15, 2, 30, 9, true));
    pose(w); for (int k = 0; k < 2; k++) { float b = fit(w, ln, 21 + k * 6.0f, 2.5f, 8, ic[k], k); w.objs[ic[k]].thr = g_keep[ic[k]].thr = b * 0.6f; }
    w.objs[ti].level = 4.8f; eyeOn(w, L, 'y', 16.05f, NEED_GREEN, 0.5f); unpose(w);
}
static void B_tidetable(World& w) {
    begin2(); ground(w, 16.8f); addo(w, mkLamp(24, 0.5f, 90, L_BEAM, 9, 0.8f)); addo(w, mkWall(19.9f, 9, 22.1f, 9.6f));
    int ti = addo(w, mkTank(12, 16.8f, 8, 5, 0, MT_WATER)); Obj i = mkIce(21, 9, 1.9f, 1.6f, 1.4f); i.link = ti; i.waterPerMelt = 3.8f; int ic = addo(w, i);
    int L = addo(w, mkLamp(1, 4.5f, 40, L_LASER, 0, 6, 450)); addo(w, mkWall(0, 11, 5.9f, 11.6f)); int sh = gate(w, 5.6f, 14.2f, 5.2f);
    int ln = addo(w, mv(mkLens(17, 5, 90, 3.6f, 0.9f), 15, 2, 30, 10.5f, true));
    pose(w); float b = fit(w, ln, 21, 2.5f, 8, ic, 0); w.objs[ic].thr = g_keep[ic].thr = b * 0.6f; w.objs[ic].melt = 1;
    int k = addo(w, mkSensor(26.6f, 13.5f, NEED_ANY, 1, F_NOGOAL)); b = fit(w, ln, 26.6f, 3, 10.5f, k, 1); w.objs[k].thr = b * 0.55f; linkTo(w, sh, k);
    w.objs[ti].level = 3.8f; w.objs[sh].open = 1; v2 c = onBeam(w, L, 'y', 16.0f); Obj cr = mkCrystal(c.x, c.y, false); cr.a = 0.55f; addo(w, cr); eyeAt(w, P(2.6f, 14.6f), NEED_GREEN, 0.4f); unpose(w);
}

// ================================================================ V. SPECTRA
static const float PR = 24.6f;   // the prism angle that throws a clean fan down and to the right
static void B_slit(World& w) {
    begin2(); ground(w); int L = addo(w, mkLamp(0.6f, 3.4f, 0, L_LASER, 0, 20, 0)); int p = addo(w, rt(mkPrism(7, 3.4f, 0, 2.6f))); sol(p, P(7, 3.4f), PR);
    pose(w); v2 a = onBeam(w, L, 'y', 13.1f, 530), e = onBeam(w, L, 'y', 15.9f, 530); addo(w, mkWall(0, 13, a.x - 0.26f, 13.2f)); addo(w, mkWall(a.x + 0.26f, 13, 32, 13.2f)); eyeAt(w, e, NEED_GREEN, 0.5f); unpose(w);
}
static void tunnel(World& w, float x0, float x1, float y, float half) { addo(w, mkWall(x0, y - half - 0.6f, x1, y - half)); addo(w, mkWall(x0, y + half, x1, y + half + 0.6f)); }
static void B_duet(World& w) {
    begin2(); ground(w); addo(w, mkLamp(0.6f, 9, 0, L_LASER, 0, 6, 640)); addo(w, mkLamp(15, 0.9f, 90, L_LASER, 0, 6, 532)); tunnel(w, 20, 30, 9, 0.6f);
    v2 s = P(15, 9); part(w, pane(), 7, 15, s, turnDeg(P(15, 0), s, P(30, 9)));
    pose(w); eyeAt(w, P(28, 9), NEED_YELLOW, 0.45f); unpose(w);
}
static void B_triad(World& w) {
    begin2(); ground(w); int l[3]; l[0] = addo(w, mkLamp(0.6f, 9, 0, L_LASER, 0, 6, 640)); l[1] = addo(w, mkLamp(11, 0.9f, 90, L_LASER, 0, 6, 532)); l[2] = addo(w, mkLamp(17, 0.9f, 90, L_LASER, 0, 6, 450));
    tunnel(w, 22, 30.5f, 9, 0.6f); v2 a = P(11, 9), b = P(17, 9); part(w, pane(), 6, 15, a, turnDeg(P(11, 0), a, P(30, 9))); part(w, pane(), 10, 15, b, turnDeg(P(17, 0), b, P(30, 9)));
    pose(w); int e = addo(w, mkSensor(28.5f, 9, NEED_WHITE, 1)); c3 m[3];
    for (int k = 0; k < 3; k++) { for (int j = 0; j < 3; j++) w.objs[l[j]].on = j == k; m[k] = rgbAt(w, e); }
    for (int j = 0; j < 3; j++) w.objs[l[j]].on = true;
    // brightnesses that add up to an even white (three equations, Cramer's rule)
    auto det = [](c3 x, c3 y, c3 z) { return x.r * (y.g * z.b - z.g * y.b) - y.r * (x.g * z.b - z.g * x.b) + z.r * (x.g * y.b - y.g * x.b); };
    c3 one = C(1, 1, 1); float D = det(m[0], m[1], m[2]), q[3] = { det(one, m[1], m[2]) / D, det(m[0], one, m[2]) / D, det(m[0], m[1], one) / D }, mx = tmax(q[0], tmax(q[1], q[2]));
    for (int k = 0; k < 3; k++) setBright(w, l[k], clampf(9 * q[k] / mx, 0.5f, 9)); calib(w, e, 0.5f); unpose(w);
}
static void B_overlap(World& w) {
    begin2(); ground(w); const float y[3] = { 3.5f, 7.5f, 11.5f }; for (int k = 0; k < 3; k++) addo(w, mkLamp(0.6f, y[k], 0, L_BEAM, 0.8f, 1.8f));
    auto fl = [](float lo, float hi) { Obj o = mkFilter(0, 0, lo, hi); return o; };
    part(w, fl(515, 700), 6, 15.4f, P(8, y[0]), 0); part(w, fl(515, 700), 9, 15.4f, P(8, y[1]), 0); part(w, fl(400, 572), 12, 15.4f, P(12, y[0]), 0); part(w, fl(400, 490), 15, 15.4f, P(8, y[2]), 0);
    pose(w); eyeAt(w, P(28, y[0]), NEED_GREEN, 0.5f); eyeAt(w, P(28, y[1]), NEED_YELLOW, 0.5f); eyeAt(w, P(28, y[2]), NEED_BLUE, 0.5f); unpose(w);
}
static void B_gathering(World& w) {
    begin2(); ground(w); int L = addo(w, mkLamp(0.6f, 3.4f, 0, L_BEAM, 0.35f, 6)); addo(w, mkPrism(6, 3.4f, PR, 2.6f)); int ln = addo(w, mv(mkLens(24, 5, 90, 3.4f, 1.15f), 1, 1, 31, 15.5f, true));
    std::vector<v2> p = beam(w, L); v2 X = p[2], d = norm(p[3] - p[2]); sol(ln, X + d * 6.0f, atan2f(d.y, d.x) / DEG);
    pose(w); v2 c = X + d * 6.0f; Obj s = mkSensor(c.x, c.y, NEED_ANY, 1); s.pr = 0.3f; int e = addo(w, s); bestPlace(w, e, c + d * 3.0f, c + d * 8.0f, 60, e); v2 at = w.objs[e].pos; w.objs.pop_back(); eyeAt(w, at, NEED_WHITE, 0.55f, 0, 0.35f); unpose(w);
}
static void B_twobirds(World& w) {
    begin2(); ground(w); addo(w, mkLamp(3, 16.4f, -90, L_BEAM, 1.0f, 2.5f)); v2 m = P(3, 5); part(w, mir(2.4f), 20, 15, m, turnDeg(P(3, 16), m, P(30, 5)));
    int c = addo(w, mv(mkCrystal(25, 15, false), 1, 1, 31, 16.4f, false)); sol(c, P(13, 5), 0);
    addo(w, mkWall(10.4f, 9.5f, 11, 17.2f)); addo(w, mkWall(15, 9.5f, 15.6f, 17.2f));
    pose(w); eyeAt(w, P(28.5f, 5), NEED_YELLOW, 0.5f); eyeAt(w, P(13, 15), NEED_GREEN, 0.45f); unpose(w);
}
static void B_harvest(World& w) {
    begin2(); ground(w); int L = addo(w, mkLamp(0.6f, 3, 0, L_BEAM, 0.35f, 8)); int p = addo(w, rt(mkPrism(7, 3, 0, 2.6f))); sol(p, P(7, 3), PR); addo(w, mkWall(0, 9, 7.5f, 9.6f));
    int c = addo(w, mv(mkCrystal(26, 14, false), 1, 1, 31, 16.4f, false)); w.objs[c].a = 0.5f;
    w.objs[p].ang = PR * DEG; w.objs[c].pos = P(-50, -50); v2 b = onBeam(w, L, 'y', 13.0f, 445), r = onBeam(w, L, 'y', 16.0f, 655); w.objs[p].ang = 0; w.objs[c].pos = P(26, 14); sol(c, b, 0);
    pose(w); eyeAt(w, r, NEED_RED, 0.45f); eyeAt(w, P(3, 13.5f), NEED_GREEN, 0.45f); unpose(w);
}
static void B_tithe(World& w) {
    begin2(); ground(w); int L = addo(w, mkLamp(0.6f, 7.5f, 0, L_BEAM, 0.4f, 8)); int p = addo(w, rt(mkPrism(17, 7.5f, 0, 2.6f))); sol(p, P(17, 7.5f), PR); addo(w, mkWall(10.5f, 4.4f, 32, 5));
    v2 s = P(8, 7.5f), m = P(8, 2.6f); part(w, pane(), 4, 15, s, turnDeg(P(0, 7.5f), s, m)); part(w, mir(), 8, 15, m, turnDeg(s, m, P(27, 2.6f)));
    pose(w); eyeAt(w, P(27, 2.6f), NEED_WHITE, 0.5f); eyeAt(w, onBeam(w, L, 'y', 15.8f, 655), NEED_RED, 0.4f); eyeAt(w, onBeam(w, L, 'y', 15.8f, 445), NEED_BLUE, 0.4f); unpose(w);
}
static void B_alloy(World& w) {
    begin2(); ground(w); int r = addo(w, mkLamp(0.6f, 12, 0, L_LASER, 0, 3, 640)), b = addo(w, mkLamp(0.6f, 3, 0, L_LASER, 0, 6, 450)); tunnel(w, 20, 30, 12, 0.9f);
    v2 m = P(16, 3); part(w, mir(), 6, 15.4f, m, turnDeg(P(0, 3), m, P(16, 12))); int c = addo(w, mv(mkCrystal(10, 7, false), 1, 1, 31, 16.4f, false)); sol(c, P(16, 12), 0);
    pose(w); int e = addo(w, mkSensor(25, 12, NEED_YELLOW, 1)); w.objs[r].on = false; c3 g = rgbAt(w, e); w.objs[r].on = true; w.objs[b].on = false; c3 q = rgbAt(w, e); w.objs[b].on = true;
    setBright(w, r, clampf(3 * (g.g - g.r) / (q.r - q.g), 0.1f, 8)); calib(w, e, 0.5f); unpose(w);
}

// ================================================================ VI. CLOCKWORK
static void B_pinwheel(World& w) {
    begin2(); ground(w); addo(w, mkLamp(4, 16.4f, -90, L_LASER, 0, 7, 532)); addo(w, mkWall(8, 0, 8.6f, 8.3f)); addo(w, mkWall(8, 9.7f, 8.6f, 17.2f));
    Obj s = mkRect(16, 9, 2.4f, 0.16f, -45, MT_MIRROR); s.baseAng = -45 * DEG; s.sweepAmp = 25 * DEG; s.sweepPer = 7; addo(w, s);
    v2 m = P(4, 9), n = P(22.5f, 1.8f); part(w, mir(), 12, 15.5f, m, turnDeg(P(4, 16), m, P(16, 9))); part(w, mir(), 20, 15.5f, n, turnDeg(P(16, 9), n, P(28, 13)));
    addo(w, mkSensor(16, 2.5f, NEED_ANY, 0.25f, F_LATCH)); addo(w, mkSensor(11, 3, NEED_ANY, 0.25f, F_LATCH)); addo(w, mkSensor(28, 13, NEED_ANY, 0.25f, F_LATCH));
}
static void B_curtain(World& w) {
    begin2(); ground(w); addo(w, mkLamp(0.6f, 11, 0, L_BEAM, 1.2f, 1)); int wl = addo(w, mkRect(17, 3.2f, 0.6f, 2.4f, 0, MT_WALL)); int r = addo(w, mkRope(17, 0, 2.0f, wl, 11, 0.35f));
    addo(w, mkLamp(0.6f, 15, 0, L_LASER, 0, 6, 640)); addo(w, mkSensor(27, 11, NEED_ANY, 0.15f, F_DARK));
    v2 a = P(11, 15), b = P(11, 1); part(w, mir(), 21, 15.6f, a, turnDeg(P(0, 15), a, b)); part(w, mir(), 25, 15.6f, b, turnDeg(a, b, P(17, 1)));
    pose(w); w.objs[wl].pos.y = 11; w.objs[r].burnt = true; eyeAt(w, P(27.5f, 1.4f), NEED_RED, 0.3f); unpose(w);
}
static void B_doubledrop(World& w) {
    begin2(); ground(w); addo(w, mkLamp(0.6f, 10, 0, L_BEAM, 3.4f, 0.6f)); int ln = addo(w, mkLens(11.5f, 3.7f, 0, 4, 1.0f)), mm = addo(w, mkRect(14.5f, 6.3f, 2.8f, 0.16f, 45, MT_MIRROR));
    addo(w, mkWall(13.4f, 4, 15.6f, 4.4f)); int r0 = addo(w, mkRope(11.5f, 0, 1.7f, ln, 10, 0.7f)), r1 = addo(w, mkRope(14.5f, 4.4f, 1.8f, mm, 10, 0.7f)); addo(w, mkWall(22, 6, 22.6f, 17.2f));
    v2 lz = P(31.4f, 14), m = P(27, 3.5f); Obj l = mkLamp(lz.x, lz.y, 180, L_LASER, 0, 7, 640); l.flags |= F_ROT; int li = addo(w, l); v2 d = m - lz; sol(li, lz, atan2f(d.y, d.x) / DEG);
    int mi = part(w, mir(), 26, 15.6f, m, turnDeg(lz, m, P(11.5f, 0.85f))); sol(mi, m, turnDeg(lz, m, P(14.5f, 5.0f)), 1);
    pose(w); w.objs[ln].pos.y = w.objs[mm].pos.y = 10; w.objs[r0].burnt = w.objs[r1].burnt = true; int e = addo(w, mkSensor(14.5f, 12, NEED_ANY, 1)); bestPlace(w, e, P(14.5f, 12.1f), P(14.5f, 15), 50, e); calib(w, e, 0.5f); unpose(w);
}
static void B_holddoor(World& w) {
    begin2(); ground(w); addo(w, mkLamp(0.6f, 8, 0, L_LASER, 0, 7, 640)); addo(w, mkWall(19.7f, 0, 20.3f, 6.5f)); addo(w, mkWall(19.7f, 9.5f, 20.3f, 17.2f)); int sh = gate(w, 20, 8, 3, true);
    v2 s = P(9, 8), m = P(27.5f, 8); part(w, pane(), 5, 15.6f, s, turnDeg(P(0, 8), s, P(11, 14))); part(w, mir(), 14, 15.6f, m, turnDeg(P(0, 8), m, P(25, 14.5f)));
    pose(w); w.objs[sh].open = 1; int k = eyeAt(w, P(11, 14), NEED_RED, 0.5f, F_NOGOAL); linkTo(w, sh, k); eyeAt(w, P(25, 14.5f), NEED_RED, 0.5f); unpose(w);
}
static void B_combination(World& w) {
    begin2(); ground(w); addo(w, mkLamp(0.6f, 3.4f, 0, L_LASER, 0, 6, 532)); int g[2];
    for (int k = 0; k < 2; k++) { float x = 12 + k * 9.0f; addo(w, mkWall(x - 0.3f, 0, x + 0.3f, 1.9f)); addo(w, mkWall(x - 0.3f, 4.9f, x + 0.3f, 17.2f)); g[k] = gate(w, x, 3.4f, 3); }
    v2 e[3] = { P(5, 14), P(18.5f, 14), P(25, 14) }, p[3] = { P(9, 3.4f), P(14.5f, 3.4f), P(28.5f, 3.4f) }; addo(w, mkWall(17.8f, 9.5f, 20.7f, 10.1f));
    int m = part(w, mir(), 9, 15.6f, p[0], turnDeg(P(0, 3.4f), p[0], e[0])); for (int k = 1; k < 3; k++) sol(m, p[k], turnDeg(P(0, 3.4f), p[k], e[k]), k);
    int k0 = addo(w, mkSensor(e[0].x, e[0].y, NEED_ANY, 0.35f, F_NOGOAL)), k1 = addo(w, mkSensor(e[1].x, e[1].y, NEED_ANY, 0.35f, F_NOGOAL)); addo(w, mkSensor(e[2].x, e[2].y, NEED_GREEN, 0.35f));
    w.objs[g[0]].link = k0; w.objs[g[1]].link = k1;
}
static void B_blackout(World& w) {
    begin2(); ground(w); addo(w, mkLamp(14, 0.8f, 90, L_BEAM, 1.2f, 1.2f)); addo(w, mkLamp(0.6f, 8, 0, L_LASER, 0, 6, 640)); int k = addo(w, mkSensor(14, 14, NEED_ANY, 0.1f, F_DARK | F_NOGOAL));
    addo(w, mkWall(20.7f, 0, 21.3f, 6.5f)); addo(w, mkWall(20.7f, 9.5f, 21.3f, 17.2f)); int sh = gate(w, 21, 8, 3, true); w.objs[sh].link = k;
    part(w, mkRect(0, 0, 2.6f, 0.5f, 0, MT_WALL), 5, 15.4f, P(14, 4), 0); v2 m = P(27, 8); part(w, mir(), 8.5f, 15.6f, m, turnDeg(P(0, 8), m, P(28.5f, 2.5f)));
    pose(w); w.objs[sh].open = 1; eyeAt(w, P(28.5f, 2.5f), NEED_RED, 0.5f); unpose(w);
}
static void B_metronome(World& w) {
    begin2(); ground(w); Obj l = mkLamp(2, 8.5f, 0, L_BEAM, 0.3f, 5); l.sweepAmp = 17 * DEG; l.sweepPer = 6; addo(w, l); int ln = addo(w, mv(mkLens(14, 8.5f, 0, 4.8f, 1.3f), 3.4f, 8.5f, 14, 8.5f, false)); sol(ln, P(6.9f, 8.5f), 0);
    const float y[4] = { 6.7f, 7.85f, 9.15f, 10.3f }; for (int k = 0; k < 4; k++) addo(w, mkWall(16.5f, y[k] - 0.15f, 30.5f, y[k] + 0.15f));
    for (int k = 0; k < 3; k++) addo(w, mkSensor(29, (y[k] + y[k + 1]) * 0.5f, NEED_ANY, 0.45f, F_LATCH));
}
static void B_lamplighter(World& w) {
    begin2(); ground(w, 16.8f); addo(w, mkLamp(6, 1.4f, 90, L_BEAM, 4, 0.8f)); int ln = addo(w, mv(mkLens(3.4f, 9, 90, 4.2f, 1.0f), 2.4f, 2, 18, 11, true)), cd = addo(w, mkCandle(6, 16.8f, 1.4f, 3));
    addo(w, mkWall(21.7f, 0, 22.3f, 4.5f)); addo(w, mkWall(21.7f, 7.5f, 22.3f, 16.8f)); int sh = gate(w, 22, 6, 3); addo(w, mkLamp(11, 15.8f, -90, L_LASER, 0, 6, 532));
    v2 a = P(11, 11), b = P(18, 11), c = P(18, 6); part(w, mir(), 14, 2.4f, a, turnDeg(P(11, 15), a, b)); part(w, mir(), 17, 2.4f, b, turnDeg(a, b, c)); part(w, mir(), 20, 2.4f, c, turnDeg(b, c, P(28, 6)));
    addo(w, mkWall(10, 4.5f, 16.5f, 5.1f)); addo(w, mkWall(12.6f, 5.1f, 13.2f, 9.8f));
    pose(w); float h = fit(w, ln, 6, 3, 11, cd, 0); w.objs[cd].thr = g_keep[cd].thr = h * 0.6f; w.objs[cd].lit = true; w.objs[sh].open = 1;
    int k = eyeAt(w, P(16.5f, 15.4f), NEED_ANY, 0.5f, F_NOGOAL); linkTo(w, sh, k); eyeAt(w, P(28, 6), NEED_GREEN, 0.5f); unpose(w);
}
static void B_contraption(World& w) {
    begin2(); ground(w, 16.8f); addo(w, mkLamp(0.6f, 10, 0, L_BEAM, 3.6f, 0.7f)); int ln = addo(w, mkLens(9, 3.8f, 0, 4.2f, 1.0f)), rp = addo(w, mkRope(9, 0, 1.7f, ln, 10, 0.25f));
    w.objs[ln].pos.y = 10; v2 f = focusOf(w, P(0.6f, 9), P(0.6f, 11), 0, 550, 2); w.objs[ln].pos.y = 3.8f; addo(w, mkWall(f.x - 1, f.y + 1.6f, f.x + 1, f.y + 2.2f)); int cd = addo(w, mkCandle(f.x, f.y + 1.6f, 1.4f, 1));
    addo(w, mkLamp(31.4f, 14.5f, 180, L_LASER, 0, 6, 532)); v2 R = P(24, 14.5f), E = P(24, 3); Obj m = mkRect(R.x, R.y, 2.0f, 0.16f, 0, MT_MIRROR); m.flags |= F_RELAY; m.flipAng = turnDeg(P(31, 14.5f), R, E) * DEG; m.baseAng = m.ang = m.flipAng + 25 * DEG; int ry = addo(w, m);
    addo(w, mkLamp(28, 12.8f, -90, L_LASER, 0, 7, 640)); addo(w, mkWall(26.5f, 5.5f, 29.5f, 6.1f)); v2 a = P(28, 9), b = P(19.5f, 9), t = P(9, 0.85f); part(w, mir(), 17, 15.4f, a, turnDeg(P(28, 12), a, b)); part(w, mir(), 20.5f, 15.4f, b, turnDeg(a, b, t));
    pose(w); w.objs[ln].pos.y = 10; w.objs[rp].burnt = true; float h = probeLux(w, cd); w.objs[cd].thr = g_keep[cd].thr = h * 0.5f; w.objs[cd].lit = true; w.objs[ry].ang = m.flipAng;
    int k = eyeAt(w, P(16.5f, 3.4f), NEED_ANY, 0.5f, F_NOGOAL); linkTo(w, ry, k); eyeAt(w, E, NEED_GREEN, 0.5f); unpose(w);
}

// ================================================================ VII. MASTERWORK
static void B_dimmer(World& w) {
    begin2(); ground(w); addo(w, mkLamp(0.6f, 4.5f, 0, L_LASER, 0, 6, 532)); addo(w, mkLamp(0.6f, 10.5f, 0, L_LASER, 0, 6, 640));
    part(w, pane(), 6, 15, P(10, 4.5f), 90); part(w, pane(), 10, 15, P(10, 10.5f), 90); part(w, pane(), 14, 15, P(15, 10.5f), 90);
    pose(w); eyeAt(w, P(27, 4.5f), NEED_GREEN, 0.7f, F_GENTLE); eyeAt(w, P(27, 10.5f), NEED_RED, 0.7f, F_GENTLE); unpose(w);
}
static void B_twopipes(World& w) {
    begin2(); ground(w); addo(w, mkLamp(0.8f, 5, 0, L_BEAM, 0.4f, 7)); Obj f; f.kind = K_FIBER; f.mat = MT_GLASS; f.b = 0.35f;
    f.path = { P(10, 5), P(13, 5), P(16.5f, 4), P(20, 3), P(22.5f, 2.8f), P(25, 2.8f) }; addo(w, f); f.path = { P(10, 13), P(13, 13), P(16.5f, 12.2f), P(20, 11), P(22.5f, 10.8f), P(25, 10.8f) }; addo(w, f);
    addo(w, mkWall(22.2f, 0, 22.8f, 2.2f)); addo(w, mkWall(22.2f, 3.4f, 22.8f, 10.2f)); addo(w, mkWall(22.2f, 11.4f, 22.8f, 17.2f));
    v2 s = P(5, 5), m = P(5, 13); part(w, pane(), 14, 15.6f, s, turnDeg(P(0, 5), s, m)); part(w, mir(), 18, 15.6f, m, turnDeg(s, m, P(12, 13)));
    pose(w); eyeAt(w, P(27, 2.8f), NEED_ANY, 0.35f); eyeAt(w, P(27, 10.8f), NEED_ANY, 0.35f); unpose(w);
}
static void B_pinholes(World& w) {
    begin2(); addo(w, mkLamp(1.5f, 9, 0, L_CONE, 34, 3)); Obj l = mkLens(0, 9, 0, 4, 1.4f); l.pos.x = 12; int A = addo(w, mv(l, 3.4f, 9, 12.5f, 9, false)); l.pos.x = 16.4f; int B = addo(w, mv(l, 16, 9, 24, 9, false));
    addo(w, mkWall(14, 0, 14.4f, 8.6f)); addo(w, mkWall(14, 9.4f, 14.4f, 18)); addo(w, mkWall(25.4f, 0, 25.8f, 8.6f)); addo(w, mkWall(25.4f, 9.4f, 25.8f, 18));
    pose(w); w.objs[B].pos.y = -50; Obj t = mkSensor(14.2f, 9, NEED_ANY, 1); t.pr = 0.3f; int e = addo(w, t); bestPlace(w, A, P(4, 9), P(12.5f, 9), 85, e); sol(A, w.objs[A].pos, 0);
    w.objs[e].pos = P(27.6f, 9); w.objs[e].pr = 0.4f; bestPlace(w, B, P(16, 9), P(24, 9), 80, e); sol(B, w.objs[B].pos, 0); calib(w, e, 0.6f); unpose(w);
}
static void B_telescope(World& w) {
    begin2(); addo(w, mkLamp(0.6f, 9, 0, L_BEAM, 4.2f, 0.5f)); int A = addo(w, mv(mkLens(4, 9, 0, 4.8f, 1.2f), 2, 9, 16, 9, false)), B = addo(w, mv(mkLens(7, 9, 0, 2.6f, 0.9f), 2, 9, 16, 9, false)); sol(A, P(5, 9), 0);
    addo(w, mkWall(18, 0, 30, 8.1f)); addo(w, mkWall(18, 9.9f, 30, 18)); pose(w); int e = addo(w, mkSensor(28.5f, 9, NEED_ANY, 1)); bestPlace(w, B, P(9, 9), P(16, 9), 70, e); sol(B, w.objs[B].pos, 0); calib(w, e, 0.65f); unpose(w);
}
static void B_dunes(World& w) {
    begin2(); ground(w); int L = addo(w, mkLamp(0.6f, 11, 0, L_LASER, 0, 6, 640)); int g = addo(w, mv(mkGrin(6, 14.4f, 0, 7, 4), 1, 1, 14, 14.4f, true)); sol(g, P(6.5f, 11), 180);
    addo(w, mkWall(15, 6.5f, 17.5f, 17.2f)); int m = part(w, mir(), 22, 15.6f, P(-50, -50), 0); pose(w); std::vector<v2> p = beam(w, L); v2 h = p.back(); crossYLast(p, 2.0f, h);
    v2 d = norm(p[p.size() - 1] - p[p.size() - 2]), E = P(27, 14); for (auto& s : g_sol) if (s.oi == m) { s.pos = h; s.ang = mirrorAng(d, norm(E - h)); } applySol(w, -1); eyeAt(w, E, NEED_RED, 0.45f); unpose(w);
}
static void B_twinkiln(World& w) {
    begin2(); ground(w); addo(w, mkLamp(16, 0.5f, 90, L_BEAM, 13, 0.75f)); int L = addo(w, mkLamp(0.6f, 11.35f, 0, L_LASER, 0, 6, 532)); int ln = addo(w, mv(mkLens(6, 6, 90, 4, 0.9f), 2, 2, 30, 8.4f, true));
    addo(w, mkWall(10.9f, 12, 14.1f, 12.6f)); int a = addo(w, mkSand(12.5f, 12, 1.1f, 0.8f, 1.0f, 2.0f)); Obj k0 = w.objs[a]; meltSand(w.objs[a]); v2 c = onBeam(w, L, 'x', 19.5f); float yb = c.y + 0.4f; w.objs[a] = k0;
    addo(w, mkWall(17.9f, yb + 1, 21.1f, yb + 1.6f)); int b = addo(w, mkSand(19.5f, yb + 1, 1.1f, 0.8f, 1.0f, 2.0f));
    pose(w); float h = fit(w, ln, 12.5f, 2.5f, 8.4f, a, 0); w.objs[a].thr = g_keep[a].thr = h * 0.6f; h = fit(w, ln, 19.5f, 2.5f, 8.4f, b, 1); w.objs[b].thr = g_keep[b].thr = h * 0.6f;
    meltSand(w.objs[a]); meltSand(w.objs[b]); eyeOn(w, L, 'x', 28.5f, NEED_GREEN, 0.45f); unpose(w);
}
static void B_lantern(World& w) {
    begin2(); ground(w, 16.5f); Obj t = mkTank(20, 16.5f, 18, 8.6f, 7, MT_OIL); t.flags |= F_SWAP; int ti = addo(w, t); sol(ti, t.pos, 0, 0, 7, MT_WATER); Obj c = mkCrystal(20, 15.5f, false); c.a = 0.6f; addo(w, c);
    addo(w, mkLamp(0.6f, 3, 0, L_LASER, 0, 6, 450)); addo(w, mkWall(12, 0, 12.6f, 5)); v2 a = P(6, 3), b = P(6, 7), d = P(20, 7);
    part(w, mir(), 3, 14, a, turnDeg(P(0, 3), a, b)); part(w, mir(), 6, 14, b, turnDeg(a, b, d)); part(w, mir(), 9, 14, d, turnDeg(b, d, P(20, 15)));
    pose(w); eyeAt(w, P(25, 4), NEED_GREEN, 0.5f); unpose(w);
}
static void B_labyrinth(World& w) {
    begin2(); ground(w); addo(w, mkLamp(0.6f, 2.6f, 0, L_LASER, 0, 7, 640)); addo(w, mkWall(7.7f, 0, 8.3f, 13)); addo(w, mkWall(15.7f, 5, 16.3f, 17.2f)); addo(w, mkWall(23.7f, 0, 24.3f, 7.3f)); addo(w, mkSensor(29, 5, NEED_ANY, 0.15f, F_DARK));
    v2 p[7] = { P(0, 2.6f), P(4, 2.6f), P(4, 15), P(12, 15), P(12, 2.6f), P(20, 2.6f), P(28.5f, 15.2f) }; const float sx[5] = { 18, 20.4f, 22.8f, 25.6f, 28 };
    for (int k = 0; k < 5; k++) part(w, mir(1.8f), sx[k], 16.2f, p[k + 1], turnDeg(p[k], p[k + 1], p[k + 2]));
    pose(w); eyeAt(w, p[6], NEED_RED, 0.4f); unpose(w);
}
static void B_grand(World& w) {
    begin2(); ground(w, 16.8f); addo(w, mkLamp(16.7f, 0.5f, 90, L_BEAM, 15.8f, 0.8f)); int ln = addo(w, mv(mkLens(5, 5, 90, 4, 0.9f), 2.5f, 2, 27, 10.4f, true));
    addo(w, mkWall(9, 12, 12, 12.6f)); int sa = addo(w, mkSand(10.5f, 12, 1.1f, 0.8f, 1.0f, 2)); addo(w, mkWall(14.8f, 12, 19.7f, 12.6f)); int ti = addo(w, mkTank(15.5f, 16.8f, 5, 4, 0, MT_WATER));
    Obj i = mkIce(16, 12, 2, 1.6f, 1.4f); i.link = ti; i.waterPerMelt = 3.4f; int ic = addo(w, i); int cd = addo(w, mkCandle(22.6f, 16.8f, 1.4f, 3));
    int B = addo(w, mkLamp(0.6f, 11.6f, 0, L_LASER, 0, 6, 450)), R = addo(w, mkLamp(3, 16.4f, -13, L_LASER, 0, 6, 640)); addo(w, mkWall(26, 11.4f, 32, 12)); addo(w, mkWall(26, 5.6f, 26.6f, 13.6f));
    pose(w); float h = fit(w, ln, 10.5f, 2.5f, 10, sa, 0); w.objs[sa].thr = g_keep[sa].thr = h * 0.6f; h = fit(w, ln, 16, 2.5f, 10, ic, 1); w.objs[ic].thr = g_keep[ic].thr = h * 0.6f; h = fit(w, ln, 22.6f, 5, 10.4f, cd, 2); w.objs[cd].thr = g_keep[cd].thr = h * 0.6f;
    meltSand(w.objs[sa]); w.objs[ic].melt = 1; w.objs[ti].level = 3.4f; w.objs[cd].lit = true; v2 c = onBeam(w, B, 'x', 27); addo(w, mkCrystal(c.x, c.y, false));
    eyeAt(w, P(30, clampf(c.y + 2, 2.5f, 9)), NEED_GREEN, 0.45f); eyeOn(w, R, 'x', 18.8f, NEED_RED, 0.5f); eyeAt(w, P(29.4f, 14), NEED_ANY, 0.45f); unpose(w);
}
