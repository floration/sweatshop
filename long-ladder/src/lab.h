// lab.h - part of gen.cpp: experiments with the rules as they are.
// gen.req "-3 0": which truths of truth.h the finished jobs already need. "-3 20 5 8": 20 seconds each for the truths 5 and 8 (without numbers: all):
// random rooms, every position of each explored, every place for the ladder tried as the goal, and kept only where the truth can't be avoided. Then
// everything that isn't needed is taken out of the room again.
#pragma once
#include "truth.h"

static const Spec* labSpecs(int h, int& n) {   // what has to be in the room for it to happen at all
    static const Spec A[H_N][3] = {
        /* take on ice */ { { "", 8, 6, "", 0, 2, 0, 4, 0, "4", 0, 0, 0, 0, 0, 0, 1 }, { "", 8, 6, "", 0, 2, 0, 3, 0, "3", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "", 0, 3, 0, 3, 0, "5", 0, 0, 0, 0, 0, 0, 1 } },
        /* held door */ { { "", 8, 6, "", 0, 0, 0, 2, 1, "4", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "", 0, 0, 0, 2, 1, "3", 0, 0, 0, 0, 0, 0, 3 }, { "", 9, 6, "", 0, 0, 0, 2, 1, "4", 0, 0, 0, 0, 0, 0, 1 } },
        /* man as a brake */ { { "", 8, 6, "", 0, 2, 0, 3, 0, "4", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "", 0, 2, 0, 2, 0, "3", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "", 0, 3, 0, 3, 0, "4", 0, 0, 0, 0, 0, 0, 1 } },
        /* his ladder as a brake */ { { "", 8, 6, "", 0, 2, 0, 2, 0, "43", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "", 0, 2, 0, 2, 0, "33", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "", 0, 2, 0, 3, 0, "42", 0, 0, 0, 0, 0, 0, 1 } },
        /* man stops a crate */ { { "", 8, 6, "1", 1, 2, 0, 2, 0, "4", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "1", 0, 2, 0, 3, 1, "4", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "1", 0, 3, 0, 3, 0, "3", 0, 0, 0, 0, 0, 0, 1 } },
        /* held ladder stops a crate */ { { "", 8, 6, "1", 0, 2, 0, 2, 0, "33", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "1", 1, 2, 0, 1, 0, "42", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "1", 0, 2, 0, 2, 1, "32", 0, 0, 0, 0, 0, 0, 1 } },
        /* lying ladder stops a crate */ { { "", 8, 6, "1", 0, 2, 0, 3, 0, "43", 0, 0, 0, 0 }, { "", 8, 6, "1", 1, 2, 0, 2, 0, "43", 0, 0, 0, 0 }, { "", 8, 6, "1", 0, 2, 0, 2, 1, "42", 0, 0, 0, 0 } },
        /* push from the plate */ { { "", 8, 6, "1", 0, 0, 0, 2, 1, "4", 0, 0, 0, 0 }, { "", 9, 6, "1", 1, 0, 0, 1, 1, "4", 0, 0, 0, 0 }, { "", 8, 6, "1", 0, 1, 0, 2, 1, "4", 0, 0, 0, 0 } },
        /* fetch by welding */ { { "", 8, 6, "", 1, 0, 0, 2, 0, "32", 0, 0, 0, 0, 0, 1 }, { "", 8, 6, "", 0, 0, 1, 3, 0, "32", 0, 0, 0, 0, 0, 1 }, { "", 8, 6, "", 0, 0, 2, 3, 0, "22", 0, 0, 0, 0, 0, 1 } },
        /* post by cutting */ { { "", 8, 6, "", 0, 0, 0, 2, 0, "5", 0, 0, 0, 0, 1, 0, 1 }, { "", 8, 6, "", 0, 0, 0, 2, 0, "5", 0, 0, 0, 0, 1, 0, 2 }, { "", 8, 6, "", 0, 0, 0, 3, 0, "4", 0, 0, 0, 0, 1, 0, 1 } },
        /* at his feet */ { { "", 8, 6, "", 0, 2, 0, 3, 0, "4", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "", 1, 0, 0, 3, 0, "4", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "", 0, 0, 0, 5, 1, "4", 0, 0, 0, 0, 0, 0, 3 } },
        /* the missing middle */ { { "", 9, 6, "", 0, 0, 0, 3, 0, "222", 0, 0, 0, 0, 0, 2 }, { "", 9, 6, "", 0, 0, 0, 2, 0, "232", 0, 0, 0, 0, 0, 2 }, { "", 9, 6, "", 1, 0, 0, 2, 0, "222", 0, 0, 0, 0, 0, 2 } },
        /* cut and join at once */ { { "", 9, 6, "", 0, 0, 0, 3, 0, "42", 0, 0, 0, 0, 1, 1 }, { "", 9, 6, "", 0, 0, 0, 3, 0, "33", 0, 0, 0, 0, 1, 1 }, { "", 9, 6, "", 1, 0, 0, 2, 0, "42", 0, 0, 0, 0, 1, 1 } },
        /* two cuts at once */ { { "", 8, 6, "", 0, 0, 0, 4, 0, "5", 0, 0, 0, 0, 2, 0 }, { "", 8, 6, "", 0, 0, 0, 3, 0, "6", 0, 0, 0, 0, 2, 0 }, { "", 8, 6, "", 0, 0, 0, 3, 0, "5", 0, 0, 0, 0, 2, 0, 1 } },
        /* one ladder, two plates */ { { "", 9, 6, "", 0, 0, 0, 2, 1, "43", 0, 0, 0, 0 }, { "", 9, 6, "", 0, 0, 0, 2, 1, "42", 0, 0, 0, 0 }, { "", 9, 6, "", 0, 0, 0, 2, 1, "44", 0, 0, 0, 0 } },
        /* bridge through a gate */ { { "", 9, 6, "", 1, 0, 0, 1, 1, "4", 0, 0, 0, 0 }, { "", 9, 6, "", 1, 0, 0, 1, 1, "5", 0, 0, 0, 0 }, { "", 9, 6, "", 1, 0, 0, 1, 1, "43", 0, 0, 0, 0 } },
        /* bridge to a crate */ { { "", 9, 6, "1", 2, 0, 0, 2, 0, "4", 0, 0, 0, 0 }, { "", 9, 6, "1", 3, 0, 0, 1, 0, "4", 0, 0, 0, 0 }, { "", 9, 6, "1", 3, 0, 0, 1, 0, "3", 0, 0, 0, 0 } },
        /* gate as a brake */ { { "", 8, 6, "", 0, 2, 0, 2, 1, "3", 0, 0, 0, 0 }, { "", 8, 6, "", 0, 2, 0, 2, 1, "4", 0, 0, 0, 0 }, { "", 8, 6, "1", 0, 2, 0, 2, 1, "3", 0, 0, 0, 0 } },
        /* gate stops a crate */ { { "", 9, 6, "1", 0, 2, 0, 2, 1, "3", 0, 0, 0, 0 }, { "", 9, 6, "1", 1, 2, 0, 1, 1, "4", 0, 0, 0, 0 }, { "", 9, 6, "1", 0, 2, 0, 2, 1, "4", 0, 0, 0, 0 } },
        /* caught by a ladder */ { { "", 8, 6, "", 0, 2, 0, 3, 0, "43", 0, 0, 0, 0 }, { "", 8, 6, "", 0, 3, 0, 3, 0, "4", 0, 0, 0, 0 }, { "", 8, 6, "", 0, 3, 0, 2, 0, "4", 0, 0, 0, 0, 0, 0, 3 } },
        /* crate in the gate */ { { "", 9, 6, "1", 0, 0, 0, 2, 1, "4", 0, 0, 0, 0 }, { "", 9, 6, "1", 0, 0, 0, 2, 1, "3", 0, 0, 0, 0 }, { "", 9, 6, "11", 0, 0, 0, 2, 1, "4", 0, 0, 0, 0 } },
        /* two crates at once */ { { "", 8, 6, "11", 0, 0, 0, 4, 0, "4", 0, 0, 0, 0 }, { "", 8, 6, "11", 1, 0, 0, 2, 0, "4", 0, 0, 0, 0 }, { "", 8, 6, "11", 0, 0, 0, 2, 1, "4", 0, 0, 0, 0 } },
        /* under the ladder */ { { "", 8, 6, "", 0, 0, 0, 6, 0, "4", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "", 0, 0, 0, 3, 1, "4", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "", 1, 0, 0, 4, 0, "4", 0, 0, 0, 0, 0, 0, 3 } },
        /* lying door */ { { "", 8, 6, "", 0, 0, 0, 2, 1, "4", 0, 0, 0, 0 }, { "", 8, 6, "", 0, 0, 0, 2, 1, "43", 0, 0, 0, 0 }, { "", 8, 6, "", 0, 0, 0, 2, 1, "3", 0, 0, 0, 0, 0, 0, 3 } },
        /* push from a bridge */ { { "", 8, 6, "1", 2, 0, 0, 2, 0, "43", 0, 0, 0, 0 }, { "", 8, 6, "1", 3, 0, 0, 1, 0, "44", 0, 0, 0, 0 }, { "", 9, 6, "1", 3, 0, 0, 1, 0, "53", 0, 0, 0, 0 } },
        /* turn on a bridge */ { { "", 8, 6, "", 2, 0, 0, 4, 0, "43", 0, 0, 0, 0 }, { "", 8, 6, "", 3, 0, 0, 3, 0, "44", 0, 0, 0, 0 }, { "", 9, 7, "", 3, 0, 0, 4, 0, "53", 0, 0, 0, 0 } },
        /* hand over on a bridge */ { { "", 8, 6, "", 3, 0, 0, 1, 0, "43", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "", 0, 0, 0, 2, 0, "43", 0, 0, 0, 0, 0, 0, 2 }, { "", 9, 6, "", 1, 0, 0, 2, 0, "44", 0, 0, 0, 0, 0, 0, 2 } },
        /* crate as a brake */ { { "", 8, 6, "1", 0, 2, 0, 2, 0, "4", 0, 0, 0, 0 }, { "", 8, 6, "1", 0, 3, 0, 2, 0, "3", 0, 0, 0, 0 }, { "", 8, 6, "11", 0, 2, 0, 1, 0, "3", 0, 0, 0, 0 } },
        /* slide with a crate */ { { "", 9, 6, "1", 1, 2, 0, 2, 0, "4", 0, 0, 0, 0 }, { "", 9, 6, "1", 0, 2, 0, 3, 0, "3", 0, 0, 0, 0 }, { "", 9, 6, "1", 0, 2, 0, 2, 1, "4", 0, 0, 0, 0 } },
        /* he takes the other end */ { { "", 9, 6, "", 0, 0, 0, 5, 0, "5", 0, 0, 0, 0, 0, 0, 3 }, { "", 9, 6, "", 0, 0, 0, 4, 0, "5", 0, 0, 0, 0, 0, 0, 1 }, { "", 9, 6, "", 0, 0, 0, 4, 0, "5", 0, 0, 0, 0, 0, 0, 2 } },
        /* cut yourself free */ { { "", 8, 6, "", 0, 0, 0, 6, 0, "5", 0, 0, 0, 0, 1, 0 }, { "", 8, 6, "1", 0, 0, 0, 4, 0, "5", 0, 0, 0, 0, 1, 0 }, { "", 8, 6, "", 0, 0, 0, 5, 0, "6", 0, 0, 0, 0, 1, 0 } },
        /* weight on a rod */ { { "", 9, 6, "", 0, 0, 0, 2, 1, "32", 0, 0, 0, 0, 0, 1 }, { "", 9, 6, "", 1, 0, 0, 1, 1, "32", 0, 0, 0, 0, 0, 1 }, { "", 9, 6, "", 0, 0, 0, 2, 1, "322", 0, 0, 0, 0, 0, 1 } },
        /* leave the door ajar */ { { "", 8, 6, "", 0, 0, 0, 3, 1, "4", 0, 0, 0, 0 }, { "", 8, 6, "", 0, 0, 0, 2, 1, "43", 0, 0, 0, 0 }, { "", 8, 6, "", 0, 0, 0, 3, 1, "4", 0, 0, 0, 0, 0, 0, 3 } },
        /* crate stops a crate */ { { "", 8, 6, "11", 0, 2, 0, 2, 0, "3", 0, 0, 0, 0 }, { "", 8, 6, "11", 1, 2, 0, 1, 0, "4", 0, 0, 0, 0 }, { "", 8, 6, "11", 0, 2, 0, 1, 1, "4", 0, 0, 0, 0 } },
        /* bridge and goods */ { { "", 9, 6, "", 1, 0, 0, 1, 0, "5", 0, 0, 0, 0, 1, 0 }, { "", 9, 6, "", 1, 0, 0, 1, 0, "4", 0, 0, 0, 0, 1, 0 }, { "", 9, 6, "", 1, 0, 0, 1, 0, "6", 0, 0, 0, 0, 1, 0 } },
        /* P any */ { { "", 8, 6, "1", 1, 0, 0, 2, 0, "43", 0, 0, 0, 0 }, { "", 8, 6, "1", 0, 0, 0, 3, 1, "43", 0, 0, 0, 0 }, { "", 8, 6, "1", 0, 2, 0, 2, 0, "33", 0, 0, 0, 0 } },
        /* P ferry */ { { "", 8, 6, "1", 1, 0, 0, 2, 0, "43", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "1", 0, 0, 1, 2, 0, "43", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "1", 0, 0, 0, 2, 1, "33", 0, 0, 0, 0, 0, 0, 3 } },
        /* P moving bridge */ { { "", 8, 6, "1", 1, 0, 0, 2, 0, "43", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "1", 2, 0, 0, 1, 0, "34", 0, 0, 0, 0, 0, 0, 2 }, { "", 8, 6, "1", 2, 0, 0, 2, 0, "33", 0, 0, 0, 0, 0, 0, 3 } },
        /* P glides */ { { "", 8, 6, "1", 0, 2, 0, 2, 0, "33", 0, 0, 0, 0 }, { "", 8, 6, "1", 0, 3, 0, 2, 0, "32", 0, 0, 0, 0 }, { "", 8, 6, "1", 1, 2, 0, 1, 0, "33", 0, 0, 0, 0 } },
        /* P sled */ { { "", 8, 6, "1", 0, 2, 0, 2, 0, "33", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "1", 0, 3, 0, 2, 0, "32", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "1", 0, 3, 1, 1, 0, "32", 0, 0, 0, 0, 0, 0, 1 } },
        /* P onto a plate */ { { "", 9, 6, "1", 0, 0, 0, 2, 1, "43", 0, 0, 0, 0 }, { "", 9, 6, "1", 1, 0, 0, 2, 1, "33", 0, 0, 0, 0 }, { "", 8, 6, "1", 0, 0, 0, 2, 1, "42", 0, 0, 0, 0 } },
        /* P off a plate */ { { "", 9, 6, "1", 0, 0, 0, 2, 1, "43", 0, 0, 0, 0 }, { "", 9, 6, "1", 0, 2, 0, 1, 1, "33", 0, 0, 0, 0 }, { "", 9, 6, "1", 1, 0, 0, 1, 1, "42", 0, 0, 0, 0 } },
        /* P into a gate */ { { "", 9, 6, "1", 0, 0, 0, 2, 1, "43", 0, 0, 0, 0 }, { "", 9, 6, "1", 0, 0, 0, 2, 1, "33", 0, 0, 0, 0 }, { "", 8, 6, "1", 0, 0, 0, 2, 1, "32", 0, 0, 0, 0, 0, 0, 3 } },
        /* P weld */ { { "", 9, 6, "1", 0, 0, 0, 2, 0, "322", 0, 0, 0, 0, 0, 1 }, { "", 9, 6, "1", 1, 0, 0, 1, 0, "322", 0, 0, 0, 0, 0, 1 }, { "", 8, 6, "1", 0, 0, 1, 1, 0, "322", 0, 0, 0, 0, 0, 1 } },
        /* P shift the bridge */ { { "", 8, 6, "1", 1, 0, 0, 2, 0, "43", 0, 0, 0, 0 }, { "", 8, 6, "1", 2, 0, 0, 2, 0, "33", 0, 0, 0, 0 }, { "", 9, 6, "1", 2, 0, 0, 1, 0, "44", 0, 0, 0, 0 } },
        /* P push out a bridge */ { { "", 9, 6, "1", 1, 0, 0, 2, 0, "43", 0, 0, 0, 0 }, { "", 9, 6, "1", 2, 0, 0, 1, 0, "33", 0, 0, 0, 0 }, { "", 9, 6, "1", 1, 0, 0, 2, 0, "33", 0, 0, 0, 0, 0, 0, 2 } },
        /* P push a bridge ashore */ { { "", 9, 6, "1", 1, 0, 0, 2, 0, "43", 0, 0, 0, 0 }, { "", 9, 6, "1", 2, 0, 0, 1, 0, "33", 0, 0, 0, 0 }, { "", 9, 6, "1", 1, 0, 0, 2, 0, "33", 0, 0, 0, 0, 0, 0, 2 } },
        /* P carry the carrier */ { { "", 8, 6, "", 1, 0, 0, 2, 0, "432", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "1", 1, 0, 0, 1, 0, "332", 0, 0, 0, 0, 0, 0, 3 }, { "", 8, 6, "1", 0, 0, 1, 1, 0, "332", 0, 0, 0, 0, 0, 0, 3 } },
        /* P crate takes its place */ { { "", 8, 6, "1", 1, 0, 0, 2, 0, "43", 0, 0, 0, 0 }, { "", 8, 6, "1", 2, 0, 0, 1, 0, "33", 0, 0, 0, 0 }, { "", 9, 6, "1", 2, 0, 0, 1, 0, "44", 0, 0, 0, 0 } },
    }; n = 3; return A[h];
}
// for every place a ladder can be held in: reached at all, and reached without the truth
struct Lab { Graph G; std::vector<uint8_t> in; int best[MAXLEN + 1][2][MAXT]; int lost = 0, times = 0; std::vector<int> q;
    bool run(const Cand& c, int h, size_t cap) {
        if (!G.run(c.b, c.s, cap)) return false; const int N = (int)G.st.size(), W = G.men * MV_N; in.assign(N, 0); memset(best, -1, sizeof best); q.assign(1, 0); in[0] = 1; times = 0;
        for (size_t i = 0; i < q.size(); i++) { const int k = q[i]; St s = G.st[k]; if (s.held) best[s.len[s.held - 1]][s.ax[s.held - 1]][s.l[s.held - 1]] = k; if (s.held2) best[s.len[s.held2 - 1]][s.ax[s.held2 - 1]][s.l[s.held2 - 1]] = k; for (int w = 0; w < G.men; w++) { if (w) s = s.swapped(); for (int m = 0; m < MV_N; m++) { const int v = G.next[(size_t)k * W + w * MV_N + m]; if (v < 0 || in[v]) continue; if (maybe(h, c.b, s, m, moved(c.b, s, m)) && isTruth(h, c.b, s, m)) { times++; continue; } in[v] = 1; q.push_back(v); } } }
        lost = N - (int)q.size(); return true;
    }
    static St moved(const Board& b, const St& s, int m) { St o; stepSim(b, s, m, o); return o; }
};
static float clutter(const Cand& c) {
    const Board& b = c.b; float m = c.s.n * 2.f + c.s.nl * 1.5f + b.nm * 1.5f + (c.s.p2 != NOBODY ? 1.5f : 0); bool seen[MAXT] = {}; std::vector<int> z;
    for (int i = 0; i < b.w * b.h; i++) { if (b.ch[i]) m += 1.2f; if (b.t[i] == T_GATE) { auto w = [&](int j) { return b.t[j] == T_WALL || b.t[j] == T_GATE; }; if (!(w(i - 1) && w(i + 1)) && !(w(i - b.w) && w(i + b.w))) m += 7; } if (rim(b, i) || seen[i] || b.t[i] == T_FLOOR || b.t[i] == T_GATE) continue; bool touch = false; int n = 0; z.assign(1, i); seen[i] = true; while (!z.empty()) { int k = z.back(); z.pop_back(); n++; for (int d = 0; d < 4; d++) { int j = nextTile(b, k, DX[d], DY[d]); if (rim(b, j)) { touch = true; continue; } if (!seen[j] && b.t[j] == b.t[i]) { seen[j] = true; z.push_back(j); } } } m += (touch ? 1.6f : 2.6f) + n * (b.t[i] == T_ICE ? .08f : b.t[i] == T_WALL ? .08f : .15f); } return m;
}
static void evalLab(Cand& c, int h, Lab& L, size_t cap) {
    c.score = -1e9f; c.g.l = -1; if (!sane(c.b, c.s) || !L.run(c, h, cap)) return; const Board& b = c.b; const float mess = clutter(c) * 1.4f; if (L.lost <= 0) { c.score = -300.f + std::min(L.times, 40); return; }
    float best = -1e9f; for (int n = 2; n <= MAXLEN; n++) for (int a = 0; a < 2; a++) for (int i = 0; i < b.w * b.h; i++) {
        const int k = L.G.best[n][a][i]; if (k < 0 || L.best[n][a][i] >= 0 || L.G.dist[k] < 5) continue; bool ok = true; for (int j = 0; j < n && ok; j++) { const int t = i + j * (a ? b.w : 1); ok = b.t[t] == T_FLOOR && !b.ch[t]; } if (!ok) continue; Goal g; g.l = i; g.ax = a; g.len = n; const int pr = prizeAt(b, g); if (pr < 0) continue;
        const float v = 100 - mess - std::max(0, L.G.dist[k] - 9) * 1.3f; if (v > best) { best = v; c.g = g; c.prop = pr; c.p = L.G.path(k); } }
    c.score = best > -1e8f ? best : -200.f + 6 * log2f(L.lost + 1.f);
}
static std::string labReport(const Cand& c, int h, Lab& L) {
    L.run(c, h, 200000); const Player P(c.b, L.G, c.g); int need = 0; std::string also; for (int f = 1; f <= R_LAST; f <<= 1) { Solver T; if (T.run(c.b, c.s, f, c.g, 300000) < 0 && !T.full) need |= f; } for (int k = 0; k < H_N; k++) if (k != h && doneWithout(c.b, c.s, c.g, k, 300000) == 0) also += std::string(also.empty() ? "" : ", ") + TRUTH[k].id;
    char t[500]; snprintf(t, sizeof t, "score %.1f  %d steps  %s   %d places, %d%% alive   also needs: %s\n", c.score, stepsIn(c.p), pathText(c.p).c_str(), (int)L.G.st.size(), 100 * P.alive / (int)L.G.st.size(), also.empty() ? "nothing" : also.c_str()); std::string r = t + show(c);
    snprintf(t, sizeof t, "  %d, %d,\n      \"%s\", \"%s\", %d, %d, %d, %d, %d, %d\n", c.prop % c.b.w, c.prop / c.b.w, mapText(c.b).c_str(), thingText(c.b, c.s).c_str(), c.b.x(c.g.l), c.b.y(c.g.l), c.g.ax, c.g.len, stepsIn(c.p), need); return r + t;
}
// is this position nonsense? (the try-out rule must not put anybody into the water or two things onto one tile)
static const char* nonsense(const Board& b, const St& a) {
    const Now N(b, a, 0); for (int w = 0; w < 2; w++) { const int p = w ? a.p2 : a.p, h = w ? a.held2 : a.held; if (p == NOBODY) continue; const int t = N.kind(a, p); if (t == T_WALL || t == T_FENCE || a.block(b, p) >= 0) return "a man in something"; if (t == T_WATER && a.lying(b, p) < 0) return "a man in the water"; if (h && a.on(b, h - 1, p) < 0) return "let go of the ladder"; } if (a.p == a.p2) return "two men on one tile"; if (a.held && a.held == a.held2) return "one ladder in four hands";
    for (int q = 0; q < a.nl; q++) for (int j = 0; j < a.len[q]; j++) { const int i = a.tile(b, q, j); if (b.t[i] == T_WALL || a.block(b, i) >= 0) return "a ladder in something"; if (!a.inHand(q) && (b.t[i] == T_FENCE || (g_tryPush < 4 && N.kind(a, i) == T_WATER && (j == 0 || j == a.len[q] - 1)))) return "a ladder lies badly"; for (int r = 0; r < q; r++) if (a.inHand(q) == a.inHand(r) && a.on(b, r, i) >= 0) return "two ladders on one tile"; } return 0;
}
// the finished jobs under the try-out rule: still possible, still the same length, still about the same thing?
static void labOld(FILE* out) {
    struct Row { int now = -2; std::string lost, bad, path; bool truth = true; }; std::vector<Row> rows(NLV); std::atomic<int> next{ 0 }; std::vector<std::thread> th; for (int t = 0; t < 4; t++) th.emplace_back([&]() { for (;;) { const int i = next++; if (i >= NLV) return; for (int go = 0; go < 30; go++) try {
        Row r; Board b; St s; Goal g; if (!load(LV[i], b, s, g)) return; R q; q.s = 77 + i * 991; for (int k = 0; k < 150 && r.bad.empty(); k++) { St a = s; for (int j = 0; j < 120; j++) { St o; int all0 = 0, all1 = 0; for (int e = 0; e < a.nl; e++) all0 += a.len[e]; if (!stepSim(b, a, q.i(6) ? q.i(MV_N) : MV_SWAP, o)) continue; for (int e = 0; e < o.nl; e++) all1 += o.len[e]; const char* n = all0 != all1 ? "a piece is lost" : nonsense(b, o); if (n) { r.bad = n; break; } a = o; } }
        Solver S; const int e = S.run(b, s, 0, g, 4000000); r.now = e >= 0 ? S.dist[e] : S.full ? -3 : -1; if (e >= 0) r.path = pathText(S.path(e)); if (e >= 0) for (int f = 1; f <= R_LAST; f <<= 1) if (LV[i].needs & f) { if (S.run(b, s, f, g, 4000000) >= 0) r.lost += " " + std::to_string(f); } for (const auto& w : SHOWS) if (w[0] == i) r.truth = doneWithout(b, s, g, w[1]) == 0; rows[i] = r; break; } catch (const std::bad_alloc&) { Sleep(2500); } } });
    for (auto& t : th) t.join(); int gone = 0, shorter = 0, longer = 0, spoiled = 0, same = 0, bad = 0, open = 0; for (int i = 0; i < NLV; i++) { const Row& r = rows[i]; bad += !r.bad.empty(); const bool sp = !r.lost.empty() || !r.truth; if (r.now == -3 || r.now == -2) open++; else if (r.now < 0) gone++; else if (r.now < LV[i].par) shorter++; else if (r.now > LV[i].par) longer++; spoiled += sp; if (r.now == LV[i].par && !sp) { same++; if (r.bad.empty()) continue; }
        fprintf(out, "job %3d %-20s %3d -> %3d steps  %s%s%s%s  %s\n", ORD.pos[i] + 1, LV[i].name, LV[i].par, r.now, r.lost.empty() ? "" : "no longer needs:", r.lost.c_str(), r.truth ? "" : "  ITS DISCOVERY IS GONE", r.bad.empty() ? "" : ("  NONSENSE: " + r.bad).c_str(), r.path.c_str()); }
    fprintf(out, "==== rule %d: %d of %d jobs untouched, %d impossible, %d shorter, %d longer, %d lose the trick they are about, %d with nonsense, %d too big to say\n", g_tryPush, same, NLV, gone, shorter, longer, spoiled, bad, open); fflush(out);
}
static void labKnown(FILE* out) {
    std::vector<std::string> by(H_N); std::mutex mx; std::atomic<int> next{ 0 }; std::vector<std::thread> th; for (int t = 0; t < 5; t++) th.emplace_back([&]() { for (;;) { const int i = next++; if (i >= NLV) return; Board b; St s; Goal g; if (!load(LV[i], b, s, g)) continue; for (int h = 0; h < H_N; h++) { int r = -1; for (int go = 0; go < 20; go++) try { r = doneWithout(b, s, g, h, 400000); break; } catch (const std::bad_alloc&) { Sleep(2000); } if (r == 0) { std::lock_guard<std::mutex> l(mx); by[h] += " " + std::to_string(ORD.pos[i] + 1); } } } });
    for (auto& t : th) t.join(); for (int h = 0; h < H_N; h++) fprintf(out, "%2d %-28s needed by:%s\n", h, TRUTH[h].id, by[h].empty() ? " none" : by[h].c_str()); fflush(out);
}
static void labSearch(FILE* out, float secs, int h) {
    int ns; const Spec* sp = labSpecs(h, ns); auto t0 = std::chrono::steady_clock::now(); auto past = [&]() { return std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count(); }; std::vector<Cand> top; std::mutex mx; std::vector<std::thread> th; long long boards = 0, places = 0, hits = 0;
    for (int t = 0; t < 9; t++) th.emplace_back([&, t]() { R r; r.s = (uint32_t)(t * 7919 + h * 104729 + 17 + GetTickCount()) | 1; Lab L; long long n0 = 0, n1 = 0, n2 = 0; const size_t cap = 14000; auto ev = [&](Cand& c) { evalLab(c, h, L, cap); n0++; n1 += c.score > -1e8f ? (long long)L.G.st.size() : 0; n2 += c.score > 0; };
        while (past() < secs) try {
            const Spec& q = sp[r.i(ns)]; Cand c; for (int k = 0; k < 30 && past() < secs; k++) { Cand n; random(n, q, r); if (!sane(n.b, n.s)) continue; ev(n); if (n.score > c.score) c = n; } if (c.score < -1e8f) continue; Cand best = c; int stuck = 0;
            for (int i = 0; i < 1600 && stuck < 380 && past() < secs; i++) { Cand n = c; mutate(n, q, r); if (!sane(n.b, n.s)) continue; ev(n); const float T = 5.f * (1 - i / 1600.f) + .1f; if (n.score >= c.score || r.f() < expf((n.score - c.score) / T)) c = n; if (c.score > best.score + .01f) { best = c; stuck = 0; } else stuck++; }
            if (best.score < 0) continue;
            for (int pass = 0; pass < 2; pass++) for (int i = 0; i < best.b.w * best.b.h && past() < secs + 6; i++) { for (int f = 1; f < 16; f <<= 1) if (best.b.mk[i] & f) { Cand n = best; n.b.mk[i] &= ~f; ev(n); if (n.score >= best.score) best = n; } if (rim(best.b, i)) continue; if (best.b.t[i] != T_FLOOR || best.b.ch[i]) { Cand n = best; n.b.t[i] = T_FLOOR; n.b.ch[i] = 0; ev(n); if (n.score >= best.score) best = n; } else { Cand n = best; n.b.t[i] = T_WALL; ev(n); if (n.score > best.score + .4f) best = n; } }
            for (int k = best.s.n - 1; k >= 0; k--) { Cand n = best; for (int j = k; j + 1 < n.s.n; j++) { n.s.c[j] = n.s.c[j + 1]; n.b.bl[j] = n.b.bl[j + 1]; n.b.bax[j] = n.b.bax[j + 1]; } n.s.n--; n.s.c[n.s.n] = 0; ev(n); if (n.score >= best.score) best = n; }
            std::lock_guard<std::mutex> g(mx); bool dup = false; for (Cand& k : top) if (pathText(k.p) == pathText(best.p)) { dup = true; if (best.score > k.score) k = best; } if (!dup) top.push_back(best); std::sort(top.begin(), top.end(), [](const Cand& a, const Cand& b2) { return a.score > b2.score; }); if (top.size() > 5) top.pop_back();
        } catch (const std::bad_alloc&) { L = Lab(); Sleep(1500); } std::lock_guard<std::mutex> g(mx); boards += n0; places += n1; hits += n2; });
    for (auto& x : th) x.join(); fprintf(out, "==== %d %s: %s\n     %lld rooms, %lld positions, needed in %lld rooms\n", h, TRUTH[h].id, TRUTH[h].says, boards, places, hits); Lab L; for (Cand& c : top) { fprintf(out, "%s\n", labReport(c, h, L).c_str()); fflush(out); } fflush(out);
}
