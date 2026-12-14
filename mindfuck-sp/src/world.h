// world.h - the island and what is under it.
// The coastline is traced (in pixels) off an aerial map of a small Caribbean island; everything that stood on it
// (villa, pools, tennis court, gazebo) is replaced with a research station: labs, a hangar, a transformer yard, a radome.
// Under it: B1, a brutalist service level, and B4, the studio.
#pragma once
#include "ui.h"

static inline u32 RGBc(float r, float g, float b) { return (u32)(clampf(r, 0, 1) * 255) << 16 | (u32)(clampf(g, 0, 1) * 255) << 8 | (u32)(clampf(b, 0, 1) * 255); }

// materials (see world.frag)
enum { M_MATTE, M_GLOW, M_SEA, M_CONC, M_GROUND, M_LEAF, M_METAL, M_CRT, M_GLASS, M_TILE, M_STRIPE, M_BLINK, M_SODIUM, M_RUST, M_SAND, M_EMERG, M_NEON, M_FENCE, M_JUNGLE, M_EYE };
enum { LG_ALWAYS, LG_POWER, LG_EMERG, LG_FLICKER, LG_BLINK };
enum { I_NOTE, I_LADDER, I_CARD, I_ELEV, I_SWITCH, I_RADIO, I_SEAT, I_PLUG, I_DOOR, I_GUN, I_TERM, I_ZCARD, I_GATE, I_BLAST, I_KEY };
static const vec3 GATE_C = { 6000.0f, 30.3f, -134.8f };   // the clearing's north gate (centre, on the ground)
enum { SP_START, SP_HATCH_TOP, SP_HATCH_BOT, SP_CULV_TOP, SP_CULV_BOT, SP_OBS_TOP, SP_OBS_BOT, SP_FRT_B1, SP_FRT_B4, SP_CORE, SP_LAND_START, SP_LAND_TOP, SP_HUT_IN, SP_HUT_OUT, SP_COUNT };
static const float LAND_X = 6000;   // the landing (scenario two) is built far east of everything else
static const vec3 GUN_SPOT = { LAND_X + 5.5f, 30.3f + 1.21f, -119.5f };   // on the crates in the clearing
static const vec3 SPIDER_SPOT = { LAND_X - 2.0f, 30.3f + 4.12f, -56.0f };   // under the tip of a branch hanging over the path, 52 m short of the zombie
static const vec3 KEY_SPOT = { LAND_X - 2.0f, 30.3f + .02f, -56.0f };      // where its key lands: right on the path
enum { REQ_NONE, REQ_CARD, REQ_POWER };

struct Box { vec3 c, h; float cs, sn; };
struct Lamp { vec3 pos; float radius; vec3 col; int group; float seed; };
struct Inter { vec3 pos; float r; int type, arg, arg2; const char* prompt; };
struct Spot { vec3 pos; float yaw; };
struct Sound { vec3 pos; int kind; float ref; };   // looping sources: 0 transformer hum, 1 generator, 2 dripping, 3 radio static

static const float PX_S = 0.5f;   // metres per map pixel
static inline float wxOf(float px) { return (px - 540) * PX_S; }
static inline float wzOf(float py) { return (py - 520) * PX_S; }

static const float COAST[][2] = { {100,395},{150,352},{220,345},{300,372},{380,385},{450,370},{505,335},{540,300},{565,262},{582,210},{590,150},{592,100},{600,80},{625,82},{660,100},{700,130},{735,170},{765,215},{770,245},{745,265},{715,290},{690,320},{688,360},{705,400},{735,430},{745,455},{720,485},{740,530},{770,575},{810,605},{860,625},{900,645},{925,690},{950,760},{975,830},{985,880},{960,915},{905,925},{860,890},{825,835},{790,780},{750,745},{700,725},{640,720},{580,700},{520,690},{465,710},{420,750},{370,775},{300,800},{240,830},{180,850},{125,845},{95,800},{90,720},{100,640},{115,560},{120,500},{110,450} };
static const int NCOAST = sizeof COAST / sizeof COAST[0];

struct Road { std::vector<vec3> pts; };
static const float ROADS_PX[][24] = {   // x,y pairs, 0-terminated
    {535,268, 560,250, 585,230, 600,200, 610,170, 640,150, 0},
    {585,230, 590,280, 580,320, 560,360, 530,410, 505,460, 490,520, 470,560, 0},
    {580,320, 610,360, 640,400, 655,425, 0},
    {655,425, 620,470, 590,500, 600,530, 660,540, 720,545, 0},
    {470,560, 420,590, 370,610, 320,640, 270,680, 220,730, 180,765, 0},
    {470,560, 400,500, 330,470, 250,430, 170,400, 130,420, 130,480, 150,560, 190,620, 250,650, 320,640, 0},
    {470,560, 540,600, 620,625, 700,660, 780,700, 840,740, 870,790, 880,850, 0},
    {540,600, 600,650, 640,735, 0},
};

struct World {
    static const int GN = 257; static constexpr float GC = 2.0f, G0 = -256.0f;   // terrain grid: 257x257 vertices, 2 m apart, from -256
    float h[GN * GN], sdg[GN * GN];
    std::vector<Vtx> mesh; std::vector<Box> boxes; std::vector<Lamp> lamps; std::vector<Inter> inters; std::vector<Sound> sounds; Spot spot[SP_COUNT]; std::vector<Spot> wake;
    std::vector<Road> roads; std::vector<std::pair<vec3, float>> pads;   // pads: centre (x, target y, z), radius
    int gateBox = -1, zcardInter = -1, keyInter = -1;   // the landing's moving parts: the gate's collider, the zombie's card
    std::vector<vec3> watchSpots[3];   // where the figure may stand: 0 surface, 1 B1, 2 B4
    // spatial buckets for the boxes
    static const int BN = 64; static constexpr float BC = 8.0f; std::vector<int> bucket[BN * BN]; std::vector<int> farBoxes;
    int bucketOf(float x, float z) const { float ox = x, oz = z; if (x > 5000) { ox = x - LAND_X; oz = z + 60; } else if (x > 1000) { ox = x - 3200; oz = z - 40; } int i = (int)floorf((ox + 256) / BC), j = (int)floorf((oz + 256) / BC); if (i < 0 || j < 0 || i >= BN || j >= BN) return -1; return j * BN + i; }

    // ---------------------------------------------------------------- mesh helpers
    void vtx(vec3 p, vec3 n, u32 c, int m) { Vtx v; v.x = p.x; v.y = p.y; v.z = p.z; v.nx = (i8)(clampf(n.x, -1, 1) * 127); v.ny = (i8)(clampf(n.y, -1, 1) * 127); v.nz = (i8)(clampf(n.z, -1, 1) * 127); v.pad = 0; v.r = (u8)(c >> 16); v.g = (u8)(c >> 8); v.b = (u8)c; v.m = (u8)m; mesh.push_back(v); }
    void tri(vec3 a, vec3 b, vec3 c, u32 col, int m) { vec3 n = norm(cross(b - a, c - a)); vtx(a, n, col, m); vtx(b, n, col, m); vtx(c, n, col, m); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, u32 col, int m) { tri(a, b, c, col, m); tri(a, c, d, col, m); }
    void quadN(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, u32 col, int m) { vtx(a, n, col, m); vtx(b, n, col, m); vtx(c, n, col, m); vtx(a, n, col, m); vtx(c, n, col, m); vtx(d, n, col, m); }
    static vec3 rotY(vec3 l, float yaw) { float c = cosf(yaw), s = sinf(yaw); return V(l.x * c - l.z * s, l.y, l.x * s + l.z * c); }
    void addCollider(vec3 c, vec3 hh, float yaw) { Box b; b.c = c; b.h = hh; b.cs = cosf(yaw); b.sn = sinf(yaw); int id = (int)boxes.size(); boxes.push_back(b);
        float rx = fabsf(hh.x * b.cs) + fabsf(hh.z * b.sn), rz = fabsf(hh.x * b.sn) + fabsf(hh.z * b.cs);
        if (rx > 60 || rz > 60) { farBoxes.push_back(id); return; }
        int seen[64]; int ns = 0;
        for (float x = c.x - rx; x <= c.x + rx + BC; x += BC) for (float z = c.z - rz; z <= c.z + rz + BC; z += BC) { int k = bucketOf(tmin(x, c.x + rx), tmin(z, c.z + rz)); if (k < 0) continue; bool dup = false; for (int q = 0; q < ns; q++) if (seen[q] == k) dup = true; if (dup) continue; if (ns < 64) seen[ns++] = k; bucket[k].push_back(id); } }
    // a box: c centre, hh half sizes, yaw about y. faces: bit 0..5 = -x +x -y +y -z +z
    void box(vec3 c, vec3 hh, float yaw, u32 col, int m, bool solid = true, int faces = 0x3B) {
        vec3 X = rotY(V(1, 0, 0), yaw), Y = V(0, 1, 0), Z = rotY(V(0, 0, 1), yaw);
        auto P = [&](float sx, float sy, float sz) { return c + X * (hh.x * sx) + Y * (hh.y * sy) + Z * (hh.z * sz); };
        if (faces & 1) quadN(P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1), -X, col, m);
        if (faces & 2) quadN(P(1, -1, 1), P(1, -1, -1), P(1, 1, -1), P(1, 1, 1), X, col, m);
        if (faces & 4) quadN(P(-1, -1, -1), P(1, -1, -1), P(1, -1, 1), P(-1, -1, 1), -Y, col, m);
        if (faces & 8) quadN(P(-1, 1, 1), P(1, 1, 1), P(1, 1, -1), P(-1, 1, -1), Y, col, m);
        if (faces & 16) quadN(P(1, -1, -1), P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1), -Z, col, m);
        if (faces & 32) quadN(P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1), Z, col, m);
        if (solid) addCollider(c, hh, yaw);
    }
    // box standing on y0 (bottom at y0)
    void block(float x, float y0, float z, float hx, float hz, float ht, float yaw, u32 col, int m, bool solid = true) { box(V(x, y0 + ht * .5f, z), V(hx, ht * .5f, hz), yaw, col, m, solid); }
    void cyl(vec3 b, float r, float ht, int seg, u32 col, int m, bool solid = true, bool cap = true, float r2 = -1) {
        if (r2 < 0) r2 = r;
        for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; vec3 d0 = V(cosf(a0), 0, sinf(a0)), d1 = V(cosf(a1), 0, sinf(a1));
            vec3 n0 = norm(V(d0.x, (r - r2) / ht, d0.z)), n1 = norm(V(d1.x, (r - r2) / ht, d1.z));
            vtx(b + d0 * r, n0, col, m); vtx(b + d1 * r, n1, col, m); vtx(b + d1 * r2 + V(0, ht, 0), n1, col, m); vtx(b + d0 * r, n0, col, m); vtx(b + d1 * r2 + V(0, ht, 0), n1, col, m); vtx(b + d0 * r2 + V(0, ht, 0), n0, col, m);
            if (cap && r2 > 0) { vtx(b + V(0, ht, 0), V(0, 1, 0), col, m); vtx(b + d1 * r2 + V(0, ht, 0), V(0, 1, 0), col, m); vtx(b + d0 * r2 + V(0, ht, 0), V(0, 1, 0), col, m); } }
        if (solid) addCollider(b + V(0, ht * .5f, 0), V(r * .8f, ht * .5f, r * .8f), 0);
    }
    void dome(vec3 c, float r, int seg, u32 col, int m, bool full = false) {
        int rings = seg / 2; for (int j = 0; j < rings; j++) { float b0 = (full ? -PI / 2 : 0) + j * (full ? PI : PI / 2) / rings, b1 = (full ? -PI / 2 : 0) + (j + 1) * (full ? PI : PI / 2) / rings;
            for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg;
                auto P = [&](float a, float b) { return V(cosf(a) * cosf(b), sinf(b), sinf(a) * cosf(b)); };
                vec3 p00 = P(a0, b0), p10 = P(a1, b0), p11 = P(a1, b1), p01 = P(a0, b1);
                vtx(c + p00 * r, p00, col, m); vtx(c + p10 * r, p10, col, m); vtx(c + p11 * r, p11, col, m); vtx(c + p00 * r, p00, col, m); vtx(c + p11 * r, p11, col, m); vtx(c + p01 * r, p01, col, m); } }
    }
    // 3D letters from the 5x7 font: every lit pixel is a small slab standing proud of the wall by `depth`
    void text3d(vec3 o, vec3 right, vec3 up, const char* s, float px, u32 col, int m, float depth = 0.05f) {
        vec3 n = norm(cross(up, right)) * -1.0f; // out of the wall, toward the reader
        n = norm(cross(right, up)); (void)n;
        vec3 out = norm(cross(right, up)); float x = 0;
        for (const char* p = s; *p; p++, x += 6) { int ch = (u8)*p - 32; if (ch < 0 || ch > 94) continue;
            for (int i = 0; i < 5; i++) { int b = FONT[ch][i]; for (int j = 0; j < 8; j++) if (b >> j & 1) {
                vec3 a = o + right * ((x + i) * px) - up * ((j + 1) * px), cc = a + right * px + up * px;
                vec3 c0 = a + out * depth, c1 = a + right * px + out * depth, c2 = cc + out * depth, c3 = a + up * px + out * depth;
                quadN(c0, c1, c2, c3, out, col, m);
                quadN(a + up * px, c3, c2, cc, up, col, m); quadN(a, a + right * px, c1, c0, -up, col, m); } } }
    }
    static float textWidth(const char* s, float px) { return (strlen(s) * 6 - 1) * px; }

    // ---------------------------------------------------------------- terrain
    float signedCoast(float x, float z) const {   // metres inside the coastline (negative in the sea)
        bool in = false; float best = 1e9f;
        for (int i = 0, j = NCOAST - 1; i < NCOAST; j = i++) {
            float ax = wxOf(COAST[j][0]), az = wzOf(COAST[j][1]), bx = wxOf(COAST[i][0]), bz = wzOf(COAST[i][1]);
            if (((az > z) != (bz > z)) && (x < (bx - ax) * (z - az) / (bz - az) + ax)) in = !in;
            float dx = bx - ax, dz = bz - az, t = clampf(((x - ax) * dx + (z - az) * dz) / (dx * dx + dz * dz), 0, 1), ex = ax + dx * t - x, ez = az + dz * t - z; best = tmin(best, ex * ex + ez * ez);
        }
        return in ? sqrtf(best) : -sqrtf(best);
    }
    static float segDist(float x, float z, float ax, float az, float bx, float bz) { float dx = bx - ax, dz = bz - az, t = clampf(((x - ax) * dx + (z - az) * dz) / tmax(dx * dx + dz * dz, 1e-6f), 0, 1), ex = ax + dx * t - x, ez = az + dz * t - z; return sqrtf(ex * ex + ez * ez); }
    float roadDist(float x, float z) const { float b = 1e9f; for (const Road& r : roads) for (size_t i = 1; i < r.pts.size(); i++) b = tmin(b, segDist(x, z, r.pts[i - 1].x, r.pts[i - 1].z, r.pts[i].x, r.pts[i].z)); return b; }
    float gh(int i, int j) const { i = tmax(0, tmin(GN - 1, i)); j = tmax(0, tmin(GN - 1, j)); return h[j * GN + i]; }
    float height(float x, float z) const {
        float gx = (x - G0) / GC, gz = (z - G0) / GC; if (gx < 0 || gz < 0 || gx >= GN - 1 || gz >= GN - 1) return -12;
        int i = (int)gx, j = (int)gz; float fx = gx - i, fz = gz - j; float a = gh(i, j), b = gh(i + 1, j), c = gh(i, j + 1), d = gh(i + 1, j + 1);
        if (fx + fz <= 1) return a + (b - a) * fx + (c - a) * fz; return d + (c - d) * (1 - fx) + (b - d) * (1 - fz);
    }
    float coastAt(float x, float z) const { float gx = (x - G0) / GC, gz = (z - G0) / GC; int i = (int)clampf(gx, 0, GN - 1), j = (int)clampf(gz, 0, GN - 1); return sdg[j * GN + i]; }
    vec3 normalAt(float x, float z) const { float e = 1.0f; return norm(V(height(x - e, z) - height(x + e, z), 2 * e, height(x, z - e) - height(x, z + e))); }
    float rawHeight(float x, float z, float sd) const {
        if (sd < 0) return -1.2f - clampf(-sd * 0.16f, 0, 10) + (fbm(x * .05f, z * .05f, 9) - .5f) * 1.5f;
        float pz = z / PX_S + 520, south = smooth(640, 740, pz);
        float rise = lerpf(clampf(sd / 28, 0, 1) * 5, clampf(sd / 7, 0, 1) * 7, south);
        float hh = 0.6f + rise;
        struct Hill { float px, py, ht, r; } H[] = { {470,560,13,75}, {230,560,9,55}, {600,670,6,40}, {880,820,10,38}, {650,170,5,45}, {600,300,4,30}, {330,700,5,40} };
        for (const Hill& q : H) { float dx = x - wxOf(q.px), dz = z - wzOf(q.py); hh += q.ht * expf(-(dx * dx + dz * dz) / (q.r * q.r)) * smooth(0, 14, sd); }
        hh += (fbm(x * .03f, z * .03f, 3) - .5f) * 3.0f * smooth(0, 20, sd) + (fbm(x * .15f, z * .15f, 4) - .5f) * 0.8f;
        float beach = tmin(segDist(x, z, wxOf(160), wzOf(352), wxOf(530), wzOf(318)), segDist(x, z, wxOf(718), wzOf(480), wxOf(800), wzOf(605)));
        float bk = 1 - smooth(14, 34, beach); hh = lerpf(hh, 0.35f + sd * 0.07f, bk * (1 - smooth(10, 30, sd)));
        return hh;
    }
    void pad(float px, float py, float r) { pads.push_back(std::make_pair(V(wxOf(px), 0, wzOf(py)), r)); }
    vec3 at(float px, float py) const { float x = wxOf(px), z = wzOf(py); return V(x, height(x, z), z); }

    void buildTerrain() {
        for (int j = 0; j < GN; j++) for (int i = 0; i < GN; i++) { float x = G0 + i * GC, z = G0 + j * GC; float sd = signedCoast(x, z) + (fbm(x * .04f, z * .04f, 1) - .5f) * 9.0f; sdg[j * GN + i] = sd; h[j * GN + i] = rawHeight(x, z, sd); }
        for (auto& p : pads) { float tx = p.first.x, tz = p.first.z, r = p.second; float target = tmax(1.3f, height(tx, tz)); p.first.y = target;
            for (int j = 0; j < GN; j++) for (int i = 0; i < GN; i++) { float x = G0 + i * GC, z = G0 + j * GC, d = sqrtf((x - tx) * (x - tx) + (z - tz) * (z - tz)); if (d > r + 10) continue; float t = 1 - smooth(r, r + 10, d); float& hv = h[j * GN + i]; hv = lerpf(hv, target, t); } }
        for (int j = 0; j < GN; j++) for (int i = 0; i < GN; i++) { float x = G0 + i * GC, z = G0 + j * GC; if (sdg[j * GN + i] > 2 && roadDist(x, z) < 2.5f) h[j * GN + i] -= 0.15f; }
        // mesh: skip cells that are all well under the sea surface
        for (int j = 0; j < GN - 1; j++) for (int i = 0; i < GN - 1; i++) {
            float a = gh(i, j), b = gh(i + 1, j), c = gh(i, j + 1), d = gh(i + 1, j + 1); if (tmax(tmax(a, b), tmax(c, d)) < -1.0f) continue;
            vec3 P[4]; u32 col[4]; int mat = M_GROUND; vec3 N[4];
            for (int k = 0; k < 4; k++) { int ii = i + (k & 1), jj = j + (k >> 1); float x = G0 + ii * GC, z = G0 + jj * GC, y = gh(ii, jj); P[k] = V(x, y, z); N[k] = normalAt(x, z);
                float sd = sdg[jj * GN + ii], rd = roadDist(x, z), n1 = fbm(x * .07f, z * .07f, 7);
                vec3 grass = mix(V(.26f, .30f, .17f), V(.36f, .35f, .21f), n1), sand = V(.60f, .56f, .46f), rock = V(.34f, .31f, .29f), dirt = V(.44f, .28f, .21f), wet = V(.47f, .45f, .39f);
                vec3 cc = grass; float steep = 1 - N[k].y;
                cc = mix(cc, rock, smooth(.25f, .45f, steep));
                float sandK = 1 - smooth(.8f, 2.4f, y); cc = mix(cc, sand, sandK); if (y < 0.1f) cc = mix(sand, wet, smooth(.1f, -1.0f, y));
                if (sd > 1 && rd < 2.2f) cc = mix(cc, dirt, 1 - smooth(1.4f, 2.2f, rd));
                for (auto& p : pads) { float dd = sqrtf((x - p.first.x) * (x - p.first.x) + (z - p.first.z) * (z - p.first.z)); if (dd < p.second * .75f) cc = mix(cc, V(.38f, .37f, .34f), .6f); }
                col[k] = RGBc(cc.x, cc.y, cc.z); }
            vtx(P[0], N[0], col[0], mat); vtx(P[1], N[1], col[1], mat); vtx(P[3], N[3], col[3], mat); vtx(P[0], N[0], col[0], mat); vtx(P[3], N[3], col[3], mat); vtx(P[2], N[2], col[2], mat);
        }
        // the sea: a tessellated sheet so the swell can move it, lighter over the reef
        const int SN = 72; const float S0 = -440, SC = 880.0f / SN;
        for (int j = 0; j < SN; j++) for (int i = 0; i < SN; i++) { vec3 P[4]; u32 c[4]; for (int k = 0; k < 4; k++) { float x = S0 + (i + (k & 1)) * SC, z = S0 + (j + (k >> 1)) * SC; P[k] = V(x, 0, z); float dep = -height(x, z); float sh = 1 - smooth(1.0f, 9.0f, dep); vec3 cc = mix(V(.11f, .15f, .15f), V(.22f, .30f, .27f), sh); c[k] = RGBc(cc.x, cc.y, cc.z); }
            vtx(P[0], V(0, 1, 0), c[0], M_SEA); vtx(P[1], V(0, 1, 0), c[1], M_SEA); vtx(P[3], V(0, 1, 0), c[3], M_SEA); vtx(P[0], V(0, 1, 0), c[0], M_SEA); vtx(P[3], V(0, 1, 0), c[3], M_SEA); vtx(P[2], V(0, 1, 0), c[2], M_SEA); }
    }

    // ---------------------------------------------------------------- props
    void palm(vec3 b, u32 seed) {
        u32 s = seed; float lean = rnd01(s) * 0.5f + 0.1f, ly = rnd01(s) * 2 * PI, ht = 6 + rnd01(s) * 5; vec3 d = V(sinf(ly) * lean, 1, cosf(ly) * lean); vec3 p = b; int segs = 5; u32 tc = RGBc(.30f, .26f, .21f);
        for (int i = 0; i < segs; i++) { float t = (i + 1) / (float)segs; vec3 q = b + V(d.x * ht * t * t, ht * t, d.z * ht * t * t); vec3 dir = q - p; float r0 = .22f - .05f * i / (float)segs;
            for (int k = 0; k < 5; k++) { float a0 = k * 2 * PI / 5, a1 = (k + 1) * 2 * PI / 5; vec3 o0 = V(cosf(a0), 0, sinf(a0)) * r0, o1 = V(cosf(a1), 0, sinf(a1)) * r0; quad(p + o0, p + o1, q + o1 * .9f, q + o0 * .9f, tc, M_MATTE); } p = q; }
        int nf = 7; u32 fc = RGBc(.13f + rnd01(s) * .05f, .20f + rnd01(s) * .05f, .10f);
        for (int f = 0; f < nf; f++) { float a = f * 2 * PI / nf + rnd01(s) * .4f; vec3 dir = V(cosf(a), 0, sinf(a)); vec3 side = V(-dir.z, 0, dir.x); float L = 3.2f + rnd01(s) * 1.2f;
            vec3 q0 = p, q1 = p + dir * (L * .45f) + V(0, .5f, 0), q2 = p + dir * L + V(0, -1.6f, 0);
            tri(q0, q1 + side * .8f, q1 - side * .8f, fc, M_LEAF); tri(q1 + side * .8f, q2, q1 - side * .8f, fc, M_LEAF); }
        addCollider(b + V(0, 2, 0), V(.25f, 2, .25f), 0);
    }
    void shrub(vec3 b, u32 seed) {
        u32 s = seed; float r = .7f + rnd01(s) * 1.0f, ht = .5f + rnd01(s) * .9f; u32 c = RGBc(.18f + rnd01(s) * .08f, .22f + rnd01(s) * .06f, .12f); vec3 top = b + V(0, ht, 0); int n = 6;
        for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n + rnd01(s) * .3f, a1 = (i + 1) * 2 * PI / n; vec3 p0 = b + V(cosf(a0) * r, -.1f, sinf(a0) * r), p1 = b + V(cosf(a1) * r, -.1f, sinf(a1) * r); vec3 m = (p0 + p1) * .5f + V(0, ht * .55f, 0) + V(cosf(a0 + .5f), 0, sinf(a0 + .5f)) * (r * .25f);
            tri(p0, m, p1, c, M_LEAF); tri(m, top, p1, c, M_LEAF); tri(p0, top, m, c, M_LEAF); }
    }
    void rock(vec3 b, float r, u32 seed) {
        u32 s = seed; float yaw = rnd01(s) * 6; vec3 hh = V(r * (.7f + rnd01(s) * .6f), r * (.4f + rnd01(s) * .5f), r * (.7f + rnd01(s) * .6f)); float g = .30f + rnd01(s) * .08f;
        box(b + V(0, hh.y * .6f, 0), hh, yaw, RGBc(g, g * .95f, g * .9f), M_MATTE, r > .7f, 0x3B);
        box(b + V(hh.x * .4f, hh.y * 1.2f, 0), hh * .6f, yaw + .7f, RGBc(g * .9f, g * .87f, g * .82f), M_MATTE, false, 0x3B);
    }
    void lampPost(vec3 b, float yaw, int group) {
        block(b.x, b.y, b.z, .08f, .08f, 5.5f, 0, RGBc(.25f, .25f, .25f), M_METAL); vec3 arm = b + rotY(V(1.0f, 0, 0), yaw) + V(0, 5.4f, 0);
        box(arm, V(.6f, .06f, .12f), yaw, RGBc(.25f, .25f, .25f), M_METAL, false); box(arm + V(0, -.12f, 0) + rotY(V(.4f, 0, 0), yaw), V(.22f, .06f, .14f), yaw, RGBc(1, .62f, .3f), M_GLOW, false);
        Lamp L = { arm + V(0, -.5f, 0) + rotY(V(.4f, 0, 0), yaw), 14, V(1.0f, .55f, .22f) * .9f, group, (float)lamps.size() * 1.7f }; lamps.push_back(L);
    }
    void fence(vec3 a, vec3 b, float ht) {
        vec3 d = b - a; float L = len2(d); int n = (int)(L / 3) + 1; u32 c = RGBc(.33f, .34f, .33f); float yaw = atan2f(d.z, d.x);
        for (int i = 0; i <= n; i++) { vec3 p = a + d * (i / (float)n); p.y = height(p.x, p.z); block(p.x, p.y - .3f, p.z, .05f, .05f, ht + .3f, 0, c, M_METAL, false); }
        vec3 m = (a + b) * .5f; m.y = tmax(height(a.x, a.z), height(b.x, b.z));
        box(m + V(0, ht, 0), V(L * .5f, .03f, .03f), yaw, c, M_METAL, false); box(m + V(0, ht * .5f, 0), V(L * .5f, .03f, .03f), yaw, c, M_METAL, false);
        // the chain link itself: a thin wall you cannot see through well, so it's a dim grey slab that stops you
        box(m + V(0, ht * .5f, 0), V(L * .5f, ht * .5f, .015f), yaw, RGBc(.40f, .41f, .40f), M_FENCE, true, 0x30);
    }
    // a hollow room: floor y0, walls of thickness .3, doors = list of (side 0..3, offset along wall, width). side 0 -z, 1 +x, 2 +z, 3 -x (local)
    struct Door { int side; float off, w; };
    void room(vec3 c, float hx, float hz, float ht, float yaw, u32 wc, u32 fc, int wm, std::initializer_list<Door> doors, bool roof = true, float doorH = 2.4f) {
        float t = .3f; auto P = [&](float lx, float ly, float lz) { return c + rotY(V(lx, ly, lz), yaw); };
        box(P(0, -.25f, 0), V(hx, .25f, hz), yaw, fc, M_TILE, true, 0x3F);
        if (roof) box(P(0, ht + .25f, 0), V(hx + .4f, .25f, hz + .4f), yaw, wc, wm, true, 0x3F);
        for (int side = 0; side < 4; side++) {
            float L = (side & 1) ? hz : hx; // half length along the wall
            std::vector<std::pair<float, float>> gaps; for (const Door& d : doors) if (d.side == side) gaps.push_back(std::make_pair(d.off - d.w * .5f, d.off + d.w * .5f)); std::sort(gaps.begin(), gaps.end());
            auto seg = [&](float a, float b, float y0, float y1) { if (b - a < .01f || y1 - y0 < .01f) return; float m = (a + b) * .5f, hl = (b - a) * .5f; vec3 lc, lh;
                if (side == 0) { lc = V(m, (y0 + y1) * .5f, -hz + t * .5f); lh = V(hl, (y1 - y0) * .5f, t * .5f); } else if (side == 2) { lc = V(m, (y0 + y1) * .5f, hz - t * .5f); lh = V(hl, (y1 - y0) * .5f, t * .5f); }
                else if (side == 1) { lc = V(hx - t * .5f, (y0 + y1) * .5f, m); lh = V(t * .5f, (y1 - y0) * .5f, hl); } else { lc = V(-hx + t * .5f, (y0 + y1) * .5f, m); lh = V(t * .5f, (y1 - y0) * .5f, hl); }
                box(P(lc.x, lc.y, lc.z), lh, yaw, wc, wm, true, 0x3F); };
            float cur = -L; for (auto& g : gaps) { seg(cur, g.first, 0, ht); seg(g.first, g.second, doorH, ht); cur = g.second; } seg(cur, L, 0, ht);
        }
    }
    void note(vec3 p, int id) { box(p + V(0, .01f, 0), V(.11f, .01f, .15f), (float)id, RGBc(.85f, .83f, .74f), M_MATTE, false, 0x3F); Inter I = { p, 1.6f, I_NOTE, id, 0, "read" }; inters.push_back(I); }
    void crt(vec3 p, float yaw, u32 sc, float s = 1) { box(p, V(.3f * s, .25f * s, .28f * s), yaw, RGBc(.30f, .28f, .24f), M_MATTE, false); vec3 f = p + rotY(V(0, 0, -.285f * s), yaw); box(f, V(.22f * s, .17f * s, .01f), yaw, sc, M_CRT, false, 0x3F); }
    void lattice(vec3 b, float ht, float w, bool beacon) {
        u32 c = RGBc(.36f, .30f, .26f); int lv = (int)(ht / 4);
        for (int k = 0; k < 4; k++) { float sx = (k & 1) ? 1 : -1, sz = (k & 2) ? 1 : -1; vec3 p0 = b + V(sx * w, 0, sz * w), p1 = b + V(sx * w * .25f, ht, sz * w * .25f);
            vec3 d = p1 - p0; for (int i = 0; i < 4; i++) { vec3 o = (i & 1) ? V(.07f, 0, 0) : V(0, 0, .07f); if (i & 2) o = o * -1.0f; quad(p0, p0 + o, p1 + o, p1, c, M_RUST); } (void)d; }
        for (int l = 1; l <= lv; l++) { float t = l / (float)(lv + 1), ww = w * (1 - .75f * t); float y = b.y + ht * t; box(V(b.x, y, b.z - ww), V(ww, .05f, .05f), 0, c, M_RUST, false); box(V(b.x, y, b.z + ww), V(ww, .05f, .05f), 0, c, M_RUST, false); box(V(b.x - ww, y, b.z), V(.05f, .05f, ww), 0, c, M_RUST, false); box(V(b.x + ww, y, b.z), V(.05f, .05f, ww), 0, c, M_RUST, false); }
        addCollider(b + V(0, ht * .5f, 0), V(w * .6f, ht * .5f, w * .6f), 0);
        if (beacon) { box(b + V(0, ht + .3f, 0), V(.25f, .25f, .25f), 0, RGBc(1, .1f, .05f), M_BLINK, false, 0x3F); Lamp L = { b + V(0, ht + .3f, 0), 18, V(1, .08f, .04f), LG_BLINK, 0 }; lamps.push_back(L); }
    }

    // ---------------------------------------------------------------- the island's buildings
    void buildSurface() {
        const u32 CONC = RGBc(.58f, .56f, .52f), CONC2 = RGBc(.48f, .47f, .44f), DARK = RGBc(.20f, .20f, .20f), FLOOR = RGBc(.42f, .41f, .38f), METAL = RGBc(.42f, .44f, .45f), RUST = RGBc(.40f, .33f, .27f);
        // --- the dock, where the boat left you
        { vec3 s = at(535, 268), e = V(wxOf(497), 0, wzOf(243)); vec3 d = e - s; float L = len2(d), yaw = atan2f(d.z, d.x); vec3 m = (s + e) * .5f; m.y = 1.3f;
            box(m, V(L * .5f + 2, .15f, 1.6f), yaw, RGBc(.36f, .30f, .24f), M_MATTE, true, 0x3F);
            for (int i = 0; i <= 8; i++) { vec3 p = s + d * (i / 8.0f); for (int k = -1; k <= 1; k += 2) { vec3 q = p + rotY(V(0, 0, 1.5f * k), yaw); cyl(V(q.x, -4, q.z), .14f, 5.3f, 6, RGBc(.24f, .2f, .17f), M_MATTE, false); } }
            vec3 end = e + rotY(V(1.6f, 0, 0), yaw); spot[SP_START].pos = V(end.x, 1.45f, end.z); spot[SP_START].yaw = yawOf(s - e);
            // the boat that brought you, tied up and dark
            vec3 bp = e + rotY(V(-3.0f, 0, 3.6f), yaw); bp.y = .2f; float by = yaw; u32 hc = RGBc(.62f, .60f, .55f);
            auto H = [&](float lx, float ly, float lz) { return bp + rotY(V(lx, ly, lz), by); };
            quad(H(-4, 1, -1.3f), H(3, 1, -1.3f), H(3, -.4f, -1.0f), H(-4, -.4f, -1.0f), hc, M_MATTE); quad(H(-4, 1, 1.3f), H(3, 1, 1.3f), H(3, -.4f, 1.0f), H(-4, -.4f, 1.0f), hc, M_MATTE);
            tri(H(3, 1, -1.3f), H(5, 1.2f, 0), H(3, 1, 1.3f), hc, M_MATTE); tri(H(3, 1, -1.3f), H(5, 1.2f, 0), H(3, -.4f, -1.0f), hc, M_MATTE); tri(H(3, 1, 1.3f), H(5, 1.2f, 0), H(3, -.4f, 1.0f), hc, M_MATTE);
            quad(H(-4, .7f, -1.2f), H(3, .7f, -1.2f), H(3, .7f, 1.2f), H(-4, .7f, 1.2f), RGBc(.3f, .28f, .25f), M_MATTE); quad(H(-4, 1, -1.3f), H(-4, 1, 1.3f), H(-4, -.4f, 1.0f), H(-4, -.4f, -1.0f), hc, M_MATTE);
            box(H(-1.5f, 1.5f, 0), V(1.0f, .8f, 1.0f), by, RGBc(.55f, .54f, .5f), M_MATTE, false); box(H(-.48f, 1.7f, 0), V(.02f, .35f, .8f), by, RGBc(.08f, .1f, .1f), M_GLASS, false, 0x3F);
            addCollider(H(0, .5f, 0), V(4.5f, 1.0f, 1.3f), by);
            // customs shed at the foot of the pier
            vec3 c = at(552, 280); room(c, 2.6f, 2.0f, 2.7f, yaw, CONC, FLOOR, M_CONC, { {0, 0, 1.1f} });
            box(c + rotY(V(1.2f, .45f, 1.0f), yaw), V(.9f, .45f, .4f), yaw, DARK, M_MATTE); note(c + rotY(V(1.2f, .92f, 1.0f), yaw), 0);
            Lamp Ls = { c + V(0, 2.3f, 0), 6, V(.9f, .85f, .7f) * .6f, LG_FLICKER, 3.1f }; lamps.push_back(Ls); box(c + V(0, 2.62f, 0), V(.2f, .04f, .2f), 0, RGBc(1, .95f, .8f), M_GLOW, false);
        }
        // --- LAB 1 / administration: a raw concrete slab on pilotis, top storey cantilevered over the cliff
        { vec3 c = at(650, 150); float yaw = .32f; auto P = [&](float lx, float ly, float lz) { return c + rotY(V(lx, ly, lz), yaw); };
            box(P(-13, 4, 0), V(7, 4, 9), yaw, CONC, M_CONC); box(P(13, 4, 0), V(7, 4, 9), yaw, CONC, M_CONC);
            room(P(0, 0, 0), 6, 9, 4, yaw, CONC2, RGBc(.36f, .35f, .33f), M_CONC, { {2, 0, 2.2f}, {0, 3, 1.4f} }, false);
            box(P(0, 6, 0), V(6.3f, 2, 9), yaw, CONC, M_CONC);
            box(P(0, 9.5f, 0), V(23, 1.5f, 11), yaw, CONC, M_CONC);
            for (int i = -5; i <= 5; i++) box(P(i * 4.2f, 9.5f, -11.05f), V(.25f, 1.5f, .1f), yaw, CONC2, M_CONC, false), box(P(i * 4.2f, 9.5f, 11.05f), V(.25f, 1.5f, .1f), yaw, CONC2, M_CONC, false);
            box(P(0, 9.6f, 11.12f), V(21, .5f, .03f), yaw, RGBc(.07f, .08f, .09f), M_GLASS, false, 0x3F); box(P(0, 9.6f, -11.12f), V(21, .5f, .03f), yaw, RGBc(.07f, .08f, .09f), M_GLASS, false, 0x3F);
            for (int i = -2; i <= 2; i++) { vec3 b = P(i * 9.f, 11, 0); block(b.x, b.y, b.z, 1.2f, 1.2f, 1.6f, yaw, CONC2, M_CONC); }
            lattice(P(-16, 11, -4), 14, 1.2f, true); { vec3 dp = P(10, 11, 3); cyl(dp, .15f, 2.5f, 6, METAL, M_METAL, false); dome(dp + V(0, 3.2f, 0), 1.4f, 10, RGBc(.7f, .7f, .68f), M_METAL); }
            text3d(P(-5.6f, 8.0f, 9.06f), rotY(V(1, 0, 0), yaw), V(0, 1, 0), "LAB 1", .26f, RGBc(.2f, .2f, .19f), M_MATTE, .06f);
            // lobby inside: director's desk with the card, a terminal, a note
            box(P(0, .45f, -3.5f), V(2.2f, .45f, .8f), yaw, RGBc(.28f, .22f, .17f), M_MATTE); crt(P(-1.2f, 1.15f, -3.6f), yaw + PI, RGBc(.4f, .9f, .5f));
            Inter card = { P(.9f, .95f, -3.5f), 1.6f, I_CARD, 0, 0, "take the keycard" }; inters.push_back(card); box(P(.9f, .91f, -3.5f), V(.09f, .005f, .055f), yaw, RGBc(.85f, .2f, .12f), M_MATTE, false, 0x3F);
            note(P(-4.5f, .91f, 5.5f), 1); box(P(-4.5f, .45f, 5.5f), V(1, .45f, .6f), yaw, DARK, M_MATTE);
            for (int i = 0; i < 4; i++) box(P(4.6f, .5f + i * .9f, 0), V(1, .05f, 3), yaw, RGBc(.3f, .28f, .25f), M_MATTE, i == 0);
            Lamp L = { P(0, 3.6f, 0), 9, V(.75f, .8f, .9f) * .7f, LG_FLICKER, 7.3f }; lamps.push_back(L); box(P(0, 3.95f, 0), V(1.2f, .04f, .15f), yaw, RGBc(.85f, .9f, 1), M_GLOW, false);
            Lamp L2 = { P(0, 3, 13), 10, V(.8f, .85f, .95f) * .7f, LG_ALWAYS, 0 }; lamps.push_back(L2); box(P(0, 4.1f, 9.4f), V(.3f, .1f, .2f), yaw, RGBc(.9f, .95f, 1), M_GLOW, false);
            // cooling pond where the pool was: black water behind a concrete lip
            vec3 pc = at(668, 218); float py = yaw + .1f; auto Q = [&](float lx, float ly, float lz) { return pc + rotY(V(lx, ly, lz), py); };
            box(Q(0, .3f, -4.2f), V(9, .5f, .3f), py, CONC2, M_CONC); box(Q(0, .3f, 4.2f), V(9, .5f, .3f), py, CONC2, M_CONC); box(Q(-9, .3f, 0), V(.3f, .5f, 4.2f), py, CONC2, M_CONC); box(Q(9, .3f, 0), V(.3f, .5f, 4.2f), py, CONC2, M_CONC);
            quadN(Q(-8.7f, .05f, -3.9f), Q(8.7f, .05f, -3.9f), Q(8.7f, .05f, 3.9f), Q(-8.7f, .05f, 3.9f), V(0, 1, 0), RGBc(.06f, .09f, .08f), M_SEA); addCollider(Q(0, 0, 0), V(8.7f, .6f, 3.9f), py);
            for (int i = 0; i < 3; i++) { vec3 tp = Q(-6 + i * 6, 0, -6.5f); cyl(tp, 1.3f, 3.5f, 10, METAL, M_METAL); }
            // gatehouse and the barrier on the road in
            vec3 g = at(600, 205); block(g.x, g.y, g.z, 1.6f, 1.4f, 2.6f, .2f, CONC, M_CONC); box(g + V(0, 2.75f, 0), V(1.9f, .15f, 1.7f), .2f, CONC2, M_CONC);
            box(g + rotY(V(4.0f, 1.0f, 0), .2f), V(3.5f, .06f, .06f), .2f, RGBc(.8f, .15f, .1f), M_STRIPE, false);
            vec3 r = at(622, 168); block(r.x, r.y, r.z, 3, 2.5f, 3.2f, yaw, CONC2, M_CONC); vec3 pp = at(600, 236); block(pp.x, pp.y, pp.z, 2, 2, 2.4f, yaw, CONC, M_CONC);
            lampPost(at(605, 190), 0, LG_ALWAYS); lampPost(at(626, 128), PI, LG_FLICKER); lampPost(at(690, 190), PI * .5f, LG_ALWAYS);
            Spot w = { P(0, .2f, 13), yaw + PI }; wake.push_back(w);
        }
        // --- the hangar: corrugated shed on the neck, big door facing the road
        { vec3 c = at(540, 338); float yaw = .67f; auto P = [&](float lx, float ly, float lz) { return c + rotY(V(lx, ly, lz), yaw); };
            room(c, 9, 21, 8, yaw, RGBc(.45f, .46f, .44f), RGBc(.35f, .34f, .31f), M_METAL, { {2, 0, 9.0f}, {0, -5, 1.2f} }, true, 7.0f);
            for (int i = -4; i <= 4; i++) box(P(0, 8.6f, i * 4.6f), V(9.3f, .2f, .15f), yaw, RUST, M_RUST, false);
            for (int i = 0; i < 6; i++) { float lx = -6 + (i % 2) * 2.4f, lz = -15 + (i / 2) * 2.6f; block(P(lx, 0, lz).x, c.y, P(lx, 0, lz).z, 1.1f, 1.1f, 2.2f - (i % 3) * .5f, yaw + i * .1f, RGBc(.36f, .32f, .22f), M_MATTE); }
            box(P(4.5f, .8f, 4), V(1.0f, .8f, 1.8f), yaw, RGBc(.8f, .6f, .1f), M_MATTE); box(P(4.5f, 1.9f, 3.4f), V(.9f, .3f, .9f), yaw, RGBc(.15f, .15f, .15f), M_MATTE, false);
            for (int k = 0; k < 8; k++) { vec3 b = P(-5.5f, 0, 6 + k * 1.6f); box(b + V(0, .4f, 0), V(.45f, .06f, .95f), yaw, RGBc(.32f, .35f, .28f), M_MATTE, false); block(b.x, b.y, b.z, .4f, .9f, .4f, yaw, RGBc(.25f, .25f, .23f), M_METAL, true); }
            note(P(-5.5f, .5f, 15.6f), 3);
            Lamp L = { P(0, 7, 0), 16, V(.85f, .9f, 1.0f) * .55f, LG_FLICKER, 11 }; lamps.push_back(L); box(P(0, 7.6f, 0), V(.5f, .1f, .5f), yaw, RGBc(.9f, .95f, 1), M_GLOW, false);
            text3d(P(-4, 7.8f, 21.06f), rotY(V(1, 0, 0), yaw), V(0, 1, 0), "HANGAR 2", .2f, RGBc(.2f, .2f, .2f), M_MATTE, .05f);
            // workshops and fuel
            vec3 w1 = at(630, 308); block(w1.x, w1.y, w1.z, 4, 3, 3.5f, .4f, CONC2, M_CONC); vec3 w2 = at(616, 336); block(w2.x, w2.y, w2.z, 3, 4, 3.0f, .4f, CONC, M_CONC); vec3 w3 = at(611, 360); block(w3.x, w3.y, w3.z, 3.5f, 2.5f, 3.2f, .2f, CONC2, M_CONC);
            vec3 f1 = at(628, 386), f2 = at(642, 396); cyl(f1, 3, 5, 14, RGBc(.62f, .62f, .6f), M_METAL); cyl(f2, 3, 5, 14, RGBc(.60f, .60f, .58f), M_METAL);
            box(f1 + V(0, 5.05f, 0), V(.6f, .05f, .6f), 0, RUST, M_RUST, false); box(f2 + V(0, 5.05f, 0), V(.6f, .05f, .6f), 0, RUST, M_RUST, false);
            vec3 s1 = at(492, 362), s2 = at(503, 384), s3 = at(450, 437); block(s1.x, s1.y, s1.z, 2, 2.6f, 2.4f, .7f, RUST, M_RUST); block(s2.x, s2.y, s2.z, 2.4f, 2, 2.4f, .7f, RUST, M_RUST); block(s3.x, s3.y, s3.z, 1.5f, 1.5f, 2.0f, .3f, CONC2, M_CONC);
            lampPost(at(585, 280), PI, LG_ALWAYS); lampPost(at(567, 345), 0, LG_FLICKER); lampPost(at(540, 400), PI, LG_ALWAYS);
            Spot w = { P(0, .2f, 26), yaw + PI }; wake.push_back(w);
        }
        // --- helipad: concrete square with a painted H and four green edge lights
        { vec3 c = at(656, 428); box(c + V(0, .1f, 0), V(8, .25f, 8), 0, RGBc(.45f, .45f, .43f), M_CONC);
            text3d(c + V(-.5f * textWidth("H", 1.2f) * 1, .36f, -4.2f), V(1, 0, 0), V(0, 0, -1), "H", 1.2f, RGBc(.8f, .72f, .25f), M_MATTE, .01f);
            for (int k = 0; k < 4; k++) { vec3 p = c + V((k & 1) ? 7.6f : -7.6f, .45f, (k & 2) ? 7.6f : -7.6f); box(p, V(.12f, .1f, .12f), 0, RGBc(.3f, 1, .4f), M_GLOW, false); Lamp L = { p + V(0, .3f, 0), 5, V(.2f, .9f, .3f) * .6f, LG_ALWAYS, 0 }; lamps.push_back(L); }
            vec3 ws = c + V(10, 0, -6); block(ws.x, ws.y, ws.z, .06f, .06f, 5, 0, METAL, M_METAL); cyl(ws + V(.1f, 4.4f, 0), .35f, 1.6f, 8, RGBc(.9f, .4f, .1f), M_STRIPE, false, false, .15f);
            Spot w = { c + V(0, .4f, 0), 0 }; wake.push_back(w);
        }
        // --- radio shack and its mast
        { vec3 c = at(494, 470); float yaw = -.2f; auto P = [&](float lx, float ly, float lz) { return c + rotY(V(lx, ly, lz), yaw); };
            room(c, 3.5f, 2.8f, 2.8f, yaw, CONC, FLOOR, M_CONC, { {2, -1.5f, 1.1f} });
            box(P(0, .45f, -2.0f), V(2.4f, .45f, .5f), yaw, DARK, M_MATTE); for (int i = 0; i < 3; i++) box(P(-1.6f + i * 1.0f, 1.25f, -2.15f), V(.4f, .32f, .3f), yaw, RGBc(.30f, .30f, .27f), M_METAL, false);
            box(P(-1.6f, 1.25f, -1.84f), V(.12f, .08f, .01f), yaw, RGBc(1, .6f, .2f), M_GLOW, false, 0x3F);
            Inter R = { P(-.6f, 1.1f, -1.9f), 1.6f, I_RADIO, 0, 0, "listen" }; inters.push_back(R); note(P(1.6f, .91f, -2.0f), 2);
            Sound s = { P(0, 1, 0), 3, 4 }; sounds.push_back(s);
            Lamp L = { P(0, 2.4f, 0), 6, V(1, .6f, .3f) * .5f, LG_ALWAYS, 0 }; lamps.push_back(L);
            lattice(P(7, 0, 0), 34, 1.6f, true);
        }
        // --- the water tank on the hill where the white rotunda was
        { vec3 c = at(488, 568); cyl(c, 5.5f, 7, 18, RGBc(.55f, .55f, .52f), M_CONC); cyl(c + V(0, 7, 0), 5.7f, 1.5f, 18, RGBc(.42f, .42f, .4f), M_METAL, false, true, .6f);
            for (int i = 0; i < 9; i++) box(c + V(5.6f, .4f + i * .75f, 0), V(.05f, .03f, .3f), 0, RUST, M_RUST, false);
            text3d(c + V(-2.7f, 5.2f, -5.56f), V(1, 0, 0), V(0, 1, 0), "W-2", .3f, RGBc(.25f, .25f, .24f), M_MATTE, .05f);
            Spot w = { c + V(-8, .2f, 0), PI * .5f }; wake.push_back(w); }
        // --- transformer yard where the tennis court was. TY-3, the manhole, sits behind the last transformer
        { vec3 c = at(365, 596); float yaw = -.12f; auto P = [&](float lx, float ly, float lz) { return c + rotY(V(lx, ly, lz), yaw); };
            box(P(0, .05f, 0), V(15, .2f, 8), yaw, RGBc(.40f, .40f, .38f), M_CONC);
            vec3 F[4] = { P(-15, 0, -8), P(15, 0, -8), P(15, 0, 8), P(-15, 0, 8) };
            fence(F[0], F[1], 2.6f); fence(F[1], F[2], 2.6f); fence(F[3], P(-3, 0, 8), 2.6f); fence(P(3, 0, 8), F[2], 2.6f); fence(F[3], F[0], 2.6f);
            for (int i = 0; i < 3; i++) { vec3 b = P(-9 + i * 7.f, .25f, -2); box(b + V(0, 1.4f, 0), V(1.6f, 1.4f, 1.2f), yaw, RGBc(.34f, .38f, .34f), M_METAL);
                for (int f = -3; f <= 3; f++) box(b + rotY(V(f * .45f, 1.3f, 1.35f), yaw), V(.05f, 1.1f, .15f), yaw, RGBc(.30f, .34f, .30f), M_METAL, false);
                for (int k = -1; k <= 1; k++) { vec3 ins = b + rotY(V(k * .9f, 2.8f, 0), yaw); cyl(ins, .12f, .7f, 6, RGBc(.55f, .35f, .25f), M_MATTE, false); }
                Sound s = { b + V(0, 1.5f, 0), 0, 6 }; sounds.push_back(s); }
            vec3 hp = P(11.5f, .27f, 4.5f); cyl(hp, .55f, .04f, 12, RGBc(.16f, .16f, .15f), M_METAL, false); box(hp + V(0, .05f, 0), V(.35f, .02f, .04f), .4f, RGBc(.12f, .12f, .12f), M_METAL, false);
            Inter H = { hp + V(0, .2f, 0), 1.7f, I_LADDER, SP_HATCH_BOT, 0, "pry the manhole open" }; inters.push_back(H);
            spot[SP_HATCH_TOP].pos = hp + rotY(V(-1.4f, .2f, 0), yaw); spot[SP_HATCH_TOP].yaw = yaw + PI * .5f;
            box(P(13.0f, 1.3f, 7.0f), V(.4f, .3f, .03f), yaw, RGBc(.8f, .78f, .7f), M_MATTE, false, 0x3F); note(P(13.6f, .3f, 6.2f), 4);
            lattice(P(-19, 0, 0), 18, 1.8f, false); lattice(P(19, 0, 0), 18, 1.8f, false);
            Lamp L = { P(0, 5, 0), 12, V(.85f, .9f, 1) * .45f, LG_FLICKER, 5 }; lamps.push_back(L);
            Spot w = { P(0, .3f, 11), yaw + PI }; wake.push_back(w);
        }
        // --- west: pumphouse, the settling tank where the pool was, and a silo
        { vec3 c = at(152, 398); float yaw = -.6f; auto P = [&](float lx, float ly, float lz) { return c + rotY(V(lx, ly, lz), yaw); };
            room(c, 4, 3, 3.2f, yaw, CONC, FLOOR, M_CONC, { {1, 0, 1.2f} });
            cyl(P(-1.5f, 0, -1), .6f, 1.4f, 10, METAL, M_METAL); cyl(P(1, 0, -1.2f), .45f, 2.5f, 8, RUST, M_RUST); box(P(0, 1.8f, -1.1f), V(2.4f, .12f, .12f), yaw, RUST, M_RUST, false);
            note(P(2.2f, .91f, 1.6f), 5); box(P(2.2f, .45f, 1.6f), V(.8f, .45f, .6f), yaw, DARK, M_MATTE);
            Lamp L = { P(0, 2.8f, 0), 6, V(.9f, .85f, .7f) * .5f, LG_FLICKER, 13 }; lamps.push_back(L);
            vec3 t = at(122, 400); float ty = yaw; auto Q = [&](float lx, float ly, float lz) { return t + rotY(V(lx, ly, lz), ty); };
            box(Q(0, .2f, -3.2f), V(7, .6f, .3f), ty, CONC2, M_CONC); box(Q(0, .2f, 3.2f), V(7, .6f, .3f), ty, CONC2, M_CONC); box(Q(-7, .2f, 0), V(.3f, .6f, 3.2f), ty, CONC2, M_CONC); box(Q(7, .2f, 0), V(.3f, .6f, 3.2f), ty, CONC2, M_CONC);
            quadN(Q(-6.7f, -.1f, -2.9f), Q(6.7f, -.1f, -2.9f), Q(6.7f, -.1f, 2.9f), Q(-6.7f, -.1f, 2.9f), V(0, 1, 0), RGBc(.14f, .2f, .12f), M_SEA); addCollider(Q(0, 0, 0), V(6.7f, .8f, 2.9f), ty);
            vec3 s = at(130, 492); cyl(s, 3.5f, 11, 16, RGBc(.5f, .5f, .48f), M_CONC); cyl(s + V(0, 11, 0), 3.6f, 1.2f, 16, RUST, M_RUST, false, true, .3f);
            lampPost(at(170, 420), 0, LG_FLICKER);
            Spot w = { P(6, .2f, 0), yaw - PI * .5f }; wake.push_back(w);
        }
        // --- the observatory: a squat blockhouse under a radome. The service lift goes down to B1 (needs a card)
        { vec3 c = at(178, 770); float yaw = .25f; auto P = [&](float lx, float ly, float lz) { return c + rotY(V(lx, ly, lz), yaw); };
            room(c, 5, 5, 4.5f, yaw, RGBc(.62f, .60f, .56f), RGBc(.35f, .34f, .32f), M_CONC, { {0, 0, 1.4f} });
            for (int i = -2; i <= 2; i++) box(P(i * 2.2f, 2.25f, -5.15f), V(.25f, 2.25f, .15f), yaw, CONC2, M_CONC, false);
            dome(P(0, 4.75f, 0), 4.8f, 16, RGBc(.80f, .80f, .76f), M_METAL); cyl(P(0, 4.75f, 0), 5.2f, .3f, 16, CONC2, M_CONC, false);
            box(P(0, .02f, 2), V(1.6f, .03f, 1.6f), yaw, RGBc(.2f, .2f, .2f), M_STRIPE, false); for (int k = 0; k < 4; k++) { float sx = (k & 1) ? 1.6f : -1.6f, sz = (k & 2) ? 3.6f : .4f; box(P(sx, 2.2f, sz), V(.06f, 2.2f, .06f), yaw, METAL, M_METAL, false); }
            box(P(2.2f, 1.1f, 2), V(.2f, .3f, .2f), yaw, DARK, M_MATTE, false); box(P(2.0f, 1.15f, 2), V(.01f, .08f, .08f), yaw, RGBc(1, .15f, .05f), M_BLINK, false, 0x3F);
            Inter E = { P(2.0f, 1.1f, 2), 1.7f, I_ELEV, SP_OBS_BOT, REQ_CARD, "call the service lift" }; inters.push_back(E);
            spot[SP_OBS_TOP].pos = P(0, .1f, -.5f); spot[SP_OBS_TOP].yaw = yaw + PI;
            note(P(-3.8f, .91f, 3.6f), 6); box(P(-3.8f, .45f, 3.6f), V(.9f, .45f, .6f), yaw, DARK, M_MATTE); crt(P(-3.2f, 1.2f, 3.9f), yaw, RGBc(.5f, .7f, 1));
            Lamp L = { P(0, 4, 0), 8, V(.8f, .85f, 1) * .4f, LG_FLICKER, 17 }; lamps.push_back(L);
            Spot w = { P(0, .2f, -9), yaw }; wake.push_back(w);
        }
        // --- monitoring huts on the south side, a pillbox on the east beach
        { vec3 m1 = at(620, 627), m2 = at(640, 740); for (int k = 0; k < 2; k++) { vec3 m = k ? m2 : m1; block(m.x, m.y, m.z, 1.6f, 1.6f, 2.5f, .3f * k, CONC2, M_CONC); box(m + V(0, 2.7f, 0), V(.1f, .2f, .1f), 0, RGBc(1, .1f, .05f), M_BLINK, false, 0x3F); crt(m + rotY(V(0, 1.3f, -1.62f), .3f * k), .3f * k, RGBc(.35f, .9f, .5f), .8f); }
            vec3 pb = at(730, 548); block(pb.x, pb.y - .5f, pb.z, 3, 3, 2.4f, -.5f, CONC, M_CONC); box(pb + rotY(V(0, 1.4f, -3.02f), -.5f), V(2.0f, .18f, .03f), -.5f, RGBc(.02f, .02f, .02f), M_MATTE, false, 0x3F); }
        // --- the beacon at the south-east tip, and a hut below it
        { vec3 t = at(885, 862); cyl(t, 2.2f, 22, 12, RGBc(.62f, .60f, .55f), M_CONC); cyl(t + V(0, 22, 0), 3, .4f, 12, CONC2, M_CONC); cyl(t + V(0, 22.4f, 0), 1, 1.5f, 8, RGBc(.12f, .12f, .12f), M_GLASS, false);
            box(t + V(0, 23.2f, 0), V(.4f, .4f, .4f), 0, RGBc(1, .1f, .05f), M_BLINK, false, 0x3F); Lamp L = { t + V(0, 23.2f, 0), 30, V(1, .1f, .05f), LG_BLINK, 1 }; lamps.push_back(L);
            for (int i = 0; i < 6; i++) box(t + V(0, 4 + i * 3, -2.25f), V(.3f, .5f, .05f), 0, RGBc(.05f, .05f, .05f), M_GLASS, false, 0x3F);
            vec3 h = at(868, 806); room(h, 2.5f, 2, 2.6f, .5f, CONC, FLOOR, M_CONC, { {3, 0, 1.1f} }); note(h + rotY(V(1.2f, .91f, .8f), .5f), 7); block((h + rotY(V(1.2f, 0, .8f), .5f)).x, h.y, (h + rotY(V(1.2f, 0, .8f), .5f)).z, .7f, .5f, .9f, .5f, DARK, M_MATTE);
            Spot w = { h + rotY(V(-5, .2f, 0), .5f), -PI * .5f }; wake.push_back(w); }
        // --- the culvert: a storm drain's mouth in the rocks on the south shore. Nobody would look here.
        { vec3 c = at(472, 700); float yaw = .1f; c.y = tmax(c.y, .9f); auto P = [&](float lx, float ly, float lz) { return c + rotY(V(lx, ly, lz), yaw); };
            for (int i = 0; i < 14; i++) { float a0 = PI * i / 14, a1 = PI * (i + 1) / 14; vec3 o0 = V(cosf(a0) * 1.5f, sinf(a0) * 1.5f, 0), o1 = V(cosf(a1) * 1.5f, sinf(a1) * 1.5f, 0);
                quad(P(o0.x, o0.y, 2), P(o1.x, o1.y, 2), P(o1.x, o1.y, -6), P(o0.x, o0.y, -6), RGBc(.40f, .39f, .36f), M_CONC); }
            quad(P(-1.5f, .02f, 2), P(1.5f, .02f, 2), P(1.5f, .02f, -6), P(-1.5f, .02f, -6), RGBc(.2f, .22f, .18f), M_MATTE); quad(P(-1.5f, 0, -6), P(1.5f, 0, -6), P(1.5f, 1.6f, -6), P(-1.5f, 1.6f, -6), RGBc(.02f, .02f, .02f), M_MATTE);
            box(P(0, 1.6f, 2.3f), V(2.4f, 1.8f, .3f), yaw, RGBc(.38f, .37f, .34f), M_CONC, false, 0x3F); box(P(-2.0f, 1.0f, -2), V(.5f, 1.6f, 4.3f), yaw, RGBc(.3f, .29f, .27f), M_MATTE); box(P(2.0f, 1.0f, -2), V(.5f, 1.6f, 4.3f), yaw, RGBc(.3f, .29f, .27f), M_MATTE); box(P(0, 2.6f, -2), V(2.5f, .6f, 4.3f), yaw, RGBc(.3f, .29f, .27f), M_MATTE, true, 0x3B); box(P(0, 3.6f, -4), V(4.5f, 1.2f, 5.0f), yaw + .2f, RGBc(.33f, .31f, .28f), M_MATTE, false);
            for (int i = 0; i < 6; i++) box(P(0, .8f, -5.6f), V(1.4f, .03f, .03f), yaw, RUST, M_RUST, false), box(P(-1.2f + i * .48f, .8f, -5.6f), V(.03f, .8f, .03f), yaw, RUST, M_RUST, false);
            Inter I = { P(0, .9f, -4.8f), 1.8f, I_LADDER, SP_CULV_BOT, 0, "squeeze past the bent grate" }; inters.push_back(I);
            spot[SP_CULV_TOP].pos = P(0, .2f, 4.5f); spot[SP_CULV_TOP].yaw = yaw + PI;
            for (int i = 0; i < 7; i++) { vec3 r = P(-5 + i * 1.7f, 0, 3 + (i % 3)); r.y = height(r.x, r.z); rock(r, .8f + (i % 2) * .5f, 900 + i); }
        }
        // --- lamps along the main road (some long dead)
        lampPost(at(500, 450), PI, LG_FLICKER); lampPost(at(480, 530), 0, LG_ALWAYS); lampPost(at(420, 595), PI * .5f, LG_FLICKER); lampPost(at(300, 655), PI * .5f, LG_ALWAYS); lampPost(at(215, 735), 0, LG_FLICKER); lampPost(at(640, 630), PI, LG_ALWAYS); lampPost(at(790, 700), PI, LG_FLICKER);
        Spot w1 = { at(330, 470) + V(0, .2f, 0), 0 }; wake.push_back(w1); Spot w2 = { at(780, 700) + V(0, .2f, 0), 2 }; wake.push_back(w2);
    }

    void buildVegetation() {
        u32 s = 4242;
        for (int k = 0; k < 9000; k++) {
            float x = rnd01(s) * 500 - 250, z = rnd01(s) * 500 - 250; float sd = coastAt(x, z); if (sd < 2) continue; float y = height(x, z); if (y < .6f) continue;
            if (roadDist(x, z) < 3.5f) continue; bool onPad = false; for (auto& p : pads) { float dx = x - p.first.x, dz = z - p.first.z; if (dx * dx + dz * dz < (p.second + 3) * (p.second + 3)) onPad = true; } if (onPad) continue;
            int bk = bucketOf(x, z); bool hit = false; if (bk >= 0) for (int id : bucket[bk]) { const Box& b = boxes[id]; float dx = x - b.c.x, dz = z - b.c.z, lx = dx * b.cs + dz * b.sn, lz = -dx * b.sn + dz * b.cs; if (fabsf(lx) < b.h.x + 1 && fabsf(lz) < b.h.z + 1) hit = true; } if (hit) continue;
            vec3 n = normalAt(x, z); float r = rnd01(s);
            float northBeach = 1 - smooth(10, 40, tmin(segDist(x, z, wxOf(160), wzOf(352), wxOf(530), wzOf(318)), segDist(x, z, wxOf(590), wzOf(100), wxOf(700), wzOf(240))));
            if (r < .028f + northBeach * .18f && n.y > .85f && sd < 70) palm(V(x, y - .1f, z), s ^ k);
            else if (r < .38f && n.y > .7f) shrub(V(x, y, z), s ^ (k * 7));
            else if (r < .44f && (n.y < .8f || sd < 10)) rock(V(x, y - .3f, z), .4f + rnd01(s) * 1.4f, k);
        }
        for (int k = 0; k < 500; k++) { float x = rnd01(s) * 520 - 260, z = rnd01(s) * 520 - 260; float sd = coastAt(x, z); if (sd > 3 || sd < -6) continue; float pz = z / PX_S + 520; if (pz < 600 && rnd01(s) < .7f) continue; float y = height(x, z); rock(V(x, y - .4f, z), .6f + rnd01(s) * 1.6f, k + 7000); }
    }

    // ---------------------------------------------------------------- under the island
    struct Level { vec3 o; int w, hgt; const char* const* rows; int idx; };
    static float ceilOf(char c) { switch (c) { case 'H': return 9; case 'G': return 8; case 'S': return 15; case 'K': return 6; case 'd': return 3.2f; case 'c': return 4.5f; case 'A': return 12; default: return 3.6f; } }
    static bool open(char c) { return c != '#' && c != 0; }
    char cell(const Level& L, int x, int z) const { if (x < 0 || z < 0 || x >= L.w || z >= L.hgt) return '#'; return L.rows[z][x]; }
    vec3 cpos(const Level& L, float cx, float cz, float y = 0) const { return V(L.o.x + cx * 4 + 2, L.o.y + y, L.o.z + cz * 4 + 2); }
    void buildLevel(const Level& L) {
        const u32 WALL = RGBc(.50f, .47f, .42f), FL = RGBc(.33f, .31f, .28f), CEIL = RGBc(.38f, .36f, .32f);
        box(V(L.o.x + L.w * 2, L.o.y - .5f, L.o.z + L.hgt * 2), V(L.w * 2.f, .5f, L.hgt * 2.f), 0, FL, M_CONC, true, 0x08);
        for (int z = 0; z < L.hgt; z++) for (int x = 0; x < L.w; x++) {
            char c = cell(L, x, z); vec3 p = cpos(L, (float)x, (float)z);
            if (!open(c)) { float mh = 0; for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) { char n = cell(L, x + dx, z + dz); if (open(n)) mh = tmax(mh, ceilOf(n)); }
                if (mh > 0) { int faces = 0; if (open(cell(L, x - 1, z))) faces |= 1; if (open(cell(L, x + 1, z))) faces |= 2; if (open(cell(L, x, z - 1))) faces |= 16; if (open(cell(L, x, z + 1))) faces |= 32; box(p + V(0, mh * .5f, 0), V(2, mh * .5f + .01f, 2), 0, WALL, M_CONC, true, faces); }
                continue; }
            float ch = ceilOf(c); float top = 16; box(p + V(0, ch + (top - ch) * .5f, 0), V(2, (top - ch) * .5f, 2), 0, CEIL, M_CONC, true, 0x04 | 0x33);
            if (c == 'w') { quadN(p + V(-2, .3f, -2), p + V(2, .3f, -2), p + V(2, .3f, 2), p + V(-2, .3f, 2), V(0, 1, 0), RGBc(.06f, .07f, .06f), M_SEA); }
            if (c == 'c' || c == 'S' || c == 'K') { quadN(p + V(-2, .005f, -2), p + V(2, .005f, -2), p + V(2, .005f, 2), p + V(-2, .005f, 2), V(0, 1, 0), c == 'S' ? RGBc(.16f, .15f, .17f) : RGBc(.36f, .34f, .3f), M_TILE); }
            // lights: sodium every few cells (power), red emergency lamps sparser (no power)
            bool tall = ch > 5; int every = tall ? 2 : 3;
            if ((x + z * 2) % every == 0 && c != 'S') { vec3 lp = p + V(0, ch - .12f, 0); box(lp, V(tall ? .5f : .35f, .06f, .12f), 0, RGBc(1, .6f, .28f), M_SODIUM, false, 0x3F); Lamp Lm = { lp + V(0, -.4f, 0), tall ? 13.f : 9.f, V(1, .55f, .22f) * (tall ? .8f : .7f), LG_POWER, (float)(x * 7 + z) }; lamps.push_back(Lm); }
            if ((x * 3 + z * 5) % 11 == 0) { vec3 lp = p + V(1.85f, tmin(ch - .4f, 2.8f), 0); box(lp, V(.08f, .12f, .12f), 0, RGBc(.9f, .1f, .05f), M_EMERG, false, 0x3F); Lamp Lm = { lp + V(-.3f, 0, 0), 8, V(.9f, .08f, .04f) * .9f, LG_EMERG, (float)(x + z) }; lamps.push_back(Lm); }
            // brutalist ribs on the walls of tall rooms
            if (tall && c != 'S') for (int k = 0; k < 4; k++) { int dx = k == 0 ? -1 : k == 1 ? 1 : 0, dz = k == 2 ? -1 : k == 3 ? 1 : 0; if (open(cell(L, x + dx, z + dz))) continue; if (((x + z) & 1)) continue; vec3 rp = p + V(dx * 1.8f, ch * .5f, dz * 1.8f); box(rp, V(dx ? .2f : .35f, ch * .5f, dz ? .2f : .35f), 0, RGBc(.44f, .42f, .38f), M_CONC, false); }
            if (tall && c != 'S' && (x % 2 == 0)) box(p + V(0, ch - .45f, 0), V(.3f, .45f, 2), 0, RGBc(.42f, .40f, .36f), M_CONC, false);
            if (c == 'w' && (x + z) % 2 == 0) { Sound s = { p + V(0, 2, 0), 2, 5 }; sounds.push_back(s); }
            if (open(c)) { if (L.idx == 0 && c == '.' && (x * 13 + z * 7) % 9 == 0) watchSpots[1].push_back(p + V(0, 0, 0)); if (L.idx == 0 && c == 'H') watchSpots[1].push_back(p); if (L.idx == 1 && (c == 'S' || c == '.')) watchSpots[2].push_back(p); }
        }
    }
    // painted slogan on a wall: centred on p, facing `facing` (yaw of the wall's outward normal)
    void slogan(vec3 p, float facingYaw, const char* s, float px, u32 col, int m) { vec3 right = rotY(V(-1, 0, 0), facingYaw), out = rotY(V(0, 0, -1), facingYaw); (void)out; float w = textWidth(s, px); vec3 o = p - right * (w * .5f) + V(0, 3.5f * px, 0); text3d(o, right, V(0, 1, 0), s, px, col, m, .04f); }

    void buildUnder() {
        static const char* B1[] = {
            "####################################",
            "#A..###############################C#",
            "#...#######HHHHHHHHHHH#############.#",
            "##.########HHHHHHHHHHH#############.#",
            "##.########HHHHHHHHHHH#############.#",
            "##.........HHHHHHHHHHH..............#",
            "##.########HHHHHHHHHHH#######.#######",
            "##.########HHHHHHHHHHH#######.##GGGG#",
            "##.####################.#####.##GGGG#",
            "##.####ddddd############.####.....GG#",
            "##.####ddddd############.#####.#GGGG#",
            "##.......ddd............######.######",
            "##.####ddddd#####.######.#####.######",
            "##.####ddddd#####.######..........###",
            "##.##############.##############.####",
            "##.##############.#####cccccc###.####",
            "#ww.#############.#####cccccc###.####",
            "#www##############.....cccccc....EE##",
            "#ww####################cccccc####EE##",
            "#w###################################",
            "#w###################################",
            "#B###################################",
            "####################################",
        };
        static const char* B4[] = {
            "############################",
            "#EE.........################",
            "#EE#######.#################",
            "##########.#################",
            "####SSSSSSSSSSSSSSSSSS######",
            "####SSSSSSSSSSSSSSSSSS######",
            "####SSSSSSSSSSSSSSSSSS######",
            "####SSSSSSSSSSSSSSSSSS######",
            "####SSSSSSSSSSSSSSSSSS######",
            "####SSSSSSSSSSSSSSSSSS######",
            "####SSSSSSSSSSSSSSSSSS######",
            "####SSSSSSSSSSSSSSSSSS######",
            "#############.##############",
            "#############.##############",
            "##########KKKKKKK###########",
            "##########KKKKKKK###########",
            "##########KKKKKKK###########",
            "############################",
        };
        Level L1 = { V(3000, -40, 0), 37, 23, B1, 0 }, L4 = { V(3300, -80, 0), 28, 18, B4, 1 };
        buildLevel(L1); buildLevel(L4);
        const u32 RED = RGBc(.62f, .08f, .06f), BONE_ = RGBc(.78f, .74f, .64f), BLK = RGBc(.06f, .06f, .06f), METAL = RGBc(.42f, .44f, .45f);
        auto find = [&](const Level& L, char ch) { for (int z = 0; z < L.hgt; z++) for (int x = 0; x < L.w; x++) if (cell(L, x, z) == ch) return cpos(L, (float)x, (float)z); return cpos(L, 1, 1); };
        // -- A: the ladder up to the manhole in the transformer yard
        { vec3 p = find(L1, 'A'); for (int i = 0; i < 30; i++) box(p + V(-1.6f, .3f + i * .4f, 0), V(.04f, .03f, .35f), 0, METAL, M_METAL, false); box(p + V(-1.7f, 6, -.38f), V(.04f, 6, .04f), 0, METAL, M_METAL, false); box(p + V(-1.7f, 6, .38f), V(.04f, 6, .04f), 0, METAL, M_METAL, false);
            Inter I = { p + V(-1.4f, 1.2f, 0), 1.8f, I_LADDER, SP_HATCH_TOP, 0, "climb the ladder" }; inters.push_back(I); spot[SP_HATCH_BOT].pos = p + V(.5f, .05f, 1.0f); spot[SP_HATCH_BOT].yaw = PI * .6f; note(cpos(L1, 2, 1) + V(0, .01f, 0), 8);
            slogan(cpos(L1, 2, 0, 0) + V(0, 2.2f, 2.0f), PI, "B1 / TY-3", .1f, BONE_, M_MATTE); }
        // -- B: the culvert end, flooded
        { vec3 p = find(L1, 'B'); Inter I = { p + V(0, 1, -0.5f), 2.0f, I_LADDER, SP_CULV_TOP, 0, "crawl back out to the sea" }; inters.push_back(I); spot[SP_CULV_BOT].pos = p + V(0, .05f, -8); spot[SP_CULV_BOT].yaw = 0;
            box(p + V(0, 1.2f, 1.7f), V(1.5f, 1.2f, .1f), 0, RGBc(.02f, .02f, .02f), M_MATTE, false, 0x3F); }
        // -- C: the observatory lift
        { vec3 p = find(L1, 'C'); box(p + V(0, .02f, 0), V(1.6f, .03f, 1.6f), 0, RGBc(.2f, .2f, .2f), M_STRIPE, false); box(p + V(1.7f, 1.1f, 0), V(.15f, .3f, .2f), 0, BLK, M_MATTE, false);
            Inter I = { p + V(1.5f, 1.1f, 0), 1.7f, I_ELEV, SP_OBS_TOP, REQ_NONE, "ride the lift up" }; inters.push_back(I); spot[SP_OBS_BOT].pos = p + V(0, .05f, 1.0f); spot[SP_OBS_BOT].yaw = PI; }
        // -- the great hall: slogans, banners, an emblem that is just an eye
        { vec3 c = cpos(L1, 16, 4.5f);
            slogan(V(c.x, L1.o.y + 6.0f, L1.o.z + 8.05f), PI, "THE ISLAND LISTENS", .16f, RED, M_MATTE);
            slogan(V(c.x, L1.o.y + 4.0f, L1.o.z + 31.95f), 0, "WORK IS SLEEP", .14f, RED, M_MATTE);
            for (int i = 0; i < 4; i++) { float bx = L1.o.x + 50 + i * 9; quadN(V(bx - 1.2f, L1.o.y + 8.5f, L1.o.z + 8.1f), V(bx + 1.2f, L1.o.y + 8.5f, L1.o.z + 8.1f), V(bx + 1.2f, L1.o.y + 3.2f, L1.o.z + 8.1f), V(bx - 1.2f, L1.o.y + 3.2f, L1.o.z + 8.1f), V(0, 0, 1), RED, M_MATTE);
                dome(V(bx, L1.o.y + 5.9f, L1.o.z + 8.15f), .6f, 8, BONE_, M_MATTE, false); box(V(bx, L1.o.y + 5.9f, L1.o.z + 8.5f), V(.22f, .22f, .1f), 0, BLK, M_MATTE, false); }
            for (int i = 0; i < 4; i++) block(L1.o.x + 52 + i * 8, L1.o.y, L1.o.z + 20, 1.6f, .4f, .45f, 0, RGBc(.4f, .38f, .34f), M_CONC);
            note(V(L1.o.x + 76, L1.o.y + .46f, L1.o.z + 20), 9);
            crt(V(L1.o.x + 62, L1.o.y + 2.0f, L1.o.z + 30.5f), 0, RGBc(.9f, .3f, .2f), 3.0f); }
        // -- dormitory: rows of bunks, one made up
        { for (int i = 0; i < 5; i++) for (int k = 0; k < 2; k++) { vec3 b = cpos(L1, 7.f + i, k ? 13.f : 9.f) + V(0, 0, k ? 1.2f : -1.2f); block(b.x, b.y, b.z, .45f, 1.0f, .5f, 0, RGBc(.3f, .3f, .27f), M_METAL); box(b + V(0, 1.4f, 0), V(.45f, .06f, 1.0f), 0, RGBc(.35f, .38f, .3f), M_MATTE, false); box(b + V(0, .55f, 0), V(.46f, .1f, 1.01f), 0, RGBc(.5f, .48f, .42f), M_MATTE, false); }
            note(cpos(L1, 9, 9) + V(0, .66f, -1.2f), 10); slogan(cpos(L1, 9, 8) + V(0, 2.0f, 2.02f), PI, "REST IS WATCHED", .08f, RED, M_MATTE); }
        // -- generator hall: two dead turbines and the breaker
        { vec3 g1 = cpos(L1, 33.5f, 8), g2 = cpos(L1, 33.5f, 10); for (int k = 0; k < 2; k++) { vec3 g = k ? g2 : g1; box(g + V(0, 1.4f, 0), V(1.6f, 1.4f, 1.3f), 0, RGBc(.32f, .38f, .32f), M_METAL); cyl(g + V(-1.6f, 1.4f, 0) + V(0, -1.2f, 0), .9f, 2.4f, 10, RGBc(.3f, .34f, .3f), M_METAL, false); Sound s = { g + V(0, 1.5f, 0), 1, 7 }; sounds.push_back(s); }
            for (int i = 0; i < 5; i++) box(cpos(L1, 32, 7) + V(0, 5 + i * .5f, 0), V(.12f, .12f, 6), 0, RGBc(.4f, .3f, .22f), M_RUST, false);
            vec3 sw = cpos(L1, 35, 9) + V(1.75f, 0, 0); box(sw + V(0, 1.3f, 0), V(.2f, .6f, .5f), 0, RGBc(.45f, .45f, .4f), M_METAL, false); box(sw + V(-.25f, 1.45f, 0), V(.05f, .3f, .06f), 0, RGBc(.8f, .2f, .1f), M_MATTE, false);
            Inter I = { sw + V(-.3f, 1.3f, 0), 1.8f, I_SWITCH, 0, 0, "throw the main breaker" }; inters.push_back(I);
            slogan(cpos(L1, 34, 6) + V(0, 4.5f, 2.02f), PI, "POWER IS PATIENCE", .1f, RGBc(.8f, .62f, .1f), M_MATTE); note(cpos(L1, 34, 10) + V(0, 2.81f, 0), 11); }
        // -- control room: a wall of screens all showing the same corridor
        { for (int i = 0; i < 6; i++) { vec3 d = cpos(L1, 23.f + i, 15) + V(0, 0, -1.2f); box(d + V(0, .45f, 0), V(1.8f, .45f, .5f), 0, RGBc(.3f, .28f, .24f), M_MATTE); crt(d + V(-.6f, 1.15f, 0), PI, RGBc(.4f, .9f, .5f)); crt(d + V(.6f, 1.15f, 0), PI, RGBc(.4f, .9f, .5f)); }
            for (int i = 0; i < 12; i++) crt(cpos(L1, 23.f + i * .5f, 18) + V(0, 2.6f + (i % 2) * .7f, 1.5f), 0, RGBc(.45f, .7f, .9f), 1.3f);
            note(cpos(L1, 26, 15) + V(.2f, .91f, -1.0f), 12); slogan(cpos(L1, 25.5f, 14) + V(0, 3.4f, 2.02f), PI, "WE ARE ALREADY HERE", .09f, RED, M_MATTE); }
        // -- freight elevator, both ends
        { vec3 p = cpos(L1, 33.5f, 17.5f); box(p + V(0, .02f, 0), V(3.6f, .03f, 3.6f), 0, RGBc(.2f, .2f, .2f), M_STRIPE, false); box(p + V(3.8f, 1.2f, -1.5f), V(.12f, .35f, .25f), 0, BLK, M_MATTE, false); box(p + V(3.66f, 1.25f, -1.5f), V(.01f, .1f, .1f), 0, RGBc(.9f, .1f, .05f), M_EMERG, false, 0x3F);
            Inter I = { p + V(3.6f, 1.2f, -1.5f), 1.8f, I_ELEV, SP_FRT_B4, REQ_POWER, "send the freight lift down" }; inters.push_back(I); spot[SP_FRT_B1].pos = p + V(1, .05f, 1); spot[SP_FRT_B1].yaw = -PI * .5f;
            slogan(V(p.x + 3.97f, p.y + 3.2f, p.z + .5f), -PI * .5f, "B4", .3f, RGBc(.8f, .62f, .1f), M_MATTE);
            vec3 q = cpos(L4, 1.5f, 1.5f); box(q + V(0, .02f, 0), V(3.6f, .03f, 3.6f), 0, RGBc(.2f, .2f, .2f), M_STRIPE, false); box(q + V(-3.8f, 1.2f, 0), V(.12f, .35f, .25f), 0, BLK, M_MATTE, false);
            Inter J = { q + V(-3.6f, 1.2f, 0), 1.8f, I_ELEV, SP_FRT_B1, REQ_NONE, "send the freight lift up" }; inters.push_back(J); spot[SP_FRT_B4].pos = q + V(1, .05f, 0); spot[SP_FRT_B4].yaw = PI * .5f; }
        // -- STUDIO 4: the show. Bleachers, a stage, a lit grid, a giant screen
        { vec3 o = L4.o; float x0 = o.x + 16, x1 = o.x + 88, z0 = o.z + 16, z1 = o.z + 48, cx = (x0 + x1) * .5f;
            for (int r = 0; r < 6; r++) { float hy = .2f * (r + 1); box(V(o.x + 28, o.y + hy, z0 + 2 + r * 1.4f), V(10, hy, .7f), 0, RGBc(.30f, .27f, .32f), M_CONC); box(V(o.x + 66, o.y + hy, z0 + 2 + r * 1.4f), V(20, hy, .7f), 0, RGBc(.30f, .27f, .32f), M_CONC); }
            box(V(cx, o.y + .6f, z1 - 9), V(14, .6f, 6), 0, RGBc(.16f, .15f, .18f), M_CONC);
            for (int i = -3; i <= 3; i++) { box(V(cx + i * 4, o.y + 1.22f, z1 - 9), V(.06f, .01f, 6), 0, RGBc(.2f, .9f, 1), M_NEON, false, 0x08); } for (int k = -1; k <= 1; k++) box(V(cx, o.y + 1.22f, z1 - 9 + k * 4), V(14, .01f, .06f), 0, RGBc(.2f, .9f, 1), M_NEON, false, 0x08);
            quadN(V(cx - 16, o.y + 11, z1 - .1f), V(cx + 16, o.y + 11, z1 - .1f), V(cx + 16, o.y + 4, z1 - .1f), V(cx - 16, o.y + 4, z1 - .1f), V(0, 0, -1), RGBc(.7f, .75f, .8f), M_CRT);
            slogan(V(cx, o.y + 12.4f, z1 - .2f), 0, "SIGNAL HOUR", .3f, RGBc(1, .2f, .7f), M_NEON);
            slogan(V(cx, o.y + 10.0f, z0 + .1f), PI, "STUDIO 4  -  LIVE", .25f, RGBc(1, .25f, .2f), M_NEON);
            for (int i = 0; i < 8; i++) { float lx = x0 + 6 + i * 8.5f; box(V(lx, o.y + 14.2f, z0 + 18), V(.4f, .3f, .4f), 0, i % 2 ? RGBc(1, .2f, .8f) : RGBc(.2f, .8f, 1), M_GLOW, false); Lamp L = { V(lx, o.y + 12, z0 + 18), 22, i % 2 ? V(1, .2f, .7f) : V(.2f, .7f, 1), LG_ALWAYS, (float)i }; lamps.push_back(L); }
            for (int i = 0; i < 2; i++) { Lamp L = { V(cx + (i ? 8 : -8), o.y + 6, z1 - 9), 16, V(1, .85f, .6f), LG_FLICKER, 20.f + i }; lamps.push_back(L); }
            note(V(cx + 6, o.y + 1.21f, z1 - 6), 13);
            for (int i = 0; i < 14; i++) { int r = (i / 7) * 2 + 1; float sx = x0 + 4 + (i % 7) * 9, sz = z0 + 2 + r * 1.4f, sy = o.y + .4f * (r + 1); if (fabsf(sx - (o.x + 42)) < 3) continue; block(sx, sy, sz, .25f, .2f, .9f, 0, RGBc(.12f, .12f, .14f), M_MATTE, false); }   // the audience: empty seats, or something sitting very still
        }
        // -- the core room: a chair, a CRT, a man in your jacket
        { vec3 c = cpos(L4, 13, 15); spot[SP_CORE].pos = cpos(L4, 13, 13) + V(0, .05f, 0); spot[SP_CORE].yaw = PI;
            block(c.x, c.y, c.z - .5f, .35f, .35f, .5f, 0, RGBc(.3f, .25f, .2f), M_MATTE); box(V(c.x, c.y + 1.0f, c.z - .85f), V(.35f, .5f, .05f), 0, RGBc(.3f, .25f, .2f), M_MATTE, false);
            crt(V(c.x, c.y + 1.3f, c.z + 2.2f), 0, RGBc(.9f, .9f, .95f), 2.0f); box(V(c.x, c.y + .4f, c.z + 2.2f), V(.6f, .4f, .5f), 0, RGBc(.2f, .2f, .2f), M_METAL);
            for (int i = 0; i < 5; i++) box(V(c.x - .4f + i * .2f, c.y + 3.6f, c.z + 2.5f), V(.04f, 2.2f, .04f), 0, RGBc(.08f, .08f, .08f), M_MATTE, false);
            Lamp Lr = { V(c.x, c.y + 1.4f, c.z + 1.2f), 5, V(.6f, .65f, .8f), LG_ALWAYS, 0 }; lamps.push_back(Lr);
            // the body slumped by the wall: built from boxes in the jacket you wear
            vec3 b = V(c.x - 8, c.y, c.z + 2.5f); u32 jk = RGBc(.55f, .35f, .12f); box(b + V(0, .45f, 0), V(.25f, .35f, .18f), .3f, jk, M_MATTE, false); box(b + V(0, .95f, .05f), V(.13f, .14f, .13f), .3f, RGBc(.55f, .48f, .42f), M_MATTE, false); box(b + V(.1f, .12f, -.4f), V(.2f, .1f, .4f), .3f, RGBc(.2f, .2f, .22f), M_MATTE, false);
            Inter body = { b + V(0, .6f, 0), 1.8f, I_NOTE, 14, 0, "look at the badge" }; inters.push_back(body);
            Inter seat = { V(c.x, c.y + .8f, c.z - .5f), 1.6f, I_SEAT, 0, 0, "sit down" }; inters.push_back(seat);
            vec3 pl = V(c.x + 10, c.y, c.z); box(pl + V(0, 1.2f, 0), V(.5f, 1.2f, .5f), 0, RGBc(.35f, .35f, .33f), M_METAL); box(pl + V(-.55f, 1.4f, 0), V(.08f, .25f, .25f), 0, RGBc(.9f, .6f, .1f), M_STRIPE, false);
            for (int i = 0; i < 6; i++) box(pl + V(0, 2.4f + i * .5f, 0), V(.15f, .25f, .15f), 0, RGBc(.4f, .3f, .2f), M_RUST, false);
            Inter plug = { pl + V(-.6f, 1.4f, 0), 1.8f, I_PLUG, 0, 0, "pull the core" }; inters.push_back(plug);
            Lamp L = { V(c.x, c.y + 5, c.z), 14, V(.7f, .75f, .9f) * .6f, LG_FLICKER, 33 }; lamps.push_back(L);
            slogan(V(c.x - 8, c.y + 4.4f, L4.o.z + 56.03f), PI, "YOU ARE THE BROADCAST", .12f, RED, M_MATTE); }
    }

    // ---------------------------------------------------------------- scenario two: the landing
    // A sandbank between two 30 m cliffs, concrete switchback stairs up the back wall, one path through jungle you can't enter,
    // a small concrete hut on the left, and a clearing with something standing at its mouth.
    void jungleTree(vec3 b, u32 seed, float sc, bool low = true) {   // lofi: a tapered four-sided trunk and one or two crowns of flat leaf blades
        u32 s = seed; float ht = (7 + rnd01(s) * 7) * sc, lean = (rnd01(s) - .5f) * .35f, ly = rnd01(s) * 6.283f;
        vec3 top = b + V(sinf(ly) * lean * ht, ht, cosf(ly) * lean * ht); u32 tc = RGBc(.20f + rnd01(s) * .08f, .18f + rnd01(s) * .04f, .14f);
        for (int k = 0; k < 4; k++) { float a0 = k * PI * .5f + .4f, a1 = a0 + PI * .5f; vec3 o0 = V(cosf(a0), 0, sinf(a0)), o1 = V(cosf(a1), 0, sinf(a1)); float r0 = .30f * sc, r1 = .10f * sc; quad(b + o0 * r0, b + o1 * r0, top + o1 * r1, top + o0 * r1, tc, M_MATTE); }
        for (int tier = 0; tier < 2; tier++) { vec3 c = tier ? top : b + (top - b) * .6f; int nf = tier ? 7 + (int)(rnd01(s) * 4) : (rnd01(s) < .5f || !low ? 0 : 4); float big = tier ? 1.0f : .7f;
            for (int f = 0; f < nf; f++) { float a = f * 2 * PI / nf + rnd01(s) * .6f; vec3 dir = V(cosf(a), 0, sinf(a)), side = V(-dir.z, 0, dir.x); float Lf = (2.4f + rnd01(s) * 2.8f) * sc * big, w = (.7f + rnd01(s) * .7f) * sc * big;
                float g = rnd01(s); u32 fc = RGBc(.06f + .06f * g, .13f + .10f * g, .05f + .04f * g);
                vec3 q1 = c + dir * (Lf * .45f) + V(0, (.3f + rnd01(s) * .5f) * sc, 0), q2 = c + dir * Lf - V(0, (.8f + rnd01(s) * 1.8f) * sc, 0);
                tri(c, q1 + side * w, q1 - side * w, fc, M_LEAF); tri(q1 + side * w, q2, q1 - side * w, fc, M_LEAF); } }
    }
    void fern(vec3 b, u32 seed, float sc) {
        u32 s = seed; int n = 5 + (int)(rnd01(s) * 5);
        for (int i = 0; i < n; i++) { float a = rnd01(s) * 6.283f; vec3 dir = V(cosf(a), 0, sinf(a)), side = V(-dir.z, 0, dir.x); float L = (.8f + rnd01(s) * 1.0f) * sc, w = (.18f + rnd01(s) * .15f) * sc, up = (.5f + rnd01(s) * .7f) * sc; float g = rnd01(s);
            u32 fc = RGBc(.10f + .08f * g, .20f + .10f * g, .07f + .03f * g); vec3 m = b + dir * (L * .5f) + V(0, up, 0), e = b + dir * L + V(0, up * .5f, 0);
            tri(b, m + side * w, m - side * w, fc, M_LEAF); tri(m + side * w, e, m - side * w, fc, M_LEAF); }
    }
    // the painted jungle behind the trees: a flat wall whose shader draws leaves and a ragged canopy line (sky above it)
    void backdrop(vec3 a, vec3 b) { u32 c = RGBc(.16f, .24f, .12f); vec3 n = norm(cross(V(0, 1, 0), b - a)); quadN(a, b, b + V(0, 24, 0), a + V(0, 24, 0), n, c, M_JUNGLE); }
    // an invisible wall: collision only
    void wallC(float ax, float az, float bx, float bz, float y0, float ht) { float dx = bx - ax, dz = bz - az, L = sqrtf(dx * dx + dz * dz); box(V((ax + bx) * .5f, y0 + ht * .5f, (az + bz) * .5f), V(L * .5f + .05f, ht * .5f, .15f), atan2f(dz, dx), 0, M_MATTE, true, 0); }

    void buildLanding() {
        const float X = LAND_X, TOP = 30.3f; auto P = [&](float x, float y, float z) { return V(X + x, y, z); };
        u32 CONC = RGBc(.50f, .49f, .46f), CONC2 = RGBc(.44f, .43f, .41f), SAND = RGBc(.60f, .56f, .46f), WET = RGBc(.42f, .40f, .33f), EARTH = RGBc(.19f, .17f, .12f), DIRT = RGBc(.33f, .29f, .21f);
        auto rockCol = [&](float y, float r) { float g = .33f + .05f * sinf(y * .7f) + r * .07f; return RGBc(g, g * .94f, g * .86f); };
        // the sea, the sandbank and the line you can't cross
        { const int NX = 40, NZ = 26; for (int j = 0; j < NZ; j++) for (int i = 0; i < NX; i++) { vec3 Q[4]; u32 c[4]; for (int k = 0; k < 4; k++) { float x = -200 + (i + (k & 1)) * 10.0f, z = 2 + (j + (k >> 1)) * 10.0f; Q[k] = P(x, 0, z); float sh = 1 - smooth(4, 60, z); vec3 cc = mix(V(.09f, .14f, .15f), V(.20f, .30f, .27f), sh); c[k] = RGBc(cc.x, cc.y, cc.z); }
            vtx(Q[0], V(0, 1, 0), c[0], M_SEA); vtx(Q[1], V(0, 1, 0), c[1], M_SEA); vtx(Q[3], V(0, 1, 0), c[3], M_SEA); vtx(Q[0], V(0, 1, 0), c[0], M_SEA); vtx(Q[3], V(0, 1, 0), c[3], M_SEA); vtx(Q[2], V(0, 1, 0), c[2], M_SEA); } }
        block(X, -3, -6.75f, 14.2f, 12.25f, 3.3f, 0, SAND, M_SAND);         // dry sand z -19 .. 5.5, top .3
        block(X, -3, 7.25f, 14.2f, 1.75f, 3.12f, 0, WET, M_SAND);           // wet sand to z 9, top .12
        block(X, -3, 12.5f, 14.2f, 3.5f, 2.7f, 0, WET, M_SAND);             // under the swell
        wallC(X - 14, 5.2f, X + 14, 5.2f, -1, 6);                          // the water's edge: you can't go in
        rock(P(-12, .3f, -1.5f), 1.3f, 901); rock(P(10.5f, .3f, 1.5f), .9f, 902); rock(P(-11.5f, .3f, 3.5f), .8f, 903); rock(P(12.2f, .3f, -2.5f), .5f, 904); rock(P(-4, .3f, 4.2f), .4f, 905);
        box(P(-2.5f, .42f, .5f), V(1.9f, .14f, .16f), .4f, RGBc(.42f, .38f, .32f), M_MATTE, false); box(P(-1.2f, .40f, .9f), V(.6f, .1f, .1f), 1.6f, RGBc(.38f, .35f, .30f), M_MATTE, false);
        block(X + 4.5f, .2f, -2.5f, .45f, .35f, .55f, .7f, RGBc(.36f, .30f, .22f), M_MATTE);                                // a washed-up crate
        cyl(P(11.8f, .1f, 4.0f), .45f, .9f, 8, RGBc(.55f, .18f, .08f), M_RUST, true);                                      // a marker buoy, beached
        // the cliffs: left and right walls of jittered rock, and the back wall the stairs climb
        for (int sgn = -1; sgn <= 1; sgn += 2) {
            for (int t = 0; t < 2; t++) { float x0 = 14 + t * 23.0f; block(X + sgn * (x0 + 11.5f), -3, -1.5f, 11.5f, 17.5f, TOP + 3, 0, rockCol(10, .3f), M_MATTE); }
            box(P(sgn * 37, TOP + .01f, -1.5f), V(23, .01f, 17.5f), 0, EARTH, M_GROUND, false, 8);
            u32 s = 7000 + sgn * 31;
            for (float z = -19; z < 17; z += 3) for (float y = -2; y < TOP - 1; y += 4.5f) { float r = rnd01(s), hx = 1.5f + r * 1.5f, hy = 2.6f + rnd01(s), hz = 1.8f + rnd01(s); float xi = 14 - rnd01(s) * .6f; float cy = tmin(y + hy, TOP - hy + .2f);
                box(P(sgn * (xi + hx), cy, z + rnd01(s)), V(hx, hy, hz), (rnd01(s) - .5f) * .3f, rockCol(y, r), M_MATTE, true); }
            for (int k = 0; k < 14; k++) { float z = -18 + k * 2.4f + rnd01(s) * 1.5f, x = 15.5f + rnd01(s) * 18; jungleTree(P(sgn * x, TOP, z), 7100 + k * 17 + sgn * 5, .9f + rnd01(s) * .4f); }
            for (int k = 0; k < 6; k++) { float z = -17 + k * 6 + rnd01(s) * 3; vec3 a = P(sgn * 14.0f, TOP, z); for (int v = 0; v < 3; v++) { float L = 4 + rnd01(s) * 9, w = .25f + rnd01(s) * .3f, dz = (rnd01(s) - .5f) * 1.5f; quad(a + V(-sgn * .1f, 0, dz - w), a + V(-sgn * .1f, 0, dz + w), a + V(-sgn * .5f, -L, dz + w * .5f), a + V(-sgn * .5f, -L, dz - w * .5f), RGBc(.10f, .17f, .07f), M_LEAF); } }   // vines over the lip
        }
        { u32 s = 7300; for (float x = -14; x < 14; x += 2.6f) for (float y = -1; y < TOP - 1; y += 3.8f) { float r = rnd01(s), hx = 1.4f + r, hy = 2.2f + rnd01(s) * .8f, hz = 1.2f; float cy = tmin(y + hy, TOP - hy + .1f);
            box(P(x + rnd01(s), cy, -19 - hz - rnd01(s) * .25f), V(hx, hy, hz), (rnd01(s) - .5f) * .2f, rockCol(y, r), M_MATTE, false, 0x3B); } }
        // the plateau: tiles 20 m wide, top at 30.3
        for (int i = 0; i < 6; i++) for (int j = 0; j < 7; j++) { float x0 = -60 + i * 20.0f, z1 = -19 - j * 20.2f; block(X + x0 + 10, -3, z1 - 10.1f, 10, 10.1f, TOP + 3, 0, EARTH, M_GROUND); }
        // the stairs: five flights of 24 steps (0.25 m rise), zig-zagging east and west, every flight one lane further into the cliff than
        // the one below it, so the whole thing steps back like a terrace: each flight and landing is solid concrete right down to the sand
        { const float RISE = .25f, RUN = 16.0f / 24, HZ = 1.3f; float L[5]; for (int k = 0; k < 5; k++) L[k] = -5.6f - 3.0f * k;   // lane centres, front to back
            for (int k = 0; k < 5; k++) { bool east = (k & 1) == 0; float zc = L[k], dir = east ? 1.0f : -1.0f, x0 = -8 * dir, base = .3f + 6 * k;
                for (int i = 0; i < 24; i++) { float xa = x0 + dir * i * RUN, xb = xa + dir * RUN, top = base + (i + 1) * RISE, bot = -.5f; float xm = (xa + xb) * .5f;
                    box(P(xm, (top + bot) * .5f, zc), V(RUN * .5f + .005f, (top - bot) * .5f, HZ), 0, (i & 1) ? CONC : RGBc(.48f, .47f, .44f), M_CONC);
                    if (k > 0) box(P(xm, (top + 1.0f - .5f) * .5f, zc + 1.5f), V(RUN * .5f + .005f, (top + 1.5f) * .5f, .2f), 0, CONC2, M_CONC);   // its front edge: a low wall over the flight below
                    else if (i >= 2) box(P(xm, (top - .55f + top + 1.0f) * .5f, zc + 1.4f), V(RUN * .5f + .005f, 1.55f * .5f, .1f), 0, CONC2, M_CONC); }
            }
            float LH[5] = { 6.3f, 12.3f, 18.3f, 24.3f, 30.3f }; for (int k = 0; k < 5; k++) { float sx = (k & 1) ? -1.0f : 1.0f, h = LH[k]; bool top = k == 4;
                float zf = L[k] + HZ, zb = top ? -19.5f : L[k + 1] - HZ, zc = (zf + zb) * .5f, hz = (zf - zb) * .5f;
                box(P(sx * 9.5f, (h - .5f) * .5f, zc), V(1.5f, (h + .5f) * .5f, hz), 0, CONC, M_CONC);   // solid to the sand
                box(P(sx * 10.9f, h + .5f, zc), V(.1f, .8f, hz), 0, CONC2, M_CONC);                    // end parapet
                box(P(sx * 9.5f, h + .5f, zf - .1f), V(1.5f, .8f, .1f), 0, CONC2, M_CONC); }          // front parapet
            slogan(P(-3.0f, 9.0f, L[1] + HZ + .42f), PI, "LANDING 2", .085f, RGBc(.20f, .19f, .17f), M_MATTE);   // on the face of the second flight, over the first
            for (int k = 0; k < 4; k++) { float h = LH[k], z = k + 2 < 5 ? L[k + 2] + HZ + .1f : -18.85f; box(P((k & 1) ? -9.5f : 9.5f, h + 2.6f, z), V(.18f, .12f, .1f), 0, RGBc(.30f, .28f, .24f), M_METAL, false); }   // dead stair lamps, on the wall of the landing above
        }
        // up top: the parapet along the edge, the apron, the walls of trees
        box(P(-3, TOP + .5f, -19.25f), V(11, .5f, .15f), 0, CONC2, M_CONC); box(P(12.5f, TOP + .5f, -19.25f), V(1.5f, .5f, .15f), 0, CONC2, M_CONC);
        box(P(0, TOP + .015f, -23), V(13.6f, .015f, 4), 0, DIRT, M_GROUND, false, 8);
        box(P(0, TOP + .02f, -68), V(2.3f, .02f, 41), 0, DIRT, M_GROUND, false, 8);   // the path's beaten line
        const float PW = 3.6f;
        wallC(X - 13.6f, -19.3f, X - 13.6f, -27.5f, TOP - 1, 8); wallC(X + 13.6f, -19.3f, X + 13.6f, -27.5f, TOP - 1, 8);
        wallC(X - 13.6f, -27.5f, X - PW, -27.5f, TOP - 1, 8); wallC(X + PW, -27.5f, X + 13.6f, -27.5f, TOP - 1, 8);
        wallC(X - PW, -27.5f, X - PW, -87.6f, TOP - 1, 8);
        wallC(X + PW, -27.5f, X + PW, -109.6f, TOP - 1, 8); wallC(X - PW, -97.4f, X - PW, -109.6f, TOP - 1, 8);   // the path stays narrow right into the clearing: no way round what stands in its mouth
        // backdrops (painted jungle) and the trees in front of them
        backdrop(P(-17, TOP, -18.6f), P(-17, TOP, -31)); backdrop(P(17, TOP, -31), P(17, TOP, -18.6f));
        backdrop(P(-17, TOP, -31), P(-8, TOP, -31)); backdrop(P(8, TOP, -31), P(17, TOP, -31));
        backdrop(P(8, TOP, -107), P(8, TOP, -31)); backdrop(P(-8, TOP, -31), P(-8, TOP, -84)); backdrop(P(-8, TOP, -84), P(-15, TOP, -84)); backdrop(P(-15, TOP, -84), P(-15, TOP, -101)); backdrop(P(-15, TOP, -101), P(-8, TOP, -101)); backdrop(P(-8, TOP, -101), P(-8, TOP, -107));
        { u32 s = 7500; auto tree = [&](float x, float z, float sc) { jungleTree(P(x, TOP, z), (u32)(s += 977), sc); };
            for (float z = -20; z > -27; z -= 2.2f) { tree(-14.8f - rnd01(s) * 1.5f, z, .8f + rnd01(s) * .4f); tree(14.8f + rnd01(s) * 1.5f, z, .8f + rnd01(s) * .4f); }
            for (float x = 4; x < 16; x += 2.4f) { tree(-x - rnd01(s), -28.5f - rnd01(s) * 2, .8f + rnd01(s) * .5f); tree(x + rnd01(s), -28.5f - rnd01(s) * 2, .8f + rnd01(s) * .5f); }
            for (float z = -30; z > -106; z -= 2.6f + rnd01(s) * 1.6f) { tree(4.4f + rnd01(s) * 2.8f, z, .7f + rnd01(s) * .6f); if (z > -82 || z < -103) tree(-4.4f - rnd01(s) * 2.8f, z, .7f + rnd01(s) * .6f); }
            {   // the spider's tree: a lone trunk on the left with one bare branch reaching out over the path
                vec3 b = P(-5.4f, TOP, -56.2f); u32 tc = RGBc(.22f, .19f, .14f), lc = RGBc(.08f, .17f, .06f);
                box(b + V(0, 4.5f, 0), V(.24f, 4.5f, .24f), .3f, tc, M_MATTE, false);
                for (int k = 0; k < 7; k++) { float a = k * .9f; vec3 c = b + V(0, 9, 0), d = V(cosf(a), 0, sinf(a)), sd = V(-d.z, 0, d.x); vec3 q = c + d * 2.0f + V(0, .5f, 0), e = c + d * 4.2f - V(0, 1.6f, 0); tri(c, q + sd * .9f, q - sd * .9f, lc, M_LEAF); tri(q + sd * .9f, e, q - sd * .9f, lc, M_LEAF); }
                vec3 a0 = b + V(.1f, 4.9f, 0), a1 = P(-2.0f, TOP + 4.3f, -56.0f), m = (a0 + a1) * .5f; vec3 dd = a1 - a0; float L = len(dd);
                box(m, V(L * .5f, .07f, .07f), atan2f(dd.z, dd.x), tc, M_MATTE, false);   // near enough level; the shader doesn't mind
                for (int k = 0; k < 3; k++) { vec3 c = a1 - V(k * .6f, 0, 0), d = V(.3f, -.25f, k ? .5f - k * .4f : -.4f); tri(c, c + d + V(0, 0, .3f), c + d - V(0, 0, .3f), lc, M_LEAF); }
                inters.push_back({ V(X, -500, 0), 1.4f, I_KEY, 0, 0, "take the key" }); keyInter = (int)inters.size() - 1; }
            for (float z = -84; z > -101; z -= 4) jungleTree(P(-14.5f, TOP, z), (u32)(s += 977), 1.4f, false);   // tall ones behind the hut, crowns well above its roof
            for (float z = -20; z > -108; z -= 1.3f) { if (z < -27.5f) { fern(P(3.9f + rnd01(s) * .8f, TOP, z), (u32)(s += 31), .8f + rnd01(s) * .6f); if (z > -87 || z < -98) fern(P(-3.9f - rnd01(s) * .8f, TOP, z), (u32)(s += 31), .8f + rnd01(s) * .6f); } else { fern(P(-13 - rnd01(s), TOP, z), (u32)(s += 31), 1); fern(P(13 + rnd01(s), TOP, z), (u32)(s += 31), 1); } }
            for (float x = 4; x < 13; x += 1.5f) { fern(P(-x, TOP, -27.2f - rnd01(s) * .6f), (u32)(s += 31), 1); fern(P(x, TOP, -27.2f - rnd01(s) * .6f), (u32)(s += 31), 1); }
        }
        // the hut: a concrete box on the left of the path, reaching back into the trees. one steel door.
        { vec3 c = P(-8.5f, TOP + .02f, -92.5f); room(c, 4.5f, 4.5f, 3.2f, 0, RGBc(.47f, .46f, .43f), RGBc(.30f, .29f, .27f), M_CONC, { Door{ 1, 0, 1.2f } }, true, 2.2f);
            box(P(-4.15f, TOP + 1.1f, -92.5f), V(.05f, 1.1f, .6f), 0, RGBc(.34f, .22f, .15f), M_RUST);                 // the door, shut
            box(P(-4.08f, TOP + 1.0f, -92.05f), V(.04f, .05f, .03f), 0, RGBc(.5f, .5f, .48f), M_METAL, false);           // handle
            box(P(-3.95f, TOP + 2.3f, -92.5f), V(.07f, .07f, .75f), 0, CONC2, M_CONC, false);                               // lintel
            slogan(P(-3.96f, TOP + 2.55f, -92.5f), PI * .5f, "W-7", .07f, RGBc(.16f, .15f, .14f), M_MATTE);
            box(P(-3.85f, TOP + 2.95f, -93.6f), V(.08f, .08f, .08f), 0, RGBc(1, .78f, .45f), M_GLOW, false, 0x3F);
            Lamp Lb = { P(-3.5f, TOP + 2.8f, -93.6f), 6, V(1, .7f, .4f) * .7f, LG_FLICKER, 71 }; lamps.push_back(Lb);
            cyl(P(-10.5f, TOP + 3.7f, -95), .18f, 1.1f, 6, RGBc(.35f, .3f, .26f), M_RUST, false);                         // a vent
            box(P(-4.0f, TOP + 1.6f, -95.6f), V(.12f, .3f, .22f), 0, RGBc(.36f, .37f, .35f), M_METAL, false);           // a junction box
            // inside
            Lamp Li = { P(-8.5f, TOP + 2.7f, -92.5f), 9, V(1, .82f, .6f) * .75f, LG_ALWAYS, 72 }; lamps.push_back(Li);
            box(P(-8.5f, TOP + 2.9f, -92.5f), V(.1f, .06f, .1f), 0, RGBc(1, .85f, .6f), M_GLOW, false, 0x3F);
            block(X - 11.7f, TOP, -94.8f, .45f, 1.0f, .42f, 0, RGBc(.30f, .31f, .29f), M_METAL); block(X - 11.7f, TOP + .42f, -94.8f, .42f, .95f, .1f, 0, RGBc(.42f, .39f, .30f), M_MATTE, false);   // cot
            block(X - 8.5f, TOP, -88.9f, .85f, .42f, .76f, 0, RGBc(.30f, .22f, .14f), M_MATTE);                                                                                                    // table
            crt(P(-8.9f, TOP + 1.02f, -88.95f), 0, RGBc(.20f, .42f, .30f), .8f);
            note(P(-7.85f, TOP + .78f, -89.2f), 15);                                                                   // his last page
            Inter term = { P(-8.9f, TOP + 1.05f, -89.35f), 1.3f, I_TERM, 0, 0, "use the terminal" }; inters.push_back(term);
            box(P(-8.35f, TOP + .82f, -89.0f), V(.07f, .04f, .05f), 0, RGBc(.25f, .25f, .24f), M_METAL, false);     // the card reader
            box(P(-8.35f, TOP + .865f, -89.03f), V(.012f, .006f, .006f), 0, RGBc(1, .15f, .05f), M_BLINK, false, 0x3F);
            block(X - 8.0f, TOP, -90.2f, .22f, .22f, .45f, 0, RGBc(.26f, .20f, .13f), M_MATTE);                                                                                                    // stool
            for (int sh = 0; sh < 3; sh++) block(X - 12.5f, TOP + .5f + sh * .7f, -90.5f, .25f, 1.4f, .05f, 0, RGBc(.32f, .30f, .27f), M_METAL, false);
            for (int k = 0; k < 9; k++) { u32 s = 7700 + k * 7; float z = -91.7f + k * .3f; cyl(P(-12.5f, TOP + .55f + (k % 3) * .7f, z), .07f, .16f, 6, RGBc(.4f + rnd01(s) * .2f, .3f, .2f), M_RUST, false); }
            box(P(-12.68f, TOP + 1.6f, -93.0f), V(.01f, .35f, .5f), 0, RGBc(.72f, .70f, .62f), M_MATTE, false, 0x3);                                                                               // a chart on the wall
            for (int k = 0; k < 5; k++) box(P(-12.66f, TOP + 1.4f + (k % 3) * .17f, -93.3f + k * .15f), V(.01f, .03f, .03f), 0, RGBc(.7f, .1f, .05f), M_MATTE, false, 0x3);
            Inter in = { P(-3.75f, TOP + 1.3f, -92.5f), 1.3f, I_DOOR, SP_HUT_IN, 0, "open the door" }; inters.push_back(in);
            Inter out = { P(-4.65f, TOP + 1.3f, -92.5f), 1.3f, I_DOOR, SP_HUT_OUT, 0, "go back out" }; inters.push_back(out);
            spot[SP_HUT_IN] = { P(-5.4f, TOP, -92.5f), -PI * .5f }; spot[SP_HUT_OUT] = { P(-2.3f, TOP, -92.5f), 0 }; }
        // the clearing
        { const float CZ = -122, R = 13; vec3 cc = P(0, TOP, CZ);
            for (int i = 0; i < 24; i++) { float a0 = i * 2 * PI / 24, a1 = (i + 1) * 2 * PI / 24; vec3 p0 = cc + V(cosf(a0) * R, .03f, sinf(a0) * R), p1 = cc + V(cosf(a1) * R, .03f, sinf(a1) * R); tri(cc + V(0, .03f, 0), p1, p0, RGBc(.27f, .24f, .18f), M_GROUND); }
            // the ring of invisible wall and painted jungle, open at the south mouth and at the north gate
            const float N = PI * 1.5f, gap = .29f, gg = asinf(2.9f / R), bg = asinf(8.0f / 17), bgN = asinf(6.0f / 17);
            auto arc = [&](float a0, float a1, int n, float rad, bool drop) { for (int i = 0; i < n; i++) { float b0 = a0 + (a1 - a0) * i / n, b1 = a0 + (a1 - a0) * (i + 1) / n; vec3 p0 = cc + V(cosf(b0) * rad, 0, sinf(b0) * rad), p1 = cc + V(cosf(b1) * rad, 0, sinf(b1) * rad);
                if (drop) backdrop(p0, p1); else wallC(p0.x, p0.z, p1.x, p1.z, TOP - 1, 8); } };
            arc(PI * .5f + gap, N - gg, 11, R + .3f, false); arc(N + gg, PI * 2.5f - gap, 11, R + .3f, false);
            arc(PI * .5f + bg, N - bgN, 10, 17, true); arc(N + bgN, PI * 2.5f - bg, 10, 17, true);
            u32 s = 7900; for (int i = 0; i < 30; i++) { float a = PI * .5f + .45f + i * (2 * PI - .9f) / 30 + rnd01(s) * .1f, r = 13.8f + rnd01(s) * 2.2f; if (fabsf(a - N) < .5f) continue; jungleTree(cc + V(cosf(a) * r, 0, sinf(a) * r), 8000 + i * 13, .9f + rnd01(s) * .5f); fern(cc + V(cosf(a) * 13.1f, 0, sinf(a) * 13.1f), 8100 + i, 1.1f); }
            // a dead fire
            for (int k = 0; k < 8; k++) { float a = k * PI / 4; rock(cc + V(cosf(a) * .85f, 0, sinf(a) * .85f - 1), .22f, 8200 + k); }
            box(cc + V(0, .1f, -1), V(.6f, .07f, .07f), .5f, RGBc(.07f, .06f, .05f), M_MATTE, false); box(cc + V(.1f, .14f, -1), V(.55f, .07f, .07f), 2.1f, RGBc(.08f, .07f, .05f), M_MATTE, false);
            box(cc + V(0, .06f, -1), V(.35f, .02f, .35f), 0, RGBc(.55f, .16f, .04f), M_GLOW, false, 8);
            Lamp Lf = { cc + V(0, .8f, -1), 8, V(1, .45f, .15f) * .7f, LG_FLICKER, 81 }; lamps.push_back(Lf);
            // a lean-to, oil drums, crates
            vec3 lt = cc + V(-7, 0, -4); block(lt.x - 1.2f, TOP, lt.z - .9f, .05f, .05f, 1.9f, 0, RGBc(.3f, .25f, .18f), M_MATTE); block(lt.x + 1.2f, TOP, lt.z - .9f, .05f, .05f, 1.9f, 0, RGBc(.3f, .25f, .18f), M_MATTE);
            quad(lt + V(-1.4f, 1.9f, -.9f), lt + V(1.4f, 1.9f, -.9f), lt + V(1.4f, .05f, 1.2f), lt + V(-1.4f, .05f, 1.2f), RGBc(.26f, .27f, .18f), M_MATTE);
            block(lt.x, TOP, lt.z, .9f, .35f, .12f, .1f, RGBc(.30f, .28f, .22f), M_MATTE, false);
            cyl(cc + V(6, 0, -3), .32f, .9f, 8, RGBc(.30f, .20f, .12f), M_RUST); cyl(cc + V(6.7f, 0, -2.4f), .32f, .9f, 8, RGBc(.24f, .26f, .22f), M_RUST); box(cc + V(6.3f, .3f, -1.4f), V(.45f, .3f, .32f), .4f, RGBc(.30f, .24f, .30f) , M_RUST, true);
            block(cc.x + 5.5f, TOP, cc.z + 2.5f, .5f, .4f, .7f, .3f, RGBc(.34f, .28f, .20f), M_MATTE); block(cc.x + 5.5f, TOP + .7f, cc.z + 2.5f, .4f, .35f, .5f, .5f, RGBc(.30f, .25f, .18f), M_MATTE);
            Inter gun = { GUN_SPOT, 1.4f, I_GUN, 0, 0, "take the pistol" }; inters.push_back(gun);   // drawn in the dynamic mesh so it can vanish when taken
            // by the gate: a concrete post with a loudspeaker horn, pointed at the fire
            block(cc.x + 5, TOP, cc.z - 10.5f, .25f, .25f, 5.2f, 0, CONC2, M_CONC); cyl(cc + V(5, 4.6f, -10.1f), .08f, .1f, 8, RGBc(.3f, .3f, .28f), M_METAL, false);
            { vec3 hb = cc + V(5, 4.7f, -10.15f); for (int i = 0; i < 8; i++) { float a0 = i * PI / 4, a1 = (i + 1) * PI / 4; vec3 d0 = V(cosf(a0), sinf(a0), 0), d1 = V(cosf(a1), sinf(a1), 0); quad(hb + d0 * .08f, hb + d1 * .08f, hb + d1 * .4f + V(0, 0, .55f), hb + d0 * .4f + V(0, 0, .55f), RGBc(.38f, .38f, .35f), M_METAL); } }
        }
        // the north gate: two concrete pillars and a steel lintel. the leaves are drawn per frame (they swing); this is their collider
        { vec3 g = GATE_C; for (int sgn = -1; sgn <= 1; sgn += 2) block(g.x + sgn * 2.75f, TOP, g.z, .3f, .3f, 3.4f, 0, CONC, M_CONC);
            box(V(g.x, TOP + 3.55f, g.z), V(3.05f, .15f, .3f), 0, CONC2, M_CONC); slogan(V(g.x, TOP + 3.98f, g.z + .31f), PI, "SECTOR 2", .07f, RGBc(.18f, .17f, .16f), M_MATTE);
            box(V(g.x + 2.4f, TOP + 1.4f, g.z + .36f), V(.1f, .14f, .06f), 0, RGBc(.24f, .24f, .23f), M_METAL, false);   // a dead card reader on the pillar
            gateBox = (int)boxes.size(); box(V(g.x, TOP + 1.5f, g.z), V(2.45f, 1.5f, .12f), 0, 0, M_MATTE, true, 0);
            Inter gi = { V(g.x, TOP + 1.3f, g.z + .4f), 1.6f, I_GATE, 0, 0, "the gate" }; inters.push_back(gi);
            // beyond it: a short track between the trees to a bunker face with a blast door
            box(V(g.x, TOP + .02f, -147), V(2.0f, .02f, 12), 0, DIRT, M_GROUND, false, 8);
            for (int sgn = -1; sgn <= 1; sgn += 2) { wallC(g.x + sgn * 2.6f, g.z, g.x + sgn * 2.6f, -158.5f, TOP - 1, 8); backdrop(V(g.x + sgn * 6, TOP, -137.9f), V(g.x + sgn * 6, TOP, -158)); }
            u32 s = 8400; for (float z = -137; z > -157; z -= 2.8f) { jungleTree(V(g.x - 3.4f - rnd01(s) * 2, TOP, z), (u32)(s += 977), .8f + rnd01(s) * .5f); jungleTree(V(g.x + 3.4f + rnd01(s) * 2, TOP, z), (u32)(s += 977), .8f + rnd01(s) * .5f);
                fern(V(g.x - 2.9f, TOP, z), (u32)(s += 31), 1); fern(V(g.x + 2.9f, TOP, z - 1.3f), (u32)(s += 31), 1); }
            block(g.x, TOP - 1, -161, 7, 2.5f, 8.5f, 0, CONC2, M_CONC);   // the bunker face
            box(V(g.x, TOP + 1.3f, -158.42f), V(1.3f, 1.3f, .08f), 0, RGBc(.30f, .30f, .31f), M_METAL);
            for (int k = 0; k < 4; k++) box(V(g.x, TOP + .3f + k * .67f, -158.33f), V(1.3f, .03f, .02f), 0, RGBc(.22f, .22f, .22f), M_METAL, false);
            box(V(g.x, TOP + 2.85f, -158.42f), V(1.6f, .25f, .12f), 0, RGBc(.4f, .32f, .08f), M_STRIPE, false);
            slogan(V(g.x, TOP + 4.1f, -158.47f), PI, "SECTOR 2 - SEALED", .08f, RGBc(.16f, .15f, .14f), M_MATTE);
            Inter bi = { V(g.x, TOP + 1.3f, -157.9f), 1.5f, I_BLAST, 0, 0, "the blast door" }; inters.push_back(bi); }
        { zcardInter = (int)inters.size(); Inter ci = { V(LAND_X, -500, 0), 1.4f, I_ZCARD, 0, 0, "take the access card" }; inters.push_back(ci); }   // moved to the body when it drops
        spot[SP_LAND_START] = { P(0, .3f, 3), 0 }; spot[SP_LAND_TOP] = { P(9.5f, TOP, -21), -.45f };
    }
    void build() {
        mesh.clear(); boxes.clear(); for (auto& b : bucket) b.clear(); farBoxes.clear(); lamps.clear(); inters.clear(); sounds.clear(); wake.clear(); roads.clear(); pads.clear(); for (int i = 0; i < 3; i++) watchSpots[i].clear();
        for (const auto& R : ROADS_PX) { Road r; for (int i = 0; i < 24 && R[i] > 0; i += 2) r.pts.push_back(V(wxOf(R[i]), 0, wzOf(R[i + 1]))); roads.push_back(r); }
        pad(545, 274, 9); pad(650, 150, 34); pad(668, 218, 13); pad(600, 205, 6); pad(540, 338, 28); pad(625, 330, 16); pad(635, 392, 10); pad(656, 428, 13); pad(494, 470, 11); pad(488, 568, 9);
        pad(365, 596, 22); pad(140, 398, 18); pad(130, 492, 6); pad(178, 770, 10); pad(620, 627, 4); pad(640, 740, 4); pad(868, 806, 5); pad(885, 862, 5); pad(498, 372, 7); pad(472, 694, 7);
        buildTerrain(); buildSurface(); buildVegetation(); buildUnder(); buildLanding();
        for (int k = 0; k < 400; k++) { u32 s = 77 + k * 13; float x = rnd01(s) * 440 - 220, z = rnd01(s) * 440 - 220; if (coastAt(x, z) < 6) continue; watchSpots[0].push_back(V(x, height(x, z), z)); }
        LOG("world: %u boxes, %u lamps, %u things to touch", (u32)boxes.size(), (u32)lamps.size(), (u32)inters.size());
    }

    // ---------------------------------------------------------------- queries
    bool surface(vec3 p) const { return p.x < 1500; }
    template<class F> void eachBoxNear(float x, float z, F f) const { int k = bucketOf(x, z); if (k >= 0) for (int id : bucket[k]) f(boxes[id]); for (int id : farBoxes) f(boxes[id]); }
    // highest standable surface at or below y+step under (x,z) within radius r
    float ground(vec3 p, float r, float step) const {
        float g = surface(p) ? height(p.x, p.z) : -1e9f;
        eachBoxNear(p.x, p.z, [&](const Box& b) { float top = b.c.y + b.h.y; if (top > p.y + step) return; float dx = p.x - b.c.x, dz = p.z - b.c.z, lx = dx * b.cs + dz * b.sn, lz = -dx * b.sn + dz * b.cs; if (fabsf(lx) < b.h.x + r * .5f && fabsf(lz) < b.h.z + r * .5f) g = tmax(g, top); });
        return g;
    }
    float ceiling(vec3 p, float r, float headY) const {
        float c = 1e9f; eachBoxNear(p.x, p.z, [&](const Box& b) { float bot = b.c.y - b.h.y; if (bot < p.y + .5f) return; float dx = p.x - b.c.x, dz = p.z - b.c.z, lx = dx * b.cs + dz * b.sn, lz = -dx * b.sn + dz * b.cs; if (fabsf(lx) < b.h.x + r * .5f && fabsf(lz) < b.h.z + r * .5f) c = tmin(c, bot); }); (void)headY; return c;
    }
    // push a standing cylinder (feet y0, height ht) out of every box it overlaps; boxes whose top is within `step` of the feet are stepped onto, not pushed against
    void collide(vec3& p, float r, float ht, float step) const {
        for (int it = 0; it < 3; it++) eachBoxNear(p.x, p.z, [&](const Box& b) {
            float top = b.c.y + b.h.y, bot = b.c.y - b.h.y; if (top <= p.y + step || bot >= p.y + ht) return;
            float dx = p.x - b.c.x, dz = p.z - b.c.z, lx = dx * b.cs + dz * b.sn, lz = -dx * b.sn + dz * b.cs;
            float ox = b.h.x + r - fabsf(lx), oz = b.h.z + r - fabsf(lz); if (ox <= 0 || oz <= 0) return;
            if (ox < oz) lx += lx > 0 ? ox : -ox; else lz += lz > 0 ? oz : -oz;
            p.x = b.c.x + lx * b.cs - lz * b.sn; p.z = b.c.z + lx * b.sn + lz * b.cs; });
    }
    bool segHitsBox(vec3 a, vec3 d, float tmaxv, const Box& b) const {   // slab test in the box's frame
        vec3 ra = a - b.c; float ax = ra.x * b.cs + ra.z * b.sn, az = -ra.x * b.sn + ra.z * b.cs, dx = d.x * b.cs + d.z * b.sn, dz = -d.x * b.sn + d.z * b.cs;
        float o[3] = { ax, ra.y, az }, v[3] = { dx, d.y, dz }, hh[3] = { b.h.x, b.h.y, b.h.z }, t0 = 0, t1 = tmaxv;
        for (int i = 0; i < 3; i++) { if (fabsf(v[i]) < 1e-6f) { if (fabsf(o[i]) > hh[i]) return false; continue; } float ta = (-hh[i] - o[i]) / v[i], tb = (hh[i] - o[i]) / v[i]; if (ta > tb) { float t = ta; ta = tb; tb = t; } t0 = tmax(t0, ta); t1 = tmin(t1, tb); if (t0 > t1) return false; }
        return true;
    }
    bool sees(vec3 a, vec3 b) const {
        vec3 d = b - a; float L = len(d); if (L < 1e-3f) return true; d = d * (1 / L);
        if (surface(a)) for (float t = 2; t < L; t += 2) { vec3 p = a + d * t; if (p.y < height(p.x, p.z)) return false; }
        int steps = (int)(L / BC) + 1; std::vector<int> done;
        for (int s = 0; s <= steps; s++) { vec3 p = a + d * tmin(L, s * BC); int k = bucketOf(p.x, p.z); if (k < 0) continue; for (int id : bucket[k]) { if (std::find(done.begin(), done.end(), id) != done.end()) continue; done.push_back(id); if (segHitsBox(a, d, L, boxes[id])) return false; } }
        return true;
    }
};
