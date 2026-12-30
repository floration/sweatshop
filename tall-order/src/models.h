// models.h - which models there are. Nearly all of them are made in Blender by tools\*.py and arrive through pack.h; only the floor,
// the ceiling and the street outside are built here. White parts take their color from the instance. y is up; people and chairs look toward +z.
#pragma once
#include <unordered_map>
#include "pack.h"
#include "stack.h"

enum { P_DISCO, P_BEEHIVE, P_TRUCKER, P_AFRO, P_BUSINESS, P_HIPPIE, P_GRANNY, P_TEEN, P_LUMBER, P_GLAM, P_PROFESSOR, P_JOGGER, P_SCARF, P_LEISURE, P_WAITER, P_CHEF, P_N };
static const char* const PNAME[P_N] = { "disco", "beehive", "trucker", "afro", "business", "hippie", "granny", "teen", "lumber", "glam", "professor", "jogger", "scarf", "leisure", "waiter", "chef" };
enum { M_BOX = 0, M_FOOD = D_N, M_SHARD = M_FOOD + 3, M_TRAY, M_SIDE, M_FRONT, M_BACK, M_KITCHEN, M_KWALL, M_DOOR, M_TABLE, M_CHAIR, M_COUNTER, M_STOOL, M_JUKE, M_LAMP, M_PLANT, M_CLOCK, M_HANDLE,
    M_HAND, M_FORK = M_HAND + 3, M_ROOM, M_SKY, M_CEIL, M_PERSON, M_N = M_PERSON + P_N * 4 };   // a person is a body and three heads: grin, gasp, straight face
static const char* const MNAME[M_ROOM] = { "PLATTER", "PLATE", "SIDE", "BOWL", "CUP", "TUMBLER", "SUNDAE", "FOOD1", "FOOD2", "FOOD3", "SHARD", "TRAY", "SIDE_WALL", "FRONT", "BACK", "KITCHEN", "KWALL", "DOOR", "TABLE", "CHAIR", "COUNTER", "STOOL", "JUKE", "LAMP", "PLANT", "CLOCK", "HANDLE", "hand_relax", "hand_fork", "hand_flat", "fork" };
enum { KW = 4, KFLOOR = 20, KPANEL, KPAPER, KTILE, KFORM, KVINYL, KCEIL, KCLOTH, KSKIN, KHAIR, KGLOW, KGLAZE, KFOOD, KEYE, KKNIT, KDENIM, KCORD, KMETAL, KSTRAW, KLEATHER, KSKY = 43, KTOWN = 45 };
static const float RX = 7.6f, RZ = 5.6f, KX = 3.2f, KZ = 9.7f, CEIL = 4.0f, DOORW = 0.92f, UARM = 0.26f, FARM = 0.24f, THIGH = 0.41f, SHIN = 0.40f;
// the skeleton, as in tools\people.py. Index +0 is the right side (-x), and what comes after it the left.
enum { B_BODY, B_HEAD, B_UA, B_FA, B_HA, B_TH = 8, B_SH, B_FT, B_EY = 14, B_LI = 16, B_BR = 18, B_N = 20 };
struct Skel { float hip = .555f, belly = 0; bool stand = false; vec3 col[4]; M34 rest[B_N]; };

struct Models {
    std::vector<MV> v; std::vector<u32> ix; struct Rng2 { u32 o0, on, g0, gn, l0, ln; } m[M_N] = {}; Skel sk[P_N]; std::string wrong;   // l: the same thing with fewer triangles, for shadows and for the far end of the room
    template<class F> void add(int id, F f) { MB b; b.rn.s = 7919u * (id + 3); f(b); put(id, b.v, b.ix, b.gx); }
    void put(int id, const std::vector<MV>& pv, const std::vector<u32>& o, const std::vector<u32>& g) {
        u32 base = (u32)v.size(); v.insert(v.end(), pv.begin(), pv.end()); Rng2 r = {}; r.o0 = (u32)ix.size(); r.on = (u32)o.size(); for (u32 i : o) ix.push_back(i + base); r.g0 = (u32)ix.size(); r.gn = (u32)g.size(); for (u32 i : g) ix.push_back(i + base); r.l0 = r.o0; r.ln = r.on;
        if (o.size() > 9000) {   // points that share a small cell, a side and a material become one
            const float cell = id >= M_PERSON ? .0085f : .012f; std::unordered_map<u64, u32> seen; std::vector<u32> to(pv.size()); for (u32 i = 0; i < pv.size(); i++) { const MV& q = pv[i]; if (q.ki == KEYE || q.ki == KGLOW) { to[i] = i; continue; } auto f = [&](float x) { return (u64)(i64)(floorf(x / cell) + 1024) & 2047; }; float ax = fabsf(q.n.x), ay = fabsf(q.n.y), az = fabsf(q.n.z); int s = ax > ay && ax > az ? (q.n.x > 0) : ay > az ? 2 + (q.n.y > 0) : 4 + (q.n.z > 0); u64 k = f(q.p.x) | f(q.p.y) << 11 | f(q.p.z) << 22 | (u64)s << 33 | (u64)q.ki << 36 | (u64)q.bn[3] << 42 | (u64)((q.c >> 6 & 3) | (q.c >> 12 & 12) | (q.c >> 18 & 48)) << 45; to[i] = seen.emplace(k, i).first->second; }
            r.l0 = (u32)ix.size(); for (size_t i = 0; i < o.size(); i += 3) { u32 a = to[o[i]], b = to[o[i + 1]], c = to[o[i + 2]]; if (a == b || b == c || a == c) continue; ix.push_back(a + base); ix.push_back(b + base); ix.push_back(c + base); } r.ln = (u32)ix.size() - r.l0;
        } m[id] = r;
    }
    void build() {
        v.clear(); ix.clear(); Pack P; if (!P.load()) { wrong = "the models inside the exe could not be read"; return; }
        auto take = [&](int id, const std::string& n) { auto it = P.m.find(n); if (it == P.m.end()) { wrong = "model " + n + " is missing"; return; } Pack::Mesh& k = it->second; std::vector<u32> o(k.ix.begin(), k.ix.begin() + k.solid), g(k.ix.begin() + k.solid, k.ix.end()); put(id, k.v, o, g); };
        for (int i = 0; i < M_ROOM; i++) take(i, MNAME[i]);
        for (int i = 0; i < P_N; i++) {
            std::string n = PNAME[i]; take(M_PERSON + i * 4, n); for (int k = 0; k < 3; k++) take(M_PERSON + i * 4 + 1 + k, n + "/" + char('0' + k)); const std::vector<float>& x = P.x[n]; if (x.size() != 15 + B_N * 12) { wrong = "bones of " + n; continue; }
            Skel& s = sk[i]; s.hip = x[0]; s.belly = x[1]; s.stand = x[2] > 0; for (int k = 0; k < 4; k++) s.col[k] = V(x[3 + k * 3], x[4 + k * 3], x[5 + k * 3]); for (int k = 0; k < B_N; k++) { const float* f = &x[15 + k * 12]; M34 a = { V(f[0], f[1], f[2]), V(f[3], f[4], f[5]), V(f[6], f[7], f[8]), V(f[9], f[10], f[11]) }; s.rest[k] = a; }
        }
        add(M_ROOM, [](MB& b) { b.mat(.4f, 0, KFLOOR); b.quad(V(-RX, 0, RZ), V(RX, 0, RZ), V(RX, 0, -RZ - .2f), V(-RX, 0, -RZ - .2f)); });
        add(M_SKY, [](MB& b) { b.mat(1, 0, KSKY); b.ball(V(0, 0, 0), 60.0f, 24); b.col(0x2a201c).mat(.9f); b.quad(V(-40, -.05f, 60), V(40, -.05f, 60), V(40, -.05f, RZ + .15f), V(-40, -.05f, RZ + .15f)); Rng r; for (int i = 0; i < 11; i++) { float x = -26 + i * 5.2f, h = r.f(3, 9); u32 C[4] = { 0x8a4a34, 0x6a5040, 0x7a5a3a, 0x54404a }; b.col(C[r.i(4)]).mat(.9f, 0, KTOWN); b.bx(x, h / 2, 19 + r.f(0, 3), 2.5f, h / 2, 2, 0); } b.col(0xffb060).mat(1, 0, KGLOW); for (int i = 0; i < 6; i++) b.ball(V(-15 + i * 6.0f, 4.2f, 12), .18f, 10); b.col(0x201814).mat(.8f); for (int i = 0; i < 6; i++) b.vcyl(-15 + i * 6.0f, 12, 0, 4.1f, .06f, .05f, 8); });
        add(M_CEIL, [](MB& b) { b.col(0xe0d2b4).mat(.95f, 0, KCEIL); b.quad(V(-RX, CEIL, RZ), V(RX, CEIL, RZ), V(RX, CEIL, -KZ), V(-RX, CEIL, -KZ)); });
    }
};
