// models.h - which models there are. Machines, parts and people are made in Blender by tools\*.py and arrive through pack.h; the hall
// itself and every sign are built here. White parts take their color from the instance. y is up; people look toward +z.
#pragma once
#include <unordered_map>
#include "pack.h"
#include "font_punchclock.h"

enum { P_BOSS, P_GUS, P_DALE, P_LINDA, P_MARGE, P_KEV, P_BIG, P_N };
static const char* const PNAME[P_N] = { "boss", "gus", "dale", "linda", "marge", "kev", "big" };
// everything the parts machine can spit out
enum { I_TOASTER, I_DUCK, I_PHONE, I_TEAPOT, I_WHEEL, I_PROP, I_BULB, I_SPRING, I_BOOT, I_CLOCK, I_FAUCET, I_PLUNGER, I_HORN, I_CONE, I_MUG, I_GEAR, I_PLANK, I_BUCKET, I_IRON, I_BAR, I_SPINDLE,
    I_FISH, I_BANANA, I_BRICK, I_WRENCH, I_CHICKEN, I_GNOME, I_SANDWICH, I_TEETH, I_DYNAMITE, I_HAND, I_FOOT, I_LEG, I_ARM, I_HEAD, I_CARTON, I_SHARD, I_N };
enum { M_BELT = I_N, M_BELTEND, M_SPITTER, M_BEACON, M_PRESS, M_RAM, M_LATHE, M_CHUCK, M_SLIDE, M_KNOB, M_GRINDER, M_ROLL, M_BENCH, M_JIG, M_BTNBOX, M_BTNCAP, M_STAND, M_DOME, M_OPENBOX, M_PALLET, M_CRATE, M_RACK, M_FORKLIFT, M_MAST, M_FORKS,
    M_BARREL, M_GAS, M_COIL, M_PANEL, M_TYRE, M_TROLLEY, M_HOOK, M_PIANO, M_LAMP, M_SLEEVE, M_STUMP, M_STAPLE, M_FLAME, M_PUFF, M_HAND, M_HALL = M_HAND + 5, M_CEIL, M_RUBBER, M_BOLT, M_ROPE, M_SIGNS, M_DIGIT, M_PERSON = M_DIGIT + 10, M_N = M_PERSON + P_N * 4 };   // a person is a body and three heads: grin, gasp, straight face
static const char* const MNAME[M_HALL] = { "TOASTER", "DUCK", "PHONE", "TEAPOT", "WHEEL", "PROP", "BULB", "SPRING", "BOOT", "CLOCK", "FAUCET", "PLUNGER", "HORN", "CONE", "MUG", "GEAR", "PLANK", "BUCKET", "IRON", "BAR", "SPINDLE",
    "FISH", "BANANA", "BRICK", "WRENCH", "CHICKEN", "GNOME", "SANDWICH", "TEETH", "DYNAMITE", "HAND", "FOOT", "LEG", "ARM", "HEAD", "CARTON", "SHARD",
    "BELT", "BELTEND", "SPITTER", "BEACON", "PRESS", "RAM", "LATHE", "CHUCK", "SLIDE", "KNOB", "GRINDER", "ROLL", "BENCH", "JIG", "BTNBOX", "BTNCAP", "STAND", "DOME", "OPENBOX", "PALLET", "CRATE", "RACK", "FORKLIFT", "MAST", "FORKS",
    "BARREL", "GAS", "COIL", "PANEL", "TYRE", "TROLLEY", "HOOK", "PIANO", "LAMP", "SLEEVE", "STUMP", "STAPLE", "FLAME", "PUFF", "hand_relax", "hand_fork", "hand_flat", "hand_rod", "hand_cup" };
enum { KW = 4, KFLOOR = 20, KSHEET, KBRICK, KVINYL = 25, KCLOTH = 27, KSKIN, KHAIR, KGLOW, KGLAZE, KFOOD, KEYE, KMETAL = 37, KPAINT = 40, KHAZARD, KRUBBER, KWINDOW, KCARTON, KPUFF = 46, KSPARK };
static const float HX = 12, HZ0 = -14, HZ1 = 4.6f, CEIL = 6.6f, UARM = 0.26f, FARM = 0.24f, THIGH = 0.41f, SHIN = 0.40f;
// the skeleton, as in tools\people.py. Index +0 is the right side (-x), and what comes after it the left.
enum { B_BODY, B_HEAD, B_UA, B_FA, B_HA, B_TH = 8, B_SH, B_FT, B_EY = 14, B_LI = 16, B_BR = 18, B_N = 20 };
struct Skel { float hip = .845f, belly = 0; bool stand = true; vec3 col[4]; M34 rest[B_N]; };

struct Models {
    std::vector<MV> v; std::vector<u32> ix; struct Rng2 { u32 o0, on, g0, gn, l0, ln; vec3 lo, hi; } m[M_N] = {}; Skel sk[P_N]; std::string wrong;   // l: the same thing with fewer triangles, for shadows and for the far end of the hall
    template<class F> void add(int id, F f) { MB b; b.rn.s = 7919u * (id + 3); f(b); put(id, b.v, b.ix, b.gx); }
    void put(int id, const std::vector<MV>& pv, const std::vector<u32>& o, const std::vector<u32>& g) {
        u32 base = (u32)v.size(); v.insert(v.end(), pv.begin(), pv.end()); Rng2 r = {}; r.lo = V(1e9f, 1e9f, 1e9f); r.hi = -r.lo; for (const MV& q : pv) { r.lo = V(tmin(r.lo.x, q.p.x), tmin(r.lo.y, q.p.y), tmin(r.lo.z, q.p.z)); r.hi = V(tmax(r.hi.x, q.p.x), tmax(r.hi.y, q.p.y), tmax(r.hi.z, q.p.z)); }
        r.o0 = (u32)ix.size(); r.on = (u32)o.size(); for (u32 i : o) ix.push_back(i + base); r.g0 = (u32)ix.size(); r.gn = (u32)g.size(); for (u32 i : g) ix.push_back(i + base); r.l0 = r.o0; r.ln = r.on;
        if (o.size() > 9000 && (id >= M_PERSON || id < M_HALL)) {   // points that share a small cell, a side and a material become one
            const float cell = id >= M_PERSON ? .0085f : id < I_N ? .008f : .016f; std::unordered_map<u64, u32> seen; std::vector<u32> to(pv.size()); for (u32 i = 0; i < pv.size(); i++) { const MV& q = pv[i]; if (q.ki == KEYE || q.ki == KGLOW) { to[i] = i; continue; } auto f = [&](float x) { return (u64)(i64)(floorf(x / cell) + 1024) & 2047; }; float ax = fabsf(q.n.x), ay = fabsf(q.n.y), az = fabsf(q.n.z); int s = ax > ay && ax > az ? (q.n.x > 0) : ay > az ? 2 + (q.n.y > 0) : 4 + (q.n.z > 0); u64 k = f(q.p.x) | f(q.p.y) << 11 | f(q.p.z) << 22 | (u64)s << 33 | (u64)q.ki << 36 | (u64)q.bn[3] << 42 | (u64)((q.c >> 6 & 3) | (q.c >> 12 & 12) | (q.c >> 18 & 48)) << 45; to[i] = seen.emplace(k, i).first->second; }
            r.l0 = (u32)ix.size(); for (size_t i = 0; i < o.size(); i += 3) { u32 a = to[o[i]], b = to[o[i + 1]], c = to[o[i + 2]]; if (a == b || b == c || a == c) continue; ix.push_back(a + base); ix.push_back(b + base); ix.push_back(c + base); } r.ln = (u32)ix.size() - r.l0;
        } m[id] = r;
    }
    vec3 half(int id) const { return (m[id].hi - m[id].lo) * .5f; }

    // a line of text as flat pen strokes, y up, its middle at the origin of b.t, looking toward +z
    static void text(MB& b, const Font& f, const char* s, float size, float cx = 0, float cy = 0, float heavy = 1) {
        float u = Font::unit(size), x = cx - f.width(s, size) / 2, r = Font::PEN * u * heavy; for (; *s; s++) { int g = Font::up(*s); const Font::Glyph& G = f.gl[g]; for (const Font::Seg& q : G.seg) { vec3 A = V(x + (q.a.x - G.x0) * u, cy - (q.a.y - 6) * u, 0), B = V(x + (q.b.x - G.x0) * u, cy - (q.b.y - 6) * u, 0), d = B - A; float l = len(d); d = l > 1e-5f ? d * (1 / l) : V(1, 0, 0); vec3 n = V(-d.y, d.x, 0) * r; A = A - d * r; B = B + d * r; b.quad(A - n, B - n, B + n, A + n); } x += G.adv * u; }
    }
    static void sign(MB& b, const Font& f, float w, float h, u32 bg, u32 fg, std::initializer_list<std::pair<const char*, float>> lines, int kind = KPAINT) {   // a plate with text in the middle
        b.col(bg).mat(.5f, 0, kind); b.box(V(0, 0, 0), V(w / 2, h / 2, .012f), .006f); b.col(fg).mat(.6f); float tot = 0; for (auto& l : lines) tot += l.second * 1.35f; float y = tot / 2; M34 k = b.t; b.t = k * mT(0, 0, .0135f); for (auto& l : lines) { y -= l.second * .675f; text(b, f, l.first, l.second, 0, y); y -= l.second * .675f; } b.t = k;
    }
    void build(const Font& F) {
        v.clear(); ix.clear(); Pack P; if (!P.load()) { wrong = "the models inside the exe could not be read"; return; }
        auto take = [&](int id, const std::string& n) { auto it = P.m.find(n); if (it == P.m.end()) { wrong = "model " + n + " is missing"; return; } Pack::Mesh& k = it->second; std::vector<u32> o(k.ix.begin(), k.ix.begin() + k.solid), g(k.ix.begin() + k.solid, k.ix.end()); put(id, k.v, o, g); };
        for (int i = 0; i < M_HALL; i++) take(i, MNAME[i]);
        for (int i = 0; i < P_N; i++) {
            std::string n = PNAME[i]; take(M_PERSON + i * 4, n); for (int k = 0; k < 3; k++) take(M_PERSON + i * 4 + 1 + k, n + "/" + char('0' + k)); const std::vector<float>& x = P.x[n]; if (x.size() != 15 + B_N * 12) { wrong = "bones of " + n; continue; }
            Skel& s = sk[i]; s.hip = x[0]; s.belly = x[1]; s.stand = x[2] > 0; for (int k = 0; k < 4; k++) s.col[k] = V(x[3 + k * 3], x[4 + k * 3], x[5 + k * 3]); for (int k = 0; k < B_N; k++) { const float* f = &x[15 + k * 12]; M34 a = { V(f[0], f[1], f[2]), V(f[3], f[4], f[5]), V(f[6], f[7], f[8]), V(f[9], f[10], f[11]) }; s.rest[k] = a; }
        }
        add(M_HALL, [](MB& b) {
            b.col(0xffffff).mat(.5f, 0, KFLOOR); b.quad(V(-HX, 0, HZ1), V(HX, 0, HZ1), V(HX, 0, HZ0), V(-HX, 0, HZ0));
            auto wall = [&](vec3 a, vec3 c) { vec3 u = V(0, 1, 0); b.col(0xffffff).mat(.9f, 0, KBRICK); b.quad(a, c, c + u * 2.6f, a + u * 2.6f); b.mat(.55f, .0f, KSHEET); b.quad(a + u * 2.6f, c + u * 2.6f, c + u * CEIL, a + u * CEIL); };
            wall(V(-HX, 0, HZ0), V(HX, 0, HZ0)); wall(V(HX, 0, HZ1), V(-HX, 0, HZ1)); wall(V(-HX, 0, HZ1), V(-HX, 0, HZ0)); wall(V(HX, 0, HZ0), V(HX, 0, HZ1));
            auto H = [&](float x, float z, float y0, float y1, bool side) { b.col(0x4f6a70).mat(.5f, 0, KPAINT); float a = .11f, c = .012f; if (side) { b.bx(x - a, (y0 + y1) / 2, z, c, (y1 - y0) / 2, a); b.bx(x + a, (y0 + y1) / 2, z, c, (y1 - y0) / 2, a); b.bx(x, (y0 + y1) / 2, z, a, (y1 - y0) / 2, c); } else { b.bx(x, (y0 + y1) / 2, z - a, a, (y1 - y0) / 2, c); b.bx(x, (y0 + y1) / 2, z + a, a, (y1 - y0) / 2, c); b.bx(x, (y0 + y1) / 2, z, c, (y1 - y0) / 2, a); } };
            for (int i = 0; i < 5; i++) { float x = -11.8f + i * 5.9f; H(x, HZ0 + .14f, 0, CEIL, false); H(x, HZ1 - .14f, 0, CEIL, false); } for (int i = 0; i < 4; i++) { float z = -10.5f + i * 4.6f; H(-HX + .14f, z, 0, CEIL, true); H(HX - .14f, z, 0, CEIL, true); }
            // high windows with the evening behind them
            for (int i = 0; i < 4; i++) for (int k = 0; k < 2; k++) { float x = -8.85f + i * 5.9f, z = k ? HZ1 - .02f : HZ0 + .02f; b.col(0xffffff).mat(.3f, 0, KWINDOW); float h = 1.9f; if (k) b.quad(V(x + h, 3.7f, z), V(x - h, 3.7f, z), V(x - h, 5.5f, z), V(x + h, 5.5f, z)); else b.quad(V(x - h, 3.7f, z), V(x + h, 3.7f, z), V(x + h, 5.5f, z), V(x - h, 5.5f, z)); b.col(0x39484c).mat(.5f, 0, KPAINT); float q = k ? z - .02f : z + .02f; b.bx(x, 3.68f, q, h + .05f, .04f, .03f); b.bx(x, 5.52f, q, h + .05f, .04f, .03f); for (int j = 0; j < 7; j++) b.bx(x - h + j * h / 3, 4.6f, q, .02f, .9f, .02f); b.bx(x, 4.6f, q, h, .02f, .02f); }
            // the crane's track, pipes along the back wall, a cable tray
            b.col(0xe8b020).mat(.4f, 0, KPAINT); for (float z : { -7.95f, -6.95f }) { b.bx(0, 5.72f, z, HX - .3f, .10f, .05f); b.col(0xe8b020); b.bx(0, 5.61f, z, HX - .3f, .012f, .10f); }
            const u32 pc[3] = { 0xb84a30, 0x8a9294, 0x3a6a94 }; for (int i = 0; i < 3; i++) { b.col(pc[i]).mat(.4f, 0, KPAINT); b.cyl(V(-HX, 3.0f + i * .17f, HZ0 + .30f), V(HX, 3.0f + i * .17f, HZ0 + .30f), .055f, .055f, 14, false); } b.col(0x8a9294); for (int i = 0; i < 8; i++) b.bx(-10.5f + i * 3.0f, 3.17f, HZ0 + .2f, .03f, .30f, .16f);
        });
        add(M_CEIL, [](MB& b) { b.col(0x8a9690).mat(.7f, 0, KSHEET); b.quad(V(-HX, CEIL, HZ1), V(HX, CEIL, HZ1), V(HX, CEIL, HZ0), V(-HX, CEIL, HZ0)); b.col(0x4f6a70).mat(.5f, 0, KPAINT); for (int i = 0; i < 7; i++) { float z = -12.6f + i * 2.7f; b.bx(0, CEIL - .12f, z, HX, .05f, .06f); b.bx(0, CEIL - .72f, z, HX, .04f, .05f); for (int k = 0; k < 24; k++) { float x = -HX + k * 1.0f; vec3 a = V(x, CEIL - .72f, z), c = V(x + .5f, CEIL - .12f, z), d = V(x + 1, CEIL - .72f, z); b.cyl(a, c, .018f, .018f, 6, false); b.cyl(c, d, .018f, .018f, 6, false); } } });
        add(M_RUBBER, [](MB& b) { b.col(0xffffff).mat(.8f, 0, KRUBBER); b.quad(V(-.5f, .86f, .30f), V(.5f, .86f, .30f), V(.5f, .86f, -.30f), V(-.5f, .86f, -.30f)); });   // 1 long, stretched
        add(M_BOLT, [](MB& b) { b.col(0xffffff).mat(1, 0, KGLOW); b.box(V(0, .5f, 0), V(.012f, .5f, .012f), .002f); });
        add(M_ROPE, [](MB& b) { b.col(0xffffff).mat(.5f); b.cyl(V(0, 0, 0), V(0, 1, 0), .011f, .011f, 8, false); });
        for (int d = 0; d < 10; d++) add(M_DIGIT + d, [&](MB& b) { char s[2] = { (char)('0' + d), 0 }; b.col(0xffffff).mat(.6f); text(b, F, s, 1); });
        add(M_SIGNS, [&](MB& b) {
            const u32 G = 0x1f6a48, W = 0xf4f0e4, K = 0x181614, Y = 0xf0c020, R = 0xc42a1c; auto at = [&](float x, float y, float z, float yaw, float roll = 0) { b.t = mT(x, y, z) * mRY(yaw) * mRZ(roll); };
            at(1.6f, 4.25f, -9.2f, 0, -.02f); sign(b, F, 4.4f, 1.55f, G, W, { { "THIS FACTORY HAS WORKED", .25f }, { " ", .60f }, { "DAYS WITHOUT AN INCIDENT", .25f } }); b.t = mI(); b.col(0x2a2c2e).mat(.5f); for (float x : { -.2f, 3.4f }) b.cyl(V(x, 5.0f, -9.2f), V(x, 6.6f, -9.2f), .012f, .012f, 6, false);
            at(-6.2f, 2.0f, HZ0 + .30f, 0); sign(b, F, 2.7f, 1.0f, W, G, { { "SAFETY", .42f }, { "IS A FEELING", .24f } }); at(8.7f, 2.0f, HZ0 + .30f, 0, .03f); sign(b, F, 2.9f, 1.0f, Y, K, { { "THINK FAST", .36f }, { "ACT FASTER", .36f } });
            at(-HX + .30f, 2.1f, -1.4f, PI / 2); sign(b, F, 3.0f, 1.1f, R, W, { { "IF IT MOVES", .30f }, { "PUT YOUR HAND IN IT", .24f } }); at(HX - .30f, 2.1f, -1.4f, -PI / 2, -.02f); sign(b, F, 2.8f, 1.1f, W, R, { { "HANDS", .42f }, { "MOST PEOPLE HAVE TWO", .19f } });
            at(-.2f, 2.35f, HZ1 - .30f, PI, .015f); sign(b, F, 3.4f, 1.1f, G, W, { { "NO RUNNING", .34f }, { "NO STOPPING. NO ASKING.", .20f } }); at(3.9f, 1.95f, HZ1 - .28f, PI, -.05f); sign(b, F, 1.5f, .9f, Y, K, { { "WET FLOOR", .20f }, { "DRY CEILING", .17f } }); at(-4.2f, 1.95f, HZ1 - .28f, PI, .04f); sign(b, F, 1.7f, .9f, W, K, { { "LOST AND FOUND", .15f }, { "FINGERS ONLY", .15f } });
            // on the machines of your own place
            at(-3.99f, .80f, -.40f, 0, .04f); sign(b, F, .52f, .17f, Y, K, { { "PARTS (MOSTLY)", .050f } }, 0); at(-1.40f, .60f, -.05f, PI / 2); sign(b, F, .42f, .16f, W, R, { { "MIND YOUR", .044f }, { "EVERYTHING", .044f } }, 0); at(-1.55f, .28f, .925f, PI); sign(b, F, .36f, .20f, W, K, { { "SCRAP", .072f }, { "NO FEEDING", .034f } }, 0); at(.74f, 1.18f, 1.625f, PI, .05f); sign(b, F, .24f, .07f, Y, K, { { "ROLL UP SLEEVES?", .021f } }, 0);
        });
    }
};
