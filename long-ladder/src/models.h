// models.h - which models there are. All that can be seen up close is made in Blender by tools\models.py and arrives through pack.h;
// only flat things (grass, water, marks on the ground) are built here. One tile is 1 unit, y is up. White parts take their color from the instance.
#pragma once
#include "pack.h"

enum { M_LADDER, M_BODY, M_HEAD, M_ARMU, M_ARMF, M_HAND, M_LEG, M_TILE, M_WALL, M_HOUSE, M_ROOF, M_WINDOW, M_DOOR, M_HEDGE, M_FPOST, M_FARM, M_CRATES, M_GOAL, M_LAMP, M_CAT, M_BANNER, M_TREE, M_BUSH, M_PACKED, M_GRASS = M_PACKED, M_WATER, M_MARK, M_BULB, M_CHIP, M_N };
static const char* const MNAME[M_PACKED] = { "LADDER", "BODY", "HEAD", "ARM_U", "ARM_F", "HAND", "LEG", "TILE", "WALL", "HOUSE", "ROOF", "WINDOW", "DOOR", "HEDGE", "FPOST", "FARM", "CRATES", "GOAL", "LAMP", "CAT", "BANNER", "TREE", "BUSH" };
enum { KMARK = 50, KDOT, KCROSS, KSQUARE, KPUFF, KGRASS = 60, KWATER };

struct Models {
    std::vector<MV> v; std::vector<u32> ix; struct Rng2 { u32 o0, on, g0, gn, l0, ln; } m[M_N] = {}; std::string wrong;
    void put(int id, const std::vector<MV>& pv, const std::vector<u32>& o, const std::vector<u32>& g) { u32 base = (u32)v.size(); v.insert(v.end(), pv.begin(), pv.end()); Rng2 r = {}; r.o0 = (u32)ix.size(); r.on = (u32)o.size(); for (u32 i : o) ix.push_back(i + base); r.g0 = (u32)ix.size(); r.gn = (u32)g.size(); for (u32 i : g) ix.push_back(i + base); r.l0 = r.o0; r.ln = r.on; m[id] = r; }
    template<class F> void add(int id, F f) { MB b; f(b); put(id, b.v, b.ix, b.gx); }
    void build() {
        v.clear(); ix.clear(); Pack P; if (!P.load()) { wrong = "the models inside the exe could not be read"; return; }
        for (int i = 0; i < M_PACKED; i++) { auto it = P.m.find(MNAME[i]); if (it == P.m.end()) { wrong = std::string("model ") + MNAME[i] + " is missing"; return; } Pack::Mesh& k = it->second; std::vector<u32> o(k.ix.begin(), k.ix.begin() + k.solid), g(k.ix.begin() + k.solid, k.ix.end()); put(i, k.v, o, g); }
        add(M_GRASS, [](MB& b) { b.mat(1, 0, KGRASS); b.quad(V(-60, 0, 60), V(60, 0, 60), V(60, 0, -60), V(-60, 0, -60)); });
        add(M_WATER, [](MB& b) { b.mat(.06f, 0, KWATER); b.quad(V(-.5f, 0, .5f), V(.5f, 0, .5f), V(.5f, 0, -.5f), V(-.5f, 0, -.5f)); });
        add(M_MARK, [](MB& b) { b.mat(1, 0, K_GLASS); b.quad(V(-.5f, 0, .5f), V(.5f, 0, .5f), V(.5f, 0, -.5f), V(-.5f, 0, -.5f)); });
        add(M_BULB, [](MB& b) { b.mat(.2f); b.ball(V(0, .87f, 0), V(.052f, .072f, .052f), 16); });
        add(M_CHIP, [](MB& b) { b.mat(.8f); b.box(V(0, 0, 0), V(.5f, .5f, .5f), .08f); });
    }
};
