// world.h - puts all islands into one space. Each one is turned and moved so that its front path lines up with a walkway of the island before it.
#pragma once
#include "levels.h"

static inline int crossDir(int a, int b) { const vec3 c = cross(dirv(a), dirv(b)); for (int d = 0; d < 6; d++) if (dot(dirv(d), c) > 0.5f) return d; return 0; }
struct Place {
    int map[6], back[6], o[3];   // which way each direction of the island points in the world, and the other way round
    void cell(const Island& L, int c, int* w) const { int p[3]; L.xyz(c, p); for (int a = 0; a < 3; a++) w[a] = o[a] + p[0] * DV[map[0]][a] + p[1] * DV[map[2]][a] + p[2] * DV[map[4]][a]; }
    Aff aff() const { Aff a = { dirv(map[0]), dirv(map[2]), dirv(map[4]), V((float)o[0], (float)o[1], (float)o[2]) }; return a; }
};
struct Link { int from = -1, to = -1, len = 0, d = 0, u = 0, p[3] = {}; Spot exit = {}; vec3 at(float k) const { return V((float)p[0], (float)p[1], (float)p[2]) + dirv(d) * k; } };
struct BoxI { int lo[3], hi[3]; bool hits(const BoxI& b, int m) const { for (int a = 0; a < 3; a++) if (lo[a] - m > b.hi[a] || b.lo[a] - m > hi[a]) return false; return true; } };

struct World {
    Island isl[NISL]; Place pl[NISL]; Link link[NISL]; BoxI box[NISL]; vec3 mid[NISL]; float rad[NISL]; int longest = 0; std::string err;   // link[i] leads to island i
    BoxI boxOf(int i, const Place& P) const { const Island& L = isl[i]; BoxI b; int w[3], v[3]; P.cell(L, L.at(PAD, PAD, PAD), w); P.cell(L, L.at(L.n[0] - 1 - PAD, L.n[1] - 1 - PAD, L.n[2] - 1 - PAD), v); for (int a = 0; a < 3; a++) { b.lo[a] = tmin(w[a], v[a]); b.hi[a] = tmax(w[a], v[a]); } return b; }
    static BoxI lineOf(const Link& k) { BoxI b; for (int a = 0; a < 3; a++) { int x = k.p[a] + DV[k.d][a], y = k.p[a] + DV[k.d][a] * (k.len - 1); b.lo[a] = tmin(x, y); b.hi[a] = tmax(x, y); } return b; }
    bool build() {
        for (int i = 0; i < NISL; i++) if (!loadIsland(i, isl[i])) { char b[64]; snprintf(b, sizeof b, "island %d is missing or broken", i); err = b; return false; }
        // the first arrangement can leave somebody with a very long carpet. Then a few others are tried, and the one with the shortest longest carpet stays
        int best = -1, bestLen = 1 << 30; for (int v = 0; v < 40 && bestLen > 14; v++) if (arrange(v) && longest < bestLen) { best = v; bestLen = longest; } if (best < 0 || !arrange(best)) return false;
        for (int i = 0; i < NISL; i++) { vec3 a = V((float)box[i].lo[0], (float)box[i].lo[1], (float)box[i].lo[2]), b = V((float)box[i].hi[0], (float)box[i].hi[1], (float)box[i].hi[2]); mid[i] = (a + b) * 0.5f; rad[i] = len(b - a) * 0.5f + 1; } return true;
    }
    // v: which of a neighbor's ways out are tried first, from the Sorting Yard on. Everything before that always hangs in the same place
    bool arrange(int v) {
        longest = 0; for (int a = 0; a < 6; a++) pl[0].map[a] = pl[0].back[a] = a; pl[0].o[0] = pl[0].o[1] = pl[0].o[2] = 0; box[0] = boxOf(0, pl[0]); std::vector<Spot> used[NISL];
        for (int nth = 1; nth < NISL; nth++) { // in the order you meet them, so the one before is always there already
            const int i = inOrder(nth); const int f = parentOf(i); const Island& A = isl[f], & B = isl[i]; int bestLen = 99; Place bp = {}; Link bk;
            const size_t ways = A.exits.size(), turn = nth >= NTUT + 6 + SORTING - NTUT - NOLD ? (size_t)(v * (i + 3) + v / 4) : 0; for (size_t w0 = 0; w0 < ways; w0++) { const Spot& e = A.exits[(w0 + turn) % ways];
                bool taken = false; for (const Spot& s : used[f]) taken |= s.c == e.c && s.d == e.d && s.u == e.u; if (taken) continue;
                Link k; k.from = f; k.to = i; k.exit = e; k.d = pl[f].map[e.d]; k.u = pl[f].map[e.u]; pl[f].cell(A, e.c, k.p); Place P; const int su = B.start.u, sd = B.start.d, st = crossDir(su, sd), wd = opp(k.d), wt = crossDir(k.u, wd);
                P.map[su] = k.u; P.map[opp(su)] = opp(k.u); P.map[sd] = wd; P.map[opp(sd)] = opp(wd); P.map[st] = wt; P.map[opp(st)] = opp(wt); for (int d = 0; d < 6; d++) P.back[P.map[d]] = d;
                for (int n = 5; n < bestLen && n < 60; n++) {
                    k.len = n; P.o[0] = P.o[1] = P.o[2] = 0; int w[3]; P.cell(B, B.start.c, w); for (int a = 0; a < 3; a++) P.o[a] = k.p[a] + DV[k.d][a] * n - w[a]; const BoxI b = boxOf(i, P), l = lineOf(k); bool bad = false;
                    for (int m = 0; m < nth && !bad; m++) { const int j = inOrder(m); bad |= b.hits(box[j], 3); if (j != f) bad |= l.hits(box[j], 2); if (j) bad |= lineOf(link[j]).hits(b, 2) || lineOf(link[j]).hits(l, 1); } if (!bad) { bestLen = n; bp = P; bk = k; break; }
                }
            }
            if (bestLen > 60) { char b[80]; snprintf(b, sizeof b, "no room for island %d beside island %d (%d ways out)", i, f, (int)A.exits.size()); err = b; return false; }
            pl[i] = bp; link[i] = bk; box[i] = boxOf(i, bp); used[f].push_back(bk.exit); longest = tmax(longest, bestLen);
        } return true;
    }
};
