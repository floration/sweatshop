#pragma once
// Plays levels in the real physics (best-first search over button presses) and marks them. Never uses a tonic, never takes a hit.
#include <queue>
#include <unordered_set>
struct Plan { bool ok = false; std::vector<u8> btn; int nodes = 0; World end; int bestX = 0, bestY = 0; };
enum { GO_EXIT, GO_POINT, GO_NEST, GO_BOSS, GO_OPEN };
static const Ent* bossOf(const World& w) { for (auto& e : w.e) if (e.type == E_BOSS) return &e; return 0; }
// how far a wall is from being opened: reach the popper or snail, bring it over, let it do its thing
static float openH(const World& w, int tx, int ty) {
    float best = 5000; for (auto& e : w.e) { if (e.b != 77 || e.dead) continue; float ex = (e.x >> 8) + 7 - (tx * 16 + 8.f), ey = (e.y >> 8) + 7 - (ty * 16 + 8.f), d = fabsf(ex) + fabsf(ey), p = fabsf((float)((e.x - w.p.x) >> 8)) + fabsf((float)((e.y - w.p.y) >> 8)), h;
        if (e.type == E_KABOO) { float away = tmax(0.f, d - 26); h = away * 1.2f + (150 - (e.state ? e.a : 0)) * .3f + (e.state == ST_GRUMPY ? 150 + p * .6f : e.state == ST_HELD ? 0 : away > 0 ? 60 + p * .5f : 0); } else h = e.state == ST_SLIDE && e.dir * ex < 0 ? d * .1f : 160 + p * .6f + d * .05f + (e.state == ST_GRUMPY ? 80 : 0) + ((w.p.x - e.x) * (ex > 0 ? -1 : 1) > 0 ? 40 : 0);
        best = tmin(best, h); } return best; }
static Plan solve(const World& start, int mode, int gx, int gy, int cap, bool tall = false) {
    struct Node { int parent; u8 act; u8 len; bool rel; }; struct Open { float f; int node; std::shared_ptr<World> w; bool operator<(const Open& o) const { return f > o.f; } };
    std::vector<Node> nodes; std::priority_queue<Open> open; std::unordered_set<unsigned long long> seen; Plan P; float bestH = 1e9f;
    auto H = [&](const World& w) { float dx = fabsf(((w.p.x >> 8) + 6) - (float)gx), dy = fabsf(((w.p.y >> 8) + 8) - (float)gy); if (mode == GO_BOSS) { const Ent* b = bossOf(w); if (!b) return 0.f; return b->state >= 9 ? 400.f - b->t : b->t < 0 ? 300.f - b->t : 40 + (b->a == 3 && b->state == 1 ? 60 : 0) + fabsf(((b->x >> 8) + 18.f) - ((w.p.x >> 8) + 6)) * .4f + fabsf((b->y >> 8) - 30.f - (w.p.y >> 8)) * .25f; } if (mode == GO_OPEN) return openH(w, gx, gy); if (w.autoScroll) dx = tmax(dx, (float)gx - (w.camx + 230)); if (mode == GO_POINT || mode == GO_NEST) return dx * .5f + dy * .5f; if (tall) return dy * .75f + dx * .08f; return dx * .42f; };
    int hp0 = 0; if (mode == GO_BOSS) if (const Ent* b = bossOf(start)) hp0 = b->b;
    auto done = [&](const World& w) { if (mode == GO_BOSS) { const Ent* b = bossOf(w); return !b || b->b < hp0; } if (mode == GO_OPEN) return w.at(gx, gy) == T_AIR; if (mode == GO_POINT) return overlap(w.p.x, w.p.y, PW, plH(w.p), (gx - 7) * 256, (gy - 7) * 256, 14, 14); if (mode == GO_NEST) return w.secret; return w.winT > 0; };
    auto s = std::make_shared<World>(start); s->fx = 0; if (mode == GO_BOSS) s->bossHp = 9; nodes.push_back({ -1, 0, 0, false }); open.push({ 0, 0, s });
    static const u8 A[] = { B_R | B_RUN, B_R | B_RUN | B_JUMP, B_RUN, B_RUN | B_JUMP, B_L | B_RUN, B_L | B_RUN | B_JUMP, B_R, B_R | B_RUN | B_TWIRL, B_U, B_R | B_JUMP };
    while (!open.empty() && P.nodes < cap) {
        Open o = open.top(); open.pop(); P.nodes++; float g0 = o.f - 0;
        (void)g0; const World& w0 = *o.w; bool water = w0.p.swim; int hold = mode == GO_POINT && 0;
        (void)hold; for (u8 a : A) {
            if (a == B_U && !(w0.p.climb || w0.at(((w0.p.x >> 8) + 6) >> 4, ((w0.p.y >> 8) + 8) >> 4) == T_VINE)) continue; if (a == (B_R | B_JUMP) && w0.p.vx > 400) continue;
            auto w = std::make_shared<World>(w0); int n = water ? 8 : 7; bool rel = false; bool win = false; int hl = w->p.health; auto play = [&](u8 b) { step(*w, b); w->p.tonic = 0; if (done(*w)) win = true; };
            if ((a & (B_JUMP | B_TWIRL)) && (w->p.prev & (B_JUMP | B_TWIRL)) && (w->p.ground || water || w->p.climb)) { play(a & ~(B_JUMP | B_TWIRL)); rel = true; }
            int held = 0; for (int i = 0; i < n && !win && !w->p.deadT; i++) { play(a); held++; }
            n = held; if (w->p.deadT || w->p.health < hl) continue; if ((w->p.y >> 8) > w->g->h * 16 - 4) continue;
            const Player& p = w->p; int pl = p.hold >= 0 ? w->e[p.hold].type : 0; if (mode == GO_NEST && pl != E_PIP && !win) continue;
            unsigned long long k = (unsigned long long)(u32)(p.x >> 11); k = k * 1031 + (u32)(p.y >> 11); k = k * 17 + (u32)((p.vx >> 8) + 8); k = k * 17 + (u32)((p.vy >> 9) + 8); k = k * 31 + pl; k = k * 2 + p.ground; k = k * 2 + w->flip; k = k * 8 + (w->frame >> 5 & 7); if (w->autoScroll || mode == GO_BOSS) k = k * 4099 + (w->frame >> 4); if (mode == GO_BOSS) if (const Ent* b = bossOf(*w)) { k = k * 131 + (u32)(b->x >> 12); k = k * 16 + b->state; } if (mode == GO_OPEN) k = k * 67 + (u32)(openH(*w, gx, gy) / 8); k = k * 2 + p.climb;
            if (!win && !seen.insert(k).second) continue;
            nodes.push_back({ o.node, a, (u8)n, rel }); int id = (int)nodes.size() - 1; float h = H(*w); if (h < bestH) { bestH = h; P.bestX = p.x >> 8; P.bestY = p.y >> 8; }
            if (win) { P.ok = true; P.end = *w; std::vector<int> path; for (int q = id; q > 0; q = nodes[q].parent) path.push_back(q); for (int i = (int)path.size() - 1; i >= 0; i--) { Node& q = nodes[path[i]]; if (q.rel) P.btn.push_back(q.act & ~(B_JUMP | B_TWIRL)); for (int j = 0; j < q.len; j++) P.btn.push_back(q.act); } return P; }
            open.push({ (w->frame - start.frame) * .55f + h * 1.6f, id, w }); } }
    return P;
}
struct Marks { std::vector<StickFix> fix; bool exit = false, sec = false; int stick = 0, frames = 0, nodes = 0; float score = 0; int bx = 0, by = 0; };
// from the state on the main road that passes closest to the target, a little earlier
static Plan solveBoss(const World& s, int cap) { // one hit at a time
    Plan all; World w = s; const Ent* b = bossOf(w); int hp = b ? b->b : 0; for (int k = 0; k < hp; k++) { Plan P = solve(w, GO_BOSS, 0, 0, cap); all.nodes += P.nodes; all.bestX = P.bestX; all.bestY = P.bestY; if (!P.ok) return all; all.btn.insert(all.btn.end(), P.btn.begin(), P.btn.end()); w = P.end; }
    for (int i = 0; i < 300 && !w.winT; i++) { step(w, 0); w.p.tonic = 0; all.btn.push_back(0); } all.ok = w.winT > 0; all.end = w; return all; }
static bool sideTrip(const Level& L, const std::vector<u8>& road, int tx, int ty, int cap, World* out, int mode = GO_POINT, int mx = 0, int my = 0) {
    World w = L.w; World best = w; std::vector<World> hist; int bd = 1 << 30, bi = 0; for (size_t i = 0; i < road.size(); i++) { if (i % 24 == 0) hist.push_back(w); step(w, road[i]); w.p.tonic = 0; int d = abs((w.p.x >> 8) - tx) + abs((w.p.y >> 8) - ty) / 2; if (d < bd) { bd = d; bi = (int)hist.size() - 1; } }
    for (int back : { 4, 9, 1 }) { int k = tmax(0, bi - back); if (hist.empty()) return false; Plan P = mode == GO_POINT ? solve(hist[k], GO_POINT, tx, ty, cap) : solve(hist[k], mode, mx, my, cap); if (P.ok) { if (out) *out = P.end; return true; } } return false;
}
static Marks judge(const Level& L, int cap) {
    Marks m; const LevelDef& D = LEVELS[L.def]; Plan P = D.style == 'B' ? solveBoss(L.w, cap / 2) : solve(L.w, GO_EXIT, L.exitX, L.exitY, cap, D.style == 'T'); m.exit = P.ok; m.nodes = P.nodes; m.bx = P.bestX; m.by = P.bestY; m.frames = (int)P.btn.size(); if (!P.ok) return m;
    if (L.hasSec) { World at; bool got; if (L.openX) { got = sideTrip(L, P.btn, L.openX * 16 - 40, L.openY * 16, 9000, &at, GO_OPEN, L.openX, L.openY); if (got) { World q = at; for (int i = 0; i < 20; i++) step(q, 0); Plan G = solve(q.p.deadT ? at : q, GO_POINT, L.pipX, L.pipY, 9000); got = G.ok; if (got) at = G.end; else { m.bx = G.bestX; m.by = 1000 + G.bestY; } } else m.by = 2000; } else got = sideTrip(L, P.btn, L.pipX, L.pipY, 9000, &at); if (got) { Plan N = solve(at, GO_NEST, L.nestX, L.nestY, 12000); m.sec = N.ok; if (!N.ok) { m.bx = N.bestX; m.by = -N.bestY; } } } else m.sec = true;
    std::vector<std::pair<int, int>> walk; { World w = L.w; for (u8 b : P.btn) { step(w, b); w.p.tonic = 0; walk.push_back({ (w.p.x >> 8) + 6, (w.p.y >> 8) + 6 }); } }
    for (size_t i = 0; i < L.stick.size(); i++) { auto& s = L.stick[i]; if (sideTrip(L, P.btn, s.first, s.second, 5000, 0)) { m.stick++; continue; } int n = (int)walk.size(), c = n * (2 * (int)i + 1) / 6, bi = c; for (int k = tmax(0, c - 70); k < tmin(n, c + 70); k++) if (walk[k].second < walk[bi].second) bi = k; m.fix.push_back({ L.def, (int)i, walk[bi].first, tmax(16, walk[bi].second) }); }
    // the critic: length, critters a screen, height changes, lollipops, how evenly the scares are spread
    const Grid& g = *L.w.g; int foes = 0, lol = 0; std::vector<int> per(g.w * 16 / 384 + 1); for (auto& e : L.w.e) if (isCritter(e.type) || e.type == E_STAMP || e.type == E_POPPER || e.type == E_JELLYF) { foes++; int s = (e.x >> 8) / 384; if (s >= 0 && s < (int)per.size()) per[s]++; } for (u8 t : g.t) lol += t == T_LOLLI;
    float screens = tmax(1.f, D.style == 'T' ? g.h / 13.5f : g.w / 24.f), dens = foes / screens, want = 1.1f + D.diff * .16f; int over = 0, empty = 0; for (int c : per) { over += c > 5; empty += c == 0; } int hts = 0, last = -1; for (int x = 0; x < g.w; x += 6) { int y = 0; while (y < g.h && g.t[y * g.w + x] != T_GROUND) y++; if (last >= 0 && y < g.h && abs(y - last) > 0) hts++; if (y < g.h) last = y; }
    float sec = m.frames / 60.f; m.score = 100 + m.stick * 12 - fabsf(dens - want) * 14 - over * 6 - tmax(0, empty - 2) * 3 + tmin(20.f, hts * 40.f / screens / 4) + tmin(lol, 90) * .12f - (sec < 18 && D.style == 'G' ? (18 - sec) * 2 : 0);
    return m;
}
