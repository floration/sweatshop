// world.h - the meat: block types, chunked voxel storage, procedural anatomy (terrain), meshing and ray casts.
#pragma once
#include "base.h"
#include <unordered_map>

enum Block : u8 {
    AIR, SKIN, FLESH, FAT, MUSCLE, BONE, BEDBONE, MARROW, TEETH, VEIN, GRISTLE, PUS, HAIR, BLOOD, EYE,
    BONEBRICK, BLADDER, HEART, STOMACH, BRAIN, I_ICHOR, I_COUNT
};
// Shading-only types used by dynamic geometry.
enum { T_OUTLINE = 30, T_CRACK = 31, T_PUPIL = 32, T_JAW = 33, T_SHADOW = 34 };

struct BlockInfo { const char* name; bool solid, opaque, natural, placeable; float hardness; u8 drop, dropN; u32 rgb; const char* desc; };
static const BlockInfo BI[I_COUNT] = {
    { "air",        false, false, false, false, 0,    AIR, 0, 0x000000, "" },
    { "Skin",       true,  true,  true,  true,  0.45f, SKIN, 1, 0xd9a088, "the crust of the world" },
    { "Flesh",      true,  true,  true,  true,  0.55f, FLESH, 1, 0xc0505a, "soft red meat" },
    { "Fat",        true,  true,  true,  true,  0.40f, FAT, 1, 0xe8cf78, "yellow and greasy" },
    { "Muscle",     true,  true,  true,  true,  0.85f, MUSCLE, 1, 0x8c1c22, "stringy red fibre" },
    { "Bone",       true,  true,  true,  true,  1.60f, BONE, 1, 0xe4dcc0, "hard and white" },
    { "Bedbone",    true,  true,  false, false, 1e9f, AIR, 0, 0x6a6050, "the floor of everything" },
    { "Marrow",     true,  true,  true,  true,  0.90f, MARROW, 1, 0xb84a24, "rich and red" },
    { "Teeth",      true,  true,  true,  true,  2.20f, TEETH, 1, 0xf4f0e6, "enamel" },
    { "Vein",       true,  true,  true,  false, 0.70f, BLOOD, 2, 0x50306a, "bleeds when cut" },
    { "Gristle",    true,  true,  true,  true,  1.10f, GRISTLE, 1, 0xb8c8cc, "chewy cartilage" },
    { "Pus",        true,  true,  true,  true,  0.30f, PUS, 1, 0xd8e060, "glows faintly" },
    { "Hair",       false, false, true,  true,  0.10f, HAIR, 1, 0x2a1a14, "coarse strands" },
    { "Blood",      false, false, false, true,  1e9f, BLOOD, 1, 0x7a0a12, "thick, warm" },
    { "Eye",        true,  true,  true,  true,  0.60f, EYE, 1, 0xf0eee8, "it watches" },
    { "Bone Brick", true,  true,  false, true,  1.40f, BONEBRICK, 1, 0xd8ccaa, "building block" },
    { "Bladder",    true,  true,  false, true,  0.50f, BLADDER, 1, 0xd8c060, "storage: haulers fill it" },
    { "Heart",      true,  true,  false, true,  0.60f, HEART, 1, 0xa01020, "place on 2 body blocks" },
    { "Stomach",    true,  true,  false, true,  0.60f, STOMACH, 1, 0x8aa050, "digester body block" },
    { "Brain",      true,  true,  false, true,  0.80f, BRAIN, 1, 0xe0a0b0, "the sovereign" },
    { "Ichor",      false, false, false, false, 0,    I_ICHOR, 1, 0x60f0a0, "digested essence" },
};
static inline bool isSolid(int b) { return b < I_COUNT && BI[b].solid; }
static inline bool isOpaque(int b) { return b < I_COUNT && BI[b].opaque; }

static const int CX = 16, CZ = 16, CH = 80, SEA = 25;
static u32 g_seed = 1337;

// Vertex for everything in 3D: position, packed data (type | ao<<8 | light<<10 | wobble<<15 | extra<<16), packed normal.
struct VV { float x, y, z; u32 d; u32 n; };
static inline u32 packN(vec3 n) { auto c = [](float f) { return (u32)(u8)(int8_t)(int)lrintf(clampf(f, -1, 1) * 127); }; return c(n.x) | c(n.y) << 8 | c(n.z) << 16; }
static inline u32 packD(int type, int ao, int light, int wobble, int extra) { return (u32)type | (u32)ao << 8 | (u32)light << 10 | (u32)wobble << 15 | (u32)extra << 16; }

struct GpuMesh { void* buf; void* mem; u32 count; };

struct Chunk {
    int cx, cz; u8 b[CH * CZ * CX]; bool dirty, modified, meshed; GpuMesh mesh[2]; int version;
    u8& at(int x, int y, int z) { return b[(y * CZ + z) * CX + x]; }
};

// ---------------------------------------------------------------------------------------------- terrain shape
static float terrainHeight(int x, int z) {
    float n1 = fbm2(x * 0.0105f, z * 0.0105f, 4, g_seed);
    float n2 = noise2(x * 0.033f + 40, z * 0.033f - 17, g_seed + 7);
    float n3 = fbm2(x * 0.003f, z * 0.003f, 2, g_seed + 99);   // continents of flesh vs. seas of blood
    float bulge = tmax(0.0f, n2); bulge = bulge * bulge * 16;
    float h = 29 + n1 * 13 + bulge + n3 * 9;
    return clampf(h, 4, CH - 14);
}

struct RibCage { bool on; int x0, z0, len, rad, base; bool alongX; };
static RibCage ribcageFor(int rx, int rz) {
    RibCage r = {}; u32 h = hash3(rx, 77, rz, g_seed);
    if ((h & 0xff) > 110) return r;
    r.on = true; r.alongX = (h >> 8) & 1; r.len = 22 + (h >> 9) % 22; r.rad = 8 + (h >> 14) % 6;
    r.x0 = rx * 112 + 20 + (h >> 18) % 60; r.z0 = rz * 112 + 20 + (h >> 24) % 60;
    r.base = (int)terrainHeight(r.x0 + (r.alongX ? r.len / 2 : 0), r.z0 + (r.alongX ? 0 : r.len / 2)) - 3;
    if (r.base < SEA - 2) r.base = SEA - 2;
    return r;
}

static void generateChunk(Chunk* c) {
    memset(c->b, 0, sizeof c->b);
    int ox = c->cx * CX, oz = c->cz * CZ; int hts[CZ][CX];
    for (int z = 0; z < CZ; z++) for (int x = 0; x < CX; x++) {
        int wx = ox + x, wz = oz + z; int h = (int)terrainHeight(wx, wz); hts[z][x] = h;
        for (int y = 0; y < CH; y++) {
            u8 t = AIR;
            if (y == 0) t = BEDBONE;
            else if (y < h) {
                int depth = h - 1 - y;
                if (depth == 0) t = h <= SEA + 1 ? FLESH : SKIN;
                else if (depth < 4) t = FLESH;
                else {
                    float fatn = noise3(wx * 0.06f, y * 0.09f, wz * 0.06f, g_seed + 3);
                    if (y < 5) t = BONE;
                    else if (fatn > 0.45f) t = FAT;
                    else if (depth > 11) t = MUSCLE;
                    else t = FLESH;
                    float vn = noise3(wx * 0.07f, y * 0.07f, wz * 0.07f, g_seed + 11);
                    if (fabsf(vn) < 0.035f) t = VEIN;
                    else if (noise3(wx * 0.17f, y * 0.17f, wz * 0.17f, g_seed + 21) > 0.80f) t = TEETH;
                    else if (y < 24 && noise3(wx * 0.14f, y * 0.14f, wz * 0.14f, g_seed + 31) > 0.74f) t = MARROW;
                    else if (noise3(wx * 0.11f, y * 0.11f, wz * 0.11f, g_seed + 41) > 0.76f) t = GRISTLE;
                    else if (noise3(wx * 0.2f, y * 0.2f, wz * 0.2f, g_seed + 51) > 0.84f) t = PUS;
                }
                // arteries: tunnels where two noise fields both cross zero
                if (y > 2) {
                    float a = noise3(wx * 0.035f, y * 0.05f, wz * 0.035f, g_seed + 61), b = noise3(wx * 0.035f, y * 0.05f, wz * 0.035f, g_seed + 71);
                    if (a * a + b * b < 0.006f && (depth > 2 || y > SEA + 2)) t = AIR;
                }
            } else if (y < SEA) t = BLOOD;
            c->at(x, y, z) = t;
        }
    }
    // Surface decoration: hair, polyps, eyes, molars.
    for (int z = 0; z < CZ; z++) for (int x = 0; x < CX; x++) {
        int wx = ox + x, wz = oz + z, h = hts[z][x]; if (h <= SEA || h >= CH - 10) continue;
        if (c->at(x, h - 1, z) != SKIN) continue;
        float r = hashf(wx, 5, wz, g_seed);
        bool inner = x >= 1 && x < CX - 1 && z >= 1 && z < CZ - 1;
        if (inner && r < 0.0035f) {   // polyp: gristle stalk with a pus head
            int sh = 3 + hash3(wx, 6, wz, g_seed) % 4;
            for (int i = 0; i < sh; i++) c->at(x, h + i, z) = GRISTLE;
            for (int dy = 0; dy < 3; dy++) for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
                if (dy != 1 && dx && dz) continue; if (dy == 2 && (dx || dz)) continue; int yy = h + sh + dy - 1; if (yy < CH) c->at(x + dx, yy, z + dz) = PUS; }
        } else if (r < 0.0050f) { c->at(x, h - 1, z) = EYE; if (r < 0.0042f && h < CH - 1) c->at(x, h, z) = EYE; }
        else if (inner && r < 0.0068f) { int th = 2 + hash3(wx, 8, wz, g_seed) % 3; for (int i = 0; i < th; i++) { c->at(x, h + i, z) = TEETH; if (i < th - 1) c->at(x + 1, h + i, z) = TEETH; } }
        else { float pn = noise2(wx * 0.08f, wz * 0.08f, g_seed + 81); if (pn > 0.15f && r < 0.06f + pn * 0.5f) { int hh = 1 + hash3(wx, 9, wz, g_seed) % 2; for (int i = 0; i < hh; i++) c->at(x, h + i, z) = HAIR; } }
    }
    // Ribcages: arches of bone with a marrow-cored spine along the top.
    int rx0 = ifloor(ox / 112.0f), rz0 = ifloor(oz / 112.0f);
    for (int rz = rz0 - 1; rz <= rz0 + 1; rz++) for (int rx = rx0 - 1; rx <= rx0 + 1; rx++) {
        RibCage rc = ribcageFor(rx, rz); if (!rc.on) continue;
        auto put = [&](int wx, int y, int wz, u8 t) { int lx = wx - ox, lz = wz - oz; if (lx < 0 || lz < 0 || lx >= CX || lz >= CZ || y < 1 || y >= CH) return; c->at(lx, y, lz) = t; };
        for (int s = 0; s <= rc.len; s++) {
            int ax = rc.alongX ? rc.x0 + s : rc.x0, az = rc.alongX ? rc.z0 : rc.z0 + s;
            int top = rc.base + (int)(rc.rad * 1.25f);
            for (int w = -1; w <= 1; w++) for (int dy = 0; dy < 2; dy++) put(ax + (rc.alongX ? 0 : w), top + dy, az + (rc.alongX ? w : 0), (w == 0 && dy == 0) ? MARROW : BONE);
            if (s % 4 != 0 || s == 0 || s == rc.len) continue;
            float rr = rc.rad * (1.0f - 0.35f * fabsf(s / (float)rc.len - 0.5f));
            for (int i = 0; i <= 80; i++) {
                float th = PI * i / 80.0f; int lat = (int)lrintf(cosf(th) * rr), up = (int)lrintf(sinf(th) * rr * 1.25f);
                for (int k = 0; k < 2; k++) put(ax + (rc.alongX ? 0 : lat), rc.base + up + k, az + (rc.alongX ? lat : 0), BONE);
            }
        }
    }
    c->dirty = true; c->modified = false; c->meshed = false; c->version = 0;
}

// ---------------------------------------------------------------------------------------------- world
static inline u64 ckey(int cx, int cz) { return ((u64)(u32)cx << 32) | (u32)cz; }

struct World {
    std::unordered_map<u64, Chunk*> map;
    std::unordered_map<u64, std::vector<u8>> saved;   // chunks read from the save file, applied when first generated

    Chunk* find(int cx, int cz) { auto it = map.find(ckey(cx, cz)); return it == map.end() ? 0 : it->second; }
    Chunk* need(int cx, int cz) {
        Chunk* c = find(cx, cz); if (c) return c;
        c = new Chunk(); memset(c->mesh, 0, sizeof c->mesh); c->cx = cx; c->cz = cz; generateChunk(c);
        auto s = saved.find(ckey(cx, cz)); if (s != saved.end() && s->second.size() == sizeof c->b) { memcpy(c->b, s->second.data(), sizeof c->b); c->modified = true; }
        map[ckey(cx, cz)] = c; return c;
    }
    int get(int x, int y, int z) {
        if (y < 0) return BEDBONE; if (y >= CH) return AIR;
        Chunk* c = find(x >> 4, z >> 4); if (!c) return AIR; return c->at(x & 15, y, z & 15);
    }
    void set(int x, int y, int z, int t) {
        if (y < 1 || y >= CH) return; Chunk* c = need(x >> 4, z >> 4); c->at(x & 15, y, z & 15) = (u8)t; c->dirty = true; c->modified = true;
        int lx = x & 15, lz = z & 15;
        if (lx == 0) { Chunk* n = find((x >> 4) - 1, z >> 4); if (n) n->dirty = true; }
        if (lx == 15) { Chunk* n = find((x >> 4) + 1, z >> 4); if (n) n->dirty = true; }
        if (lz == 0) { Chunk* n = find(x >> 4, (z >> 4) - 1); if (n) n->dirty = true; }
        if (lz == 15) { Chunk* n = find(x >> 4, (z >> 4) + 1); if (n) n->dirty = true; }
    }
    // Highest y whose block is solid (or blood) in a column, -1 if none.
    int topSolid(int x, int z, bool countBlood = true) { for (int y = CH - 1; y >= 0; y--) { int b = get(x, y, z); if (isSolid(b) || (countBlood && b == BLOOD)) return y; } return -1; }

    bool raycast(vec3 o, vec3 d, float maxD, int hit[3], int prev[3]) {
        int x = ifloor(o.x), y = ifloor(o.y), z = ifloor(o.z); int sx = d.x > 0 ? 1 : -1, sy = d.y > 0 ? 1 : -1, sz = d.z > 0 ? 1 : -1;
        float tdx = fabsf(1 / (d.x == 0 ? 1e-9f : d.x)), tdy = fabsf(1 / (d.y == 0 ? 1e-9f : d.y)), tdz = fabsf(1 / (d.z == 0 ? 1e-9f : d.z));
        float tx = (sx > 0 ? (x + 1 - o.x) : (o.x - x)) * tdx, ty = (sy > 0 ? (y + 1 - o.y) : (o.y - y)) * tdy, tz = (sz > 0 ? (z + 1 - o.z) : (o.z - z)) * tdz;
        int px = x, py = y, pz = z;
        for (int i = 0; i < 256; i++) {
            int b = get(x, y, z);
            if (b != AIR && b != BLOOD) { hit[0] = x; hit[1] = y; hit[2] = z; prev[0] = px; prev[1] = py; prev[2] = pz; return true; }
            px = x; py = y; pz = z;
            if (tx < ty && tx < tz) { if (tx > maxD) break; x += sx; tx += tdx; }
            else if (ty < tz) { if (ty > maxD) break; y += sy; ty += tdy; }
            else { if (tz > maxD) break; z += sz; tz += tdz; }
        }
        return false;
    }
};

// ---------------------------------------------------------------------------------------------- mesher
static const int FACE_N[6][3] = { {1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1} };
static const int FACE_C[6][4][3] = {
    { {1,0,0},{1,1,0},{1,1,1},{1,0,1} }, { {0,0,1},{0,1,1},{0,1,0},{0,0,0} },
    { {0,1,0},{0,1,1},{1,1,1},{1,1,0} }, { {0,0,1},{0,0,0},{1,0,0},{1,0,1} },
    { {1,0,1},{1,1,1},{0,1,1},{0,0,1} }, { {0,0,0},{0,1,0},{1,1,0},{1,0,0} } };

struct Mesher {
    static const int PX = CX + 2, PZ = CZ + 2;
    u8 pad[CH][PZ][PX]; int top[PZ][PX];
    int g(int x, int y, int z) { if (y < 0) return BEDBONE; if (y >= CH) return AIR; return pad[y][z + 1][x + 1]; }
    int lightAt(int x, int y, int z) { if (y >= CH) return 31; int t = top[z + 1][x + 1]; if (y > t) return 31; return tmax(3, 31 - (t - y) * 3); }

    void build(World& w, Chunk* c, std::vector<VV>& op, std::vector<VV>& lq) {
        op.clear(); lq.clear();
        for (int dz = -1; dz <= CZ; dz++) for (int dx = -1; dx <= CX; dx++) {
            int wx = c->cx * CX + dx, wz = c->cz * CZ + dz; Chunk* n = w.find(wx >> 4, wz >> 4);
            for (int y = 0; y < CH; y++) pad[y][dz + 1][dx + 1] = n ? n->at(wx & 15, y, wz & 15) : AIR;
            int t = -1; for (int y = CH - 1; y >= 0; y--) { int b = pad[y][dz + 1][dx + 1]; if (b != AIR && b != HAIR) { t = y; break; } } top[dz + 1][dx + 1] = t;
        }
        float ox = (float)(c->cx * CX), oz = (float)(c->cz * CZ);
        for (int y = 0; y < CH; y++) for (int z = 0; z < CZ; z++) for (int x = 0; x < CX; x++) {
            int b = pad[y][z + 1][x + 1]; if (b == AIR) continue;
            if (b == HAIR) {   // two crossed quads
                int L = lightAt(x, y, z); float bx = ox + x, bz = oz + z; u32 d0 = packD(HAIR, 3, L, 1, 0), d1 = packD(HAIR, 3, L, 1, 255), nn = packN(V(0, 1, 0));
                float q[2][4][3] = { { {0.15f,0,0.15f},{0.85f,0,0.85f},{0.85f,1,0.85f},{0.15f,1,0.15f} }, { {0.85f,0,0.15f},{0.15f,0,0.85f},{0.15f,1,0.85f},{0.85f,1,0.15f} } };
                for (int k = 0; k < 2; k++) { int ix[6] = { 0,1,2,0,2,3 }; for (int i = 0; i < 6; i++) { float* p = q[k][ix[i]]; VV v = { bx + p[0], y + p[1], bz + p[2], p[1] > 0.5f ? d1 : d0, nn }; op.push_back(v); } }
                continue;
            }
            bool liquid = b == BLOOD;
            for (int f = 0; f < 6; f++) {
                int nx = x + FACE_N[f][0], ny = y + FACE_N[f][1], nz = z + FACE_N[f][2]; int nb = g(nx, ny, nz);
                if (liquid) { if (nb == BLOOD || isOpaque(nb)) continue; }
                else if (isOpaque(nb)) continue;
                int L = lightAt(nx, ny, nz);
                int ao[4];
                int na = f / 2, ua = (na + 1) % 3, va = (na + 2) % 3;
                for (int k = 0; k < 4; k++) {
                    if (liquid) { ao[k] = 3; continue; }
                    int su = FACE_C[f][k][ua] ? 1 : -1, sv = FACE_C[f][k][va] ? 1 : -1;
                    int p[3] = { nx, ny, nz }, pu[3] = { nx, ny, nz }, pv[3] = { nx, ny, nz }, puv[3];
                    pu[ua] += su; pv[va] += sv; memcpy(puv, pu, sizeof puv); puv[va] += sv; (void)p;
                    int s1 = isOpaque(g(pu[0], pu[1], pu[2])), s2 = isOpaque(g(pv[0], pv[1], pv[2])), cc = isOpaque(g(puv[0], puv[1], puv[2]));
                    ao[k] = (s1 && s2) ? 0 : 3 - (s1 + s2 + cc);
                }
                bool wob = !liquid && BI[b].natural; float lower = (liquid && g(x, y + 1, z) != BLOOD) ? 0.14f : 0.0f;
                VV v[4]; u32 nn = packN(V((float)FACE_N[f][0], (float)FACE_N[f][1], (float)FACE_N[f][2]));
                for (int k = 0; k < 4; k++) { v[k].x = ox + x + FACE_C[f][k][0]; v[k].y = y + FACE_C[f][k][1] - (FACE_C[f][k][1] ? lower : 0); v[k].z = oz + z + FACE_C[f][k][2]; v[k].d = packD(b, ao[k], L, wob, f); v[k].n = nn; }
                std::vector<VV>& out = liquid ? lq : op;
                if (ao[0] + ao[2] < ao[1] + ao[3]) { VV t[6] = { v[1], v[2], v[3], v[1], v[3], v[0] }; out.insert(out.end(), t, t + 6); }
                else { VV t[6] = { v[0], v[1], v[2], v[0], v[2], v[3] }; out.insert(out.end(), t, t + 6); }
            }
        }
    }
};
