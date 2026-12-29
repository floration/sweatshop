// posedump.cpp - takes the soldier and the guns out of ../multiplayer64 (its own models, its own posing code) so they can be turned into sprites:
//   obj\parts.txt        every sculpted part
//   obj\poses.txt        the soldier in every position the enemies need, for tools/sprites.py (Blender)
//   obj\gg\selftest.js   the guns in first person, animated, as GLB files inside the script that makes ../gg3d22d bake them
// build.bat builds and runs it when obj\sprites.req or obj\guns.req exists.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <mmsystem.h>
#include <string>
#include <map>
#include <set>
#include "../../multiplayer64/src/meshes.h"
#include "../../multiplayer64/src/pose.h"
void logf_(const char*, ...) {}
void fatal(const char* fmt, ...) { printf("posedump: %s\n", fmt); exit(1); }

enum { M_SNIPER = 1000, M_THERMO };   // this game's own two rifles, in place of multiplayer64's
#include "../src/rifles.inc"
static int g_rifle = 0;
static World W;
static const vec3 HANDTINT = { 1.25f, 1.25f, 1.25f }, GEARTINT = { 1.15f, 1.15f, 1.15f };

// ---------------------------------------------------------------- parts
static void parts(FILE* f, const short (*v)[7], const unsigned short (*t)[8], const int (*p)[4], int n) {
    for (int i = 0; i < n; i++) { int nv = 0; for (int k = 0; k < p[i][3]; k++) for (int q = 0; q < 3; q++) nv = tmax(nv, (int)t[p[i][2] + k][q] + 1);
        fprintf(f, "P %d %d %d\n", p[i][0], nv, p[i][3]); for (int k = 0; k < nv; k++) { const short* s = v[p[i][1] + k]; fprintf(f, "%d %d %d %d %d %d %d\n", s[0], s[1], s[2], s[3], s[4], s[5], s[6]); }
        for (int k = 0; k < p[i][3]; k++) { const unsigned short* s = t[p[i][2] + k]; fprintf(f, "%d %d %d %d %d %d %d\n", s[0], s[1], s[2], s[3], s[4], s[5], s[7]); } }
}

// ---------------------------------------------------------------- the soldier
static Player man(int weapon) { static Player p; memset((void*)&p, 0, sizeof p); p.used = p.alive = p.grounded = true; p.weapon = weapon; p.name[0] = 'A'; for (int i = 0; i < W_COUNT; i++) p.ammo[i] = 5; p.ori = xfIdent(); return p; }
static void pose(FILE* f, const char* gun, const char* anim, int idx, const Player& p, float fall, float look, bool eyes) {
    Pose o; poseSoldier(W, p, fall, o); vec3 e = (o.eyeL + o.eyeR) * .5f, ef = o.eyeFwd;
    for (int i = 0; i < o.n; i++) if (o.mesh[i] == M_HEAD) { Xf& H = o.part[i]; vec3 y = H.y; H.x = rotAxis(H.x, y, -look); H.z = rotAxis(H.z, y, -look); e = mul(H, V(0, .118f, -.178f)); ef = -H.z; }
    fprintf(f, "F %s %s %d %d %d %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f\n", gun, anim, idx, o.n, eyes ? 1 : 0, o.muzzle.x, o.muzzle.y, o.muzzle.z, e.x, e.y, e.z, ef.x, ef.y, ef.z);
    for (int i = 0; i < o.n; i++) { const Xf& m = o.part[i]; fprintf(f, "%d %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n", o.mesh[i] == M_RIFLE ? (int)M_SNIPER : o.mesh[i], m.x.x, m.x.y, m.x.z, m.y.x, m.y.y, m.y.z, m.z.x, m.z.y, m.z.z, m.t.x, m.t.y, m.t.z); }
}
static void soldier(FILE* f, const char* gun, int weapon) {
    static const char* ST[3] = { "stand", "crouch", "prone" }; char nm[32]; Player p;
    g_poseT = 0; p = man(weapon); { static const float LOOK[4] = { 0, -.55f, 0, .55f }; for (int i = 0; i < 4; i++) { g_poseT = i * .95f; pose(f, gun, "idle", i, p, 0, LOOK[i], true); } } g_poseT = 0;
    for (int i = 0; i < 8; i++) { static const int K[8] = { 0, 1, 3, 4, 6, 7, 9, 10 }; p = man(weapon); p.vel = V(0, 0, -5.2f); p.leanV = p.vel; p.phase = K[i] / 12.0f * 2 * PI; g_poseT = i * .08f; pose(f, gun, "run", i, p, 0, 0, true); } g_poseT = 0;
    p = man(weapon); p.stanceF = .5f; pose(f, gun, "duck", 0, p, 0, 0, true); p.stanceF = 1; p.stance = 1; pose(f, gun, "duck", 1, p, 0, 0, true);
    p = man(weapon); p.stanceF = 1.5f; p.stance = 2; pose(f, gun, "drop", 0, p, 0, 0, true); p.stanceF = 2; pose(f, gun, "drop", 1, p, 0, 0, true);
    for (int s = 0; s < 3; s++) { snprintf(nm, 32, "shoot_%s", ST[s]); p = man(weapon); p.stance = s; p.stanceF = (float)s; p.kickAnim = 1; pose(f, gun, nm, 0, p, 0, 0, true); p.kickAnim = .4f; pose(f, gun, nm, 1, p, 0, 0, true); }
    static const float FALL[3][6] = { { .12f, .30f, .52f, .76f, .93f, 1 }, { .20f, .45f, .75f, 1, 0, 0 }, { .35f, .70f, 1, 0, 0, 0 } }; static const int FN[3] = { 6, 4, 3 };
    for (int s = 0; s < 3; s++) { snprintf(nm, 32, "die_%s", ST[s]); for (int i = 0; i < FN[s]; i++) { p = man(weapon); p.stance = s; p.stanceF = (float)s; p.deathDir = V(0, 0, 1); pose(f, gun, nm, i, p, FALL[s][i], 0, i == 0); } }
}

// ---------------------------------------------------------------- the guns, the way scene.h holds them in front of the camera (the eye at the origin, looking toward -z)
struct Held { int mesh; Xf m; vec3 tint; }; typedef std::vector<Held> Shot;
static Xf grip(vec3 h, vec3 axis, vec3 elbow, float side) { Xf A; A.t = h; A.y = norm(axis); vec3 b = elbow - h; A.z = norm(b - A.y * dot(b, A.y)); A.x = cross(A.y, A.z) * side; return A; }
static Shot hold(const Player& p) {
    Shot s;
    if (p.weapon == W_KNIFE) {   // a slash: across to the left and back
        float k = p.kickAnim; vec3 o = mix(V(.21f, -.22f, -.40f), V(-.06f, -.15f, -.54f), k), d = norm(mix(V(-.24f, 1, -.20f), V(-.85f, .50f, -.42f), k));
        Xf G; G.z = d * -1.0f; G.x = norm(cross(V(0, 1, 0), G.z)); if (k <= 0) G.x = norm(cross(V(0, 1, 0), G.z)); G.y = cross(G.z, G.x); G.t = o; s.push_back({ M_KNIFE, G, GEARTINT }); s.push_back({ M_VARM, grip(mul(G, V(0, 0, -.05f)), d + V(0, 0, .50f), V(.34f, -.62f, .40f), 1), HANDTINT }); return s; }
    bool rifle = g_rpg || g_gl || g_railgun || p.weapon == W_RIFLE; float rl = p.reloadT > 0 ? powf(tmax(0.0f, sinf(PI * clampf(1 - p.reloadT / WPN[p.weapon].reload, 0, 1))), .35f) : 0, kk = p.kickAnim * p.kickAnim;
    vec3 o = rifle ? V(.200f, -.255f, -.46f) : p.weapon == W_MP5 ? V(.125f, -.165f, -.46f) : V(.110f, -.140f, -.42f); o.y -= rl * (rifle ? .05f : -.015f); if (!rifle) o.z -= rl * .07f; o.z += kk * (rifle ? .11f : .075f); o.y += kk * (rifle || p.weapon == W_MP5 ? .01f : .03f);
    float work = p.weapon == W_RIFLE && p.boltT > .12f && p.boltT < .7f ? sinf((p.boltT - .12f) / .58f * PI) : 0; o = o + V(-.045f, .010f, -.13f) * work;
    Xf G = xfLook(o, -.03f - rl * (rifle ? .22f : .50f), (rifle ? .015f : .01f) + kk * (rifle ? .12f : p.weapon == W_MP5 ? .05f : .42f) + rl * (rifle ? .08f : .28f)); float roll = rl * (rifle ? -.35f : -.45f) + work * .14f; G.x = rotAxis(G.x, G.z, roll); G.y = rotAxis(G.y, G.z, roll);
    GunKit k; gunKit(p, G, k, false); for (int i = 0; i < k.n; i++) s.push_back({ g_rifle && k.mesh[i] == M_RIFLE ? g_rifle : k.mesh[i], k.part[i], GEARTINT }); s.push_back({ M_GUNR, k.R, HANDTINT }); s.push_back({ k.support ? M_GUNP : M_GUNL, k.L, HANDTINT }); return s;
}
static float lin(float c) { c = clampf(c, 0, 1); return c <= .04045f ? c / 12.92f : powf((c + .055f) / 1.055f, 2.4f); }
static void quat(const Xf& m, float* q) {
    float M[3][3] = { { m.x.x, m.y.x, m.z.x }, { m.x.y, m.y.y, m.z.y }, { m.x.z, m.y.z, m.z.z } }, t = M[0][0] + M[1][1] + M[2][2];
    if (t > 0) { float s = sqrtf(t + 1) * 2; q[3] = .25f * s; q[0] = (M[2][1] - M[1][2]) / s; q[1] = (M[0][2] - M[2][0]) / s; q[2] = (M[1][0] - M[0][1]) / s; }
    else if (M[0][0] > M[1][1] && M[0][0] > M[2][2]) { float s = sqrtf(1 + M[0][0] - M[1][1] - M[2][2]) * 2; q[3] = (M[2][1] - M[1][2]) / s; q[0] = .25f * s; q[1] = (M[0][1] + M[1][0]) / s; q[2] = (M[0][2] + M[2][0]) / s; }
    else if (M[1][1] > M[2][2]) { float s = sqrtf(1 + M[1][1] - M[0][0] - M[2][2]) * 2; q[3] = (M[0][2] - M[2][0]) / s; q[0] = (M[0][1] + M[1][0]) / s; q[1] = .25f * s; q[2] = (M[1][2] + M[2][1]) / s; }
    else { float s = sqrtf(1 + M[2][2] - M[0][0] - M[1][1]) * 2; q[3] = (M[1][0] - M[0][1]) / s; q[0] = (M[0][2] + M[2][0]) / s; q[1] = (M[1][2] + M[2][1]) / s; q[2] = .25f * s; }
}
struct Glb {
    std::vector<u8> bin; std::string views, acc; int na = 0;
    static std::string num(const char* f, ...) { char b[512]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return b; }
    int put(const std::vector<float>& d, int comp, bool range) {   // one accessor in a view of its own
        size_t at = bin.size(), n = d.size() * 4; bin.resize(at + n); memcpy(&bin[at], d.data(), n); static const char* TY[5] = { "", "SCALAR", "", "VEC3", "VEC4" }; views += num("%s{\"buffer\":0,\"byteOffset\":%u,\"byteLength\":%u}", na ? "," : "", (u32)at, (u32)n);
        acc += num("%s{\"bufferView\":%d,\"componentType\":5126,\"count\":%u,\"type\":\"%s\"", na ? "," : "", na, (u32)(d.size() / comp), TY[comp]);
        if (range) { std::string lo, hi; for (int c = 0; c < comp; c++) { float a = 1e9f, b = -1e9f; for (size_t i = c; i < d.size(); i += comp) { a = tmin(a, d[i]); b = tmax(b, d[i]); } lo += num("%s%.7g", c ? "," : "", a); hi += num("%s%.7g", c ? "," : "", b); } acc += ",\"min\":[" + lo + "],\"max\":[" + hi + "]"; }
        acc += "}"; return na++; }
};
struct Clip { const char* name; std::vector<Shot> shots; };
static const float STEP = .1f;
static std::vector<u8> glb(const std::vector<Clip>& clips) {
    Glb g; std::vector<int> ms; std::map<int, vec3> tint; for (auto& c : clips) for (auto& s : c.shots) for (auto& h : s) if (!tint.count(h.mesh)) { tint[h.mesh] = h.tint; ms.push_back(h.mesh); }
    std::string meshes, nodes, kids, anims; static const float ROUGH[3] = { .92f, .62f, .38f };
    for (size_t i = 0; i < ms.size(); i++) {
        const short (*v)[7] = 0; const unsigned short (*t)[8] = 0; const int* p = 0; for (auto& q : CLAYW_PART) if (q[0] == ms[i]) { p = q; v = CLAYW_V; t = CLAYW_T; } for (auto& q : CLAY_PART) if (q[0] == ms[i]) { p = q; v = CLAY_V; t = CLAY_T; } for (auto& q : CLAYR_PART) if (q[0] == ms[i]) { p = q; v = CLAYR_V; t = CLAYR_T; } if (!p) fatal("a gun part has no mesh");
        std::string prims; for (int b = 0; b < 3; b++) { std::vector<float> P, N, C; vec3 tn = tint[ms[i]];
            for (int k = 0; k < p[3]; k++) { const unsigned short* s = t[p[2] + k]; if ((s[7] < 25 ? 0 : s[7] < 50 ? 1 : 2) != b) continue; const short* q[3] = { v[p[1] + s[0]], v[p[1] + s[1]], v[p[1] + s[2]] };
                vec3 a = V(q[0][0], q[0][1], q[0][2]), e1 = V(q[1][0], q[1][1], q[1][2]) - a, e2 = V(q[2][0], q[2][1], q[2][2]) - a, nn = V(q[0][3] + q[1][3] + q[2][3], q[0][4] + q[1][4] + q[2][4], q[0][5] + q[1][5] + q[2][5]); if (dot(cross(e1, e2), nn) < 0) { const short* w = q[1]; q[1] = q[2]; q[2] = w; }
                for (int c = 0; c < 3; c++) { vec3 n = norm(V(q[c][3], q[c][4], q[c][5])); for (int a_ = 0; a_ < 3; a_++) { P.push_back(q[c][a_] * 1e-4f); C.push_back(lin(s[3 + a_] / 255.0f * q[c][6] / 128.0f * tn.x)); } N.push_back(n.x); N.push_back(n.y); N.push_back(n.z); } }
            if (P.empty()) continue; int a = g.put(P, 3, true), n = g.put(N, 3, false), c = g.put(C, 3, false); prims += Glb::num("%s{\"attributes\":{\"POSITION\":%d,\"NORMAL\":%d,\"COLOR_0\":%d},\"material\":%d}", prims.empty() ? "" : ",", a, n, c, b); }
        meshes += Glb::num("%s{\"primitives\":[", i ? "," : "") + prims + "]}"; nodes += Glb::num("%s{\"name\":\"part%d\",\"mesh\":%d}", i ? "," : "", (int)i, (int)i); kids += Glb::num("%s%d", i ? "," : "", (int)i);
    }
    for (size_t c = 0; c < clips.size(); c++) {
        std::vector<Shot> s = clips[c].shots; if (s.size() == 1) s.push_back(s[0]); std::vector<float> T; for (size_t k = 0; k < s.size(); k++) T.push_back(k * STEP); int ti = g.put(T, 1, true), ns = 0; std::string sm, ch;
        for (size_t i = 0; i < ms.size(); i++) { std::vector<float> pt, pr, ps; Xf last = xfIdent();
            for (auto& sh : s) { bool on = false; for (auto& h : sh) if (h.mesh == ms[i]) { last = h.m; on = true; } float q[4]; quat(last, q); pt.push_back(last.t.x); pt.push_back(last.t.y); pt.push_back(last.t.z); for (float x : q) pr.push_back(x); for (int a = 0; a < 3; a++) ps.push_back(on ? 1.0f : 1e-4f); }
            int A[3] = { g.put(pt, 3, false), g.put(pr, 4, false), g.put(ps, 3, false) }; static const char* PN[3] = { "translation", "rotation", "scale" };
            for (int a = 0; a < 3; a++) { sm += Glb::num("%s{\"input\":%d,\"output\":%d}", ns ? "," : "", ti, A[a]); ch += Glb::num("%s{\"sampler\":%d,\"target\":{\"node\":%d,\"path\":\"%s\"}}", ns ? "," : "", ns, (int)i, PN[a]); ns++; } }
        anims += Glb::num("%s{\"name\":\"%s\",\"samplers\":[", c ? "," : "", clips[c].name) + sm + "],\"channels\":[" + ch + "]}";
    }
    std::string mats; for (int b = 0; b < 3; b++) mats += Glb::num("%s{\"pbrMetallicRoughness\":{\"baseColorFactor\":[1,1,1,1],\"metallicFactor\":0,\"roughnessFactor\":%.2f}}", b ? "," : "", ROUGH[b]);
    std::string js = "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[" + kids + "]}],\"nodes\":[" + nodes + "],\"meshes\":[" + meshes + "],\"materials\":[" + mats + "],\"animations\":[" + anims + "],\"accessors\":[" + g.acc + "],\"bufferViews\":[" + g.views + "],\"buffers\":[{\"byteLength\":" + Glb::num("%u", (u32)g.bin.size()) + "}]}";
    while (js.size() % 4) js += ' '; std::vector<u8> o; auto u = [&](u32 x) { for (int i = 0; i < 4; i++) o.push_back((u8)(x >> (i * 8))); }; u(0x46546C67); u(2); u((u32)(12 + 8 + js.size() + 8 + g.bin.size())); u((u32)js.size()); u(0x4E4F534A); o.insert(o.end(), js.begin(), js.end()); u((u32)g.bin.size()); u(0x004E4942); o.insert(o.end(), g.bin.begin(), g.bin.end()); return o;
}
static std::string b64(const std::vector<u8>& d) { static const char* A = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; std::string s; for (size_t i = 0; i < d.size(); i += 3) { u32 v = d[i] << 16 | (i + 1 < d.size() ? d[i + 1] : 0) << 8 | (i + 2 < d.size() ? d[i + 2] : 0); s += A[v >> 18]; s += A[v >> 12 & 63]; s += i + 1 < d.size() ? A[v >> 6 & 63] : '='; s += i + 2 < d.size() ? A[v & 63] : '='; } return s; }

int main() {
    memset(W.h, 0, sizeof W.h); W.map = MAP_HILLS; setWorldSize(256);
    FILE* f = fopen("obj/parts.txt", "w"); if (!f) return 1; parts(f, CLAY_V, CLAY_T, CLAY_PART, sizeof CLAY_PART / sizeof *CLAY_PART); parts(f, CLAYW_V, CLAYW_T, CLAYW_PART, sizeof CLAYW_PART / sizeof *CLAYW_PART); parts(f, CLAYR_V, CLAYR_T, CLAYR_PART, sizeof CLAYR_PART / sizeof *CLAYR_PART); fclose(f);
    f = fopen("obj/poses.txt", "w"); if (!f) return 1; soldier(f, "mp5", W_MP5); soldier(f, "rifle", W_RIFLE); fclose(f);

    f = fopen("obj/gg/selftest.js", "wb"); if (!f) return 1; fprintf(f, "const GLB = {\n");
    struct G { const char* name; int weapon, flag; }; static const G GUNS[] = { { "knife", W_KNIFE, 0 }, { "pistol", W_PISTOL, 0 }, { "revolver", W_REVOLVER, 0 }, { "smg", W_MP5, 0 }, { "rifle", W_RIFLE, 4 }, { "launcher", W_RIFLE, 1 }, { "rocket", W_RIFLE, 2 }, { "rail", W_RIFLE, 3 }, { "thermo", W_RIFLE, 5 } };
    for (const G& gn : GUNS) {
        g_gl = gn.flag == 1; g_rpg = gn.flag == 2; g_railgun = gn.flag == 3; std::vector<Clip> cl; Player p = man(gn.weapon); cl.push_back({ "idle", { hold(p) } }); Clip fire = { "fire", {} }, rel = { "reload", {} }; g_rifle = gn.flag == 4 ? M_SNIPER : gn.flag == 5 ? M_THERMO : 0; if (g_rifle) { cl[0].shots[0] = hold(p); } bool sniper = g_rifle != 0, knife = gn.weapon == W_KNIFE;
        static const float KICK[4] = { 1, .72f, .42f, .18f }, STAB[5] = { .40f, .85f, 1, .6f, .25f };
        if (knife) for (float k : STAB) { p.kickAnim = k; fire.shots.push_back(hold(p)); } else for (float k : KICK) { p.kickAnim = k; fire.shots.push_back(hold(p)); } p.kickAnim = 0;
        if (sniper) { for (int i = 0; i < 8; i++) { p.boltT = .14f + .54f * i / 7; fire.shots.push_back(hold(p)); } p.boltT = 0; }
        cl.push_back(fire); if (!knife) { for (int i = 0; i < 14; i++) { p.reloadT = WPN[p.weapon].reload * (1 - (i + .5f) / 14); rel.shots.push_back(hold(p)); } cl.push_back(rel); }
        fprintf(f, "%s: '%s',\n", gn.name, b64(glb(cl)).c_str());
    }
    fprintf(f, "};\n"); FILE* s = fopen("tools/bake.js", "rb"); if (!s) return 1; char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, s)) > 0) fwrite(b, 1, n, f); fclose(s); fclose(f); printf("posedump: done\n"); return 0;
}
