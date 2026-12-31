// bot.h - part of "huntergather.exe --test": a player made of code. It walks, sneaks, swings and waits through whole saves
// with the same controls as a person, so the log can say how long things take and what they earn. Only the steps inside the
// museum and the clicks in menus are charged as fixed times instead of being walked.
#pragma once
#include "game.h"
struct Plan { const char* name; bool museum; float sight, pause; int order[WARES]; };
struct Bot {
    Game& G; Plan plan; float t = 0; int hows = 31; bool stayIsle = false, noBuy = false;
    std::vector<int> field; std::vector<std::pair<vec3, float>> skip;
    float earned[HOWS] = {}, spentAt[WARES], foundAt[ITEMS], doneAt = -1, starsAt = -1, starAt[6] = {}, five = -1, extra = 0, busy = 0, wander = 0, walking = 0, menus = 0; int stuck = 0, sidesteps = 0, strayed = 0, wrong = 0, trips = 0, isleTrips = 0, tries[HOWS] = {}, hits[HOWS] = {}; float shownAt10[25] = {}; float moneyAt10[25] = {};
    static constexpr float DT = 1 / 30.0f;
    Bot(Game& g, const Plan& p) : G(g), plan(p) { for (float& f : spentAt) f = -1; for (float& f : foundAt) f = -1; }

    float total() const { float s = 0; for (float e : earned) s += e; return s; }
    void tick(In in = In()) {
        G.cy = 0; if (G.menu == Game::M_DONE) G.menu = Game::M_NONE;
        G.update(in, DT); t += DT;
        for (int i = 0; i < ITEMS; i++) if (G.found[i] && foundAt[i] < 0) foundAt[i] = t;
        if (G.done && doneAt < 0) doneAt = t; if (G.five && starsAt < 0) starsAt = t; const bool now = ++ticks % 60 == 0; if (now) { const float r = G.rating(); for (int k = 1; k < 6; k++) if (!starAt[k] && r >= k - 0.001f) starAt[k] = t; } if (five < 0 && G.shownCount() >= 5) five = t;
        if (G.act != Game::A_NONE) busy += DT; else busy = 0; if (busy > 90 && busy < 90 + DT * 1.5f) LOG("LONG: act %d for 90 s, at %.2f, hit %d, bag %d", G.act, G.at, G.hit, (int)G.bag.size());
        const int k = (int)(t / 600); if (now && k < 25) { moneyAt10[k] = total(); shownAt10[k] = (float)G.displayed(); }
    }
    void idle(float s) { for (float e = t + s; t < e;) tick(); }
    void finish() {      // until the hands are free again
        for (int n = 0; G.act != Game::A_NONE && n < 30 * 40; n++) { In in; if (G.act == Game::A_SHOW && G.at > (G.isNew ? 1.6f : 0.9f)) in.act = true; tick(in); }
    }
    int cell(vec3 p) const {
        const Pack& P = *G.P; const int nx = P.nx, nz = P.nz, i0 = (int)((p.x - P.x0) / P.step + 0.5f), j0 = (int)((p.z - P.z0) / P.step + 0.5f), side = G.isIsle(p) ? 2 : 1; int best = -1; float bd = 1e9f;
        for (int r = 0; r <= 14 && best < 0; r += 2) for (int j = j0 - r; j <= j0 + r; j++) for (int i = i0 - r; i <= i0 + r; i++) { if (i < 0 || j < 0 || i >= nx || j >= nz || G.reach[j * nx + i] != side) continue; const float d = hypotf(P.x0 + i * P.step - p.x, P.z0 + j * P.step - p.z); if (d < bd) { bd = d; best = j * nx + i; } }
        return best;
    }
    bool chart(vec3 to) {
        const int nx = G.P->nx, a = cell(to), b = cell(G.pos); if (a < 0 || b < 0) return false; field.assign(G.reach.size(), -1); std::vector<int> q(1, a); field[a] = 0; int more = 400;
        for (size_t n = 0; n < q.size(); n++) { const int k = q[n]; if (field[b] >= 0 && !more--) break; for (int e : { 1, -1, nx, -nx }) if (k + e >= 0 && k + e < (int)G.reach.size() && G.reach[k + e] && field[k + e] < 0) { field[k + e] = field[k] + 1; q.push_back(k + e); } }
        return field[b] >= 0;
    }
    vec3 ahead(int steps) const {
        const Pack& P = *G.P; int k = cell(G.pos); if (k < 0 || field[k] < 0) return G.pos;
        for (int n = 0; n < steps; n++) { int b = k; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { const int e = k + i + j * P.nx; if (e >= 0 && e < (int)field.size() && field[e] >= 0 && field[e] < field[b]) b = e; } if (b == k) break; k = b; }
        return V(P.x0 + (k % P.nx) * P.step, 0, P.z0 + (k / P.nx) * P.step);
    }
    static In toward(vec3 d, bool sneak) { const float l = tmax(0.001f, hypotf(d.x, d.z)); In in; in.mx = d.x / l; in.my = -d.z / l; in.sneak = sneak; return in; }
    // Says where it got stuck, and how far a person could get from there by holding one direction for a second.
    void jammed(vec3 to) {
        static int said = 0; const vec3 a = G.pos; float far_ = 0; int ways = 0; for (int k = 0; k < 16; k++) { vec3 p = a; for (int n = 0; n < 40; n++) G.step(p, dirOf(k * PI / 8) * 0.1f, false); const float d = dist2(p, a); far_ = tmax(far_, d); ways += d > 1; }
        const int c = cell(a); vec3 w = ahead(1); if (said++ < 6) LOG("JAM at %.2f %.2f (height %.2f, ground %.2f) going to %.1f %.1f, next step %.2f %.2f, cell %d field %d; %d of 16 ways lead out, best %.1f m; folk %.1f %.1f", a.x, a.z, a.y, G.P->ground(a.x, a.z), to.x, to.z, w.x, w.z, c, c >= 0 ? field[c] : -9, ways, far_, dist2(G.folk[0].p, a), dist2(G.folk[1].p, a));
    }
    // Walks until it is closer than r. A bug may be followed; then the last meters are sneaked.
    bool walk(vec3 to, float r, int bug = -1) {
        if (!chart(to)) return false; const float t0 = t; float best = 1e9f, since = t, again = t + 1.5f;
        while (t - t0 < 60) {
            if (bug >= 0) { const Game::Bug& b = G.bugs[bug]; if (b.mode >= 2 || b.wait > 0) { walking += t - t0; return false; } to = b.p; if (t > again) { again = t + 1.5f; if (!chart(to)) return false; } }
            const float d = dist2(G.pos, to); if (d < r) { walking += t - t0; return true; }
            const bool near_ = d < 1.6f; vec3 go = near_ ? to : ahead(t - since > 1 ? 1 : 6); if (dist2(go, G.pos) < 0.1f) go = to;
            if (t - since > 1.2f) { sidesteps++; const In side = toward(dirOf(rnd(0, 6.28f)), false); for (int n = 0; n < 12; n++) tick(side); } else tick(toward(go - G.pos, bug >= 0 && d < 5.2f)); if (G.inside) return true;
            if (d < best - 0.15f) { best = d; since = t; } else if (field[tmax(0, cell(G.pos))] >= 0) { const float left = field[tmax(0, cell(G.pos))] * G.P->step + 200; if (left < best) { best = left; since = t; } else if (t - since > 9) { stuck++; jammed(to); walking += t - t0; return false; } }
        }
        walking += t - t0; return false;
    }

    // ---------------------------------------------------------------- errands
    // Its photo is not perfect yet, and it will not be around for a long time: something else does better in its place
    bool late(int it) const { return (whenOf(it).sky == AFTER_STORM || !(whenOf(it).seasons >> G.season() & 1)) && Game::photoPoints(G.photo[it], G.light[it]) < 20; }
    // Is it around then, in the light its photo needs? Looks at a time to come
    bool fine(int it, double at) { const double c = G.clock; G.clock = at; const bool r = G.goodLight(it) && G.on(it, it == SCARAB || it == CONCH || it == COCONUT || it == MASK); G.clock = c; return r; }
    // Only the light is missing, and it is not here now: sleep on a bench until it is
    bool waitForLight() {
        if (!plan.museum || !G.lvl[T_CAM] || G.restWait > 0 || G.side || G.shownCount() < WINGS) return false; double best = 0; for (int i : G.piece) if (i >= 0 && !(G.photo[i] && G.light[i])) { if (fine(i, G.clock)) return false; for (float h : { 6.5f, 12.0f, 18.0f, 22.0f }) { const double at = G.nextAt(h); if (fine(i, at) && (!best || at < best)) best = at; } } if (!best) { for (float h : { 6.5f, 18.0f }) if (!best || G.nextAt(h) < best) best = G.nextAt(h); }
        int b = G.benches[0]; for (int i : G.benches) if (hypotf(G.P->inst[i].x - G.pos.x, G.P->inst[i].z - G.pos.z) < hypotf(G.P->inst[b].x - G.pos.x, G.P->inst[b].z - G.pos.z)) b = i; if (!walk(V(G.P->inst[b].x, 0, G.P->inst[b].z), 1.4f)) return false; idle(3); G.rest(best); idle(1.5f); rests++; return true;
    }
    int rests = 0, ticks = 0;
    // the best one in the bag for its wing, and better than what hangs there
    // Everything that is not on show yet goes there. As long as there is something to buy, the dear ones of a wing that has a few get sold.
    bool keeps(int i) const { if (!plan.museum) return false; const int it = G.bag[i], w = wingOf(it); if (G.onShow(it)) return false; for (int k = 0; k < i; k++) if (G.bag[k] == it) return false; if (G.piece[w] < 0) { for (int k = 0; k < (int)G.bag.size(); k++) if (k != i && wingOf(G.bag[k]) == w && ITEM[G.bag[k]].value > ITEM[it].value) return G.isOpen[w] && ITEM[it].value < 30; return true; } return wanted() < 0 || ITEM[it].value < 30 || G.shownIn(w) < 3; }
    bool canOpen() const { const int n = wanted(), c = G.openPrice(); return G.money >= c && (n < 0 || c < WARE[n].price); }
    bool useful(int i) const { if (!keeps(i)) return false; const int w = wingOf(G.bag[i]); return G.isOpen[w] || (!G.locked(w) && canOpen()); }
    int sellable() const { int s = 0; for (int i = 0; i < (int)G.bag.size(); i++) if (!keeps(i)) s += (int)(ITEM[G.bag[i]].value * G.paysFor(G.bag[i])); return s; }
    int newKinds() const { int n = 0; for (int i = 0; i < (int)G.bag.size(); i++) n += useful(i); return n; }
    int wanted() const { if (noBuy) return -1; for (int w : plan.order) if (w >= 0 && G.wareState(w) == 1) return w; return -1; }
    // Encrusted finds go over the workbench first: the way there, then the brushing
    void brushCrusts(float way) { if (!G.crusts()) return; idle(way); extra += way; while (G.crusts()) { const float s = G.brush ? 12.0f : 20.0f; idle(s); extra += s; G.revealCrust(); crustsDone++; } }
    int crustsDone = 0;
    bool stall() {
        brushCrusts(15); const Pt& s = G.P->pt("stall"); if (!walk(V(s.x, 0, s.z), 1.7f)) return false; G.yaw = angOf(V(s.x, 0, s.z) - G.pos); tick(); In a; a.act = true; tick(a); if (G.menu != Game::M_SHOP) { wrong++; if (G.act != Game::A_NONE) finish(); idle(0.5f); G.menu = Game::M_SHOP; } trips++;
        idle(3); menus += 3;
        for (int i = (int)G.bag.size() - 1; i >= 0; i--) if (!keeps(i) || (!useful(i) && G.bag.size() > 11)) { const int it = G.bag[i], had = G.money; G.sell(i); earned[ITEM[it].how] += G.money - had; }
        for (int w; (w = wanted()) >= 0 && G.money >= WARE[w].price;) { idle(1.5f); menus += 1.5f; G.buy(w); spentAt[w] = t; }
        G.menu = Game::M_NONE; idle(0.3f);
        // everything bought: the specialists get the rest of the money. 15 s to find each of them, 4 s a piece
        if (plan.museum && wanted() < 0) for (int s = 0; s < SPECS; s++) { bool went = false; for (int i : G.piece) if (i >= 0 && specOf(i) == s && G.qual[i] == 1 && G.money >= restorePrice(i)) { if (!went) { idle(15); extra += 15; went = true; } idle(4); extra += 4; G.restore(i); G.menu = Game::M_NONE; } }
        return true;
    }
    // A photo of something before it gets picked up: 7 s to get the camera out, aim and wait
    void photo(int it) { if (!plan.museum || !G.lvl[T_CAM]) return; const int n = G.lvl[T_CAM] > 1 ? 3 : 2; const int l = G.goodLight(it); if (Game::photoPoints(n, l) <= Game::photoPoints(G.photo[it], G.light[it])) return; idle(7); extra += 7; G.photo[it] = n; G.light[it] = l; G.rate(); G.menu = Game::M_NONE; }
    bool museum() {
        const Pt& d = G.P->pt("door"); if (!walk(V(d.x, 0, d.z + 1.2f), 0.7f)) return false; for (int n = 0; n < 200 && !G.inside; n++) tick(toward(V(d.x - G.pos.x, 0, -1.5f), false)); if (!G.inside) { stuck++; return false; } idle(1);
        const float t0 = t; brushCrusts(4); for (int n = 0; n < 24; n++) { int i = 0; while (i < (int)G.bag.size() && !useful(i)) i++; if (i >= (int)G.bag.size()) break; const int w = wingOf(G.bag[i]); if (!G.isOpen[w]) { idle(2); G.openWing(w); } idle(13.0f); if (G.piece[w] < 0) { if (!G.place(w, i)) { wrong++; break; } } else i = -1; const int more = G.shownIn(w); G.putIn(w); idle(2.0f * (G.shownIn(w) - more)); if (i < 0 && G.shownIn(w) == more) { wrong++; break; } G.menu = Game::M_NONE; if (!G.qual[G.piece[w]]) { const float s = G.brush ? 8.0f : 14.0f; idle(s); extra += s; G.qual[G.piece[w]] = 1; G.rate(); G.menu = Game::M_NONE; } if (G.gateReady()) { idle(6); G.openGate(); } }      // 13 s: to the door, in, the piece, and out; then the brushing
        idle(2); menus += t - t0; G.go(2); G.fadeTo = 0; idle(0.4f); return true;
    }
    bool row() {
        const Pt& d = G.P->pt(G.side ? "dock2" : "dock1"); if (!walk(V(d.x, 0, d.z), 0.9f)) return false; G.yaw = G.side ? -PI / 2 : PI / 2; tick(); In a; a.act = true; tick(a); if (G.act != Game::A_ROW) { wrong++; finish(); G.menu = Game::M_NONE; return false; } finish(); isleTrips += G.side; return true;
    }

    // ---------------------------------------------------------------- gathering
    struct Cand { int kind = -1, i = 0; vec3 p; float score = 0; };
    bool skipped(vec3 p) const { for (auto& s : skip) if (s.second > t && dist2(s.first, p) < 0.8f) return true; return false; }
    // still missing in the museum (or never seen, for the one who only sells), and not in the bag yet
    bool lacks(int it) const { if (!plan.museum) return !G.found[it]; if (G.onShow(it) && G.lvl[T_CAM] && Game::photoPoints(1 + G.lvl[T_CAM], G.goodLight(it)) > Game::photoPoints(G.photo[it], G.light[it])) return true; const int p = G.piece[wingOf(it)]; if (p >= 0 && late(p) && !late(it)) return true; if (p >= 0) return !G.found[it]; for (int i : G.bag) if (wingOf(i) == wingOf(it)) return false; return true; }
    float worth(std::initializer_list<int> l, float mean) const { float k = 1; for (int i : l) if (lacks(i)) k = 3; return mean * k; }
    Cand pick() {
        Cand b; const int isle = G.isIsle(G.pos); auto offer = [&](int kind, int i, vec3 p, float val, float secs, bool known) { const float d = dist2(p, G.pos); if (((!known || plan.pause > 2) && d > plan.sight) || G.isIsle(p) != isle || skipped(p)) return; const float s = val / (secs + plan.pause + d * 1.2f / 4.1f); if (s > b.score) { b.kind = kind; b.i = i; b.p = p; b.score = s; } };
        const bool rich = G.lvl[T_PICK] && G.lvl[T_SHOVEL] && G.lvl[T_ROD];
        if (!G.full()) for (int i = 0; i < (int)G.items.size(); i++) { const auto& q = G.items[i]; const bool fresh = plan.museum && lacks(q.item); if (plan.museum && G.lvl[T_CAM] && !fresh && (ITEM[q.item].how == H_SHOVEL || ITEM[q.item].how == H_PICK || ITEM[q.item].value >= 60) && G.onShow(q.item) && !G.light[q.item]) continue; /* what was dug up stays where it is: left there until the light is right for its photo */ if (!(hows & 1) && q.wild) continue; if (!(hows & 1) && ITEM[q.item].how == H_HAND) continue; if (rich && ITEM[q.item].value < 22 && !fresh && !(hows == 1)) continue; if (q.vy == 0) offer(0, i, q.p, ITEM[q.item].value * (fresh ? 3.0f : 1.0f), 0.8f, false); }
        if (hows & 1) for (int i = 0; i < (int)G.trees.size(); i++) if (G.trees[i].left > 0) { const InstDef& q = G.P->inst[G.trees[i].inst]; const int it = q.kind == K_APPLE ? APPLE : q.kind == K_PEAR ? PEAR : q.kind == K_PINE ? PINECONE : COCONUT; if (rich && ITEM[it].value < 22 && !lacks(it) && hows != 1) continue; offer(1, i, V(q.x, 0, q.z), worth({ it }, (float)ITEM[it].value * G.trees[i].left), 1.0f + 1.6f * G.trees[i].left, true); }
        if (hows & 2 && G.lvl[T_NET] && !G.full()) for (int i = 0; i < (int)G.bugs.size(); i++) { const auto& q = G.bugs[i]; if (q.mode < 2 && q.wait <= 0) offer(2, i, q.p, worth({ q.item }, (float)ITEM[q.item].value), 4.5f, q.fixed); }
        if (hows & 4 && G.lvl[T_ROD] && !G.full()) for (int i = 0; i < (int)G.fish.size(); i++) { const auto& q = G.fish[i]; if (!q.gone) offer(3, i, q.p, q.pond ? worth({ PERCH, KOI, EEL }, 47) : worth({ MACKEREL, CLOWNFISH, PUFFER, SALMON }, 59), 9, q.pond); }
        if (hows & 8 && G.lvl[T_SHOVEL]) for (int i = 0; i < (int)G.cracks.size(); i++) { const auto& q = G.cracks[i]; if (q.hole > 0 || (q.stone && G.lvl[T_SHOVEL] < 2)) continue; offer(4, i, q.p, q.isle ? worth({ MASK, COIN, TOOTH, TRILOBITE }, 170) : worth({ AMMONITE, POT, TRILOBITE, TOOTH, COIN, WATCH, POTATO }, 85), 3, false); }
        if (hows & 16 && G.lvl[T_PICK]) for (int i = 0; i < (int)G.ores.size(); i++) { const auto& q = G.ores[i]; const InstDef& d = G.P->inst[q.inst]; if (q.wait > 0 || (q.dark && G.lvl[T_PICK] < 2)) continue; offer(5, i, V(d.x, 0, d.z), q.dark ? worth({ EMERALD }, 220) : worth({ IRON, COPPER, AMETHYST, GOLD }, 54), 3.5f, true); }
        return b;
    }
    void gather(const Cand& c) {
        const float p = plan.pause * rnd(0.6f, 1.4f); idle(p); In use; use.use = true; In act; act.act = true; bool ok = false; const size_t had = G.bag.size();
        if (c.kind == 0) { if (walk(c.p, 0.9f)) { if (c.i < (int)G.items.size()) photo(G.items[c.i].item); G.yaw = angOf(c.p - G.pos); tick(); if (G.target.kind != Game::G_ITEM) wrong++; tick(act); G.menu = Game::M_NONE; finish(); ok = G.bag.size() > had; } }
        if (c.kind == 1) { const float R = G.P->inst[G.trees[c.i].inst].rad; if (walk(c.p, R + 0.75f)) { G.yaw = angOf(c.p - G.pos); tick(); if (G.target.kind != Game::G_TREE) { if (G.target.kind != Game::G_ITEM) wrong++; } tick(act); G.menu = Game::M_NONE; finish(); ok = G.trees[c.i].left == 0 || G.bag.size() > had; } }
        if (c.kind == 2) { tries[1]++; if (walk(c.p, rnd(1.3f, 2.4f), c.i)) { photo(G.bugs[c.i].item); G.tool = T_NET; idle(rnd(0.1f, 0.3f)); tick(use); finish(); if (G.bag.size() > had) { ok = true; hits[1]++; } } }
        if (c.kind == 3) {
            vec3 from = G.pos; float bd = 1e9f; for (auto& q : G.spots[G.isIsle(c.p)]) { const float e = dist2(q, c.p) * 1.5f + dist2(q, G.pos) * 0.3f; if (e < bd && dist2(q, c.p) < 6.3f) { bd = e; from = q; } }
            if (bd < 1e8f && walk(from, 0.5f)) { photo(G.fish[c.i].item); G.tool = T_ROD; G.yaw = angOf(G.fish[c.i].p - G.pos); idle(0.3f); tick(use); if (G.act == Game::A_CAST) { tries[2]++; const float react = rnd(0.24f, 0.55f), t0 = t; while (G.act == Game::A_CAST || G.act == Game::A_FISH) { In in; if (t - t0 > 60) { const Game::Fish* f = G.fi >= 0 ? &G.fish[G.fi] : 0; LOG("LONG: a fish never bites: state %d, fish %d gone %d, at %.2f %.2f, bobber %.2f %.2f, me %.2f %.2f, %d nibbles left, ft %.1f", G.fst, G.fi, f ? f->gone : -1, f ? f->p.x : 0, f ? f->p.z : 0, G.bob.x, G.bob.z, G.pos.x, G.pos.z, G.nibbles, G.ft); in.mx = 1; } if (G.act == Game::A_FISH && ((G.fst == Game::F_BITE && G.ft > react) || (G.fst == Game::F_WAIT && t - t0 > 14 && G.fi < 0))) in.use = true; tick(in); } finish(); if (G.bag.size() > had) { ok = true; hits[2]++; } } }
        }
        if (c.kind == 4) { tries[3]++; if (walk(c.p, 1.2f)) { G.tool = T_SHOVEL; const size_t n = G.items.size(); for (int k = 0; k < 3 && G.items.size() <= n; k++) { tick(use); finish(); } ok = G.items.size() > n; hits[3] += ok; idle(0.7f); } }
        if (c.kind == 5) { tries[4]++; const float R = G.P->inst[G.ores[c.i].inst].rad; if (walk(c.p, R + 0.8f)) { G.tool = T_PICK; for (int k = 0; k < 4 && G.ores[c.i].wait <= 0; k++) { tick(use); finish(); } ok = G.ores[c.i].wait > 0; hits[4] += ok; idle(0.7f); } }
        if (!ok) skip.push_back({ c.p, t + 15 }); if (skip.size() > 60) skip.erase(skip.begin());
    }
    // Down into the cave behind the quarry for the ores and what lies next to them. The way there is walked, below every step is charged as time only.
    float caveAgain = 0; int caveTrips = 0; bool cave() {
        const Pt& m = G.caveIn(0); if (!walk(V(m.x, 0, m.z), 1.8f)) { caveAgain = t + 60; return false; } if (!G.favorDone(1)) { idle(plan.pause > 2 ? 75.0f : 45.0f); G.given[1] = 9; }      // Bram wants three things to eat first, and then he needs a moment
        G.enterCave(0); idle(2); if (!G.inCave()) { wrong++; caveAgain = t + 60; return false; } caveTrips++; const float t0 = t, bored = plan.pause > 2 ? 300.0f : 210.0f; vec3 at_ = G.pos;
        while (t - t0 < bored && G.bag.size() < 15) {
            float best = 0, cost = 0; int kd = -1, k = -1; vec3 to = at_; auto offer = [&](int kind, int i, vec3 p, float v, float sec) { const float d = dist2(p, at_); if (placeOf(p) != P_CAVE || underVolcano(p) || d > plan.sight + 6) return; const float c = sec + plan.pause + d * 1.35f / 4.1f; if (v / c > best) { best = v / c; cost = c; kd = kind; k = i; to = p; } };
            for (int i = 0; i < (int)G.items.size(); i++) offer(0, i, G.items[i].p, (float)ITEM[G.items[i].item].value * (lacks(G.items[i].item) ? 3 : 1), 1); for (int i = 0; i < (int)G.ores.size(); i++) if (G.ores[i].wait <= 0 && !(G.ores[i].dark && G.lvl[T_PICK] < 2)) { const InstDef& q = G.P->inst[G.ores[i].inst]; offer(1, i, V(q.x, 0, q.z), G.ores[i].dark ? 220.0f : 90.0f, 5); } if (G.lvl[T_SHOVEL]) for (int i = 0; i < (int)G.cracks.size(); i++) if (G.cracks[i].hole <= 0 && !(G.cracks[i].stone && G.lvl[T_SHOVEL] < 2)) offer(2, i, G.cracks[i].p, 120, 5); if (G.lvl[T_NET]) for (int i = 0; i < (int)G.bugs.size(); i++) if (G.bugs[i].wait <= 0 && G.bugs[i].mode < 2) offer(3, i, G.bugs[i].p, ITEM[G.bugs[i].item].value * 0.75f, 6);
            if (kd < 0) { const auto& S = G.spots[P_CAVE]; for (int n = 0; n < 60; n++) { to = S[rndi((int)S.size())]; if (!underVolcano(to) && dist2(to, at_) < 26) break; } cost = dist2(to, at_) * 1.35f / 4.1f; } int it = -1;
            if (kd == 0) { it = G.items[k].item; G.items.erase(G.items.begin() + k); } if (kd == 1) { it = G.oreItem(G.ores[k].dark, P_CAVE); G.ores[k].wait = rnd(240, 360); tries[4]++; hits[4]++; } if (kd == 2) { it = G.digItem(P_CAVE); G.cracks[k].hole = 14; } if (kd == 3) { it = G.bugs[k].item; G.bugs[k].wait = 60; } at_ = to; G.pos = V(to.x, G.footing(to.x, to.z, 0.6f), to.z); if (it >= 0) { photo(it); G.bag.push_back(it); G.found[it]++; } idle(tmax(0.2f, cost)); G.menu = Game::M_NONE; finish(); }
        const Pt& e = G.caveOut(0); idle(dist2(V(e.x, 0, e.z), G.pos) * 1.2f / 4.1f); G.enterCave(0); idle(2); caveAgain = t + 330; return true;
    }
    bool isleMissing() const { if (plan.museum && G.lvl[T_CAM] > 1) for (int i : { COCONUT, CONCH, SCARAB, MASK }) if (G.onShow(i) && (G.photo[i] < 3 || (!G.light[i] && G.goodLight(i)))) return true; return !G.found[COCONUT] || !G.found[CONCH] || !G.found[SCARAB] || (!G.found[MASK] && G.lvl[T_SHOVEL] > 1); }
    void play(float until, bool stopWhenDone = true) {
        float idleSince = -1, arrived = t; int fails = 0; while (t < until && !(stopWhenDone && (plan.museum ? G.five : G.done))) {
            if (G.inside) { strayed++; idle(1.5f); G.go(2); G.fadeTo = 0; idle(0.5f); }      // walked in by accident
            const bool isle = G.isIsle(G.pos); const int w = wanted(); const float t0 = t;
            if (isle) { const bool go = G.bag.size() >= 15 || (!stayIsle && !isleMissing() && G.bag.size() >= 8) || (!stayIsle && !isleMissing() && t - arrived > 240); if (go) { row(); if (t == t0) idle(0.5f); continue; } }
            else {
                const bool afford = w >= 0 && G.money + sellable() >= WARE[w].price;
                if (afford || G.bag.size() >= 15 || (noBuy && G.bag.size() >= 14)) { if (sellable() || afford) stall(); if (plan.museum && newKinds()) museum(); if (G.bag.size() > 11) stall(); if (t - t0 < 0.5f || G.full()) { if (++fails > 20) { LOG("bot: cannot empty its bag, %d in it, $%d", (int)G.bag.size(), G.money); return; } idle(1); } else fails = 0; continue; }
                if (plan.museum && (newKinds() >= (G.shownCount() < 6 ? 2 : 9) || (newKinds() && !G.shownCount() && G.lvl[T_NET]))) { museum(); if (t == t0) idle(0.5f); continue; }
                if ((hows & 16) && G.lvl[T_PICK] && !stayIsle && t > caveAgain && G.bag.size() < 5) { cave(); if (t == t0) idle(0.5f); continue; }
                if (G.boat && (stayIsle || isleMissing()) && G.bag.size() < 5) { if (row()) arrived = t; if (t == t0) idle(0.5f); continue; }
            }
            if (!isle && wanted() < 0 && waitForLight()) continue; const Cand c = pick(); if (c.kind >= 0) { idleSince = -1; gather(c); if (t == t0) idle(0.2f); if (t - t0 > 150) LOG("LONG: %.0f s for one thing of kind %d at %.1f %.1f, standing at %.1f %.1f, act %d", t - t0, c.kind, c.p.x, c.p.z, G.pos.x, G.pos.z, G.act); continue; }
            if (idleSince < 0) idleSince = t; const auto& S = G.spots[isle]; vec3 q = S[rndi((int)S.size())]; for (int n = 0; n < 40 && (dist2(q, G.pos) < 8 || dist2(q, G.pos) > 24); n++) q = S[rndi((int)S.size())]; walk(q, 1.0f); if (t == t0) idle(0.5f); wander += t - t0; if (isle && !stayIsle && t - idleSince > 60 && G.bag.size()) row();
        }
    }
    int bagWorth() const { int s = 0; for (int i : G.bag) s += ITEM[i].value; return s; }
};

static void botFresh(Game& G) { G.clear(); G.populate(); G.leanStart(); G.started = true; G.menu = Game::M_NONE; G.side = 0; G.fade = 0; G.fadeTo = 0; G.fi = -1; }
static void botRuns(Game& G) {
    const DWORD real = timeGetTime(); G.breaks = false; G.crustK = 1;
    // The bot stays in town and on the island, so it buys the detector, the rifle and the bicycle without using them, and none of the things
    // that go further. What the far places pay is in placetests.h.
    static const Plan PLANS[] = {
        { "slow first timer who knows no places", true, 9, 2.5f, { 0, 8, 1, 2, 10, 3, 12, 14, 4, 9, 5, 6, 7, 13, 11, -1, -1, -1, -1 } },
        { "casual, does what the goal line says", true, 13, 0.9f, { 0, 8, 1, 2, 10, 3, 12, 14, 11, 4, 9, 5, 6, 7, 13, -1, -1, -1, -1 } },
        { "quick, does what the goal line says", true, 20, 0.35f, { 0, 8, 1, 2, 10, 3, 12, 14, 11, 4, 9, 5, 6, 7, 13, -1, -1, -1, -1 } },
        { "quick, never uses the museum", false, 20, 0.35f, { 0, 1, 2, 3, 11, 14, 4, 5, 6, 7, 8, 9, 10, 12, 13, -1, -1, -1, -1 } },
        { "quick, boat first, extras last", true, 20, 0.35f, { 0, 3, 1, 2, 11, 5, 7, 8, 9, 10, 4, 6, 12, 13, 14, -1, -1, -1, -1 } },
        { "quick, never buys wide net or strong rod", true, 20, 0.35f, { 0, 8, 1, 2, 10, 3, 9, 5, 7, 11, -1, -1, -1, -1, -1, -1, -1, -1, -1 } },
    };
    // many short saves for the averages
    for (const Plan& p : PLANS) {
        const int N = 3; std::vector<float> d, all, first, half, st; float five = 0; int fives = 0, last[WINGS] = {}, strayed = 0; for (int s = 0; s < N; s++) {
            botFresh(G); Bot b(G, p); b.play(p.museum ? 7200.0f : 5400.0f); b.tick(); d.push_back(b.doneAt < 0 ? 999 : b.doneAt / 60); st.push_back(b.starsAt < 0 ? 999 : b.starsAt / 60); float x = 0; for (int w : p.order) if (w >= 0) x = tmax(x, b.spentAt[w] < 0 ? 5940 : b.spentAt[w]); all.push_back(x / 60); first.push_back(b.spentAt[W_BOAT] / 60); half.push_back(b.spentAt[3] / 60); strayed += b.strayed;
            if (p.museum && !G.five) { std::string m; for (int w = 0; w < WINGS; w++) if (G.wingScore(w) < 100) { char q[90]; const int i = G.piece[w]; snprintf(q, sizeof q, " %s %.0f with %d", i < 0 ? WING[w].name : ITEM[i].name, G.wingScore(w), G.shownIn(w)); m += q; if (i >= 0) { snprintf(q, sizeof q, " (state %d, photo %d, light %d)", G.qual[i], G.photo[i], G.light[i]); m += q; } } LOG("no five stars in two hours, save %d:%s; $%d", s, m.c_str(), G.money); }
            if (b.five > 0) { fives++; five += b.five / 60; } if (p.museum) for (int w = 0; w < WINGS; w++) last[w] += G.piece[w] < 0; }
        for (auto* v : { &d, &all, &first, &half, &st }) std::sort(v->begin(), v->end()); std::string s; for (int i = 0; i < WINGS; i++) if (last[i]) { char m[40]; snprintf(m, sizeof m, " %s %d", WING[i].name, last[i]); s += m; }
        LOG("SUM %s, %d saves: four tools by %.0f min, boat %.0f, everything bought %.0f (worst %.0f), all wings filled %.0f (best %.0f, worst %.0f), five stars %.0f (best %.0f, worst %.0f); five wings filled in %d of them at %.1f; still empty after two hours:%s; walked into the museum by accident %d times", p.name, N, half[N / 2], first[N / 2], all[N / 2], all[N - 1], d[N / 2], d[0], d[N - 1], st[N / 2], st[0], st[N - 1], fives, five / tmax(1, fives), s.c_str(), strayed);
    }
    for (const Plan& p : PLANS) for (int seed = 0; seed < 1; seed++) {
        botFresh(G); Bot b(G, p); b.play(p.museum ? 3 * 3600.0f : 2 * 3600.0f); LOG("BOT %s, run %d: %s after %.0f min, earned $%.0f", p.name, seed + 1, G.done ? "all wings filled" : "stopped", b.t / 60, b.total());
        std::string s = "   bought:"; char m[96]; for (int w = 0; w < WARES; w++) { snprintf(m, sizeof m, " %s %.1f", WARE[w].name, b.spentAt[w] / 60); s += m; } LOG("%s", s.c_str());
        s = "   found:"; for (int i = 0; i < ITEMS; i++) { snprintf(m, sizeof m, " %s %.1f", ITEM[i].key, b.foundAt[i] / 60); s += m; } LOG("%s", s.c_str());
        LOG("   income: hand %.0f, net %.0f, rod %.0f, shovel %.0f, pick %.0f; money left %d; stars 1 to 5 after %.1f %.1f %.1f %.1f %.1f; brushing, photos and restoring took %.0f%%", b.earned[0], b.earned[1], b.earned[2], b.earned[3], b.earned[4], G.money, b.starAt[1] / 60, b.starAt[2] / 60, b.starAt[3] / 60, b.starAt[4] / 60, b.starAt[5] / 60, 100 * b.extra / b.t);
        LOG("   five wings at %.1f, walking %.0f%%, menus and museum %.0f%%, looking for something %.0f%%; stall trips %d, island trips %d, cave trips %d; got stuck %d (%d sidesteps), wrong prompt %d; net %d/%d rod %d/%d", b.five / 60, 100 * b.walking / b.t, 100 * b.menus / b.t, 100 * b.wander / b.t, b.trips, b.isleTrips, b.caveTrips, b.stuck, b.sidesteps, b.wrong, b.hits[1], b.tries[1], b.hits[2], b.tries[2]);
        s = "   earned after 10, 20.. min:"; for (int k = 0; k < 18 && k * 600 < b.t; k++) { snprintf(m, sizeof m, " %.0f(%.0f)", b.moneyAt10[k], b.shownAt10[k]); s += m; } LOG("%s", s.c_str());
    }
    // what one kind of work earns on its own, with the simple tool and the better one
    struct Job { const char* name; int hows, level; bool isle; }; static const Job JOBS[] = { { "hands", 1, 1, false }, { "net", 2, 1, false }, { "wide net", 2, 2, false }, { "rod", 4, 1, false }, { "strong rod", 4, 2, false }, { "shovel", 8, 1, false }, { "good shovel", 8, 2, false }, { "pickaxe", 16, 1, false }, { "steel pickaxe", 16, 2, false }, { "everything, simple", 31, 1, false }, { "everything, better", 31, 2, false }, { "island: everything", 31, 2, true }, { "island: good shovel only", 8, 2, true }, { "island: net only", 2, 2, true } };
    Plan only = { "one job", false, 20, 0.35f, {} };
    for (const Job& j : JOBS) { float sum = 0; int tr = 0, hi = 0; const float mins = 20; const int N = 6; for (int seed = 0; seed < N; seed++) { botFresh(G); for (int i = 0; i < KN; i++) G.found[i] = 1; for (int k = 1; k < TOOLS; k++) G.lvl[k] = j.level; G.boat = j.isle; Bot b(G, only); b.noBuy = true; b.hows = j.hows; b.stayIsle = j.isle; b.play(mins * 60, false); sum += G.money + b.bagWorth(); for (int k = 0; k < 5; k++) { tr += b.tries[k]; hi += b.hits[k]; } } LOG("JOB %s: $%.0f a minute, %d of %d tries worked", j.name, sum / N / mins, hi, tr); }
    G.act = Game::A_NONE; LOG("the bot took %.1f s", (timeGetTime() - real) / 1000.0f);
}
