// hunt.h - breeds test rooms. A room is made up at random and then changed bit by bit. Every version is gone through completely, every place a ladder or the two men can end up in
// is tried as the goal, and the tricks are taken away one at a time. What counts is which of them the goal can't be reached without, and whether each thing laid down on the way has to be laid exactly there.
#pragma once
#include "room.h"
#include <map>
#include <chrono>
#include <thread>
#include <mutex>

struct Hunted {
    int w = 0, h = 0; std::string t; struct Th { char c; int n, x, y; }; std::vector<Th> th; std::string goal; float score = -1; uint32_t needs = 0; int deeds = 0, forced = 0, depth = 0; size_t places = 0;
    std::string map() const { std::string r; for (int y = 0; y < h; y++) { if (y) r += '|'; r += t.substr(y * w, w); } return r; }
    std::string things() const { std::string r; char b[40]; for (const Th& q : th) { if (q.c == 'a' || q.c == 'b') snprintf(b, sizeof b, "%c%d", q.c, q.n); else if (q.c == 'h' || q.c == 'v') snprintf(b, sizeof b, "%c%d %d %d", q.c, q.n, q.x, q.y); else snprintf(b, sizeof b, "%c %d %d", q.c, q.x, q.y); if (!r.empty()) r += ", "; r += b; } return r; }
};
// what a kind of room is made of
struct Breed { const char* name; int lads[3]; int lifts, saws, welds; int goal; int water, block, wall; };   // goal: 0 a ladder, 1 the pads, 2 a ladder longer than any at the start, 3 one shorter. water, block, wall: how much of it, in percent
static const Breed BREEDS[] = {
    { "one ladder, get both across", { 4, 0, 0 }, 0, 0, 0, 1, 28, 28, 6 }, { "one ladder, bring it there", { 4, 0, 0 }, 0, 0, 0, 0, 20, 34, 8 }, { "one ladder and a lift, get across", { 4, 0, 0 }, 1, 0, 0, 1, 26, 26, 6 }, { "one ladder and a lift, bring it there", { 4, 0, 0 }, 1, 0, 0, 0, 20, 30, 8 },
    { "in two pieces", { 2, 3, 0 }, 0, 0, 1, 2, 24, 28, 6 }, { "in two pieces, with a lift", { 2, 3, 0 }, 1, 0, 1, 2, 22, 24, 6 }, { "a saw", { 5, 0, 0 }, 0, 1, 0, 3, 24, 28, 6 }, { "a saw and a lift, get across", { 5, 0, 0 }, 1, 1, 0, 1, 26, 24, 6 },
    { "cut it and join it", { 5, 0, 0 }, 0, 1, 1, 0, 22, 26, 8 }, { "two ladders, get across", { 3, 3, 0 }, 0, 0, 0, 1, 30, 28, 6 }, { "two ladders and a lift, get across", { 3, 2, 0 }, 1, 0, 0, 1, 30, 24, 6 }, { "in two pieces, get across", { 2, 3, 0 }, 0, 0, 1, 1, 32, 24, 6 }, { "in two pieces with a lift, get across", { 2, 3, 0 }, 1, 0, 1, 1, 30, 22, 6 }, { "two lifts", { 4, 0, 0 }, 2, 0, 0, 1, 26, 20, 6 } };
static const int NBREED = sizeof BREEDS / sizeof *BREEDS;

struct Hunter {
    struct Dice { uint32_t s; int i(int n) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return n <= 0 ? 0 : (int)(s % (uint32_t)n); } } r; RoomSeek S; std::vector<uint32_t> acc; std::vector<uint16_t> dep; size_t cap = 60000; int focus = -1; long long rooms = 0, places = 0;
    static int spot(const YLad& L) { return L.l | (L.ax && L.len > 1) << 7 | L.len << 8 | (L.z & 7) << 11; }
    static int pair(const RoomS& s) { const int a = std::min(s.p[0], s.p[1]), b = std::max(s.p[0], s.p[1]); return a << 7 | b; }
    char tile(const Breed& B) { const int q = r.i(100); if (q < B.water) return '~'; if (q < B.water + B.block) return "112233 23"[r.i(6)]; if (q < B.water + B.block + B.wall) return '#'; return '.'; }
    bool rim(const Hunted& H, int i) const { const int x = i % H.w, y = i / H.w; return !x || !y || x == H.w - 1 || y == H.h - 1; }
    int inner(const Hunted& H) { return (1 + r.i(H.h - 2)) * H.w + 1 + r.i(H.w - 2); }
    void put(Hunted& H, Hunted::Th& q) { const int i = inner(H); q.x = i % H.w; q.y = i / H.w; if (q.c == 'h' || q.c == 'v') { q.c = r.i(2) ? 'h' : 'v'; if (q.n > (q.c == 'h' ? H.w : H.h) - 2) q.c = q.c == 'h' ? 'v' : 'h'; if (q.c == 'h') q.x = 1 + r.i(std::max(1, H.w - 1 - q.n)); else q.y = 1 + r.i(std::max(1, H.h - 1 - q.n)); } else if (strchr("sSwW", q.c)) { const bool saw = q.c == 's' || q.c == 'S'; q.c = r.i(2) ? (saw ? 's' : 'w') : (saw ? 'S' : 'W'); } }
    void lever(Hunted& H, char c) { for (char& q : H.t) if (q == c) q = '#'; for (int go = 0; go < 50; go++) { const int i = r.i(H.w * H.h); const int x = i % H.w, y = i / H.w; if (!rim(H, i) || ((!x || x == H.w - 1) && (!y || y == H.h - 1)) || H.t[i] != '#') continue; H.t[i] = c; return; } }
    void make(Hunted& H, const Breed& B) {
        H = Hunted(); H.w = 6 + r.i(4); H.h = 5 + r.i(3); if (H.w * H.h > 56) H.h--; H.t.assign(H.w * H.h, '#'); for (int i = 0; i < H.w * H.h; i++) if (!rim(H, i)) H.t[i] = tile(B); for (int L : B.lads) if (L) { Hunted::Th q = { 'h', L, 1, 1 }; put(H, q); H.th.push_back(q); } for (int k = 0; k < 2; k++) { Hunted::Th q = { 'm', 0, 1, 1 }; put(H, q); H.th.push_back(q); }
        for (int k = 0; k < B.saws; k++) { Hunted::Th q = { 's', 0, 1, 1 }; put(H, q); H.th.push_back(q); } for (int k = 0; k < B.welds; k++) { Hunted::Th q = { 'w', 0, 1, 1 }; put(H, q); H.th.push_back(q); }
        for (int k = 0; k < B.lifts; k++) { const char c = (char)('a' + k); lever(H, (char)('A' + k)); for (int n = 1 + r.i(3); n > 0; n--) H.t[inner(H)] = c; H.th.push_back({ c, r.i(4), 0, 0 }); }
    }
    void change(Hunted& H, const Breed& B) {
        for (int n = 1 + r.i(3); n > 0; n--) { const int q = r.i(10); if (q < 5) { const int i = inner(H); H.t[i] = B.lifts && !r.i(6) ? (char)('a' + r.i(B.lifts)) : tile(B); } else if (q < 8) { Hunted::Th& t = H.th[r.i((int)H.th.size())]; if (t.c == 'a' || t.c == 'b') t.n = r.i(4); else if ((t.c == 'h' || t.c == 'v') && !r.i(4)) { t.n = std::min(5, std::max(2, t.n + (r.i(2) ? 1 : -1))); put(H, t); } else if (r.i(2)) { const int d = r.i(4), x = t.x + DX[d], y = t.y + DY[d]; if (x > 0 && y > 0 && x < H.w - 1 && y < H.h - 1) { t.x = x; t.y = y; } } else put(H, t); } else if (q < 9) { if (B.lifts) lever(H, (char)('A' + r.i(B.lifts))); else H.t[inner(H)] = tile(B); } else std::swap(H.t[inner(H)], H.t[inner(H)]); }
    }
    static float worth(uint32_t m) { float v = 0; int n = 0; for (int t = 0; t < D_N; t++) if (m >> t & 1) { v += TRICK[t].worth; if (TRICK[t].worth > 2) n++; } return v + n * 1.5f; }   // several good ones in one room are worth more than the same apart
    // the value of a room; -1 if it is no room at all or too big. floor: below that nobody needs to know exactly
    float judge(Hunted& H, const Breed& B, float floor) {
        H.score = -1; H.goal.clear(); RoomRules R; RoomS s0; const std::string mp = H.map(), th = H.things(); for (const auto& q : H.th) if (((q.c == 'h' && q.x + q.n > H.w - 1) || (q.c == 'v' && q.y + q.n > H.h - 1))) return -1; if (!R.read(mp.c_str(), th.c_str(), s0)) return -1;
        S.run(R, s0, 0, cap, true); rooms++; places += S.q.size(); if (S.full || S.q.size() < 300) return -1; const size_t N = S.q.size(); acc.assign(N, 0); dep.assign(N, 0); int longest = 0; for (int k = 0; k < s0.n; k++) longest = std::max(longest, (int)s0.a[k].len);
        struct Go { int id, node; float top; }; std::vector<Go> go; static thread_local std::vector<int> first; first.assign(1 << 14, -1); const bool pads = B.goal == 1; auto look = [&](const RoomS& s, int from, const RoomS* was, const std::function<void(int)>& f) { (void)from; if (pads) { if (s.p[0] != s.p[1] && s.f[0] == R.top(s, s.p[0]) && s.f[1] == R.top(s, s.p[1])) f(pair(s)); return; } for (int k = 0; k < s.n; k++) { const YLad& L = s.a[k]; if (L.held >= 0 || L.len < 2 || (B.goal == 2 && L.len <= longest) || (B.goal == 3 && L.len >= longest)) continue; if (was && k < was->n && was->a[k] == L) continue; f(spot(L)); } };
        for (size_t i = 0; i < N; i++) { const auto& n = S.q[i]; if (n.from >= 0) { acc[i] = acc[n.from] | n.mk; dep[i] = (uint16_t)(dep[n.from] + 1); } look(n.s, n.from, n.from >= 0 ? &S.q[n.from].s : 0, [&](int id) { if (first[id] < 0) { first[id] = (int)i; go.push_back({ id, (int)i, worth(acc[i]) + std::min(40, (int)dep[i]) * .06f }); } }); }
        if (focus >= 0) {   // only this trick counts, and a way of about 18 steps: long enough to hide it, short enough to see it
            const uint32_t f = 1u << focus; std::vector<Go> g2; for (const Go& q : go) if ((acc[q.node] & f) && dep[q.node] > 3) g2.push_back(q); if (g2.empty()) return H.score = -.5f; std::vector<int> D; for (const Go& q : g2) D.push_back(dep[q.node]); static thread_local std::vector<char> got; got.assign(1 << 14, 0); S.run(R, s0, f, cap, true); for (const auto& n : S.q) look(n.s, n.from, 0, [&](int id) { got[id] = 1; });
            int best = -1; float bv = -1e9f; for (size_t k = 0; k < g2.size(); k++) { const float v = (got[g2[k].id] ? 2.f : 12.f) - .25f * abs(D[k] - 18); if (v > bv) { bv = v; best = (int)k; } } aim(H, R, g2[best].id, pads); H.depth = D[best]; H.places = N; if (got[g2[best].id]) return H.score = std::max(0.f, bv); if (!R.read(mp.c_str(), (th + ", " + H.goal).c_str(), s0)) return -1; const RoomProof P = proof(R, s0, f); if (!P.solved) return -1; H.needs = f; H.deeds = P.deeds; H.forced = P.forced;
            return H.score = bv + (P.deeds ? 6.f * P.forced / P.deeds : 0) + (P.deeds && P.forced == P.deeds ? 3 : 0) + (P.deeds > 1 ? 1 : 0) + (P.deeds > 2 ? 1 : 0);
        }
        if (go.empty()) return -1; std::sort(go.begin(), go.end(), [](const Go& a, const Go& b) { return a.top > b.top; }); if (go[0].top + 9 < floor) return -1; if (go.size() > 400) go.resize(400);
        uint32_t all = 0; for (size_t k = 0; k < go.size() && k < 24; k++) all |= acc[go[k].node]; std::vector<uint32_t> A(go.size()); std::vector<int> D(go.size()); for (size_t k = 0; k < go.size(); k++) { A[k] = acc[go[k].node]; D[k] = dep[go[k].node]; } std::vector<uint32_t> need(go.size(), 0); std::vector<char> got(1 << 14);
        for (int t = 0; t < D_N; t++) if (all >> t & 1) { std::fill(got.begin(), got.end(), 0); S.run(R, s0, 1u << t, cap, true); for (const auto& n : S.q) look(n.s, n.from, 0, [&](int id) { got[id] = 1; }); for (size_t k = 0; k < go.size(); k++) if (!got[go[k].id]) need[k] |= 1u << t; }
        int best = -1; float bv = -1; for (size_t k = 0; k < go.size(); k++) { const float v = worth(need[k]) + std::min(40, D[k]) * .06f; if (v > bv) { bv = v; best = (int)k; } } if (best < 0 || !need[best] || bv + 9 < floor) return -1;
        aim(H, R, go[best].id, pads); H.needs = need[best]; H.depth = D[best]; H.places = N;
        const std::string all1 = th + ", " + H.goal; if (!R.read(mp.c_str(), all1.c_str(), s0)) return -1; const RoomProof P = proof(R, s0, need[best]); if (!P.solved) return -1; H.deeds = P.deeds; H.forced = P.forced; H.depth = (int)P.path.size(); return H.score = bv + (P.deeds ? 6.f * P.forced / P.deeds : 0) + (P.deeds && P.forced == P.deeds ? 3 : 0) - .4f * std::max(0, H.depth - 45);
    }
    static void aim(Hunted& H, const RoomRules& R, int id, bool pads) { char g[60]; if (pads) snprintf(g, sizeof g, "p %d %d, p %d %d", R.b.x(id >> 7), R.b.y(id >> 7), R.b.x(id & 127), R.b.y(id & 127)); else snprintf(g, sizeof g, "%c%d %d %d", id >> 7 & 1 ? 'G' : 'g', id >> 8 & 7, R.b.x(id & 127), R.b.y(id & 127)); H.goal = g; }
    RoomProof proof(const RoomRules& R, const RoomS& s0, uint32_t needs) {   // roomProof without the part that is known already
        RoomProof P; const int e = S.run(R, s0, 0, cap); if (e < 0) return P; P.solved = true; P.needs = needs; std::vector<RoomDeed> deed; for (int i : S.path(e)) { const auto& n = S.q[i]; const RoomS& a = S.q[n.from].s; P.path.push_back(n.a); const int k = a.held(n.a.w); RoomDeed D = {}; if (n.a.m == RM_LADDER && k >= 0) { D.lay = true; D.L = a.a[k]; deed.push_back(D); } else if (k < 0 && (n.a.m == RM_UP || n.a.m == RM_DOWN)) { for (int c = 0; c < 2; c++) if (a.lift[c] != n.s.lift[c]) { D.ch = (uint8_t)c; D.from = a.lift[c]; D.to = n.s.lift[c]; } deed.push_back(D); } }
        P.deeds = (int)deed.size(); for (const RoomDeed& D : deed) if (S.run(R, s0, 0, cap, false, [&](const RoomS& a, const RoomS& o, RoomAct c, uint32_t) { return D.is(a, o, c); }) < 0) P.forced++; return P;
    }
};
static std::string trickList(uint32_t m) { std::string r; for (int t = 0; t < D_N; t++) if (m >> t & 1) { if (!r.empty()) r += ", "; r += TRICK[t].name; } return r; }
static void huntPrint(FILE* out, const Hunted& H) {
    std::string mp = H.map(); fprintf(out, "%.1f  needs %s.  %d of %d forced, %d steps, %d places\n", H.score, trickList(H.needs).c_str(), H.forced, H.deeds, H.depth, (int)H.places); fprintf(out, "%s;%s, %s\n", mp.c_str(), H.things().c_str(), H.goal.c_str()); for (char& c : mp) if (c == '|') c = '\n'; fprintf(out, "%s\n", mp.c_str());
    RoomRules R; RoomS s; if (R.read(H.map().c_str(), (H.things() + ", " + H.goal).c_str(), s)) { RoomSeek S; const RoomProof P = roomProof(R, s, 400000, S, false); fprintf(out, "keys: %s\n", roomKeys(R, s, P.path).c_str()); } fprintf(out, "\n");
}
// breed: which kind. Keeps the best room for every set of tricks
static void hunt(FILE* out, float secs, int breed, int threads, size_t cap) {
    const Breed& B = BREEDS[breed]; std::map<uint32_t, Hunted> best; std::mutex mx; long long rooms = 0, places = 0; const auto t0 = std::chrono::steady_clock::now(); auto past = [&]() { return std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count(); }; std::vector<std::thread> th; int climbs = 0;
    for (int t = 0; t < threads; t++) th.emplace_back([&, t]() {
        Hunter Q; Q.cap = cap; Q.r.s = (uint32_t)(t * 7919 + breed * 104729 + 17 + (uint32_t)std::chrono::steady_clock::now().time_since_epoch().count()) | 1; while (past() < secs) {
            Hunted H; Hunted C; for (int i = 0; i < 60 && past() < secs; i++) { Q.make(C, B); if (Q.judge(C, B, H.score) > H.score) H = C; } if (H.score < 0) continue; int stale = 0; const float give = 260;
            for (int i = 0; stale < give && past() < secs; i++) { C = H; Q.change(C, B); const float slack = stale > 120 ? 1.5f : .01f; if (Q.judge(C, B, H.score - slack) >= H.score - (Q.r.i(8) ? 0 : slack)) { stale = C.score > H.score + .05f ? 0 : stale + 1; H = C; std::lock_guard<std::mutex> g(mx); auto& b = best[H.needs]; if (H.score > b.score) b = H; } else stale++; }
            for (int pass = 0; pass < 2; pass++) for (int i = 0; i < H.w * H.h; i++) { if (Q.rim(H, i) || H.t[i] == '.' || H.t[i] == 'a' || H.t[i] == 'b' || past() > secs + 15) continue; C = H; C.t[i] = '.'; if (Q.judge(C, B, H.score) >= H.score - .3f) H = C; }   // take out what isn't needed
            std::lock_guard<std::mutex> g(mx); climbs++; auto& b = best[H.needs]; if (H.score >= b.score - .3f) b = H; }
        std::lock_guard<std::mutex> g(mx); rooms += Q.rooms; places += Q.places; });
    for (auto& x : th) x.join(); std::vector<Hunted> v; for (auto& q : best) v.push_back(q.second); std::sort(v.begin(), v.end(), [](const Hunted& a, const Hunted& b) { return a.score > b.score; });
    fprintf(out, "==== %d %s: %lld rooms gone through, %lld positions, %d climbs, %d different sets of tricks\n\n", breed, B.name, rooms, places, climbs, (int)v.size()); for (size_t i = 0; i < v.size() && i < 14; i++) huntPrint(out, v[i]); fflush(out);
}
// focus: one trick. Every climb takes a kind of room that can have it; the best few are kept, each with everything it needs
static void huntFor(FILE* out, float secs, int focus, int threads, size_t cap) {
    static const int LIFTS[] = { 2, 3, 5, 7, 10, 12, 13 }, SAWS[] = { 6, 7, 8 }, WELDS[] = { 4, 5, 8, 11, 12 }, TWO[] = { 4, 9, 10, 11, 6 }, ANY[] = { 0, 1, 2, 3, 6, 9 }; const bool lift = focus == D_LIFTFREE || focus == D_JACK || focus == D_HANG || focus == D_BOOST || focus == D_CAGELEVER || focus == D_SINKHELD || focus == D_LEVER; const int* K = ANY; int nk = 6; if (lift) K = LIFTS, nk = 7; else if (focus == D_CUTLEVER) { static const int Q[] = { 7 }; K = Q; nk = 1; } else if (focus == D_WELDLEVER) { static const int Q[] = { 5, 12 }; K = Q; nk = 2; } else if (focus >= D_CUT && focus < D_WELD) K = SAWS, nk = 3; else if (focus >= D_WELD && focus <= D_WELDLEVER) K = WELDS, nk = 5; else if (focus == D_ACROSS || focus == D_TOWER || focus == D_THREAD) K = TWO, nk = 5;
    std::vector<Hunted> top; std::mutex mx; long long rooms = 0, places = 0; const auto t0 = std::chrono::steady_clock::now(); auto past = [&]() { return std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count(); }; std::vector<std::thread> th; int climbs = 0;
    for (int t = 0; t < threads; t++) th.emplace_back([&, t]() {
        Hunter Q; Q.cap = cap; Q.focus = focus; Q.r.s = (uint32_t)(t * 7919 + focus * 104729 + 17 + (uint32_t)std::chrono::steady_clock::now().time_since_epoch().count()) | 1; while (past() < secs) {
            const Breed& B = BREEDS[K[Q.r.i(nk)]]; Hunted H, C; for (int i = 0; i < 80 && past() < secs; i++) { Q.make(C, B); if (Q.judge(C, B, H.score) > H.score) H = C; } if (H.score < 0) continue; int stale = 0;
            for (int i = 0; stale < 300 && past() < secs; i++) { C = H; Q.change(C, B); const float slack = stale > 150 ? .8f : .01f; if (Q.judge(C, B, 0) >= H.score - (Q.r.i(8) ? 0 : slack)) { stale = C.score > H.score + .05f ? 0 : stale + 1; H = C; } else stale++; }
            for (int pass = 0; pass < 2; pass++) for (int i = 0; i < H.w * H.h; i++) { if (Q.rim(H, i) || H.t[i] == '.' || past() > secs + 15) continue; C = H; C.t[i] = '.'; if (Q.judge(C, B, 0) >= H.score - .15f) H = C; }
            if (H.forced < H.deeds || !H.needs) continue; std::lock_guard<std::mutex> g(mx); climbs++; top.push_back(H); std::sort(top.begin(), top.end(), [](const Hunted& a, const Hunted& b) { return a.score > b.score; }); if (top.size() > 7) top.pop_back(); }
        std::lock_guard<std::mutex> g(mx); rooms += Q.rooms; places += Q.places; });
    for (auto& x : th) x.join(); fprintf(out, "==== %s (%s): %lld rooms gone through, %lld positions, %d rooms that need it and can only be done one way\n\n", TRICK[focus].name, TRICK[focus].says, rooms, places, climbs); for (Hunted& H : top) { RoomRules R; RoomS s; RoomSeek S; if (R.read(H.map().c_str(), (H.things() + ", " + H.goal).c_str(), s)) { const RoomProof P = roomProof(R, s, 400000, S); H.needs = P.needs; H.forced = P.forced; H.deeds = P.deeds; } huntPrint(out, H); } fflush(out);
}
// the same room turned over so that it can be seen best: wide, and no lever on the high wall at the back
static void upright(std::string& map, std::string& things) {
    std::vector<std::string> g(1); for (char c : map) if (c == '|') g.push_back(""); else g.back() += c; const int w = (int)g[0].size(), h = (int)g.size(); int best = -999; std::string bm, bt; for (int v = 0; v < 8; v++) {
        const bool fx = v & 1, fy = v & 2, tr = v & 4; auto to = [&](int x, int y, int& X, int& Y) { if (fx) x = w - 1 - x; if (fy) y = h - 1 - y; X = tr ? y : x; Y = tr ? x : y; }; const int W = tr ? h : w, H = tr ? w : h; std::vector<std::string> o(H, std::string(W, ' ')); int score = W >= H ? 10 : 0; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int X, Y; to(x, y, X, Y); const char c = g[y][x]; o[Y][X] = c; if (c == 'A' || c == 'B') score += Y == 0 ? -8 : Y == H - 1 ? 1 : 0; if (c == '3') score -= Y > H / 2 ? 1 : 0; } if (v == 0) score++;
        std::string m, t; for (int y = 0; y < H; y++) { if (y) m += '|'; m += o[y]; } const char* q = things.c_str(); while (*q) { while (*q == ' ' || *q == ',') q++; if (!*q) break; const char* e = strchr(q, ','); std::string s(q, e ? e - q : strlen(q)); q += s.size(); if (!t.empty()) t += ", "; char c = s[0]; int n = 2, x = 0, y = 0; if (c == 'a' || c == 'b') { t += s; continue; } const bool num = strchr("hvgG", c) != 0; if (num) sscanf(s.c_str() + 1, "%d %d %d", &n, &x, &y); else sscanf(s.c_str() + 1, "%d %d", &x, &y); if (c == 'm' || c == 'p') n = 1;
            const bool down = c == 'v' || c == 'G' || c == 'S' || c == 'W'; int X0, Y0, X1, Y1; to(x, y, X0, Y0); to(x + (down ? 0 : n - 1), y + (down ? n - 1 : 0), X1, Y1); if (tr) { static const char F[] = "hvgGsSwW"; if (const char* k = strchr(F, c)) c = F[(k - F) ^ 1]; } char b[40]; if (num) snprintf(b, sizeof b, "%c%d %d %d", c, n, std::min(X0, X1), std::min(Y0, Y1)); else snprintf(b, sizeof b, "%c %d %d", c, std::min(X0, X1), std::min(Y0, Y1)); t += b; }
        if (score > best) { best = score; bm = m; bt = t; } } map = bm; things = bt;
}
// rooms written down in obj\rooms.txt, "map;things" a line: takes them apart. show: also every position on the way
static void huntRead(FILE* out, bool show) {
    static const char* const WAY[] = { "right", "down", "left", "up" }; static const char* const DOES[] = { "forward", "back", "turns left", "turns right", "up", "down", "LADDER" };
    FILE* in = fopen("obj/rooms.txt", "r"); if (!in) return; char ln[1000]; while (fgets(ln, sizeof ln, in)) {
        char* a = strchr(ln, ';'); if (!a) continue; *a++ = 0; if (char* e = strpbrk(a, "\r\n")) *e = 0; RoomRules R; RoomS s; std::string um = ln, ut = a; if (ut.find(':') == std::string::npos) upright(um, ut); else ut = ut.substr(0, ut.find(':')); if (um.size() + ut.size() + 2 < sizeof ln) { strcpy(ln, um.c_str()); a = ln + um.size() + 1; strcpy(a, ut.c_str()); } if (!R.read(ln, a, s)) { fprintf(out, "CAN'T READ %s;%s\n\n", ln, a); continue; } RoomSeek S; const RoomProof P = roomProof(R, s, 1500000, S); if (!P.solved) { fprintf(out, "%s  %s;%s\n\n", P.big ? "TOO BIG" : "NO SOLUTION", ln, a); fflush(out); continue; }
        fprintf(out, "%s;%s\nneeds %s%s\n%d of %d forced, %d steps, %d places\nkeys: %s\n", ln, a, trickList(P.needs).c_str(), P.big ? " (some too big to tell)" : "", P.forced, P.deeds, (int)P.path.size(), (int)P.places, roomKeys(R, s, P.path).c_str());
        { std::string m; for (int t = 0; t < D_N; t++) if (P.needs >> t & 1) m += (m.empty() ? "" : " | ") + std::string("1u << ") + std::to_string(t); fprintf(out, "    { \"\", \"%s\", \"%s\", 0x%xu, \"%s\" },\n", ln, a, P.needs, roomKeys(R, s, P.path).c_str()); }
        if (show) for (size_t k = 0; k <= P.path.size(); k++) { uint32_t mk = 0; RoomS o; std::string line; for (int y = 0; y < R.b.h; y++) { for (int x = 0; x < R.b.w; x++) { const int i = y * R.b.w + x; char c = R.lever[i] ? (char)('A' + R.lever[i] - 1) : R.wall(i) ? '#' : R.b.t[i] == T_WATER ? '~' : ".123"[R.hi(s, i)], l = ' ', m = ' '; for (int q = 0; q < s.n; q++) if (R.on(s.a[q], i) >= 0) l = (char)((s.a[q].held < 0 ? 'k' : 'K') + s.a[q].z); for (int w = 0; w < 2; w++) if (s.p[w] == i) m = "xo"[w]; line += c; line += l; line += m; line += ' '; } line += '\n'; } fprintf(out, "%s", line.c_str()); if (k == P.path.size()) break; const RoomAct c = P.path[k]; if (c.d < 4) s.d[c.w] = c.d; R.step(s, c.w, c.m, o, 0, &mk); s = o; fprintf(out, " %s %s  [%s] feet %d %d\n", c.w ? "o" : "x", c.m == RM_FWD && c.d < 4 ? WAY[c.d] : DOES[c.m], trickList(mk).c_str(), s.f[0], s.f[1]); } fprintf(out, "\n"); fflush(out); }
    fclose(in);
}
