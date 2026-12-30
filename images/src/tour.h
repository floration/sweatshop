// tour.h - the self test and the picture tour of the cover and the table.
#pragma once
#include "game.h"

static void tableBot(const Table& t, float speed, bool rude, vec2& q, bool& down) { const Line* l = t.line(); down = l && (rude || t.cat == Table::SLEEP || (t.cat == Table::STIR && t.catT < 0.35f)); q = l ? Table::along(*l, t.prog + speed / 60) : V2(9, 9); }

template<class W> static void testPictures(W want) {
    for (int p = 0; p < NPG; p++) {
        const Page& P = PG[p]; std::string e; for (int i = 0; i < P.n; i++) { if (hypotf(P.hole[i].x, P.hole[i].z) > Desert::AREA - 1 || hypotf(P.piece[i].x, P.piece[i].z) > Desert::AREA + 0.3f) e = "something is out of reach"; for (int j = 0; j < P.n; j++) { if (hypotf(P.hole[i].x - P.piece[j].x, P.hole[i].z - P.piece[j].z) < 1.6f) e = "a piece lies in a hole"; if (j < i && hypotf(P.hole[i].x - P.hole[j].x, P.hole[i].z - P.hole[j].z) < 2.8f) e = "two holes are too close"; } }
        want(fmt("cover %d is laid out right %s", p + 1, e.c_str()), e.empty());
        int wins = 0; float tm = 0; for (int r = 0; r < 6; r++) { Desert d; d.start(p, 3 + r); DesertBot b; while (!d.won && d.t < 240) { vec2 m; bool on; float f; b.think(d, m, on, f); d.step(1 / 60.0f, m, on, f); } wins += d.won; tm += d.t; } LOG("  bot: %d of 6, %.1f s on average", wins, tm / 6); want("  it can be done", wins == 6);
        Desert d; d.start(p, 5); Rng r; bool out = false, on = false; vec2 m = V2(0, 0); for (int k = 0; k < 60000 && !d.won; k++) { if (k % 45 == 0) { float a = r.f(0, 2 * PI); m = V2(cosf(a), sinf(a)); on = r.f() < 0.5f; } d.step(r.f(0.002f, 0.04f), m, on, r.f(0, 6)); for (const Desert::Cut& c : d.cut) out |= !(hypotf(c.x, c.z) < Desert::AREA + 0.6f && c.y > -0.01f && c.y < 8); } want("  nothing leaves the picture", !out);
        // coming from behind must work, and coming from the front must not
        if (p == 1) { for (int side = -1; side <= 1; side += 2) { Desert q; q.start(1, 9); Desert::Cut& c = q.cut[2]; c.x = c.z = 0; c.yaw = 0; c.t = 99; q.x = -Desert::SHX; q.z = side * 9.0f - Desert::SHZ; bool ran = false; while (q.t < 1.5f) { q.step(1 / 60.0f, V2(0, q.z + Desert::SHZ > 0.4f ? -0.6f : q.z + Desert::SHZ < -0.4f ? 0.6f : 0), false, 0); ran |= q.evRun; } want(side > 0 ? "  a shadow in front is seen" : "  a shadow from behind is not", ran == (side > 0)); } }
    }
    Table* t = new Table(); bool in = true;
    for (int i = 0; i < 3; i++) { float l = 0; for (const Line& q : t->c[i].trace) { l += q.len(); for (vec2 p : q.p) in &= fabsf(p.x) < 0.575f && fabsf(p.y) < 0.935f; } for (const Line& q : t->c[i].deco) for (vec2 p : q.p) in &= fabsf(p.x) < 0.60f && fabsf(p.y) < 0.96f; LOG("card %d: %d lines, %.1f long", i + 1, (int)t->c[i].trace.size(), l); }
    want("the drawings stay on their cards", in);
    for (int kind = 0; kind < 3; kind++) {
        static const char* N[3] = { "careful", "slow and careful", "never lifts the pen" }; static const float V_[3] = { 1.0f, 0.5f, 1.0f }; int wins = 0, hits = 0; float tm = 0;
        for (int r = 0; r < 5; r++) { t->start(9 + r); while (!t->won && t->t < 400) { vec2 q; bool down; tableBot(*t, V_[kind], kind == 2, q, down); t->step(1 / 60.0f, q, down); } wins += t->won; hits += t->hits; tm += t->t; if (!t->won) LOG("    stuck on card %d, line %d at %.3f, cat %d, wake %.2f, speed %.2f", t->card + 1, t->cur + 1, t->prog, t->cat, t->wake, t->spd); }
        LOG("  %s: %d of 5, %.0f s, %.1f paws", N[kind], wins, tm / 5, hits / 5.0f); if (kind < 2) want("  the cards can be drawn", wins == 5 && !hits); else want("  the paw comes if you never stop", hits > 0);
    }
    delete t;
}

template<class S> static void tourPictures(Game& g, float W, float H, S shot) {
    auto still = [&](float s) { for (int i = 0; i < (int)(s * 60); i++) g.update(1 / 60.0f, W, H); }; g.in.mx = W / 2; g.in.my = H / 2;
    g.in.hit['E'] = true; g.update(1 / 60.0f, W, H); still(0.17f); shot("cut0"); still(0.2f); shot("cut1"); still(1); shot("c0_title");
    for (int p = 0; p < NPG; p++) {
        g.page = p; g.begin(); DesertBot b; int n = 0; bool was = false;
        for (int f = 0; f < 60 * 200 && g.st == ST_PLAY; f++) {
            vec2 m; bool on; float face; b.think(g.ds, m, on, face); if (g.ds.held < 0 && (m.x || m.y)) face = atan2f(-m.x, -m.y); g.dyaw += clampf(angDiff(face, g.dyaw), -0.05f, 0.05f); g.clock += 1 / 60.0f; g.desertTick(1 / 60.0f, m, on, g.dyaw); if (g.st != ST_PLAY) break;
            bool now = g.ds.held >= 0 && g.ds.cut[g.ds.held].y > 0.6f; if (f == 60 || (now && !was && n < 6)) { g.draw(); shot(fmt("c%d_%d", p + 1, n++)); } was = now;
        }
        still(2.4f); shot(fmt("c%d_won", p + 1));
    }
    g.page = 0; g.begin(); g.ds.x = g.ds.z = 0; for (int i = 0; i < 4; i++) { g.dyaw = i * 1.57f; g.dpitch = i == 3 ? 1.0f : 0.1f; g.draw(); shot(fmt("c_turn%d", i)); } g.go(ST_PAUSE); g.draw(); shot("c_pause");
    g.world = 2; g.go(ST_TITLE); g.tb.start(3); still(1.5f); shot("t0_title"); g.begin(); int n = 0, card = 0; bool eye = false;
    for (int f = 0; f < 60 * 300 && g.st == ST_PLAY; f++) {
        vec2 q; bool down; tableBot(g.tb, 1.0f, false, q, down); if (g.tb.card == 1 && !g.tb.hits && g.tb.cat == Table::LOOK) down = true; g.clock += 1 / 60.0f; g.tableTick(1 / 60.0f, q, down); if (g.st != ST_PLAY) break; bool e = g.tb.cat == Table::LOOK && g.tb.catT > 0.4f, paw = g.tb.cat == Table::STRIKE, fin = g.tb.doneT > 2.0f && card == g.tb.card;
        if (f == 20 || f == 400 || (e && !eye && n < 5) || (paw && (int)(g.tb.catT * 60) % 14 == 0) || fin) { if (fin) card++; g.draw(); shot(fmt("t%d_%d%s", g.tb.card + 1, n++, e ? "_eye" : paw ? "_paw" : "")); } eye = e;
    }
    still(1.5f); shot("t_won"); g.world = 0; g.load(2); g.go(ST_TITLE);
}
