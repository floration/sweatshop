// app.h - the studio's state: scene set up for the ray tracer, camera, history, files, rolling
#pragma once
#include "phys.h"
#include "games.h"
#include "materials.h"
#include "snd.h"
#include "stl.h"
#include "gif.h"
#include "ui.h"

static void lin(u32 c, float* o, float k = 1) { for (int i = 0; i < 3; i++) o[i] = powf((c >> (16 - i * 8) & 255) / 255.f, 2.2f) * k; }
static void put(float* o, vec3 v, float w = 0) { o[0] = v.x; o[1] = v.y; o[2] = v.z; o[3] = w; }
static const int TABLES = 7;
static const u32 TABLE_COL[TABLES] = { 0x34906A, 0x6A4026, 0xE8E4E0, 0x0C0A10, 0x4A2418, 0x8A8E98, 0x7A6A60 };

enum { ON_DIE, ON_PROP, ON_LAMP, ON_ROOM };
enum { KEEP_ALL, KEEP_HIGH, KEEP_LOW, DROP_LOW, KEEPS };
static const char* KEEP[KEEPS] = { "Add everything", "Highest die only", "Lowest die only", "Drop the lowest" };
struct Shot { const char* name; int w, h; };
static const Shot SHOTS[6] = { { "1920 x 1080", 1920, 1080 }, { "2560 x 1440", 2560, 1440 }, { "3840 x 2160", 3840, 2160 }, { "Square 2048", 2048, 2048 }, { "Portrait 1080 x 1350", 1080, 1350 }, { "Banner 3000 x 1000", 3000, 1000 } };
static const char* QUALITY[3] = { "Quick", "Good", "Spotless" };
static const int QFRAMES[3] = { 60, 150, 420 };
struct Step { std::string text, name; };
// what an impossible die (styles from ST_TESS on) or a die with a second one inside remembers between two frames
struct Fx { bool init = false; quat in, inT, l, r; vec3 ax{ 0, 1, 0 }; float sgn = 1, seed = 0, bead = 0, bead0 = 0, beadT = 0; int walls[3] = { 7, 7, 7 }, depth = 0; std::vector<int> more; float cam[21][7]; };   // in: how the small die lies in the big one. l, r: the tesseract, turned in four dimensions (every corner v becomes l v r). ax, sgn: the plane it turns in during this roll. bead: where the light on the Moebius band is, in sides. walls: the sides lightning struck, 7 none. depth, cam: how deep the fractal went and the way of the eye down there (place, direction, distance to the surface). more: sides that count on top of the one in A.rolled
struct PaneAt { float x0, y0, x1, y1; int die; float level; };
struct App {
    HWND hwnd = 0; std::string home, status; double statusT = 0; bool wantFrame = true, noShell = false, sound = true, quit = false; SetDef set; Stage g; World w; Rng rng{ 1 }; int sel = 0, face = 0, tab = 0, on = ON_DIE, selP = 0, selL = 0, dock = 0, hand = ROLL_HAND, scroll = 0; bool all = true, close = false, place = false, hidden = false;
    float yaw = .12f, pitch = .62f, dist = 12.5f; vec3 aim; float yawT = .12f, pitchT = .62f, distT = 12.5f; vec3 aimT; int grab = -1, drag = 0, dragX = 0, dragY = 0, lastX = 0, lastY = 0; vec3 grabV, grabO; bool moved = false;
    std::vector<Step> hist; int at = 0, swaps = 0; GScene gs, prev; int lightN = 0, viewN = 0, level = 0; double lastT = 0; float ms = 0; bool showRoll = false; std::vector<int> rolled; std::vector<std::vector<u32>> thumbs, ownThumbs; std::vector<Preset> own; int brush = 2; std::vector<int> fair; int fairShape = -1; std::string path; std::vector<std::string> recent; int uw = 0, uh = 0, side = 280;   // side: how wide the theme's columns are
    int keep = 0; float bonus = 0; std::vector<std::string> log; std::vector<int> totals; int shot = 1, quality = 1; Look clip; std::string clipFont; bool hasClip = false, mine = false; Reading read; int gstate = 0;
    int framed = 0;   // who chose the camera: 0 the hand on the wheel, 1 the lined up table, 2 the result, 3 a throw
    bool motion = true, live = false; bool swift = true;   /* swift: while something moves the picture is carried on from the last one instead of gathered from nothing (Options) */ float clock = 0; int fairSpin = 0;   // motion: colors, lights and liquids may move by themselves; live: something on the table does right now; clock: their time in seconds. read: what the last roll came to. gstate: what the game remembers. mine: games keep my dice and table
    std::vector<Fx> fx; Rng fxRng{ 77 }; bool reveal = false, fxReady = true; float fxT = 0, fxLen = 0, fxAfter = 0; std::vector<PaneAt> panes;   // reveal: the dice lie still and the impossible ones are showing what they came to, for fxLen seconds, fxT of them gone. fxAfter: seconds since that was over. panes: where the views into the fractals are, in parts of the window
    DieDef& D() { return set.d[sel]; } SceneDef& S() { return set.s; }
} A;
static int fxKind(const DieDef& d) { const int k = g_shape[d.shape].fx; return k >= ST_TESS ? k : 0; }
static bool twin(const DieDef& d) { return !fxKind(d) && (int)(d.look.f[F_CORE] + .5f) == CO_DIE && d.look.f[F_CAGE] <= .005f && d.look.f[F_METAL] < .5f; }   // a small die shut in a bigger one: it tumbles by itself and counts too
static int tessFace(const quat& l, const quat& r) {   // the square of the tesseract that is nearest to the eye in the fourth direction. There are 24: two of the four axes are fixed at one end each. The shader finds it the same way
    float w[4]; for (int k = 0; k < 4; k++) { quat e = { k == 0 ? 1.f : 0.f, k == 1 ? 1.f : 0.f, k == 2 ? 1.f : 0.f, k == 3 ? 1.f : 0.f }; w[k] = qmul(qmul(l, e), r).w; } int c = 0; for (int k = 1; k < 4; k++) if (fabsf(w[k]) > fabsf(w[c])) c = k; int d = c ? 0 : 1; for (int k = 0; k < 4; k++) if (k != c && fabsf(w[k]) > fabsf(w[d])) d = k; if (c > d) std::swap(c, d);
    return (c == 0 ? d - 1 : c == 1 ? d + 1 : 5) * 4 + (w[c] < 0 ? 1 : 0) + (w[d] < 0 ? 2 : 0);
}
static float bulbDE(vec3 p, int it) {   // how far it is to the Mandelbulb at least. bulb() in common.glsl is the same
    vec3 z = p; float dr = 1, r = 0; for (int i = 0; i < it; i++) { r = len(z); if (r > 2) break; const float th = acosf(clampf(z.z / std::max(r, 1e-9f), -1, 1)) * 8, ph = atan2f(z.y, z.x) * 8, r7 = r * r * r * r * r * r * r; dr = r7 * 8 * dr + 1; z = vec3(sinf(th) * cosf(ph), sinf(ph) * sinf(th), cosf(th)) * (r7 * r) + p; } return .5f * logf(std::max(r, 1e-9f)) * r / dr;
}
static int bulbIts(float dist) { return std::max(7, std::min(14, 7 + (int)(log2f(2.6f / std::max(dist, 1e-5f)) * .7f))); }   // finer the closer the eye is
static bool bulbRay(vec3 o, vec3 d, float eps, int it, float& t) { t = 0; for (int k = 0; k < 400; k++) { const float e = bulbDE(o + d * t, it); if (e < eps * std::max(t, .02f)) return true; t += e * .7f; if (t > 6) return false; } return true; }
static float fxLevelTime(int depth) { return clampf(4.5f / std::max(1, depth), .3f, .9f); }
static const int TH = 52, LIGHT_GOAL = 150, VIEW_GOAL = 90;
static void say(const std::string& s) { A.status = s; A.statusT = nowMs(); A.wantFrame = true; }

// how much open sky a die sees: next to nothing at the bottom of a cup
static float openSky(const std::vector<Part>& pt, const SceneDef& s, const Stage& g, vec3 p) {
    static std::vector<vec3> dir; if (dir.empty()) for (int i = 0; i < 24; i++) { float y = 1 - (i + .5f) / 24 * .92f, a = i * 2.39996f, r = sqrtf(1 - y * y); dir.push_back(vec3(cosf(a) * r, y, sinf(a) * r)); } int free_ = 0;
    for (auto& d : dir) { bool hit = false; for (auto& q : g.grp) { vec3 o = q.c - p; float b = dot(o, d); if (dot(o, o) - b * b > q.r * q.r * 1.3f) continue; for (int i = q.first; i < q.first + q.n && !hit; i++) { if (pt[i].flags & PF_DECOR) continue; if (q.def >= 0) { const PropDef& e = s.prop[q.def]; if (pt[i].slot == 2 || (q.inner ? e.matC : pt[i].slot ? e.matB : e.matA) == MT_CLEAR) continue; } float t = 1e9f; hit = partRay(pt[i], p, d, t); } if (hit) break; } free_ += !hit; } return .14f + .86f * free_ / 24.f;
}
static u32 d_neon(const DieDef& d) { return d.look.c[K_NEON]; }
static bool hovers(const DieDef& d) { return d.look.f[F_HOVER] > .5f; }
static bool livesOn(const DieDef& d, const Body& b) {   // does this die move or change while it just lies there
    int ch = (int)d.look.f[F_CHANGE], co = (int)d.look.f[F_CORE]; if (fxKind(d)) return fxKind(d) == ST_STORM; /* the clouds never stand still */ if (ch == CH_FADE || ch == CH_CYCLE || hovers(d)) return true; if (d.look.f[F_CAGE] > 0 || co < CO_LIQUID) return false;
    return co == CO_POTION || co == CO_LIQUID || co == CO_FLOATING || co == CO_LED || co == CO_HOLE || (co == CO_HOURGLASS && b.rest < 21);
}
static void fillScene(GScene& g, const SetDef& set, const World& w, const Stage& st, float aspect, vec3 eye, vec3 aim, float focus) {
    memset(&g, 0, sizeof g); const SceneDef& s = set.s; vec3 f = norm(aim - eye), r = norm(cross(f, vec3(0, 1, 0))), u = cross(r, f); put(g.cam[0], eye); put(g.cam[1], r, aspect); put(g.cam[2], u, .26f); put(g.cam[3], f, focus);
    float am = s.amb * s.bright; for (int i = 0; i < 3; i++) lin(s.sky[i], g.sky[i], am); /* sky[3], the fog, stays black */ g.cnt[0] = (int)set.d.size(); int nb = 0, no = 0;
    for (size_t i = 0; i < s.lamp.size(); i++) {
        const LampDef& l = s.lamp[i]; if (!l.on) continue; if (l.local()) { if (no >= MAXORB) continue; GOrb& o = g.orb[no++]; put(o.p, st.lamp[i].p, st.lamp[i].r); lin(l.col, o.c, l.power * s.bright); o.c[3] = l.kind == LK_CANDLE; continue; }
        if (nb >= MAXBOX) continue; float a = l.az * PI / 180 + s.turn * PI, e = l.el * PI / 180, ro = l.roll * PI / 180; vec3 L(sinf(a) * cosf(e), sinf(e), cosf(a) * cosf(e)), R = norm(cross(fabsf(L.y) > .98f ? vec3(0, 0, 1) : vec3(0, 1, 0), L)), U = cross(L, R); float (*o)[4] = &g.lit[nb++ * 4]; put(o[0], L, l.w); lin(l.col, o[1], l.power * s.bright); o[1][3] = l.h; put(o[2], R * cosf(ro) + U * sinf(ro), (float)l.kind); put(o[3], U * cosf(ro) - R * sinf(ro), l.soft);
    } g.cnt[1] = nb; g.cnt[2] = no;
    float ext = std::max(std::max(-st.lo.x, st.hi.x), std::max(-st.lo.z, st.hi.z)); g.tab[0][0] = (float)s.table; g.tab[0][1] = MAT_GLOSS[s.table] * std::min(1.f, s.gloss * 2); g.tab[0][2] = std::max(1.f, ext / 7); g.tab[0][3] = clampf(std::max(ext, st.wall) + 1.8f, 9, 60); lin(s.col, g.tab[1]); for (int i = 0; i < 3; i++) g.tab[2][i] = g.tab[1][i] * MAT_DARK[s.table]; g.tab[3][0] = s.lens * .12f * std::max(1.f, len(eye - aim) / 24); g.tab[3][1] = A.clock; g.tab[3][2] = s.uv;
    { float r = .001f, b = .001f; for (auto& l : s.lamp) if (l.on) { float c[3]; lin(l.col, c, l.power * l.w * l.h); r += c[0]; b += c[2]; } float q = sat((r / (r + b) - .52f) / .22f); g.tab[3][3] = q * q * (3 - 2 * q); }   /* how warm the lamps are, for stones like alexandrite */
    std::vector<Part> pt = st.part; vec3 cp; quat cq; bool cup = w.running && w.mode == ROLL_CUP && w.t < w.cupEnd && st.cup >= 0; if (cup) { w.cupPose(w.t, cp, cq); const Placed& q = st.grp[st.cup]; std::vector<Part> c(pt.begin() + q.first, pt.begin() + q.first + q.n); placeParts(c, 0, cp, cq); std::copy(c.begin(), c.end(), pt.begin() + q.first); }
    int np = 0, ng = 0; for (int k = 0; k < (int)st.grp.size(); k++) {
        const Placed& q = st.grp[k]; if (ng >= MAXGRP || np + q.n > MAXPART) continue; GGroup& o = g.grp[ng++]; vec3 c = cup && k == st.cup ? qrot(cq, q.c) + cp : q.c; put(o.s, c, q.r + .05f); o.i[0] = (float)np; o.i[1] = (float)q.n; int ma, mb; u32 ca, cb; float gl = -1; if (q.def >= 0) { const PropDef& d = s.prop[q.def]; ma = q.inner ? d.matC : d.matA; mb = d.matB; ca = q.inner ? d.colC : d.colA; cb = d.colB; } else { const LampDef& l = s.lamp[q.lamp]; ma = l.kind == LK_CANDLE ? MT_WAX : MT_METAL; mb = MT_METAL; ca = MAT_COL[MT_WAX]; cb = l.kind == LK_CANDLE ? 0xD8A850 : 0x50545C; if (l.kind == LK_CANDLE) gl = std::min(1.2f, l.power * s.bright * .012f); }
        o.i[2] = (float)ma; o.i[3] = (float)mb; lin(ca, o.ca); lin(cb, o.cb); lin(ca, o.da, MAT_DARK[ma]); lin(cb, o.db, MAT_DARK[mb]); o.ca[3] = gl >= 0 ? gl : MAT_GLOSS[ma]; o.cb[3] = MAT_GLOSS[mb];
        for (int i = q.first; i < q.first + q.n; i++, np++) { const Part& p = pt[i]; GPart& z = g.part[np]; put(z.a, p.c, (float)p.tube); put(z.x, p.x, p.h.x); put(z.y, p.y, p.h.y); put(z.z, p.z, p.h.z); z.m[0] = p.slot == 1; z.m[1] = p.slope; z.m[2] = p.round; z.m[3] = p.slot == 2; }
    }
    for (size_t i = 0; i < set.d.size(); i++) {   // the stand under a hovering die: a base full of magnets with a ring of light
        if (!hovers(set.d[i]) || w.b[i].rise <= .001f || ng >= MAXGRP || np + 3 > MAXPART) continue; const float R = g_shape[set.d[i].shape].R * set.d[i].size, k = std::min(1.f, w.b[i].rise / (.3f * R)), r = R * .62f * (.5f + .5f * k); GGroup& o = g.grp[ng++]; vec3 at(w.b[i].p.x, 0, w.b[i].p.z); put(o.s, at, r * 1.2f); o.i[0] = (float)np; o.i[1] = 3; o.i[2] = o.i[3] = (float)MT_METAL; lin(0x2A2E36, o.ca); lin(0x2A2E36, o.da, .8f); lin(d_neon(set.d[i]), o.cb); lin(d_neon(set.d[i]), o.db, .8f); o.ca[3] = .9f; o.cb[3] = .8f;
        const float H[3][4] = { { r, R * .07f, r, 0 }, { r * .80f, R * .085f, r * .10f, 1 }, { r * .5f, R * .10f, r * .5f, 0 } }; for (int q = 0; q < 3; q++) { GPart& z = g.part[np++]; put(z.a, at + vec3(0, H[q][1], 0), 1); put(z.x, vec3(1, 0, 0), H[q][0]); put(z.y, vec3(0, 1, 0), H[q][1]); put(z.z, vec3(0, 0, 1), H[q][2]); z.m[0] = H[q][3]; z.m[2] = .05f; }
    }
    g.cnt[3] = ng; g.cnt2[0] = (int)st.zone.size(); for (size_t i = 0; i < st.zone.size(); i++) { const Zone& z = st.zone[i]; GZone& o = g.zone[i]; o.p[0] = z.x; o.p[1] = z.z; o.p[2] = cosf(z.yaw); o.p[3] = sinf(z.yaw); o.s[0] = (float)z.shape; o.s[1] = z.hx; o.s[2] = z.hz; o.s[3] = (float)z.mat; lin(z.col, o.c); o.c[3] = MAT_GLOSS[z.mat]; lin(z.col, o.d, MAT_DARK[z.mat]); }
    int ff = 0, cells = 0; for (size_t i = 0; i < set.d.size(); i++) {   // ff counts planes, cells only the ones with a number
        const DieDef& d = set.d[i]; const Shape& sh = g_shape[d.shape]; const Body b = posed(w.b[i]); GDie& o = g.dice[i]; float z = d.size; put(o.ax, qrot(b.q, vec3(1, 0, 0))); put(o.ay, qrot(b.q, vec3(0, 1, 0))); put(o.az, qrot(b.q, vec3(0, 0, 1))); put(o.pos, b.p, sh.R * z); o.info[0] = (float)ff; o.info[1] = (float)sh.n.size(); o.info[2] = (.0032f + d.look.f[F_ROUND] * .1f) * sh.R * z; o.info[3] = (float)cells; cells += sh.sides;
        const int fxk = fxKind(d); Look lk = d.look; const Fx* x = &set == &A.set && i < A.fx.size() ? &A.fx[i] : nullptr;
        if (fxk) {   // an impossible die is a clear vessel for what goes on inside; whatever else the look says has no place in it
            static const int F0[] = { F_METAL, F_CAGE, F_OPA_A, F_OPA_B, F_PATTERN, F_GLIT, F_FOIL, F_INCL, F_ROUGH, F_CRACK, F_SOFT, F_GRATE, F_DICHRO, F_CHANGE, F_LIQUID, F_IRID }; for (int q : F0) lk.f[q] = 0; lk.f[F_TINT] = fxk == ST_MORPH ? .01f : std::min(lk.f[F_TINT], .12f); lk.f[F_CORESZ] = 1; lk.f[F_CORE] = fxk == ST_TESS ? (float)CO_TESS : fxk == ST_STORM ? (float)CO_STORM : fxk == ST_FRACTAL ? (float)CO_BULB : fxk == ST_MOEBIUS ? (float)CO_MOEBIUS : (float)CO_MORPH;
            if (fxk != ST_STORM) { lk.f[F_TRIM] = lk.f[F_EDGE] = 0; } if (fxk == ST_MORPH) lk.f[F_IOR] = 1.03f; /* liquid metal needs no glass around it */ else lk.f[F_IOR] = std::min(lk.f[F_IOR], 1.6f);
        }
        if (sh.fx == ST_STAR) { lk.f[F_CAGE] = 0; lk.f[F_TRIM] = lk.f[F_EDGE] = 0; if (lk.f[F_METAL] < .5f) lk.f[F_OPA_A] = lk.f[F_OPA_B] = 1; }
        const float cg = lk.f[F_CAGE]; const int co = (int)lk.f[F_CORE]; const bool wet = cg <= 0 && co >= CO_LIQUID && co <= CO_FLOATING; o.ax[3] = wet ? b.sx : 0; o.ay[3] = wet ? b.sz : 0; o.az[3] = A.motion && livesOn(d, w.b[i]) ? b.rest : co == CO_HOURGLASS && A.motion ? 21.f : 9.f; o.ext[0] = sh.clip * z; o.ext[1] = cg > .005f ? std::min((.030f + .10f * cg) * sh.R, sh.half * .45f) * z : 0; o.ext[2] = (float)sh.sides; const int upf = World::upFace(b); o.ext[3] = upf + 256.f * (d.shape == D4 ? 1 : sh.edges || d.face[0].kind == FK_PIPS ? 2 : 0) + (sh.edges && upf < sh.low ? 1024.f : 0.f);
        static_assert(sizeof d.look.f <= sizeof o.s, "the shader needs room for every setting"); memcpy(o.s, lk.f, sizeof lk.f); for (int c = 0; c < NK; c++) lin(lk.c[c], o.c[c]); o.c[0][3] = st.grp.empty() ? 1.f : openSky(pt, s, st, b.p);
        const bool ball = fxk && fxk != ST_STORM; if (ball) o.ext[2] = 0;   /* nothing is written on the glass: the flats are only there for the physics */
        for (size_t f2 = 0; f2 < sh.n.size(); f2++, ff++) { GFace& q = g.faces[ff]; put(q.n, sh.n[f2], ball ? sh.clip * z * 1.03f : sh.dist[f2] * z); put(q.c, sh.c[f2] * z, sh.room[f2] * z); put(q.u, cross(sh.up[f2], sh.n[f2])); put(q.v, sh.up[f2]); }
        for (size_t f2 = 0; f2 < sh.sn.size(); f2++, ff++) put(g.faces[ff].n, sh.sn[f2], sh.sd[f2] * z);   /* the planes of a star, behind those of its hull */
        // c[1..9].w: what only these dice need. c[9].w says which kind: 1 a second die inside, 2 tesseract, 3 storm, 4 fractal, 5 liquid metal, 6 Moebius band, 7 star
        auto P = [&](int k, float v) { o.c[k][3] = v; }; const bool still = !w.running && !(x && A.reveal);
        if (sh.fx == ST_STAR) { P(9, 7); P(1, (float)sh.sn.size()); P(2, (float)sh.sm); }
        if (x && twin(d)) { P(9, 1); P(1, x->in.x); P(2, x->in.y); P(3, x->in.z); P(4, x->in.w); }
        if (fxk == ST_TESS) { quat l = x ? x->l : quat{ .18f, .42f, -.31f, .83f }, r = x ? x->r : quat{ -.35f, .12f, .55f, .75f }; l = qnorm(l); r = qnorm(r); if (r.w < 0) { l = { -l.x, -l.y, -l.z, -l.w }; r = { -r.x, -r.y, -r.z, -r.w }; } P(9, 2); P(1, l.x); P(2, l.y); P(3, l.z); P(4, l.w); P(5, r.x); P(6, r.y); P(7, r.z); }
        if (fxk == ST_STORM) { P(9, 3); P(1, x ? (float)(x->walls[0] + 8 * x->walls[1] + 64 * x->walls[2]) : 511.f); P(2, x ? x->seed : 1.f); P(8, x && A.reveal ? A.fxT : 99.f); }
        if (fxk == ST_FRACTAL) P(9, 4);
        if (fxk == ST_MORPH) { P(9, 5); P(8, w.running && x ? 0.f : x && A.reveal ? smooth01(A.fxT / 1.5f) : 1.f); P(2, x ? x->seed : 1.f); }
        if (fxk == ST_MOEBIUS) { P(9, 6); P(1, x ? x->bead : upf + .5f); P(2, (float)sh.sides); P(8, still ? 1.f : 0.f); }
    }
    // the views into the fractals: one pane for each of those dice, zooming in as deep as it went
    A.panes.clear(); if (&set == &A.set && (A.reveal || A.showRoll)) {
        std::vector<int> who; bool only = true; for (size_t i = 0; i < set.d.size() && i < A.fx.size(); i++) { if (fxKind(set.d[i]) == ST_FRACTAL && A.fx[i].depth > 0) who.push_back((int)i); else only = false; } const int n = (int)who.size();
        if (n) {
            const float W = (float)std::max(1, A.uw), H = (float)std::max(1, A.uh), hx0 = A.hidden ? .03f : (A.side + 22) / W, hx1 = 1 - hx0, hy0 = A.hidden ? .06f : 96 / H, hy1 = A.hidden ? .92f : 1 - 214 / H, shrunk = smooth01((A.fxAfter - 2.5f) / .8f), tall = lerpf(only ? 1.f : .52f, .26f, A.reveal ? 0 : shrunk);   /* when it is over they make room for the table again */
            const int cols = n < 2 ? 1 : n < 3 || n == 4 ? 2 : n < 7 ? 3 : 4, rows = (n + cols - 1) / cols; const float ph = (hy1 - hy0) * tall / rows, pw = std::min((hx1 - hx0) / cols, ph * H / W * 1.5f), x0 = (hx0 + hx1) / 2 - pw * std::min(n, cols) / 2;
            for (int k = 0; k < n; k++) {
                const Fx& f = A.fx[who[k]]; const float lv = A.reveal ? std::min((float)f.depth, A.fxT / fxLevelTime(f.depth)) : (float)f.depth; const int a = std::min((int)lv, f.depth), b2 = std::min(a + 1, f.depth); const float u = smooth01(lv - a); vec3 p0(f.cam[a][0], f.cam[a][1], f.cam[a][2]), p1(f.cam[b2][0], f.cam[b2][1], f.cam[b2][2]), d0(f.cam[a][3], f.cam[a][4], f.cam[a][5]), d1(f.cam[b2][3], f.cam[b2][4], f.cam[b2][5]);
                const float dist = f.cam[a][6] * powf(f.cam[b2][6] / f.cam[a][6], u), e = f.cam[a][6] == f.cam[b2][6] ? u : (dist - f.cam[a][6]) / (f.cam[b2][6] - f.cam[a][6]); /* the eye slows down as it comes closer */ const float gap = .006f; PaneAt r = { x0 + (k % cols) * pw + gap, hy0 + (k / cols) * ph + gap * W / H, x0 + (k % cols + 1) * pw - gap, hy0 + (k / cols + 1) * ph - gap * W / H, who[k], lv };
                put(g.pane[k * 3], mix(p0, p1, e), dist); put(g.pane[k * 3 + 1], norm(mix(d0, d1, u)), lv); g.pane[k * 3 + 2][0] = r.x0; g.pane[k * 3 + 2][1] = r.y0; g.pane[k * 3 + 2][2] = r.x1; g.pane[k * 3 + 2][3] = r.y1; A.panes.push_back(r);
            }
            g.cnt2[1] = n;
        }
    }
}
static void fitBody(Body& b, const DieDef& d) { b.shape = d.shape; b.size = d.size; b.spin = d.spin; b.acts = actsOf(d.look); b.heavy = powf(b.acts.dens / 1.2f, .7f); b.mag = d.look.f[F_MAGNET]; }
static void restage() { makeStage(A.set, A.g); A.w.use(A.g); auto& b = A.w.b; b.resize(A.set.d.size()); for (size_t i = 0; i < b.size(); i++) fitBody(b[i], A.set.d[i]); A.fx.resize(b.size()); for (auto& x : A.fx) if (!x.init) { x.init = true; x.in = World::randomQ(A.fxRng); x.inT = x.in; x.l = World::randomQ(A.fxRng); x.r = World::randomQ(A.fxRng); x.seed = A.fxRng.f() * 64; } }
// ---- the impossible dice and the die inside a die: what they show while they roll, and what they come to ----
static void fxClear() { A.reveal = false; A.fxReady = true; A.fxT = A.fxLen = A.fxAfter = 0; for (auto& x : A.fx) { x.more.clear(); x.depth = 0; x.walls[0] = x.walls[1] = x.walls[2] = 7; } }
static vec3 fxAxis() { vec3 v; do v = vec3(A.fxRng.range(-1, 1), A.fxRng.range(-1, 1), A.fxRng.range(-1, 1)); while (dot(v, v) > 1 || dot(v, v) < .01f); return norm(v); }
static void fxStart() {   // a roll begins
    fxClear(); A.fxReady = false; for (size_t i = 0; i < A.fx.size(); i++) { Fx& x = A.fx[i]; x.seed = A.fxRng.f() * 64; x.ax = fxAxis(); x.sgn = A.fxRng.chance(.5f) ? 1.f : -1.f; }   // the tesseract: a turn in the plane of the fourth direction and ax, or in the plane across both
}
static void fxTurn(Fx& x, float a) { const float s = sinf(a * .5f), c = cosf(a * .5f); quat L = { x.ax.x * s, x.ax.y * s, x.ax.z * s, c }, R = { x.ax.x * s * x.sgn, x.ax.y * s * x.sgn, x.ax.z * s * x.sgn, c }; x.l = qnorm(qmul(L, x.l)); x.r = qnorm(qmul(x.r, R)); }
static void fxPath(Fx& x, int sides) {   // the fractal: a point somewhere on what the eye sees, closer, a point on what it sees now, and so on. How many times is the result
    Rng& r = A.fxRng; x.depth = 1 + r.i(sides); const float zoom = std::min(3.f, powf(800.f, 1.f / sides)); vec3 d = fxAxis(); if (fabsf(d.y) > .8f) d = norm(vec3(d.x, d.y * .5f, d.z)); vec3 p = d * -2.6f; float t = 1.5f; bulbRay(p, d, .002f, 8, t); float dist = std::max(t, .5f);
    auto keep = [&](int k) { x.cam[k][0] = p.x; x.cam[k][1] = p.y; x.cam[k][2] = p.z; x.cam[k][3] = d.x; x.cam[k][4] = d.y; x.cam[k][5] = d.z; x.cam[k][6] = dist; }; keep(0);
    for (int k = 1; k <= x.depth && k < 21; k++) {
        const vec3 rt = norm(cross(d, fabsf(d.y) > .9f ? vec3(1, 0, 0) : vec3(0, 1, 0))), up = cross(rt, d); vec3 e = d; float te = dist; bool ok = false; for (int go = 0; go < 12 && !ok; go++) { const float m = go < 8 ? .3f : .1f; e = norm(d + rt * (r.range(-m, m)) + up * (r.range(-m, m))); ok = bulbRay(p, e, .0015f, bulbIts(dist), te) && te < dist * 3 && te > dist * .3f; } if (!ok) { e = d; te = dist; }
        const vec3 hit = p + e * te; dist /= zoom; p = hit - e * dist; d = e; keep(k);
    }
}
static float fxLenOf(int i) { const DieDef& d = A.set.d[i]; const int k = fxKind(d); return twin(d) ? .6f : k == ST_TESS ? 1.8f : k == ST_STORM ? .5f + .7f * (d.opt + 1) : k == ST_FRACTAL ? A.fx[i].depth * fxLevelTime(A.fx[i].depth) + 1.2f : k == ST_MORPH ? 1.6f : k == ST_MOEBIUS ? 1.8f : 0.f; }
static void fxDecide(bool anim) {   // the dice lie still. anim: there is time to show how it ends
    A.fxReady = true; A.fxLen = 0; Rng& r = A.fxRng; for (size_t i = 0; i < A.fx.size() && i < A.set.d.size(); i++) {
        Fx& x = A.fx[i]; const DieDef& d = A.set.d[i]; const Shape& s = g_shape[d.shape]; const Body& b = A.w.b[i]; const int k = fxKind(d), up = World::upFace(b); x.more.clear();
        if (twin(d)) { if (!anim) x.in = World::randomQ(r); const vec3 U = qrot(qconj(b.q), vec3(0, 1, 0)); int f = 0; float m = -2; for (int g = 0; g < s.sides; g++) { const float y = dot(qrot(x.in, s.n[g]), U) * (g < s.low ? -1 : 1); if (y > m) { m = y; f = g; } } x.inT = qnorm(qmul(qbetween(qrot(x.in, s.n[f]), U * (f < s.low ? -1.f : 1.f)), x.in)); x.more.push_back(f); if (!anim) x.in = x.inT; }
        if (k == ST_TESS && !anim) { x.ax = fxAxis(); x.sgn = r.chance(.5f) ? 1.f : -1.f; fxTurn(x, r.range(.6f * PI, 2.6f * PI)); }
        if (k == ST_STORM) { int at = -1; for (int q = 0; q < 3; q++) { if (q > d.opt) { x.walls[q] = 7; continue; } int w; do w = r.i(6); while (w == at); x.walls[q] = at = w; if (q) x.more.push_back(w); } }   /* every strike jumps on to another wall */
        if (k == ST_FRACTAL) fxPath(x, s.sides);
        if (k == ST_MOEBIUS) { const float n = (float)s.sides; x.bead0 = x.bead; x.beadT = floorf(x.bead / n) * n + up + .5f; while (x.beadT < x.bead0 + n * .75f) x.beadT += n; if (!anim) x.bead = x.beadT; }
        A.fxLen = std::max(A.fxLen, fxLenOf((int)i));
    }
}
static void fxTick(float dt) {
    const bool run = A.w.running; if (!run && !A.reveal) { if (A.showRoll) A.fxAfter += dt; return; }
    for (size_t i = 0; i < A.fx.size() && i < A.set.d.size(); i++) {
        Fx& x = A.fx[i]; const DieDef& d = A.set.d[i]; const int k = fxKind(d);
        if (k == ST_TESS) fxTurn(x, dt * 3.2f * (run ? 1.f : sat(1 - A.fxT / 1.6f)));   /* it turns on while the ball around it already lies still, and what it shows when it stops counts */
        if (k == ST_MOEBIUS) { if (run) x.bead += dt * 7; else { const float u = sat(A.fxT / 1.7f); x.bead = x.bead0 + (x.beadT - x.bead0) * (1 - (1 - u) * (1 - u)); } }
        if (twin(d)) { if (run) x.in = qnorm(qmul(qaxis(vec3(sinf(x.seed * 1.7f + A.w.t * 2.1f), cosf(x.seed + A.w.t * 1.3f), sinf(x.seed * .7f + A.w.t * .9f) + .01f), dt * 9), x.in)); else { quat g = x.inT; if (g.x * x.in.x + g.y * x.in.y + g.z * x.in.z + g.w * x.in.w < 0) g = { -g.x, -g.y, -g.z, -g.w }; const float e = 1 - expf(-dt * 9); x.in = qnorm({ lerpf(x.in.x, g.x, e), lerpf(x.in.y, g.y, e), lerpf(x.in.z, g.z, e), lerpf(x.in.w, g.w, e) }); } }
    }
}
static int valueOf(int i) { const DieDef& d = A.set.d[i]; int v = numOf(d, A.rolled[i]) * (d.shape == D100 ? 10 : 1); if (i < (int)A.fx.size()) for (int f : A.fx[i].more) v += numOf(d, f); return v; }   // what a die came to: two numbers where there is a second die inside, one for every wall the lightning struck
static std::string rollTag(int i) { const DieDef& d = A.set.d[i]; std::string t = faceName(d, A.rolled[i]); if (i < (int)A.fx.size()) for (int f : A.fx[i].more) t += " + " + faceName(d, f); return t; }
static void lineUp() { restage(); fxClear(); A.w.lineUp(A.g.spot); A.showRoll = false; for (auto& b : A.w.b) { b.rest = A.noShell ? 9.f : 0.f; b.sx = b.sz = b.ux = b.uz = 0; b.lv = vec3(); } }
// what goes on while nobody touches the dice: liquids swing until they are level, hovering dice rise from their stands and turn
static void liven(float dt) {
    A.live = false; if (A.motion && !A.noShell) A.clock = fmodf(A.clock + dt, 600.f);
    for (int i = 0; i < (int)A.w.b.size(); i++) {
        Body& b = A.w.b[i]; const DieDef& d = A.set.d[i]; const bool held = i == A.grab || (A.drag == 3 && i == A.sel), busy = A.w.running || held; if (busy) { b.rest = 0; if (b.turn != 0 && !held) { b.q = posed(b).q; b.turn = 0; } } else b.rest = A.noShell ? 9.f : std::min(60.f, b.rest + dt);
        const float R = g_shape[b.shape].R * b.size, want = hovers(d) && !busy ? R * .62f : 0; if (A.noShell) b.rise = want; else b.rise += (want - b.rise) * (1 - expf(-dt * (want > 0 ? 3.f : 14.f))); if (fabsf(b.rise - want) < .001f * R) b.rise = want; if (hovers(d) && !busy && A.motion && !A.noShell) b.turn = wrapf(b.turn + dt * 2 * PI / 6 * sat(b.rise / (.3f * R)), 2 * PI); else if (!hovers(d) && !busy) b.turn = 0;
        vec3 v = i == A.grab ? A.grabV : b.v, a = (v - b.lv) * (1 / std::max(dt, .004f)); b.lv = v; if (b.held) a = vec3(); float n = 2; dt /= n; for (int s = 0; s < 2; s++) { b.ux += (-b.sx * 70 - b.ux * 2.6f - a.x * .22f) * dt; b.uz += (-b.sz * 70 - b.uz * 2.6f - a.z * .22f) * dt; b.sx = clampf(b.sx + b.ux * dt, -.8f, .8f); b.sz = clampf(b.sz + b.uz * dt, -.8f, .8f); } dt *= n; if (!busy && fabsf(b.sx) + fabsf(b.sz) + .1f * (fabsf(b.ux) + fabsf(b.uz)) < .006f) b.sx = b.sz = b.ux = b.uz = 0;
        if (A.motion && !A.noShell && livesOn(d, b)) A.live = true;
    }
}
static int groupOf(int prop) { for (int i = 0; i < (int)A.g.grp.size(); i++) if (A.g.grp[i].def == prop) return i; return -1; }
// far enough back that the whole box is between the panels
struct Ball { vec3 p; float r; };
// moves and turns nothing: finds the place from which all of these fill the opening between the panels, and sit in its middle. fill: how much of it. top: pixels kept free above
static void frameBalls(const std::vector<Ball>& v, float fill, float top = 48) {
    const float W = (float)std::max(1, A.uw), H = (float)std::max(1, A.uh), asp = W / H, T = .26f, X = A.hidden ? .94f : 1 - 2 * (A.side + 16) / W, Yt = A.hidden ? .90f : 1 - 2 * top / H, Yb = A.hidden ? -.86f : -(1 - 2 * 200 / H);   /* the thing that rolls stands in the foot of the arch */
    vec3 b(sinf(A.yawT) * cosf(A.pitchT), sinf(A.pitchT), cosf(A.yawT) * cosf(A.pitchT)), r = norm(cross(b * -1, vec3(0, 1, 0))), u = cross(r, b * -1), c; for (auto& q : v) c = c + q.p * (1.f / v.size()); float E = 1; for (auto& q : v) E = std::max(E, (len(q.p - c) + q.r) * 4);
    for (int it = 0; it < 30; it++) {
        float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; for (auto& q : v) { vec3 e = q.p - c; float z = std::max(E * .1f, E - dot(e, b)) * T, x = dot(e, r) / z / asp, y = dot(e, u) / z, h = q.r / z; x0 = std::min(x0, x - h / asp); x1 = std::max(x1, x + h / asp); y0 = std::min(y0, y - h); y1 = std::max(y1, y + h); }
        c = c + r * ((x0 + x1) * .5f * E * T * asp) + u * (((y0 + y1) - (Yt + Yb)) * .5f * E * T); E *= clampf(std::max((x1 - x0) / (2 * X * fill), (y1 - y0) / ((Yt - Yb) * fill)), .5f, 2.f);
    }
    A.aimT = c; A.distT = clampf(E / 1.75f, 1.f, 110.f);
}
static void frameBox(vec3 lo, vec3 hi) { std::vector<Ball> v; for (int k = 0; k < 8; k++) v.push_back({ vec3(k & 1 ? hi.x : lo.x, k & 2 ? hi.y : lo.y, k & 4 ? hi.z : lo.z), 0 }); frameBalls(v, .9f); A.framed = 0; }
static void ballsOfDice(std::vector<Ball>& v, float over) { for (int i = 0; i < (int)A.w.b.size(); i++) { const Body& b = A.w.b[i]; float R = World::radius(b); v.push_back({ b.p, R }); if (hovers(A.set.d[i])) v.push_back({ vec3(b.p.x, R * 1.7f, b.p.z), R }); if (over > 0) v.push_back({ b.p + vec3(0, R * over, 0), .1f * R }); } }   // over: room for the numbers above them
static void ballsOfStage(std::vector<Ball>& v) { for (auto& q : A.g.grp) { for (int i = q.first; i < q.first + q.n; i++) { const Part& p = A.g.part[i]; vec3 h = p.h; if (p.tube) { h.x += fabsf(p.slope) * h.y; h.z = h.x; } for (int k = 0; k < 8; k++) v.push_back({ p.c + partW(p, vec3(k & 1 ? h.x : -h.x, k & 2 ? h.y : -h.y, k & 4 ? h.z : -h.z)), 0 }); } if (q.lamp >= 0) v.push_back({ A.g.lamp[q.lamp].p, A.g.lamp[q.lamp].r }); } }
static float fillOf() { size_t n = A.set.d.size(); return n == 1 ? .56f : n == 2 ? .70f : .86f; }   // one die alone does not need to fill the whole window
static void setAim() {
    A.framed = 1; if (A.close) { A.aimT = posed(A.w.b[A.sel]).p; A.distT = 6.2f * g_shape[A.D().shape].R * A.D().size / 1.2f; return; }
    std::vector<Ball> v; ballsOfDice(v, 0); ballsOfStage(v); frameBalls(v, A.g.grp.empty() ? fillOf() : .97f);
}
static void aimAtThrow() {   // all the room the dice may roll in
    A.framed = 3; std::vector<Ball> v; for (int k = 0; k < 16; k++) { float a = k * PI / 8, e = A.g.wall; v.push_back({ A.w.mid + vec3(cosf(a) * e, A.g.big, sinf(a) * e), 0 }); } ballsOfStage(v); frameBalls(v, 1);
}
static bool faceTotalOk(int more) { return (int)A.set.d.size() < 12 && faceTotal(A.set) + more <= 256; }
static void pickFix() { A.sel = std::max(0, std::min(A.sel, (int)A.set.d.size() - 1)); A.face = std::max(0, std::min(A.face, (int)A.D().face.size() - 1)); A.selP = std::max(0, std::min(A.selP, (int)A.S().prop.size() - 1)); A.selL = std::max(0, std::min(A.selL, (int)A.S().lamp.size() - 1)); if ((A.on == ON_PROP && A.S().prop.empty()) || (A.on == ON_LAMP && A.S().lamp.empty())) A.on = ON_DIE; }
static std::string layoutKey(const SetDef& s) { std::string k; char b[64]; for (auto& d : s.d) { snprintf(b, sizeof b, "%d %g|", d.shape, d.size); k += b; } for (auto& p : s.s.prop) { snprintf(b, sizeof b, "%d%d%d%d%d %g %g %g|", p.kind, p.style, p.on, p.tray, p.inside, p.size, p.tall, p.wide); k += b; } return k; }
static void adopt(const SetDef& s) { bool same = layoutKey(A.set) == layoutKey(s); A.swaps++; if (A.set.game != s.game) { A.gstate = 0; A.showRoll = false; } A.set = s; pickFix(); if (!same) { lineUp(); setAim(); } else restage(); }

// ---- history: every step is the whole scene as text ----
static std::string changeName(const std::string& a, const std::string& b) {
    static const char* FN[NF] = { "Cloudiness", "Second cloud", "Pattern", "Pattern detail", "Swirl", "Contrast", "Depth of color", "Brilliance", "Glitter", "Glitter size", "Holographic", "Metal leaf", "Leaf size", "Frosted", "Shimmer", "Rainbow fire", "Solid metal", "Soft edges", "Core", "Core size", "Metallic paint", "Glowing paint", "Edge trim", "Number size", "Liquid surface", "Glowing pattern", "Neon edges", "Hollow numbers", "Glow in the dark", "Black light glow", "Changing color", "Speed of change", "Kind of stone", "Cage", "Raised numbers", "Dichroic", "Crackle", "Rubber", "Hologram", "Inclusions", "Kind of inclusion", "Magnet", "Hover", "Acts like" }; static const char* KN[NK] = { "Color", "Second color", "Glitter color", "Leaf color", "Core color", "Paint color", "Neon color", "Third color", "Glow color", "Inclusion color" };
    auto lines = [](const std::string& s) { std::vector<std::string> v; size_t p = 0; while (p < s.size()) { size_t e = s.find('\n', p); if (e == std::string::npos) e = s.size(); v.push_back(s.substr(p, e - p)); p = e + 1; } return v; }; auto words = [](const std::string& s) { std::vector<std::string> v; size_t p = 0; while (p < s.size()) { size_t e = s.find(' ', p); if (e == std::string::npos) e = s.size(); v.push_back(s.substr(p, e - p)); p = e + 1; } return v; };
    auto x = lines(a), y = lines(b); auto count = [](std::vector<std::string>& v, const char* k) { int n = 0; for (auto& l : v) n += !l.compare(0, strlen(k), k); return n; }; static const char* KD[3] = { "die ", "prop ", "lamp " }; static const char* NM[3] = { "die", "prop", "light" }; for (int k = 0; k < 3; k++) { int d = count(y, KD[k]) - count(x, KD[k]); if (d) return d == 1 ? std::string("Add ") + NM[k] : d == -1 ? std::string("Remove ") + NM[k] : "New scene"; }
    std::string got; for (size_t i = 0; i < std::min(x.size(), y.size()); i++) if (x[i] != y[i]) {
        auto p = words(x[i]), q = words(y[i]); size_t n = 0, f = 0; for (size_t k = 0; k < std::min(p.size(), q.size()); k++) if (p[k] != q[k]) { if (!n) f = k; n++; } std::string r = "Edit"; const std::string& t = q[0];
        if (t == "look") r = n > 1 ? "Look" : f - 1 < NF ? FN[f - 1] : f - 1 - NF < NK ? KN[f - 1 - NF] : "Look"; if (t == "die") r = f == 2 ? "Die size" : f == 3 && abs(atoi(p[3].c_str()) - atoi(q[3].c_str())) > 1 ? "Counting order" : "Font"; if (t == "face" || t == "draw") r = "Side of a die"; static const char* SC[9] = { "", "Lighting", "Table", "Turn lights", "Brightness", "Camera blur", "Glare", "Table polish", "Table color" }; if (t == "scene") r = n > 1 && f == 2 ? "Table" : f < 9 ? SC[f] : "Scene"; if (t == "room") r = "Room light"; if (t == "lamp") { int k = atoi(q[1].c_str()); r = k >= 0 && k < LKS ? LAMP_KIND[k] : "Light"; } if (t == "prop") { int k = atoi(q[1].c_str()); r = k >= 0 && k < PRS ? PROP_KIND[k] : "Prop"; }
        if (got.empty() || r == "Look") got = r; if (t == "scene" || t == "room") return r;
    }
    return got.empty() ? "Edit" : got;
}
static void remember(bool save = true, const char* name = nullptr) {
    std::string t = saveText(A.set); if (!A.hist.empty() && t == A.hist[A.at].text) return; std::string n = A.hist.empty() ? "Start" : name ? name : changeName(A.hist[A.at].text, t); if (!A.hist.empty()) A.hist.resize(A.at + 1); A.hist.push_back({ t, n }); if (A.hist.size() > 160) A.hist.erase(A.hist.begin()); A.at = (int)A.hist.size() - 1; if (save && !A.home.empty()) writeFile(A.home + "autosave.dice", t.data(), t.size());
}
static void goTo(int k) { SetDef s; ui.pop = 0; if (k < 0 || k >= (int)A.hist.size() || !loadText(A.hist[k].text, s)) return; A.at = k; adopt(s); }
static void undo() { goTo(A.at - 1); }
static void redo() { goTo(A.at + 1); }

static void applyPreset(const Look& k, const std::string& font) { for (int i = 0; i < (int)A.set.d.size(); i++) if (A.all || i == A.sel) { float nz = A.set.d[i].look.f[F_NUMSZ]; A.set.d[i].look = k; A.set.d[i].look.f[F_NUMSZ] = nz; if (!font.empty()) A.set.d[i].font = font; } }
static void applyStuff(int k) { for (int i = 0; i < (int)A.set.d.size(); i++) if (A.all || i == A.sel) A.set.d[i].look = libLook(k, A.set.d[i].look); }   // a gem or a workshop material: only the matter changes, the engraving and the build stay
static void addDie(int shape) { needShape(shape); if (!faceTotalOk(g_shape[shape].sides)) { say((int)A.set.d.size() < 12 ? "Too many sides: 256 on one table at most" : "The table is full: 12 dice at most"); return; } DieDef d = newDie(shape, &A.D()); d.size = A.D().size; A.set.d.push_back(d); A.sel = (int)A.set.d.size() - 1; A.face = 0; A.on = ON_DIE; lineUp(); setAim(); }
static const char* NOT_ANY = "Any number from D1 to D250";
static void setSides(int n, int st = -1) {   // the picked die gets another number of sides or another style and keeps its look
    if (!anyN(n)) { say(NOT_ANY); return; } const int was = A.D().shape; if (st < 0) st = was == plainOf(was) ? ST_CLASSIC : styleOf(was); int k = dieOf(st, n); if (st && !canStyle(st, n)) say(std::string(STYLE[st]) + " has no D" + std::to_string(n) + ", so this is the classic one"); DieDef& d = A.D(); if (k == d.shape) return; needShape(k); if (faceTotal(A.set) - (int)d.face.size() + g_shape[k].sides > 256) { say("Too many sides: 256 on one table at most"); return; }
    bool rune = d.face[0].kind == FK_RUNE; DieDef q = newDie(k, &d); q.size = d.size; if (rune) for (auto& f : q.face) f.kind = FK_RUNE; d = q; A.face = 0; A.swaps++; lineUp(); setAim();
}
static bool addAny(const std::string& t) {   // "17", "d17" or "3d17"
    int a = 0, b = 0; size_t i = 0; bool d = false; for (; i < t.size(); i++) { char c = t[i]; if (c == ' ') continue; if (c == 'd' || c == 'D') { if (d) return false; d = true; continue; } if (c < '0' || c > '9') return false; int& v = d ? b : a; v = std::min(9999, v * 10 + c - '0'); } int n = d ? b : a, many = d && a ? a : 1;
    if (!anyN(n)) { say(NOT_ANY); return false; } size_t had = A.set.d.size(); for (int k = 0; k < std::min(many, 12); k++) { size_t m = A.set.d.size(); addDie(dieFor(n)); if (A.set.d.size() == m) break; } return A.set.d.size() > had;
}
static bool addProp(int kind) { if ((int)A.S().prop.size() >= MAXPROP) { say("Six props at most"); return false; } A.S().prop.push_back(newProp(kind)); A.selP = (int)A.S().prop.size() - 1; A.on = ON_PROP; A.close = false; lineUp(); setAim(); return true; }
static void addLamp(int kind) { if ((int)A.S().lamp.size() >= MAXLAMP) { say("Eight lights at most"); return; } LampDef l = newLamp(kind); if (!l.local()) { l.az = A.rng.range(-80, 80); l.power = A.S().amb > .6f && kind != LK_RING ? 14.f : l.power; } A.S().lamp.push_back(l); A.selL = (int)A.S().lamp.size() - 1; A.on = ON_LAMP; restage(); if (l.local() && !A.close) setAim(); }
static void removePicked() {
    if (A.on == ON_PROP && !A.S().prop.empty()) { A.S().prop.erase(A.S().prop.begin() + A.selP); pickFix(); lineUp(); setAim(); } else if (A.on == ON_LAMP && !A.S().lamp.empty()) { bool l = A.S().lamp[A.selL].local(); A.S().lamp.erase(A.S().lamp.begin() + A.selL); pickFix(); restage(); if (l && !A.close) setAim(); }
    else if (A.on == ON_DIE) { if (A.set.d.size() < 2) { say("The last die stays"); return; } A.set.d.erase(A.set.d.begin() + A.sel); A.sel = std::max(0, A.sel - 1); pickFix(); lineUp(); setAim(); }
}
static void duplicatePicked() {
    if (A.on == ON_DIE) { if (!faceTotalOk((int)A.D().face.size())) { say((int)A.set.d.size() < 12 ? "Too many sides: 256 on one table at most" : "The table is full: 12 dice at most"); return; } DieDef d = A.D(); A.set.d.push_back(d); A.sel = (int)A.set.d.size() - 1; lineUp(); setAim(); }
    if (A.on == ON_PROP && !A.S().prop.empty()) { PropDef p = A.S().prop[A.selP]; p.moved = false; if (addProp(p.kind)) { A.S().prop.back() = p; lineUp(); setAim(); } } if (A.on == ON_LAMP && !A.S().lamp.empty()) { LampDef l = A.S().lamp[A.selL]; int n = (int)A.S().lamp.size(); addLamp(l.kind); if ((int)A.S().lamp.size() > n) { l.az = wrapf(l.az + 25 + 180, 360) - 180; l.x = l.z = 0; A.S().lamp.back() = l; restage(); } }
}

// ---- rolling ----
static void roll() {
    A.close = false; int kind = A.hand == ROLL_CUP ? PR_CUP : PR_TOWER; restage(); if (A.hand != ROLL_HAND && (A.hand == ROLL_CUP ? A.g.cup : A.g.tower) < 0) { bool back = false; for (auto& p : A.S().prop) if (p.kind == kind && !back) { p.on = back = true; } if (!back && !addProp(kind)) return; lineUp(); say(kind == PR_CUP ? "Brought a cup to the table" : "Brought a tower to the table"); }
    aimAtThrow(); A.showRoll = false; A.grab = -1; A.w.eye = PI / 2 - A.yawT; A.w.start(A.g, A.hand, A.rng); fxStart();
}
static void lookAtRoll() { std::vector<Ball> v; ballsOfDice(v, 2.4f); frameBalls(v, std::min(.8f, fillOf()), 124); A.framed = 2; }   // the dice went somewhere: bring all of them, and the numbers over them, into view, below the ribbon with the result
static void reframe() { int f = A.framed; if (A.close || !f) return; if (f == 2) lookAtRoll(); else if (f == 3) aimAtThrow(); else setAim(); }   // the window changed its size
static void rollDone() {
    lookAtRoll();
    if (!A.fxReady) fxDecide(false); A.reveal = false; A.fxAfter = 0;
    A.showRoll = true; A.rolled.clear(); for (auto& b : A.w.b) A.rolled.push_back(World::upFace(b));
    for (size_t i = 0; i < A.rolled.size() && i < A.fx.size(); i++) {   // the impossible ones: not what lies on top
        Fx& x = A.fx[i]; const DieDef& d = A.set.d[i]; const Shape& s = g_shape[d.shape]; const int k = fxKind(d); if (twin(d)) x.in = x.inT; if (k == ST_MOEBIUS) x.bead = x.beadT; if (k == ST_TESS) A.rolled[i] = std::min(tessFace(x.l, x.r), s.sides - 1); if (k == ST_STORM && x.walls[0] < 6) A.rolled[i] = x.walls[0];
        if (k == ST_FRACTAL) for (int f = 0; f < s.sides; f++) if ((d.spin ? s.spin[f] : s.num[f]) == x.depth) A.rolled[i] = f;
    }
    std::string t; std::vector<int> v; for (size_t i = 0; i < A.rolled.size(); i++) { const DieDef& d = A.set.d[i]; int f = A.rolled[i]; if (faceCounts(d, f)) v.push_back(valueOf((int)i)); else t += (t.empty() ? "" : ", ") + rollTag((int)i); }
    if (A.log.size() > 199) A.log.erase(A.log.begin()); A.wantFrame = true;
    if (gameFits(A.set)) {   // the game says what it means
        A.read = readGame(A.set, A.rolled, (int)A.bonus, A.gstate); Reading& r = A.read; std::string dice; for (size_t i = 0; i < A.rolled.size(); i++) dice += (i ? " " : "") + faceName(A.set.d[i], A.rolled[i]); if (r.sum) A.totals.push_back(r.total); A.log.push_back((r.sum ? std::to_string(r.total) : "-") + "\t" + (r.big.empty() ? dice : r.big)); if (r.big.empty()) r.big = "Total " + std::to_string(r.total); return;
    }
    A.read = Reading(); if (A.keep != KEEP_ALL && v.size() > 1) { int lo = -1, hi = -1; auto val = [&](int i) { return valueOf(i); }; A.read.out.assign(A.rolled.size(), 0); for (int i = 0; i < (int)A.rolled.size(); i++) if (faceCounts(A.set.d[i], A.rolled[i])) { if (lo < 0 || val(i) < val(lo)) lo = i; if (hi < 0 || val(i) > val(hi)) hi = i; } for (int i = 0; i < (int)A.rolled.size(); i++) if (faceCounts(A.set.d[i], A.rolled[i])) A.read.out[i] = A.keep == DROP_LOW ? i == lo : i != (A.keep == KEEP_HIGH ? hi : lo); }
    if (v.size() > 1 || (v.size() == 1 && A.bonus != 0)) A.read.big = A.keep == KEEP_HIGH ? "Highest " : A.keep == KEEP_LOW ? "Lowest " : "Total ";
    int sum = (int)A.bonus; std::string parts; if (!v.empty()) { int lo = *std::min_element(v.begin(), v.end()), hi = *std::max_element(v.begin(), v.end()); if (A.keep == KEEP_HIGH) sum += hi; else if (A.keep == KEEP_LOW) sum += lo; else { for (int q : v) sum += q; if (A.keep == DROP_LOW && v.size() > 1) sum -= lo; } for (size_t i = 0; i < A.rolled.size(); i++) if (faceCounts(A.set.d[i], A.rolled[i])) { std::string q = rollTag((int)i); if (q.find(' ') != std::string::npos) q = "(" + q + ")"; parts += (parts.empty() ? "" : " ") + q; } A.totals.push_back(sum); if (!A.read.big.empty()) A.read.big += std::to_string(sum); parts = std::to_string(sum) + "\t" + parts; if (A.bonus != 0) parts += (A.bonus > 0 ? " +" : " ") + std::to_string((int)A.bonus); } else parts = "-\t"; if (!t.empty()) parts += (v.empty() ? "" : ", ") + t; A.log.push_back(parts); if (A.log.size() > 200) A.log.erase(A.log.begin()); A.wantFrame = true;
}
static std::vector<int> fairness(int shape, int n, const Look* k = nullptr, int first = 0) {   // really thrown, one at a time, on every other core
    std::vector<int> c(g_shape[shape].sides, 0); std::vector<int> r(n); parallelFor(n, 8, [&](int a, int b) { for (int i = a; i < b; i++) { World w; w.b.resize(1); w.b[0].shape = shape; if (k) { w.b[0].acts = actsOf(*k); w.b[0].heavy = powf(w.b[0].acts.dens / 1.2f, .7f); } Rng q((i + first) * 7919 + shape * 131 + 17); w.toss(q); while (!w.advance(.05f, q)) w.hits.clear(); r[i] = World::upFace(w.b[0]); } }); for (int f : r) c[f]++; return c;
}

// ---- files ----
static bool askFile(bool save, const wchar_t* filter, const wchar_t* ext, std::string& out) { if (A.noShell) return false; wchar_t b[1024] = L""; wcscpy_s(b, widen(out).c_str()); OPENFILENAMEW o = { sizeof o }; o.hwndOwner = A.hwnd; o.lpstrFilter = filter; o.lpstrFile = b; o.nMaxFile = 1024; o.lpstrDefExt = ext; o.Flags = OFN_NOCHANGEDIR | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST); if (!(save ? GetSaveFileNameW(&o) : GetOpenFileNameW(&o))) return false; out = narrow(b); return true; }
static std::string baseName(const std::string& p) { size_t a = p.find_last_of("\\/"); return a == std::string::npos ? p : p.substr(a + 1); }
static void setPath(const std::string& p) { A.path = p; auto& r = A.recent; r.erase(std::remove(r.begin(), r.end(), p), r.end()); r.insert(r.begin(), p); if (r.size() > 6) r.resize(6); if (!A.home.empty()) { std::string t; for (auto& s : r) t += s + "\n"; writeFile(A.home + "recent.txt", t.data(), t.size()); } if (A.hwnd) SetWindowTextW(A.hwnd, widen("ggdice - " + baseName(p)).c_str()); }
static void fileSave(bool as = false) { std::string p = A.path.empty() ? "my set.dice" : A.path; if ((as || A.path.empty()) && !askFile(true, L"Dice set\0*.dice\0", L"dice", p)) return; std::string t = saveText(A.set); if (writeFile(p, t.data(), t.size())) { setPath(p); say("Saved " + baseName(p)); } else say("Could not save there"); }
static bool openPath(const std::string& p) { std::vector<u8> b; SetDef s; if (!readFile(p, b) || !loadText(std::string(b.begin(), b.end()), s)) { say("That is not a dice set"); return false; } A.sel = A.face = 0; A.on = ON_DIE; A.close = false; A.swaps++; A.set = s; A.yawT = .12f; A.pitchT = .62f; pickFix(); lineUp(); setAim(); setPath(p); remember(true, "Open file"); say("Opened " + baseName(p)); return true; }
static void fileOpen() { std::string p; if (askFile(false, L"Dice set\0*.dice\0", L"dice", p)) openPath(p); }
static void fileNew(int k) { A.swaps++; A.set = makeTemplate(k); A.sel = A.face = 0; A.on = ON_DIE; A.close = false; A.path.clear(); A.yawT = .12f; A.pitchT = .62f; lineUp(); setAim(); remember(true, "New scene"); if (A.hwnd) SetWindowTextW(A.hwnd, L"ggdice"); say(TEMPLATES[k]); }
static void gameNew(int id) {
    DieDef d = A.D(); SceneDef r = A.S(); A.swaps++; A.set = makeGame(id, A.mine ? &d : nullptr, A.mine ? &r : nullptr); A.gstate = 0; A.sel = A.face = 0; A.on = ON_DIE; A.close = false; A.path.clear(); if (!A.mine) { A.hand = ROLL_HAND; for (auto& p : A.S().prop) if (p.kind != PR_TRAY) A.hand = p.kind == PR_CUP ? ROLL_CUP : ROLL_TOWER; }
    A.yawT = .12f; A.pitchT = .62f; lineUp(); setAim(); remember(true, g_game[id].name); if (A.hwnd) SetWindowTextW(A.hwnd, L"ggdice"); say(g_game[id].name);
}
static int cellOf(int die) { int c = 0; for (int i = 0; i < die; i++) c += (int)A.set.d[i].face.size(); return c; }
static std::string dieFile(int i) { const DieDef& d = A.set.d[i]; char b[48]; snprintf(b, sizeof b, "%s %d mm", d.shape == D100 ? "D100 tens" : shapeName(d.shape), (int)(d.size * MM + .5f)); return b; }
static void fileStl(int what) {   // 0 the picked die, 1 every die, 2 the picked prop
    if (what == 2) { if (A.S().prop.empty() || groupOf(A.selP) < 0) { say("Pick a tower, cup or tray first"); return; } const PropDef& d = A.S().prop[A.selP]; std::string p = std::string(PROP_KIND[d.kind]) + ".stl"; if (!askFile(true, L"3D print mesh\0*.stl\0", L"stl", p)) return; SetCursor(LoadCursorW(0, (LPCWSTR)IDC_WAIT)); Mesh m = propMesh(d, A.g, A.g.grp[groupOf(A.selP)], 300); char b[160]; snprintf(b, sizeof b, "Saved %s: %d triangles, one solid piece", baseName(p).c_str(), (int)m.t.size() / 3); say(saveStl(p, m, 10.8f) ? b : "Could not save there"); return; }
    std::string p = dieFile(A.sel) + ".stl"; if (!askFile(true, L"3D print mesh\0*.stl\0", L"stl", p)) return; SetCursor(LoadCursorW(0, (LPCWSTR)IDC_WAIT)); updateAtlas(A.set); int n = 0; for (int i = 0; i < (int)A.set.d.size(); i++) { if (what == 0 && i != A.sel) continue; std::string q = p; if (what == 1) { size_t s = p.find_last_of("\\/"); q = (s == std::string::npos ? "" : p.substr(0, s + 1)) + std::to_string(i + 1) + " " + dieFile(i) + ".stl"; } if (saveStl(q, dieMesh(A.set.d[i], cellOf(i), 200), 10.8f * A.set.d[i].size)) n++; }
    say(n == 0 ? "Could not save there" : what ? "Saved " + std::to_string(n) + " dice, engraved, in millimeters" : "Saved " + baseName(p) + ", engraved, in millimeters");
}

static bool g_mask = false; static int g_sppMul = 1;   // g_mask: one ray instead of three under the panels. Measured: saves nothing, the work is in the dice and props, not in the bare table under the panels. Off; the test still measures it. g_sppMul: more rays, to tell the work of the view from everything else in a frame
static Job jobFor(int w, int h, int k) { Job j; j.w = w; j.h = h; j.uiK = k; j.exposure = A.S().expo; j.bloom = A.S().glare * 2; return j; }
static void wide(GScene& g, int w, int h) { float a = (float)w / h; g.cam[2][3] = .26f * std::max(1.f, 1.45f / a); }
static vec3 eyePos(float yaw) { return A.aim + vec3(sinf(yaw) * cosf(A.pitch), sinf(A.pitch), cosf(yaw) * cosf(A.pitch)) * A.dist * 1.75f; }
// a clean picture without the interface; restarts the gathering afterwards
static bool picture(const std::string& p, int w, int h, int frames) {
    vkLate(true); std::vector<u32> z(4, 0), v; GScene g; vec3 eye(A.gs.cam[0][0], A.gs.cam[0][1], A.gs.cam[0][2]); fillScene(g, A.set, A.w, A.g, (float)w / h, eye, A.aim, A.gs.cam[3][3]); wide(g, w, h); Job j = jobFor(w, h, 1); j.hideUi = true; j.present = false; bool ok = true;
    for (int i = 0; i < frames && ok; i++) { j.lightA = 1.f / (i + 2); j.viewA = 1.f / (i + 1); if (i == frames / 3) j.viewA = 1; else if (i > frames / 3) j.viewA = 1.f / (i - frames / 3 + 1); j.viewSpp = 3; j.lightSpp = 6; ok = vkFrame(g, z.data(), 2, 2, j, i == frames - 1 ? &v : nullptr); }
    if (ok) { std::vector<u8> o((size_t)w * h * 3); for (size_t i = 0; i < (size_t)w * h; i++) { o[i * 3] = v[i]; o[i * 3 + 1] = v[i] >> 8; o[i * 3 + 2] = v[i] >> 16; } ok = writePng(p, w, h, 3, 8, o.data()); } A.lightN = A.viewN = 0; A.wantFrame = true; return ok;
}
static bool turntable(const std::string& p, int w, int h, int frames, int gather) {   // once around the table, as a looping GIF
    vkLate(true); std::vector<u32> z(4, 0); GifOut gif; gif.w = w; gif.h = h; gif.delay = std::max(2, 600 / frames); gif.f.resize(frames); bool ok = true; bool live = false; for (size_t i = 0; i < A.set.d.size(); i++) live |= A.motion && livesOn(A.set.d[i], A.w.b[i]); const float c0 = A.clock; for (int k = 0; k < frames && ok; k++) { GScene g; World wo = A.w; if (A.motion) { A.clock = c0 + 6.f * k / frames; for (size_t i = 0; i < wo.b.size(); i++) if (hovers(A.set.d[i])) wo.b[i].turn -= 2 * PI * k / frames; } vec3 eye = eyePos(A.yaw + 2 * PI * k / frames); fillScene(g, A.set, wo, A.g, (float)w / h, eye, A.aim, len(eye - A.aim)); A.clock = c0; wide(g, w, h); Job j = jobFor(w, h, 1); j.hideUi = true; j.present = false; j.viewSpp = 3; j.lightSpp = 6; if (!k) for (int i = 0; i < 80 && ok; i++) { j.lightA = 1.f / (i + 2); j.viewA = 1; ok = vkFrame(g, z.data(), 2, 2, j, nullptr); } j.lightA = live ? .12f : 0; for (int i = 0; i < gather && ok; i++) { j.viewA = 1.f / (i + 1); ok = vkFrame(g, z.data(), 2, 2, j, i == gather - 1 ? &gif.f[k] : nullptr); } }
    A.lightN = A.viewN = 0; A.wantFrame = true; return ok && gif.save(p);
}
static void filePicture() { const Shot& s = SHOTS[A.shot]; std::string p = "dice.png"; if (!askFile(true, L"PNG picture\0*.png\0", L"png", p)) return; SetCursor(LoadCursorW(0, (LPCWSTR)IDC_WAIT)); say(picture(p, s.w, s.h, QFRAMES[A.quality]) ? "Saved " + baseName(p) + ", " + s.name : "Could not save the picture"); }
static void fileGif() { std::string p = "dice.gif"; if (!askFile(true, L"Looping GIF\0*.gif\0", L"gif", p)) return; SetCursor(LoadCursorW(0, (LPCWSTR)IDC_WAIT)); say(turntable(p, 640, 480, 90, 14 + A.quality * 16) ? "Saved " + baseName(p) + ", one turn in 6 seconds" : "Could not save the GIF"); }

// ---- looks ----
static std::vector<u32> thumbOf(const Preset& q) {
    std::vector<u32> out, z(4, 0); SetDef s; s.d.push_back(newDie(D20)); s.d[0].look = q.k; s.d[0].font = q.font; s.s.table = 3; s.s.col = 0xD8C49C; s.s.gloss = 0; s.s.lens = 0; if (q.k.f[F_LIQUID] + q.k.f[F_EDGE] + q.k.f[F_PGLOW] > 0 || std::find(g_scifi.begin(), g_scifi.end(), q.font) != g_scifi.end()) { s.s.lighting(6); s.s.col = 0x0C0C14; }   // neon needs the dark
    if (q.k.f[F_CORE] == CO_LED || q.k.f[F_CORE] == CO_HOLE) { s.s.lighting(6); s.s.col = 0x0C0C14; } if (q.k.f[F_GLOW] > .5f || q.k.f[F_UV] > .95f) { s.s.lighting(7); s.s.col = 0x0C0C14; }
    Stage st; makeStage(s, st); World w; w.use(st); w.b.resize(1); fitBody(w.b[0], s.d[0]); w.b[0].rest = 8; w.lineUp(st.spot); w.b[0].p.x = w.b[0].p.z = 0; updateAtlas(s); GScene g; fillScene(g, s, w, st, 1, vec3(.9f, 5.2f, 3.9f), vec3(0, 1.0f, 0), 6); Job j; j.w = j.h = TH; j.hideUi = true; j.present = false; j.viewSpp = 8; j.lightSpp = 3; j.exposure = 1.1f; j.bloom = .5f;
    for (int k = 0; k < 8; k++) { j.lightA = k < 4 ? 1.f / (k + 1) : 0; j.viewA = 1.f / (k + 1); if (!vkFrame(g, z.data(), 2, 2, j, k == 7 ? &out : nullptr)) return {}; } return out;
}
// little pictures of every look, painted when they first come into view and kept in a file for the next start
static const int THUMB_VERSION = 5; static std::map<unsigned long long, std::vector<u32>> g_kept; static bool g_newThumbs = false; static std::vector<int> g_wantThumb;   // count the version up whenever the pictures would come out different
static const Preset& lookAt_(int i) { return i < (int)g_presets.size() ? g_presets[i] : g_lib[i - g_presets.size()]; }
static unsigned long long thumbKey(const Preset& p) { unsigned long long h = 1469598103934665603ull + THUMB_VERSION; auto eat = [&](const void* d, size_t n) { for (size_t i = 0; i < n; i++) h = (h ^ ((const u8*)d)[i]) * 1099511628211ull; }; eat(p.k.f, sizeof p.k.f); eat(p.k.c, sizeof p.k.c); eat(p.font.data(), p.font.size()); return h; }
static void keptLoad() { std::vector<u8> f; const size_t one = 8 + TH * TH * 4; A.thumbs.assign(g_presets.size() + g_lib.size(), {}); if (A.home.empty() || !readFile(A.home + "thumbs.bin", f) || f.size() % one) return; for (size_t p = 0; p < f.size(); p += one) { unsigned long long k; memcpy(&k, &f[p], 8); auto& v = g_kept[k]; v.resize(TH * TH); memcpy(v.data(), &f[p + 8], TH * TH * 4); } }
static void keptSave() { if (A.home.empty() || !g_newThumbs) return; std::vector<u8> f; for (size_t i = 0; i < A.thumbs.size(); i++) if (!A.thumbs[i].empty()) { unsigned long long k = thumbKey(lookAt_((int)i)); size_t p = f.size(); f.resize(p + 8 + TH * TH * 4); memcpy(&f[p], &k, 8); memcpy(&f[p + 8], A.thumbs[i].data(), TH * TH * 4); } if (!f.empty()) writeFile(A.home + "thumbs.bin", f.data(), f.size()); g_newThumbs = false; }
static const std::vector<u32>& thumb(int i) { auto& v = A.thumbs[i]; if (v.empty()) { auto k = g_kept.find(thumbKey(lookAt_(i))); if (k != g_kept.end()) v = k->second; else if (std::find(g_wantThumb.begin(), g_wantThumb.end(), i) == g_wantThumb.end()) g_wantThumb.push_back(i); } return v; }
static bool paintThumbs(double ms) {   // a few of those somebody looked for. True when it did something: the big picture has to start over then
    if (g_wantThumb.empty()) return false; if (!V.full) { g_wantThumb.clear(); return false; } double t0 = nowMs(); const float c = A.clock; A.clock = 1; for (int i : g_wantThumb) { if (nowMs() - t0 > ms) break; A.thumbs[i] = thumbOf(lookAt_(i)); if (A.thumbs[i].empty()) break; g_newThumbs = true; } A.clock = c; g_wantThumb.clear(); updateAtlas(A.set); A.lightN = A.viewN = 0; A.wantFrame = true; return true;
}
static std::string looksText() { std::string t; for (auto& p : A.own) { SetDef s; DieDef d = newDie(D20); d.look = p.k; d.font = p.font; s.d.push_back(d); t += "own " + saveText(s); } return t; }
static void looksLoad(const std::string& t) { size_t p = 0; A.own.clear(); A.ownThumbs.clear(); while ((p = t.find("own ggdice", p)) != std::string::npos) { size_t e = t.find("own ggdice", p + 4); SetDef s; if (loadText(t.substr(p + 4, e == std::string::npos ? e : e - p - 4), s) && A.own.size() < 60) { Preset q; q.name = "Your look"; q.k = s.d[0].look; q.font = s.d[0].font; A.own.push_back(q); A.ownThumbs.push_back(thumbOf(q)); } p += 4; } }
static void looksSave() { if (A.home.empty()) return; std::string t = looksText(); writeFile(A.home + "looks.txt", t.data(), t.size()); }
static void keepLook() { if (A.own.size() >= 60) { say("60 looks of your own at most"); return; } Preset q; q.name = "Your look"; q.k = A.D().look; q.font = A.D().font; A.own.push_back(q); A.ownThumbs.push_back(thumbOf(q)); looksSave(); A.lightN = A.viewN = 0; A.dock = 1; A.scroll = 9999; say("Saved to your looks"); }

static void findHome() { wchar_t b[MAX_PATH]; DWORD n = GetEnvironmentVariableW(L"APPDATA", b, MAX_PATH); if (n > 0 && n < MAX_PATH - 20) { std::wstring h = std::wstring(b) + L"\\ggdice"; CreateDirectoryW(h.c_str(), 0); A.home = narrow(h) + "\\"; } }   // autosave, own looks, recent files. Tests never call this
static void appInit() {
    makeShapes(); makePresets(); makeLib(); artInit(); A.set = starterSet(0); A.uw = 1600; A.uh = 900;
    if (!A.home.empty()) { std::vector<u8> f; SetDef s; if (readFile(A.home + "autosave.dice", f) && loadText(std::string(f.begin(), f.end()), s)) A.set = s; if (readFile(A.home + "looks.txt", f)) looksLoad(std::string(f.begin(), f.end())); if (readFile(A.home + "recent.txt", f)) { std::string t(f.begin(), f.end()); size_t p = 0; while (p < t.size() && A.recent.size() < 6) { size_t e = t.find('\n', p); if (e == std::string::npos) e = t.size(); if (e > p) A.recent.push_back(t.substr(p, e - p)); p = e + 1; } } }
    lineUp(); setAim(); A.aim = A.aimT; A.dist = A.distT; remember(false); keptLoad(); A.lastT = nowMs();
}
static bool appBusy() { return A.w.running || A.reveal || (A.showRoll && !A.panes.empty() && A.fxAfter < 3.5f) || A.grab >= 0 || A.viewN < VIEW_GOAL || A.lightN < LIGHT_GOAL || fabsf(A.dist - A.distT) > .002f || len(A.aim - A.aimT) > .002f || fabsf(A.yaw - A.yawT) > .0005f || fabsf(A.pitch - A.pitchT) > .0005f; }
