// city.h - the town on the desk: 8 x 6 blocks. Thirty-six of them are somebody's job; the rest is the town they belong to.
#pragma once
#include "job.h"

struct Site { int pz = -1, i = 0, j = 0; vec3 c = { 0, 0, 0 }; std::unique_ptr<Job> job; bool ice = false, beams = false, done = false, open = false; float lit = 0, gone = 0, ring = 0; };
struct City {
    static constexpr int NX = 8, NZ = 6; static constexpr float PX = 17, PZ = 15, BX = 13, BZ = 11, ROAD = -.16f, DESK = -1.8f;
    // W warehouse, G gas, C cable; h hospital, r rail yard, p park, E Brandt Elevators, t town hall, n newspaper, g gasworks, d b o offices, k church, m cinema
    static const char* row(int j) { static const char* const R[NZ] = { "WWhWCGCW", "WrWpGCGC", "WWWEtGnC", "WgWdbCGk", "WWoWGCmG", "WWWWGCGC" }; return R[j]; }
    static vec3 center(int i, int j) { return V((i - (NX - 1) * .5f) * PX, 0, (j - (NZ - 1) * .5f) * PZ); }
    static vec3 crossing(int i, int j) { return V((i - NX * .5f) * PX, 0, (j - NZ * .5f) * PZ); }
    std::vector<Site> site; int at[NX * NZ]; float cars = 0; std::vector<vec3> vanWay; float vanAt = -1;
    // every puzzle gets a block of its job, scattered over the town in an order that never changes
    bool settle(const std::vector<Puzzle>& pz, std::unique_ptr<Job> (*mk)(int)) {
        site.clear(); site.resize(pz.size()); for (int& a : at) a = -1; std::vector<int> cell[3]; for (int k = 0; k < NX * NZ; k++) { char c = row(k / NX)[k % NX]; int t = c == 'W' ? 0 : c == 'G' ? 1 : c == 'C' ? 2 : -1; if (t >= 0) cell[t].push_back(k); }
        for (auto& c : cell) std::sort(c.begin(), c.end(), [](int a, int b) { return hash3(a, 3, 1, 77) < hash3(b, 3, 1, 77); }); int used[3] = {};
        for (size_t p = 0; p < pz.size(); p++) { Site& s = site[p]; const int t = pz[p].job; if (t > 2 || used[t] >= (int)cell[t].size()) return false; const int k = cell[t][used[t]++]; at[k] = (int)p; s.pz = (int)p; s.i = k % NX; s.j = k / NX; s.ice = pz[p].rule("ice"); s.beams = pz[p].rule("beams"); s.job = mk(t); if (!s.job || !s.job->load(pz[p])) { LOG("the board of %s makes no sense", pz[p].name.c_str()); return false; } float w, d; s.job->extent(w, d); if (t == 0) { w += 1; d += 1; } if (w > BX + .01f || d > BZ + .01f) { LOG("%s is too big for a block: %.1f x %.1f", pz[p].name.c_str(), w, d); return false; } s.c = center(s.i, s.j) + V(0, 0, (BZ - d) * .5f - tmin(.35f, (BZ - d) * .5f)); s.job->place(s.c); }
        return true;
    }
    float around(int i, int j) const { int n = 0; for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) { int x = i + a, y = j + b; if (x < 0 || y < 0 || x >= NX || y >= NZ) continue; int k = at[y * NX + x]; if (k >= 0) n += site[k].lit > .5f; } return tmin(1.0f, n / 4.f); }
    float glow = 0;   // the title: a town in which everybody is still up
    float share(int i, int j) const { return tmax(.10f + .62f * around(i, j), .55f * glow); }
    // how bright the lamp over a crossing is: the blocks round it switch it on
    float street(int i, int j) const { float s = .30f; for (int k = 0; k < 4; k++) { int x = i - (k & 1), y = j - (k >> 1); if (x < 0 || y < 0 || x >= NX || y >= NZ) continue; int q = at[y * NX + x]; if (q >= 0) s += .28f * site[q].lit; } return tmin(1.15f, tmax(s, .9f * glow)); }

    static void car(World& w, int model, vec3 p, float yaw, u32 c) { w.put(model, mT(p.x, p.y, p.z) * mRY(yaw), c); vec3 f = V(sinf(yaw), 0, cosf(yaw)); vec3 q = p + f * 3.4f; w.put(M_MARK, mT(q.x, ROAD + .02f, q.z) * mRY(yaw) * mS(3.0f, 1, 5.4f), HEX(0xffd9a0, .34f), KPOOL, 1); q = p - f * 1.6f; w.put(M_MARK, mT(q.x, ROAD + .02f, q.z) * mRY(yaw) * mS(1.9f, 1, 1.8f), HEX(0xff3018, .34f), KPOOL, 1); }
    void ground(World& w) const {
        for (int k = 0; k < 9; k++) { const u32 h = hash3(k, 1, 2, 3); w.put(M_CUBE, mT(0, DESK - 6, -92 + k * 24.f) * mS(560, 6, 23.86f), cmix(HEX(0x6a4a32), HEX(0x7a573c), (h & 255) / 255.f), KDESK); }
        w.put(M_CUBE, mT(0, DESK, 0) * mS(NX * PX + 12, 1.62f, NZ * PZ + 12), HEX(0x2c353b)); w.put(M_CUBE, mT(0, DESK, 0) * mS(NX * PX + 13.4f, .62f, NZ * PZ + 13.4f), HEX(0x8a6a38), 71); w.put(M_QUAD, mT(0, ROAD, 0) * mS(NX * PX + 4, 1, NZ * PZ + 4), HEX(0x4a5058), KASPHALT);
        for (int j = 0; j <= NZ; j++) for (int i = 0; i < NX; i++) for (int k = -2; k <= 2; k++) { vec3 p = crossing(i, j); w.put(M_CUBE, mT(p.x + PX * .5f + k * 2.2f, ROAD, p.z) * mS(1.1f, .012f, .11f), HEX(0x9a978a)); } for (int i = 0; i <= NX; i++) for (int j = 0; j < NZ; j++) for (int k = -2; k <= 2; k++) { vec3 p = crossing(i, j); w.put(M_CUBE, mT(p.x, ROAD, p.z + PZ * .5f + k * 1.9f) * mS(.11f, .012f, 1.0f), HEX(0x9a978a)); }
        for (int j = 0; j <= NZ; j++) for (int i = 0; i <= NX; i++) { vec3 p = crossing(i, j); const float s = street(i, j); w.put(M_HANGLAMP, mT(p.x, ROAD, p.z), HEX(0xffc070), 0, .5f + .7f * s); w.put(M_MARK, mT(p.x, ROAD + .015f, p.z) * mS(15), HEX(0xff9a40, .16f * s), KPOOL, 1); }
    }
    void trees(World& w, vec3 c, float hx, float hz, int n, u32 seed) const { for (int k = 0; k < n; k++) { float x = hashf(k, 1, 0, seed) * 2 - 1, z = hashf(k, 2, 0, seed) * 2 - 1; w.put(len(V(c.x + x * hx, 0, c.z + z * hz) - w.eye) > 45 ? M_TREEFAR : M_TREE, mT(c.x + x * hx, -.02f, c.z + z * hz) * mRY(hashf(k, 3, 0, seed) * 6) * mS(.8f + .5f * hashf(k, 4, 0, seed))); } }
    void houses(World& w, vec3 a, int n, float step, float yaw, float share, u32 seed) const { static const u32 C[5] = { HEX(0x6a4438), HEX(0x4c5a62), HEX(0x3f5c5a), HEX(0x6e6658), HEX(0x584a52) }; for (int k = 0; k < n; k++) { const u32 h = hash3(k, 7, 0, seed); w.put(h % 4 == 0 ? M_SHOP : M_ROWH, mT(a.x + (k - (n - 1) * .5f) * step, -.02f, a.z) * mRY(yaw) * mS(h % 4 == 0 ? step / 3.05f : step / 2.25f, .92f, .86f), C[(h >> 8) % 5], 0, share); } }
    void landmark(World& w, char ch, int i, int j, float sink) const {
        const vec3 c = center(i, j); const float s = share(i, j), y = -.02f - sink * 27; const u32 sd = i * 31 + j * 7 + 5; auto P = [&](int m, float x, float z, float yaw, u32 col = ~0u, float sc = 1, float lx = -1) { w.put(m, mT(c.x + x, y, c.z + z) * mRY(yaw) * mS(sc), col, 0, lx < 0 ? s : lx); };
        switch (ch) {
        case 'h': P(M_HOSP, 0, -.6f, 0, HEX(0x58d8d0), 1, tmax(s, .45f)); trees(w, c + V(0, 0, 4.2f), 5.5f, .7f, 6, sd); break;
        case 'r': for (int t = 0; t < 4; t++) for (int k = 0; k < 6; k++) w.put(M_TRACK, mT(c.x - 4.6f + t * 2.5f, -.02f, c.z - 5 + k * 2.f)); { static const u32 C[4] = { HEX(0x7a3a2a), HEX(0x3f5c5a), HEX(0x5a5f66), HEX(0x8a6a38) }; for (int t = 0; t < 4; t++) for (int k = 0; k < 2; k++) if (hash3(t, k, 1, sd) % 4) w.put(M_WAGON, mT(c.x - 4.6f + t * 2.5f, .10f, c.z - 2.6f + k * 4.3f + (t & 1)), C[(t + k * 2) & 3]); } P(M_WATERT, 5.1f, -3.4f, 0); P(M_SHOP, 5.0f, 3.2f, 0, HEX(0x5a5f66), .85f); break;
        case 'p': w.put(M_QUAD, mT(c.x, 0, c.z) * mS(12, 1, 10), HEX(0x3a5a44)); w.put(M_CUBE, mT(c.x, -.01f, c.z) * mS(12.4f, .03f, 1.1f), HEX(0x6e6a5e)); w.put(M_CUBE, mT(c.x, -.01f, c.z) * mS(1.1f, .031f, 10.4f), HEX(0x6e6a5e)); trees(w, c + V(-3.4f, 0, -2.9f), 2.3f, 1.6f, 8, sd); trees(w, c + V(3.4f, 0, -2.9f), 2.3f, 1.6f, 7, sd + 1); trees(w, c + V(-3.4f, 0, 2.9f), 2.3f, 1.6f, 7, sd + 2); trees(w, c + V(3.4f, 0, 2.9f), 2.3f, 1.6f, 8, sd + 3); break;
        case 'E': P(M_ELEV, 0, -.8f, 0, HEX(0xdfe6ff), 1, tmax(s, elevLit)); if (elevLit > .8f) w.put(M_GLOWBOX, mT(c.x, 26.5f + 5 * elevLit, c.z) * mS(1.5f, 1.1f, 1.5f), HEX(0xeef2ff), 0, .9f); trees(w, c + V(0, 0, 4.4f), 5.5f, .5f, 5, sd); houses(w, c + V(-4.7f, 0, -.8f), 1, 2.6f, 0, s, sd); houses(w, c + V(4.7f, 0, -.8f), 1, 2.6f, 0, s, sd + 9); break;
        case 't': P(M_HALL, 0, -1.2f, 0, HEX(0xffe2a8)); trees(w, c + V(0, 0, 4.2f), 5.5f, .6f, 5, sd); break;
        case 'n': P(M_OFFB, 0, -2.2f, 0); w.put(M_GLOWBOX, mT(c.x, y + 7.6f, c.z + .25f) * mS(5.0f, .16f, .16f), HEX(0xffe0a0), 0, .6f); houses(w, c + V(0, 0, 3.4f), 4, 2.9f, 0, s, sd); break;
        case 'g': P(M_GASOM, -2.8f, -1.2f, 0, HEX(0x4a6a5c), .95f); P(M_GASOM, 3.6f, .9f, 0, HEX(0x5a5f66), .72f); P(M_TANK, 4.6f, -3.8f, 0, HEX(0xa9dc4e), .7f); P(M_STACK, .8f, -4.2f, 0, HEX(0xff4a30), .8f); break;
        case 'd': P(M_OFFA, -2.6f, -1.4f, 0); P(M_OFFC, 3.2f, -1.8f, 0, HEX(0xff5a40), .82f); houses(w, c + V(0, 0, 3.8f), 4, 2.9f, 0, s, sd); break;
        case 'b': P(M_OFFB, -1.4f, -2.4f, 0); P(M_STACK, 4.6f, -3.0f, 0, HEX(0xff4a30), .9f); houses(w, c + V(0, 0, 3.2f), 5, 2.4f, 0, s, sd); break;
        case 'o': P(M_OFFC, -3.0f, -.8f, 0, HEX(0xff5a40)); P(M_OFFA, 2.8f, -1.6f, PI / 2, ~0u, .86f); trees(w, c + V(1.0f, 0, 4.2f), 4.5f, .6f, 5, sd); break;
        case 'k': P(M_CHURCH, 0, -.8f, 0); trees(w, c + V(-4.4f, 0, 0), 1.0f, 4.2f, 6, sd); trees(w, c + V(4.4f, 0, 0), 1.0f, 4.2f, 6, sd + 1); break;
        case 'm': P(M_CINEMA, -1.6f, -.8f, 0, HEX(0xff5ca0), 1, .8f); houses(w, c + V(4.4f, 0, -.4f), 1, 2.8f, 0, s, sd); w.put(M_MARK, mT(c.x - 1.6f, .01f, c.z + 4.2f) * mS(8, 1, 4), HEX(0xff5ca0, .45f), KPOOL, 1); break;
        }
    }
    float elevLit = 0;
    // the hall round a warehouse. up: 0 standing .. 1 flown off to the back
    void hall(World& w, const Site& s, float up) const {
        if (up >= 1) return; float bw, bd; s.job->extent(bw, bd); const float hw = bw - 1.2f, hd = bd - 1.2f, e = up * up; const int n = tmax(2, (int)roundf(hw / 2)); const float sx = hw / (2 * n); const vec3 c = s.c + V(0, e * 13, -e * 46); const u32 h = hash3(s.i, s.j, 4, 9); static const u32 ROOF[4] = { HEX(0x3f545c), HEX(0x4c4a52), HEX(0x5a4034), HEX(0x38504a) }; const int m = s.ice ? M_COLD : s.beams ? M_GABLE : M_SAW; const u32 col = s.ice ? s.beams ? HEX(0x8a7a66) : HEX(0x6f8894) : ROOF[h & 3];
        for (int k = 0; k < n; k++) w.put(m, mT(c.x + (k - (n - 1) * .5f) * 2 * sx, c.y, c.z) * mS(sx, 1, hd), col, 0, tmax(.04f + .96f * s.lit, .45f * glow)); const int door = 1 + h % tmax(1, n - 2); for (int k = 0; k < n; k++) { M34 T = mT(c.x + (k - (n - 1) * .5f) * 2 * sx, c.y, c.z + hd * .5f); if (k == door) { w.put(M_DOCK, T, HEX(0xffb45a), 0, .35f + .75f * s.lit); if (!up) w.put(M_MARK, T * mT(0, .02f, 1.2f) * mS(3.6f), HEX(0xffa040, .30f + .35f * s.lit), KPOOL, 1); } else w.put(M_FACADE, T, ~0u, 0, s.lit); }
    }
    void draw(World& w, int active, float in, float time) {
        ground(w); const Site* A = active >= 0 ? &site[active] : 0; if (A) A->job->draw(w, in, true, A->lit);
        for (int j = 0; j < NZ; j++) for (int i = 0; i < NX; i++) {
            const vec3 c = center(i, j); const char ch = row(j)[i]; w.put(M_CUBE, mT(c.x, ROAD, c.z) * mS(BX + .5f, .10f, BZ + .5f), HEX(0x7c8286), KCONC); w.put(M_CUBE, mT(c.x, ROAD, c.z) * mS(BX, .14f, BZ), ch == 'W' || ch == 'r' || ch == 'g' ? HEX(0x4c5156) : HEX(0x55604e), ch == 'W' || ch == 'r' || ch == 'g' ? KASPHALT : KYARD); const int k = at[j * NX + i];
            if (k < 0) { const bool front = A && j > A->j && abs(i - A->i) <= 2; landmark(w, ch, i, j, front ? smooth(.05f, .5f, in) : 0); continue; }
            Site& s = site[k]; float bw, bd; s.job->extent(bw, bd); const int t = ch == 'W' ? 0 : ch == 'G' ? 1 : 2; if (!t) { bw -= 1; bd -= 1; } const u32 sd = i * 13 + j * 101; const float north = c.z - BZ * .5f, room = s.c.z - bd * .5f - north, side = (BX - bw) * .5f;
            if (room > 3.1f) houses(w, V(c.x, 0, north + 1.55f), 5, 2.45f, 0, tmax(.08f + .9f * s.lit, .5f * glow), sd); else if (room > 1.3f) trees(w, V(c.x, 0, north + .85f), BX * .5f - 1, .15f, 6, sd);
            if (side > 1.7f) for (int q = -1; q <= 1; q += 2) { const vec3 e = V(c.x + q * (bw * .5f + side * .55f), 0, s.c.z); if (t == 0) { static const u32 PC[3] = { HEX(0x8a6a48), HEX(0x5d7a72), HEX(0x7a4a3a) }; for (int u = 0; u < 3; u++) if (hash3(u, q, sd, 8) % 4) w.put(M_PALLET, mT(e.x, -.02f, e.z - 2.6f + u * 2.1f) * mRY(hashf(u, q, sd, 1) * .3f), PC[hash3(u, q, 5, sd) % 3]); } else trees(w, e, .3f, bd * .4f, 4, sd + q); }
            if (k != active) s.job->draw(w, 0, false, s.lit); else (void)0; if (!t) hall(w, s, k == active ? smooth(.22f, .66f, in) : 0);
            // whoever is waiting for you to fix it. Afterwards they drive off
            if (s.gone < 1) { const float g = s.gone * s.gone, x = c.x - 2.5f + g * (NX * PX * .5f + 8 - (c.x - 2.5f)); static const u32 VC[3] = { HEX(0x8a5a30), HEX(0x5a7a3c), HEX(0x3a6286) }; if (!s.done || s.gone > 0) { vec3 p = V(x, ROAD, c.z + PZ * .5f + .95f); if (s.gone > 0) car(w, t ? M_VAN : M_TRUCK, p, PI / 2, VC[t]); else w.put(t ? M_VAN : M_TRUCK, mT(p.x, p.y, p.z) * mRY(PI / 2), VC[t]); } }
            if (s.open && !s.done) { const float b = .5f + .5f * sinf(time * 5 + k); w.put(M_MARK, mT(s.c.x, t ? .30f : 3.6f, s.c.z) * mS(tmax(bw, bd) * 1.9f), withA(JOBC[t], (.10f + .28f * b) * (1 - in)), KPOOL, 1); }
        }
        // a few people are on the road anyway
        for (int k = 0; k < 4; k++) { const bool v = k & 1; const float L = (v ? NZ * PZ : NX * PX) + 60, u = fmodf(time * (5.5f + k) + k * 71, L) - L * .5f, lim = v ? NZ * PZ * .5f + 1 : NX * PX * .5f + 1; if (fabsf(u) > lim) continue; static const int R[4] = { 2, 5, 4, 2 }; vec3 q = crossing(R[k], R[k]); static const u32 C[4] = { HEX(0x6a6f76), HEX(0x7a3a30), HEX(0x4a6a72), HEX(0x8a7a50) }; if (v) car(w, M_VAN, V(q.x + (k == 1 ? .95f : -.95f), ROAD, k == 1 ? -u : u), k == 1 ? PI : 0, C[k]); else car(w, M_VAN, V(-u, ROAD, q.z - .95f), -PI / 2, C[k]); }
        if (vanAt >= 0 && vanWay.size() > 1) { float u = vanAt; for (size_t k = 0; k + 1 < vanWay.size(); k++) { vec3 d = vanWay[k + 1] - vanWay[k]; float l = len(d); if (l < .01f) continue; if (u <= l || k + 2 == vanWay.size()) { u = tmin(u, l); vec3 p = vanWay[k] + d * (u / l); car(w, M_VAN, V(p.x, ROAD, p.z), atan2f(d.x, d.z), HEX(0xe8dcc0)); w.lamp(p + V(0, 2, 0), 7, V(1, .8f, .5f)); break; } u -= l; } }
    }
    float vanLen() const { float s = 0; for (size_t k = 0; k + 1 < vanWay.size(); k++) s += len(vanWay[k + 1] - vanWay[k]); return s; }
    // the round of the bread van: past these blocks, along the streets
    void vanPast(const std::vector<int>& who) { vanWay.clear(); std::vector<int> o = who; std::sort(o.begin(), o.end(), [&](int a, int b) { return site[a].i < site[b].i; }); if (o.empty()) return; int j = site[o[0]].j + 1; vanWay.push_back(crossing(0, j) + V(-2, 0, 0)); int i = 0; for (int k : o) { if (site[k].i != i) { i = site[k].i; vanWay.push_back(crossing(i, j)); } if (site[k].j + 1 != j) { j = site[k].j + 1; vanWay.push_back(crossing(i, j)); } } vanWay.push_back(crossing(NX, j) + V(2, 0, 0)); }
};
