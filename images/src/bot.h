// bot.h - somebody who plays the plates for the self test. It walks on small squares over every side of every sheet
// (a square with a wall through it counts as two), finds the cheapest way to the next ring where being looked at is
// expensive, and reacts a little late, like a person.
#pragma once
#include "sim.h"
#include <queue>

struct Bot {
    static constexpr float C = 0.32f; struct Grid { int nu, nv, base; }; std::vector<Grid> g; std::vector<int> nb, var; std::vector<Spot> cell; Rng r; float wait = 0, late = 0; int act = -1; bool still = false, won = false, wasFlee = false; float time = 0, worst = 0, seen = 0; Spot from; int traced = 0, aim = -1;
    // which side of every wall standing on this sheet
    static int room(const Sim& s, const Spot& p) { int b = 0; vec3 P = s.at(p); for (int j = 0; j < s.ns; j++) if (j != p.s && Sim::inside(s.sh[j], P, 0.05f) && dot(s.sh[j].n, P - s.sh[j].c) > 0) b |= 1 << j; return b; }
    int square(const Sim& s, const Spot& p) const { const Grid& q = g[p.s * 2 + (p.side > 0)]; float hu = s.sh[p.s].hu, hv = s.sh[p.s].hv; int a = (int)clampf((p.u + hu) / (2 * hu) * q.nu, 0, q.nu - 1.0f), b = (int)clampf((p.v + hv) / (2 * hv) * q.nv, 0, q.nv - 1.0f); return q.base + b * q.nu + a; }
    int cellOf(const Sim& s, const Spot& p) const { int k = square(s, p), v = var[k * 16 + room(s, p)]; for (int i = 0; v < 0 && i < 16; i++) v = var[k * 16 + i]; return v; }
    void squares(const Sim& s) {
        g.clear(); cell.clear(); int n = 0; for (int i = 0; i < s.ns; i++) for (int k = 0; k < 2; k++) { Grid q = { (int)ceilf(2 * s.sh[i].hu / C), (int)ceilf(2 * s.sh[i].hv / C), n }; g.push_back(q); n += q.nu * q.nv; } var.assign(n * 16, -1);
        for (int i = 0; i < s.ns; i++) for (int k = 0; k < 2; k++) { const Grid& q = g[i * 2 + k]; const Sheet& h = s.sh[i]; for (int b = 0; b < q.nv; b++) for (int a = 0; a < q.nu; a++) { float su[16] = {}, sv[16] = {}; int c[16] = {}; for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { Spot p = { i, k ? 1 : -1, ((a + (x + 0.5f) / 4) / q.nu * 2 - 1) * h.hu, ((b + (y + 0.5f) / 4) / q.nv * 2 - 1) * h.hv }; int m = room(s, p); su[m] += p.u; sv[m] += p.v; c[m]++; } for (int m = 0; m < 16; m++) if (c[m]) { Spot p = { i, k ? 1 : -1, su[m] / c[m], sv[m] / c[m] }; var[(q.base + b * q.nu + a) * 16 + m] = (int)cell.size(); cell.push_back(p); } } }
        nb.assign(cell.size() * 8, -1); for (size_t i = 0; i < cell.size(); i++) for (int k = 0; k < 8; k++) { Spot p = cell[i]; vec2 w = way(k); s.walk(p, w, k & 1 ? C * 1.414f : C); int q = cellOf(s, p); if (q != (int)i) nb[i * 8 + k] = q; }
    }
    void begin(const Sim& s, u32 seed, float delay) { r.s = seed * 7919 + 13; late = delay; wait = 0; nb.clear(); }
    static vec2 way(int k) { float a = k * PI / 4; return V2(cosf(a), sinf(a)); }
    void think(const Sim& s, float dt, vec2& d, bool& slip) {
        wait -= dt; slip = false; if (wait <= 0) {
            wait = late * r.f(0.7f, 1.3f); bool spin = false; for (int i = 0; i < s.ns; i++) spin |= s.L->sh[i].spin != s.L->sh[0].spin; if (nb.empty() || spin) { squares(s); if (spin && wasFlee) aim = -1; } const int n = (int)cell.size();
            std::vector<float> cost(n, 1e9f), soon(n, 1e9f); std::vector<int> how(n, -1); std::vector<u8> look(n, 2); auto lit = [&](int i) { if (look[i] == 2) look[i] = s.seenAt(cell[i]); return look[i] == 1; }; typedef std::pair<float, int> E; std::priority_queue<E, std::vector<E>, std::greater<E>> q;
            const float fear = 3 + 14 * s.expo, step = C / WALK; int me = cellOf(s, s.me), goal = -1, ring = -1; float top = 1e9f; cost[me] = 0; q.push(E(0, me)); bool flee = s.expo > (wasFlee ? 0.30f : 0.50f) || (still && s.expo > 0.25f && s.seen); if (flee != wasFlee) aim = -1; wasFlee = flee;
            // how long the heads need until they could look at a square
            for (int i = 0; i < n; i++) for (int k = 0; k < s.nh; k++) { const Head& h = s.hd[k]; vec3 w = s.at(cell[i]) - h.c; w = norm(w + s.up(cell[i]) * (0.42f * len(w))); float a = dot(w, h.d); if (h.faces == 2) a = fabsf(a); soon[i] = tmin(soon[i], (acosf(clampf(a, -1, 1)) - 0.45f) / h.turn); }
            while (!q.empty()) {
                E e = q.top(); q.pop(); int i = e.second; if (e.first > cost[i]) continue; if (e.first > top) break;
                if (flee) { if (!lit(i)) { float c = e.first + 1.2f * tmax(0.0f, 1.6f - (soon[i] - e.first)) + (i == aim ? 0 : 0.5f); if (c < top) { top = c; goal = i; ring = i; } } }
                else for (int k = 0; k < s.nn; k++) if (s.node[k] < 1 && s.L->nd[k].s == cell[i].s && len(s.nodeAt(k) - s.at(i == me ? s.me : cell[i])) < NODE_R * 0.85f) { float c = e.first + (k == aim ? 0 : 1.5f) - s.node[k]; if (c < top) { top = c; goal = i; ring = k; } }
                for (int k = 0; k < 8; k++) { int j = nb[i * 8 + k]; if (j < 0) continue; float c = e.first + step * (k & 1 ? 1.414f : 1.0f) * (lit(j) ? 1 + fear : e.first > soon[j] ? 1.6f : 1); if (c < cost[j]) { cost[j] = c; how[j] = i == me ? k : how[i]; q.push(E(c, j)); } }
                if (i != me || s.cd <= 0) { Spot p = i == me ? s.me : cell[i]; p.side = -p.side; int j = cellOf(s, p); float c = e.first + 0.25f + (lit(j) ? step * fear : 0) + (i == me ? 0 : 0.2f); if (c < cost[j]) { cost[j] = c; how[j] = i == me ? 8 : how[i]; q.push(E(c, j)); } }
            }
            act = goal < 0 || goal == me ? -1 : how[goal]; still = goal == me && !flee; aim = ring; next = act >= 0 && act < 8 ? nb[me * 8 + act] : -1;
        }
        d = V2(0, 0); if (act == 8) { slip = s.cd <= 0; act = -1; } else if (act >= 0) {
            // head for the middle of the next square if it is in the same room, otherwise straight at the wall or the edge
            d = way(act); if (next >= 0 && next < (int)cell.size() && cell[next].s == s.me.s && cell[next].side == s.me.side && room(s, cell[next]) == room(s, s.me)) { float a = cell[next].u - s.me.u, b = cell[next].v - s.me.v, l = sqrtf(a * a + b * b); if (l < 0.05f) wait = 0; else d = V2(a / l, b / l); }
        }
    }
    int next = -1;
    void run(const Level& L, u32 seed, float delay) {
        Sim s; s.start(L); begin(s, seed, delay); while (!s.dead && !s.won && s.t < 90) { vec2 d; bool sl; int ws = s.me.s, wd = s.me.side; think(s, 1 / 60.0f, d, sl); s.step(1 / 60.0f, d, sl); if (s.me.s != ws || s.me.side != wd) wait = 0; worst = tmax(worst, s.expo); seen += s.seen ? 1 / 60.0f : 0.0f; } won = s.won; time = s.t;
        for (int i = 0; i < s.nn; i++) traced += s.node[i] >= 1; if (!won) LOG("    lost at %.1f s with %d of %d rings, on sheet %d side %d at %.2f %.2f, act %d still %d", s.t, traced, s.nn, s.me.s, s.me.side, s.me.u, s.me.v, act, still);
    }
};
