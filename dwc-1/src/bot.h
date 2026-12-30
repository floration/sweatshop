// bot.h - somebody who does the job, for the self-test. It aims, waits like a person would, and clicks; it never cheats.
#pragma once
#include "game.h"

struct Bot {
    float wait = 0, slow = .35f; bool aimed = false, hold = false; Rng r; int clicks = 0;
    static void look(Game& g, vec3 p) { vec3 d = p - g.eye; g.yaw = atan2f(d.x, d.z); g.pitch = asinf(clampf(d.y / len(d), -1, 1)); }
    void act(Game& g, float dt) {
        Input& in = g.in; in.key['C'] = g.duckNow(); in.key['A'] = in.key['D'] = in.key['W'] = false; if (g.crateT >= 0 && g.crateT < 2.6f && fabsf(g.px - g.crateX) < .64f) in.key[g.px >= g.crateX ? 'D' : 'A'] = true, look(g, V(g.px, .9f, -1)); if (g.pz > .15f && !in.key['A'] && !in.key['D']) { in.key['W'] = true; look(g, V(g.px, .9f, -1)); }
        for (PHand& q : g.h) if (q.st == H_JAM) { in.rx = r.f(-45, 45); in.ld = hold = false; return; } if (g.ko >= 0 || g.spun >= 0) { in.ld = hold = aimed = false; return; } Thing* c = g.chucked(); if (hold) { in.ld = true; if (!c || c->kind == I_SPINDLE) { hold = in.ld = false; wait = slow; } return; }
        wait -= dt; if (wait > 0) return; PHand& q = g.h[0]; if (q.st != H_REST) { aimed = false; return; } if (aimed) { aimed = false; in.lh = true; in.ld = false; clicks++; wait = slow; if (wheel) { in.ld = hold = true; wheel = false; } return; }
        bool safe = g.pressSt == 4 || (g.pressSt == 0 && g.pressT > .8f); auto go = [&](vec3 p) { look(g, p); aimed = true; wait = .10f; };
        if (Thing* t = g.find(q.held)) { int k = g.wanted(*t); if (k == 1) go(JIG + V(0, .13f, 0)); else if (k == 2 && t->kind == I_BAR) { if (!c) go(CHUCKED); } else if (k == 2) { if (safe) go(BED + V(0, .12f, 0)); } else if (g.hungry < -1 && g.hungry > -90) go(HOLE); return; }
        if (q.stump && q.repl < 0) { for (Thing& t : g.th) if (t.where == W_FREE && t.kind != I_DYNAMITE && len(t.p - g.eye) < 1.8f && t.p.y > .8f && !g.inPress(t.p)) { go(t.p); return; } return; }
        if (g.gotN() == (int)g.got.size() && g.shipT < 0) { go(SHIPB); return; } if (c) { if (c->kind == I_SPINDLE) { if (g.chuckV < .15f) go(c->p); } else if (c->kind == I_BAR && g.chuckV > .4f) { go(g.wheelAt()); wheel = true; } return; }
        Thing* best = 0; float bd = 1.85f; for (Thing& t : g.th) { if (t.where != W_FREE || t.p.y < .8f) continue; int k = g.wanted(t); if (!k || (g.inPress(t.p) && (k == 2 || !safe))) continue; float d = len(t.p + V(g.beltV * .3f, 0, 0) - g.eye); if (d < bd) { bd = d; best = &t; } } if (best) { go(best->p + (best->p.z < -.6f ? V(g.beltV * .12f, 0, 0) : V(0, 0, 0))); wait = .10f; }
    }
    bool wheel = false;
};
