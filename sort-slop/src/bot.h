// bot.h - works the tables through the same mouse and keys as a player. For the self-test and the pictures.
#pragma once
#include "game.h"

struct Bot {
    int misses = 0; Game& g; float W, H; std::function<void()> each; Bot(Game& q, float w = 1280, float h = 720) : g(q), W(w), H(h) {}
    void tick() { g.update(1 / 60.f, W, H); if (each) each(); } void run(float t) { for (int i = 0; i < (int)(t * 60 + .5f); i++) tick(); }
    void point(vec3 p) { vec3 q = g.worldP(g.cur, p) - g.eye; float z = dot(q, g.fwd), t = tanf(g.fov / 2); if (z < .05f) return; g.px = clampf((dot(q, g.rgt) / (z * t * g.asp) + 1) * g.W / 2, 2, g.W - 2); g.py = clampf((1 - dot(q, g.upv) / (z * t)) * 360, 2, 658); }
    void to(vec3 p, float t) { vec3 a = g.P; int n = tmax(1, (int)(t * 60)); for (int i = 1; i <= n; i++) { point(mixv(a, p, i / (float)n)); tick(); } } void hover(vec3 p, float t) { for (int i = 0; i < (int)(t * 60); i++) { point(p); tick(); } }
    void down() { g.in.lh = g.in.ld = true; } void up() { g.in.ld = false; } void key(int k) { g.in.hit[k] = true; tick(); }
    void enter(int i) { g.leave(); g.st = ST_WALK; g.enter(i); run(.8f); }
    void scoop(vec3 at, int size = 1) { if (g.tool != T_SCOOP) key('2'); g.size = size; vec3 d = V(DC.x + 40, 20, DC.z); hover(d, .5f); down(); hover(d, .6f); hover(at, .5f); up(); hover(at, 1.0f); }
    float quiet(float most) { float t = 0; while (t < most && g.c().w.nAct) { tick(); t += 1 / 60.f; } return t; }
    // ---- the excavator: the mouse swings and reaches, W and S lift and lower, a click shuts or opens the grab. p: where the grab should hang, meters in the site
    bool digTo(vec3 p, float most = 7) {
        Site& s = g.y(); const float rr = sqrtf(tmax(.01f, p.x * p.x + p.z * p.z - XB * XB)); float yw = atan2f(p.x, -p.z) - atan2f(XB, rr); yw += 2 * PI * roundf((s.yaw - yw) / (2 * PI)); const float rw = clampf(rr, 2.8f, 8.0f); bool ok = false;
        for (float t = 0; t < most && !ok; t += 1 / 60.f) { g.in.rx = clampf((yw - s.yawT) / (.0016f * g.sens), -400, 400); g.in.ry = -clampf((rw - s.rT) / (.0075f * g.sens), -200, 200); g.in.key['W'] = s.hT < p.y - .04f; g.in.key['S'] = s.hT > p.y + .04f; tick(); ok = fabsf(s.yaw - yw) < .012f && fabsf(s.r - rw) < .04f && fabsf(s.h - tmax(p.y, s.hT)) < .06f && !g.in.key['W'] && !g.in.key['S']; }
        g.in.key['W'] = g.in.key['S'] = false; return ok;
    }
    void digClick() { g.in.lh = g.in.ld = true; tick(); g.in.ld = false; tick(); }
    float digQuiet(float most) { float t = 0; tick(); while (t < most && g.y().w.nAct) { tick(); t += 1 / 60.f; } return t; }
    // one load: the nearest piece on the ground and its like, over to the bay it belongs in
    bool digSort() {
        Site& s = g.y(); int b = -1; float bd = 1e9f; for (int i = 0; i < (int)s.w.b.size(); i++) { const Body& q = s.w.b[i]; if (q.st > 1 || Site::bayOf(q.x) >= 0 || Site::overBox(q.x, .6f)) continue; vec3 e = q.x - s.G; float d = e.x * e.x + e.z * e.z; if (d < bd) { bd = d; b = i; } } if (b < 0) return false;
        const vec3 x = s.w.b[b].x * YU; digTo(V(x.x, 3.0f, x.z), 5); digTo(V(x.x, x.y + .45f, x.z), 3); digClick(); run(.5f); if (s.held.empty()) { digClick(); if (misses++ < 6) LOG("      the grab closed on nothing at %.1f %.1f %.1f, it hangs at %.1f %.1f %.1f", x.x, x.y, x.z, s.G.x * YU, s.G.y * YU, s.G.z * YU); return true; }
        const vec3 bay = Site::bayAt(s.heldKind - s.D().k0); digTo(V(bay.x - .3f, 3.2f, bay.z), 6); digTo(V(bay.x - .3f, 2.1f, bay.z), 3); digClick(); run(.6f); return true;
    }
    // one load of the vacuum: the nearest piece, whatever lies near it of the same kind, then over the right bin
    bool vacuum(float most) {
        Station& s = g.c(); if (g.tool != T_VAC) key('1'); auto next = [&](int kind) { int b = -1; float bd = 1e9f; for (int i = 0; i < (int)s.w.b.size(); i++) { const Body& q = s.w.b[i]; if (q.st > 1 || Station::overBin(q.x) || (kind >= 0 && q.kind != kind)) continue; vec3 e = q.x - g.P; float d = e.x * e.x + e.z * e.z; if (d < bd) { bd = d; b = i; } } return b; };
        int i = next(-1); if (i < 0) return false; hover(s.w.b[i].x, .25f); down(); tick(); float t = 0; size_t was = 0; float idle = 0; while (t < most) { int k = next(g.heldKind); if (k < 0) break; vec3 d = s.w.b[k].x - g.P; d.y = 0; float l = len(d); vec3 p = g.P + d * tmin(1.f, 9 / tmax(l, .1f)); p.y = s.w.b[k].x.y; point(p); tick(); t += 1 / 60.f; if (g.held.size() != was) { was = g.held.size(); idle = 0; } else if ((idle += 1 / 60.f) > .8f) break; }
        if (g.held.empty()) { int k = next(-1); if (k >= 0 && misses++ < 4) { vec3 x = s.w.b[k].x; LOG("      could not reach %s at %.0f %.0f %.0f, hand at %.0f %.0f, nozzle at %.0f %.0f %.0f, tool %d mode %d, on card %d", KINDS[s.w.b[k].kind].name, x.x, x.y, x.z, g.P.x, g.P.z, g.tp.x, g.tp.y, g.tp.z, g.tool, g.mode, g.onCard); } up(); tick(); return true; } int b = g.heldKind - DRUM[g.cur].k0; vec3 bin = V(-HX + (b + .5f) * s.binW(), 0, -HZ - 100); to(bin, .45f); hover(bin, .2f); up(); tick(); for (int q = 0; q < 600 && g.mode; q++) tick(); return true;
    }
};
