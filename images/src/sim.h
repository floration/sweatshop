// sim.h - the rules. Sheets in space, somebody walking on them, and heads that look.
// You stand on one side of one sheet. Walk into another sheet and you climb it; walk over an edge and you
// are on the other side; slip and you go straight through. A head only sees what no sheet hides from its eyes.
#pragma once
#include "base.h"

static const int MAXSH = 8, MAXHEAD = 2, MAXNODE = 8;
static const float WALK = 1.75f, KEEP = 1.42f, BODY = 0.10f, CONE = 0.47f, SWIVEL = 0.60f, NODE_R = 0.34f, SLIP_CD = 1.15f;

struct SheetDef { vec3 c, u; float hu; vec3 v; float hv; vec3 ax; float spin; };
struct HeadDef { vec3 c; float turn; bool janus; };
struct NodeDef { int s; float u, v; };
struct Level {
    const char* title; const char* note;
    int ns; SheetDef sh[MAXSH]; int nh; HeadDef hd[MAXHEAD]; int nn; NodeDef nd[MAXNODE];
    int ps, pside; float pu, pv; float fill, trace; float yaw, pitch;
};

struct Sheet { vec3 c, u, v, n; float hu, hv; };
struct Spot { int s, side; float u, v; };
struct Head { vec3 c, d, up, gaze[2]; float turn; int faces; bool sees[2]; };
struct Eye { vec3 p, d; };

struct Sim {
    const Level* L = 0; Sheet sh[MAXSH]; int ns = 0; Head hd[MAXHEAD]; int nh = 0; float node[MAXNODE]; int nn = 0;
    Spot me; vec2 dir; float t = 0, expo = 0, cd = 0, walked = 0; bool seen = false, dead = false, won = false, moving = false;
    // what happened during the last step, for sound and drawing
    bool evTurn = false, evSlip = false, evSeen = false, evNode = false; int tracing = -1;

    static Sheet place(const SheetDef& d, float t) {
        Sheet s; float a = d.spin * t; vec3 k = d.spin != 0 ? norm(d.ax) : V(0, 1, 0);
        s.c = rotv(d.c, k, a); s.u = rotv(norm(d.u), k, a); s.v = rotv(norm(d.v), k, a); s.n = cross(s.v, s.u); s.hu = d.hu; s.hv = d.hv; return s;
    }
    void start(const Level& l) {
        L = &l; ns = l.ns; nh = l.nh; nn = l.nn; t = expo = cd = walked = 0; seen = dead = won = moving = false; tracing = -1;
        for (int i = 0; i < ns; i++) sh[i] = place(l.sh[i], 0);
        for (int i = 0; i < nn; i++) node[i] = 0;
        me.s = l.ps; me.side = l.pside; me.u = l.pu; me.v = l.pv; dir = V2(1, 0);
        // every head starts out looking the other way
        for (int i = 0; i < nh; i++) {
            Head& h = hd[i]; h.c = l.hd[i].c; h.turn = l.hd[i].turn; h.faces = l.hd[i].janus ? 2 : 1; vec3 a = pos() - h.c; a.y = 0; h.d = norm(-a);
            if (h.faces == 2) h.d = norm(cross(h.d, V(0, 1, 0))); h.up = V(0, 1, 0); h.gaze[0] = h.d; h.gaze[1] = -h.d; h.sees[0] = h.sees[1] = false;
        }
    }
    vec3 at(const Spot& p) const { const Sheet& s = sh[p.s]; return s.c + s.u * p.u + s.v * p.v; }
    vec3 pos() const { return at(me); }
    vec3 up(const Spot& p) const { return sh[p.s].n * (float)p.side; }
    vec3 body(const Spot& p) const { return at(p) + up(p) * BODY; }
    vec3 heading() const { return sh[me.s].u * dir.x + sh[me.s].v * dir.y; }
    vec3 nodeAt(int i) const { const NodeDef& n = L->nd[i]; Spot p = { n.s, 1, n.u, n.v }; return at(p); }
    static bool inside(const Sheet& s, vec3 q, float pad = 0) { q = q - s.c; return fabsf(dot(q, s.u)) <= s.hu + pad && fabsf(dot(q, s.v)) <= s.hv + pad; }
    // where two sheets cross, if they do
    static bool crossing(const Sheet& a, const Sheet& b, vec3& p, vec3& q) {
        vec3 d = cross(a.n, b.n); float l2 = dot(d, d); if (l2 < 1e-5f) return false;
        vec3 o = (cross(b.n, d) * dot(a.n, a.c) + cross(d, a.n) * dot(b.n, b.c)) * (1 / l2); d = norm(d); float lo = -100, hi = 100;
        for (int k = 0; k < 4; k++) {
            const Sheet& s = k < 2 ? a : b; vec3 x = k & 1 ? s.v : s.u; float h = k & 1 ? s.hv : s.hu, f = dot(d, x), g = dot(o - s.c, x);
            if (fabsf(f) < 1e-6f) { if (fabsf(g) > h) return false; continue; }
            float t0 = (-h - g) / f, t1 = (h - g) / f; if (t0 > t1) std::swap(t0, t1); lo = tmax(lo, t0); hi = tmin(hi, t1);
        }
        if (hi - lo < 1e-3f) return false; p = o + d * lo; q = o + d * hi; return true;
    }
    // walk a distance in direction d (in the sheet's own two axes); d comes back turned if a corner was taken
    bool walk(Spot& p, vec2& d, float dist) const {
        bool turned = false;
        for (int guard = 0; guard < 8 && dist > 1e-5f; guard++) {
            const Sheet& s = sh[p.s]; vec3 P = at(p), h = s.u * d.x + s.v * d.y; float best = dist; int what = 0, other = -1;
            if (d.x > 1e-5f && (s.hu - p.u) / d.x < best) { best = (s.hu - p.u) / d.x; what = 1; }
            if (d.x < -1e-5f && (-s.hu - p.u) / d.x < best) { best = (-s.hu - p.u) / d.x; what = 1; }
            if (d.y > 1e-5f && (s.hv - p.v) / d.y < best) { best = (s.hv - p.v) / d.y; what = 2; }
            if (d.y < -1e-5f && (-s.hv - p.v) / d.y < best) { best = (-s.hv - p.v) / d.y; what = 2; }
            for (int j = 0; j < ns; j++) if (j != p.s) {
                const Sheet& o = sh[j]; float f0 = dot(o.n, P - o.c), f1 = dot(o.n, h); if (fabsf(f1) < 1e-5f) continue;
                float q = -f0 / f1; if (q < 0 || q >= best || fabsf(f0) < 1e-5f || !inside(o, P + h * q)) continue; best = q; what = 3; other = j;
            }
            best = tmax(best, 0.0f); p.u += d.x * best; p.v += d.y * best; dist -= best; if (!what) break;
            if (what == 1) { p.side = -p.side; p.u = (p.u > 0 ? 1 : -1) * (s.hu - 0.012f); d.x = -d.x; turned = true; continue; }
            if (what == 2) { p.side = -p.side; p.v = (p.v > 0 ? 1 : -1) * (s.hv - 0.012f); d.y = -d.y; turned = true; continue; }
            const Sheet& o = sh[other]; vec3 Q = at(p), n = s.n * (float)p.side; float f0 = dot(o.n, P - o.c); vec3 w = norm(n - o.n * dot(n, o.n));
            if (!inside(o, Q + w * 0.08f)) { p.u += d.x * 0.012f; p.v += d.y * 0.012f; dist -= 0.012f; continue; }
            vec3 line = norm(cross(s.n, o.n)); float a = dot(h, line), b = sqrtf(tmax(0.0f, 1 - a * a)); vec3 g = line * a + w * b; Q = Q + w * 0.012f - o.c;
            p.s = other; p.side = f0 > 0 ? 1 : -1; p.u = dot(Q, o.u); p.v = dot(Q, o.v); d = V2(dot(g, o.u), dot(g, o.v)); turned = true;
        }
        // the heads themselves are in the way
        const Sheet& s = sh[p.s];
        for (int i = 0; i < nh; i++) {
            vec3 r = hd[i].c - s.c; float h = dot(r, s.n); if (fabsf(h) >= KEEP) continue; float a = p.u - dot(r, s.u), b = p.v - dot(r, s.v), l = sqrtf(a * a + b * b), k = sqrtf(KEEP * KEEP - h * h);
            if (l < k) { if (l < 1e-4f) { a = 1; b = 0; l = 1; } p.u += a / l * (k - l); p.v += b / l * (k - l); }
        }
        p.u = clampf(p.u, -s.hu, s.hu); p.v = clampf(p.v, -s.hv, s.hv); return turned;
    }
    static bool blocks(const Sheet& s, vec3 a, vec3 b) { float f0 = dot(s.n, a - s.c), f1 = dot(s.n, b - s.c); if (f0 * f1 >= 0) return false; return inside(s, a + (b - a) * (f0 / (f0 - f1))); }
    Eye eye(int h, int f) const { const Head& H = hd[h]; Eye e = { H.c + H.d * (f ? -1.0f : 1.0f) + H.up * 0.04f, H.gaze[f] }; return e; }
    bool sees(const Eye& e, vec3 p) const { vec3 v = p - e.p; if (dot(norm(v), e.d) < cosf(CONE)) return false; for (int j = 0; j < ns; j++) if (blocks(sh[j], e.p, p)) return false; return true; }
    bool seenAt(const Spot& p) const { vec3 b = body(p); for (int i = 0; i < nh; i++) for (int f = 0; f < hd[i].faces; f++) if (sees(eye(i, f), b)) return true; return false; }

    // aim: the point a head tries to see; it leans over to your side of the sheet
    void turnHeads(float dt, vec3 P, vec3 n) {
        for (int i = 0; i < nh; i++) {
            Head& h = hd[i]; vec3 r = P - h.c; vec3 want = norm(r + n * (0.42f * len(r))); if (h.faces == 2 && dot(want, h.d) < 0) want = -want;
            float ang = acosf(clampf(dot(want, h.d), -1, 1)); vec3 o = h.d; h.d = turnTo(h.d, want, tmin(h.turn * dt, ang * 5 * dt));
            vec3 k = cross(o, h.d); float s = len(k); if (s > 1e-7f) h.up = rotv(h.up, k * (1 / s), asinf(tmin(s, 1.0f)));
            vec3 w = V(0, 1, 0) - h.d * h.d.y; float l = len(w); h.up = norm(h.up - h.d * dot(h.up, h.d)); if (l > 0.05f) h.up = norm(turnTo(h.up, w * (1 / l), dt * 1.6f * l));
            for (int f = 0; f < h.faces; f++) { vec3 face = f ? -h.d : h.d; vec3 g = turnTo(face, norm(P - eye(i, f).p), SWIVEL); if (dot(norm(P - h.c), face) < -0.2f) g = face; h.gaze[f] = turnTo(h.gaze[f], g, h.turn * 2.6f * dt); h.gaze[f] = turnTo(face, h.gaze[f], SWIVEL); }
        }
    }
    void step(float dt, vec2 d, bool slip) {
        evTurn = evSlip = evSeen = evNode = false; if (dead || won) return; const float l = sqrtf(d.x * d.x + d.y * d.y);
        // turning sheets carry you, and push you when they sweep over you
        float f0[MAXSH]; { vec3 P = pos(); for (int j = 0; j < ns; j++) f0[j] = dot(sh[j].n, P - sh[j].c); }
        t += dt; for (int i = 0; i < ns; i++) if (L->sh[i].spin != 0) sh[i] = place(L->sh[i], t);
        for (int j = 0; j < ns; j++) if (j != me.s && (L->sh[j].spin != L->sh[me.s].spin)) {
            const Sheet& s = sh[me.s]; const Sheet& o = sh[j]; vec3 P = pos(); float f1 = dot(o.n, P - o.c); if (f0[j] * f1 >= 0 || !inside(o, P, 0.02f)) continue;
            vec3 g = norm(o.n - s.n * dot(o.n, s.n)); float k = ((f0[j] > 0 ? 0.03f : -0.03f) - f1) / dot(o.n, g); me.u = clampf(me.u + dot(g, s.u) * k, -s.hu, s.hu); me.v = clampf(me.v + dot(g, s.v) * k, -s.hv, s.hv);
        }
        cd = tmax(0.0f, cd - dt); if (slip && cd <= 0) { me.side = -me.side; cd = SLIP_CD; evSlip = true; }
        moving = l > 0.01f; if (moving) { dir = V2(d.x / l, d.y / l); evTurn = walk(me, dir, WALK * dt * tmin(l, 1.0f)); walked += WALK * dt * tmin(l, 1.0f); }
        turnHeads(dt, pos(), up(me));
        bool was = seen; seen = false; vec3 b = body(me); for (int i = 0; i < nh; i++) for (int f = 0; f < hd[i].faces; f++) { hd[i].sees[f] = sees(eye(i, f), b); seen |= hd[i].sees[f]; } evSeen = seen && !was;
        expo = seen ? expo + dt / L->fill : tmax(0.0f, expo - dt * 0.55f); if (expo >= 1) { expo = 1; dead = true; return; }
        tracing = -1; vec3 P = pos(); int left = 0;
        for (int i = 0; i < nn; i++) { if (node[i] < 1 && L->nd[i].s == me.s && len(nodeAt(i) - P) < NODE_R) { tracing = i; node[i] += dt / L->trace; if (node[i] >= 1) { node[i] = 1; evNode = true; } } else if (node[i] < 1) node[i] = tmax(0.0f, node[i] - dt * 0.12f); left += node[i] < 1; }
        won = left == 0;
    }
};
