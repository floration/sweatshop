// world.h - the meat: block types, biomes, chunked voxel storage, procedural anatomy (terrain), meshing and ray casts.
#pragma once
#include "base.h"
#include <unordered_map>

enum Block : u8 {
    AIR, SKIN, FLESH, FAT, MUSCLE, BONE, BEDBONE, MARROW, TEETH, VEIN, GRISTLE, PUS, HAIR, BLOOD, EYE,
    BONEBRICK, BLADDER, HEART, STOMACH, BRAIN, GUTWALL, BILE, INTESTINE, TUMOR, CYST, NERVE, LIVER, WOMB,
    I_ICHOR, I_CLUB, I_SPEAR, I_JAW,
    SINEW, GOB, MAGGOT, EGG, BOIL, FACE, ARM, HUNG, I_COUNT  // new things go at the end so old saves keep their block numbers
};
// Shading-only types used by dynamic geometry.
enum { T_OUTLINE = 40, T_CRACK, T_PUPIL, T_FLY, T_TICK, T_LEECH, T_RAIN, T_SPORE, T_SPLAT, T_PUSSPLAT, T_VOMIT, T_RAW, T_BIGEYE, T_HIDE, T_SAC, T_DEAD };

struct BlockInfo { const char* name; bool solid, opaque, natural, placeable; float hardness; u8 drop, dropN; u32 rgb; int glow; int food; };
static const BlockInfo BI[I_COUNT] = {
    { "air",         false, false, false, false, 0,     AIR, 0, 0x000000, 0, 0 },
    { "Skin",        true,  true,  true,  true,  0.45f, SKIN, 1, 0xd9a088, 0, 0 },
    { "Flesh",       true,  true,  true,  true,  0.55f, FLESH, 1, 0xc0505a, 0, 8 },
    { "Fat",         true,  true,  true,  true,  0.40f, FAT, 1, 0xe8cf78, 0, 12 },
    { "Muscle",      true,  true,  true,  true,  0.85f, MUSCLE, 1, 0x8c1c22, 0, 10 },
    { "Bone",        true,  true,  true,  true,  1.60f, BONE, 1, 0xe4dcc0, 0, 0 },
    { "Bedbone",     true,  true,  false, false, 1e9f,  AIR, 0, 0x6a6050, 0, 0 },
    { "Marrow",      true,  true,  true,  true,  0.90f, MARROW, 1, 0xb84a24, 0, 28 },
    { "Teeth",       true,  true,  true,  true,  2.20f, TEETH, 1, 0xf4f0e6, 0, 0 },
    { "Vein",        true,  true,  true,  false, 0.70f, BLOOD, 2, 0x50306a, 0, 0 },
    { "Gristle",     true,  true,  true,  true,  1.10f, GRISTLE, 1, 0xb8c8cc, 0, 0 },
    { "Pus",         true,  false, true,  true,  0.30f, PUS, 1, 0xd8e060, 26, 0 },
    { "Hair",        false, false, true,  true,  0.10f, HAIR, 1, 0x2a1a14, 0, 0 },
    { "Blood",       false, false, false, true,  1e9f,  BLOOD, 1, 0x7a0a12, 0, 5 },
    { "Eye",         true,  false, true, true,  0.60f, EYE, 1, 0xf0eee8, 0, 6 },
    { "Bone Brick",  true,  true,  false, true,  1.40f, BONEBRICK, 1, 0xd8ccaa, 0, 0 },
    { "Bladder",     true,  true,  false, true,  0.50f, BLADDER, 1, 0xd8c060, 6, 0 },
    { "Heart",       true,  true,  false, true,  0.60f, HEART, 1, 0xa01020, 10, 0 },
    { "Stomach",     true,  true,  false, true,  0.60f, STOMACH, 1, 0x8aa050, 0, 0 },
    { "Brain",       true,  true,  false, true,  0.80f, BRAIN, 1, 0xe0a0b0, 22, 0 },
    { "Gut Wall",    true,  true,  true,  true,  0.50f, GUTWALL, 1, 0xb87868, 0, 0 },
    { "Bile",        false, false, false, false, 1e9f,  BILE, 1, 0x7a9a20, 10, 0 },
    { "Intestine",   true,  true,  true,  true,  0.60f, INTESTINE, 1, 0xd88890, 0, 6 },
    { "Tumor",       true,  true,  true,  true,  0.70f, TUMOR, 1, 0x7a5a78, 0, 0 },
    { "Cyst",        true,  true,  true,  true,  0.35f, PUS, 2, 0xe8e0a8, 16, 0 },
    { "Nerve",       true,  true,  true,  true,  0.80f, NERVE, 1, 0xf0e0a0, 20, 0 },
    { "Liver",       true,  true,  true,  true,  0.70f, LIVER, 1, 0x5a1414, 0, 20 },
    { "Womb",        true,  true,  false, true,  0.80f, WOMB, 1, 0xd05070, 12, 0 },
    { "Ichor",       false, false, false, false, 0,     I_ICHOR, 1, 0x60f0a0, 0, 0 },
    { "Bone Club",   false, false, false, false, 0,     I_CLUB, 1, 0xe4dcc0, 0, 0 },
    { "Tooth Spear", false, false, false, false, 0,     I_SPEAR, 1, 0xf4f0e6, 0, 0 },
    { "Jaw Pick",    false, false, false, false, 0,     I_JAW, 1, 0xc0b090, 0, 0 },
    { "Sinew",       false, false, true,  true,  0.15f, SINEW, 1, 0xb03a40, 0, 4 },
    { "Gob",         true,  false, true,  false, 1.50f, TEETH, 3, 0xb03040, 0, 0 },
    { "Maggots",     true,  true,  true,  true,  0.35f, MAGGOT, 1, 0xe8dcb0, 0, 9 },
    { "Egg",         true,  false, true,  false, 0.35f, I_ICHOR, 1, 0xd08060, 20, 0 },
    { "Boil",        true,  false, true,  false, 0.20f, PUS, 3, 0xe0b080, 14, 0 },
    { "Face",        true,  false, true,  false, 0.90f, SKIN, 2, 0xd09080, 0, 0 },
    { "Arm",         false, false, true,  false, 0.45f, SINEW, 1, 0xb04040, 0, 0 },
    { "One of the Strung", false, false, true, false, 0.80f, SINEW, 1, 0x902028, 0, 0 },
};
static inline bool isSolid(int b) { return b < I_COUNT && BI[b].solid; }
static inline bool isOpaque(int b) { return b < I_COUNT && BI[b].opaque; }
static inline bool isLiquid(int b) { return b == BLOOD || b == BILE; }
static inline bool isBall(int b) { return b == EYE || b == GOB || b == PUS || b == EGG || b == BOIL || b == FACE; }   // drawn as spheres sunk into the meat
static inline bool isWisp(int b) { return b == HAIR || b == SINEW || b == ARM || b == HUNG; }   // no shadow: crossed quads, or (arms and the Strung) drawn by the game because they move

static const int CX = 16, CZ = 16, CH = 80, SEA = 25;
static u32 g_seed = 1337;

// Vertex for everything in 3D: position, packed data, packed normal.
// d: type | ao<<8 | light<<10 | wobble<<15 | extra<<16 | glow<<24
// n: the normal, and how deep in a crease it is (top byte). m: where it is in its own material, for things that move; 0 means use the world
struct VV { float x, y, z; u32 d; u32 n; u32 m = 0; };
static inline u32 packN(vec3 n) { auto c = [](float f) { return (u32)(u8)(int8_t)(int)lrintf(clampf(f, -1, 1) * 127); }; return c(n.x) | c(n.y) << 8 | c(n.z) << 16; }
static inline u32 packD(int type, int ao, int light, int wobble, int extra, int glow = 0) { return (u32)type | (u32)ao << 8 | (u32)light << 10 | (u32)wobble << 15 | (u32)extra << 16 | (u32)tmin(31, glow) << 24; }

struct GpuMesh { void* buf; void* mem; u32 count; };

struct Chunk {
    int cx, cz; u8 b[CH * CZ * CX]; bool dirty, modified, meshed; GpuMesh mesh[2]; int version; uint32_t split;   // split: where the caverns (below y 22) start in mesh[0]
    std::vector<u32> props;   // arms and Strung in here, y<<8 | z<<4 | x, listed when it is meshed
    u8& at(int x, int y, int z) { return b[(y * CZ + z) * CX + x]; }
};

// ---------------------------------------------------------------------------------------------- biomes and terrain shape
enum Biome { B_SKIN, B_GUT, B_BONE, B_TUMOR, B_COUNT };
static const char* BIOME_NAME[B_COUNT] = { "THE SKINLANDS", "THE GUT MARSH", "THE BONE WASTES", "THE TUMOR FIELDS" };
static void biomeParams(int x, int z, float& t, float& u) { t = fbm2(x * 0.0032f + 11, z * 0.0032f - 7, 3, g_seed + 500); u = fbm2(x * 0.0032f - 40, z * 0.0032f + 23, 3, g_seed + 600); }
static int biomeAt(int x, int z) { float t, u; biomeParams(x, z, t, u); if (t > 0.18f) return B_GUT; if (t < -0.20f) return B_BONE; if (u > 0.21f) return B_TUMOR; return B_SKIN; }

static float terrainHeight(int x, int z) {
    float n1 = fbm2(x * 0.0105f, z * 0.0105f, 4, g_seed);
    float n2 = noise2(x * 0.033f + 40, z * 0.033f - 17, g_seed + 7);
    float n3 = fbm2(x * 0.003f, z * 0.003f, 2, g_seed + 99);
    float bulge = tmax(0.0f, n2); bulge = bulge * bulge * 16;
    float h = 29 + n1 * 13 + bulge + n3 * 9;
    float t, u; biomeParams(x, z, t, u);
    float wGut = smooth(0.12f, 0.24f, t), wBone = smooth(-0.14f, -0.26f, t), wTum = smooth(0.15f, 0.28f, u) * (1 - wGut) * (1 - wBone);
    float hG = 24.5f + n1 * 5 + bulge * 0.25f;
    float hB = 31 + 11 * smooth(-0.1f, 0.15f, n2) + n1 * 6;
    float lump = tmax(0.0f, noise2(x * 0.09f, z * 0.09f, g_seed + 13)); float hT = h + lump * lump * 9 + 2;
    h = lerpf(h, hG, wGut); h = lerpf(h, hB, wBone); h = lerpf(h, hT, wTum);
    return clampf(h, 4, CH - 14);
}

struct RibCage { bool on; int x0, z0, len, rad, base; bool alongX; };
static RibCage ribcageFor(int rx, int rz) {
    RibCage r = {}; u32 h = hash3(rx, 77, rz, g_seed);
    r.alongX = (h >> 8) & 1; r.len = 22 + (h >> 9) % 22; r.rad = 8 + (h >> 14) % 6;
    r.x0 = rx * 112 + 20 + (h >> 18) % 60; r.z0 = rz * 112 + 20 + (h >> 24) % 60;
    int bm = biomeAt(r.x0, r.z0); int thr = bm == B_BONE ? 230 : (bm == B_GUT ? 0 : 70);
    if ((int)(h & 0xff) > thr) return r;
    r.on = true;
    r.base = (int)terrainHeight(r.x0 + (r.alongX ? r.len / 2 : 0), r.z0 + (r.alongX ? 0 : r.len / 2)) - 3;
    if (r.base < SEA - 2) r.base = SEA - 2;
    return r;
}
struct Coil { bool on; float cx, cz, base, R; float turns; };
static Coil coilFor(int rx, int rz) {
    Coil c = {}; u32 h = hash3(rx, 91, rz, g_seed); c.cx = rx * 64 + 16 + (float)((h >> 8) % 32); c.cz = rz * 64 + 16 + (float)((h >> 16) % 32);
    if (biomeAt((int)c.cx, (int)c.cz) != B_GUT || (h & 0xff) > 170) return c;
    c.on = true; c.R = 4.5f + (h >> 24) % 4; c.turns = 2.0f + ((h >> 4) & 3) * 0.6f; c.base = terrainHeight((int)c.cx, (int)c.cz) + 1.0f; return c;
}

// The Gullets: toothed throats that open in the ground and go all the way down to a pool of bile.
struct Gullet { bool on; int x, z, top; float r; };
static Gullet gulletFor(int rx, int rz) {
    Gullet g = {}; u32 h = hash3(rx, 123, rz, g_seed); g.x = rx * 144 + 24 + (int)((h >> 8) % 96); g.z = rz * 144 + 24 + (int)((h >> 16) % 96); g.r = 3.6f + (h >> 28) * 0.13f;
    if ((h & 0xff) > 150) return g;
    g.top = (int)terrainHeight(g.x, g.z); g.on = g.top > SEA + 4 && g.top < CH - 18; return g;
}

// Every Gullet ends in the Depths, and 17 blocks from where it drops you a Mother sits on her eggs.
static void nestFor(const Gullet& g, int& x, int& z) { float a = hashf(g.x, 9, g.z, g_seed) * 2 * PI; x = g.x + (int)(cosf(a) * 17); z = g.z + (int)(sinf(a) * 17); }

// The Great Eyes: eyeballs the size of a house, sunk in the skin. The ball itself is drawn by the game; the world holds a core of gristle.
struct GreatEye { bool on; int x, y, z; };
static GreatEye greatEyeFor(int rx, int rz) {
    GreatEye e = {}; u32 h = hash3(rx, 131, rz, g_seed); e.x = rx * 128 + 16 + (int)((h >> 8) % 96); e.z = rz * 128 + 16 + (int)((h >> 16) % 96); if ((h & 0xff) > 190) return e;
    int bm = biomeAt(e.x, e.z); e.y = (int)terrainHeight(e.x, e.z); e.on = (bm == B_SKIN || bm == B_TUMOR) && e.y > SEA + 3 && e.y < CH - 16; return e;
}

// The Choirs: a pit with rows of faces round it, all turned to the middle. y is the floor. (x, 2, z) turns into a Gob once it has sung for you.
struct Choir { bool on; int x, y, z; };
static Choir choirFor(int rx, int rz) {
    Choir c = {}; u32 h = hash3(rx, 141, rz, g_seed); c.x = rx * 160 + 24 + (int)((h >> 8) % 112); c.z = rz * 160 + 24 + (int)((h >> 16) % 112); if ((h & 0xff) > 170) return c;
    int bm = biomeAt(c.x, c.z), t = (int)terrainHeight(c.x, c.z); c.y = t - 4; if ((bm != B_SKIN && bm != B_TUMOR) || t < SEA + 7 || t > CH - 24) return c;
    auto near_ = [&](int x, int z) { return abs(x - c.x) < 32 && abs(z - c.z) < 32; };
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { Gullet g = gulletFor(ifloor(c.x / 144.0f) + i, ifloor(c.z / 144.0f) + j); if (g.on && near_(g.x, g.z)) return c; GreatEye e = greatEyeFor(ifloor(c.x / 128.0f) + i, ifloor(c.z / 128.0f) + j); if (e.on && near_(e.x, e.z)) return c; }
    c.on = true; return c;
}

// The Dinners: a small house of skin with a table in it. y is the floor. (x, 2, z) turns into a Gob once it is over.
struct Dinner { bool on; int x, y, z; };
static Dinner dinnerFor(int rx, int rz) {
    static std::unordered_map<u64, Dinner> memo; static u32 seed = 0; if (seed != g_seed) { memo.clear(); seed = g_seed; }
    u64 key = (u64)(u32)rx << 32 | (u32)rz; auto it = memo.find(key); if (it != memo.end()) return it->second;
    Dinner d = {}; u32 h = hash3(rx, 151, rz, g_seed); d.x = rx * 176 + 24 + (int)((h >> 8) % 128); d.z = rz * 176 + 24 + (int)((h >> 16) % 128); d.y = (int)terrainHeight(d.x, d.z); d.on = (h & 0xff) < 200 && biomeAt(d.x, d.z) != B_GUT && d.y > SEA + 3 && d.y < CH - 20;
    auto near_ = [&](int x, int z) { return abs(x - d.x) < 28 && abs(z - d.z) < 28; };
    for (int j = -1; j <= 1 && d.on; j++) for (int i = -1; i <= 1; i++) { Gullet g = gulletFor(ifloor(d.x / 144.0f) + i, ifloor(d.z / 144.0f) + j); GreatEye e = greatEyeFor(ifloor(d.x / 128.0f) + i, ifloor(d.z / 128.0f) + j); Choir c = choirFor(ifloor(d.x / 160.0f) + i, ifloor(d.z / 160.0f) + j); if ((g.on && near_(g.x, g.z)) || (e.on && near_(e.x, e.z)) || (c.on && near_(c.x, c.z))) d.on = false; }
    memo[key] = d; return d;
}

// The Depths: caverns under everything, from y 3 to about 20. False where the meat is solid.
static bool depthsAt(int x, int z, int h, const std::vector<Gullet>& gs, int& fl, int& ce, float& nest) {
    float m = fbm2(x * 0.018f, z * 0.018f, 2, g_seed + 301); nest = 0; float boost = 0;
    for (const Gullet& g : gs) { float dx = (float)(x - g.x), dz = (float)(z - g.z), d = sqrtf(dx * dx + dz * dz); boost = tmax(boost, 1 - smooth(9, 22, d)); int nx, nz; nestFor(g, nx, nz); dx = (float)(x - nx); dz = (float)(z - nz); d = sqrtf(dx * dx + dz * dz); nest = tmax(nest, 1 - smooth(8, 16, d)); }
    boost = tmax(boost, nest); m = tmax(m, boost * 0.5f); float w = clampf((m + 0.02f) / 0.28f, 0, 1); if (w <= 0) return false;
    if (boost < 0.3f && noise2(x * 0.17f, z * 0.17f, g_seed + 305) > 0.60f) return false;   // pillars
    float f = 5.4f + noise2(x * 0.06f, z * 0.06f, g_seed + 303) * 2.6f; f = lerpf(f, 6.0f, nest); fl = (int)f; ce = tmin((int)(f + 1 + w * (11 + noise2(x * 0.09f, z * 0.09f, g_seed + 304) * 3.5f)), h - 6); return ce - fl >= 3;
}

static void generateChunk(Chunk* c) {
    memset(c->b, 0, sizeof c->b);
    int ox = c->cx * CX, oz = c->cz * CZ; int hts[CZ][CX]; u8 bio[CZ][CX];
    for (int z = 0; z < CZ; z++) for (int x = 0; x < CX; x++) {
        int wx = ox + x, wz = oz + z; int h = (int)terrainHeight(wx, wz); hts[z][x] = h; int bm = biomeAt(wx, wz); bio[z][x] = (u8)bm;
        u8 top = bm == B_GUT ? GUTWALL : bm == B_BONE ? BONE : bm == B_TUMOR ? TUMOR : SKIN;
        if (bm == B_BONE && noise2(wx * 0.12f, wz * 0.12f, g_seed + 5) > 0.45f) top = SKIN;
        u8 sub = bm == B_GUT ? GUTWALL : bm == B_BONE ? BONE : bm == B_TUMOR ? TUMOR : FLESH;
        u8 liq = bm == B_GUT ? BILE : BLOOD;
        for (int y = 0; y < CH; y++) {
            u8 t = AIR;
            if (y == 0) t = BEDBONE;
            else if (y < h) {
                int depth = h - 1 - y;
                if (depth == 0) t = (h <= SEA + 1 && bm == B_SKIN) ? FLESH : top;
                else if (depth < 3) t = sub;
                else if (depth < 4) t = FLESH;
                else {
                    float fatn = noise3(wx * 0.06f, y * 0.09f, wz * 0.06f, g_seed + 3);
                    if (y < 5) t = BONE;
                    else if (fatn > 0.45f) t = FAT;
                    else if (depth > 11) t = MUSCLE;
                    else t = FLESH;
                    float vn = noise3(wx * 0.07f, y * 0.07f, wz * 0.07f, g_seed + 11);
                    if (fabsf(vn) < 0.035f) t = VEIN;
                    else if (y < 32 && fabsf(noise3(wx * 0.09f, y * 0.09f, wz * 0.09f, g_seed + 17)) < 0.02f) t = NERVE;
                    else if (noise3(wx * 0.17f, y * 0.17f, wz * 0.17f, g_seed + 21) > (bm == B_BONE ? 0.70f : 0.80f)) t = TEETH;
                    else if ((y < 24 || bm == B_BONE) && noise3(wx * 0.14f, y * 0.14f, wz * 0.14f, g_seed + 31) > 0.74f) t = MARROW;
                    else if (noise3(wx * 0.11f, y * 0.11f, wz * 0.11f, g_seed + 41) > 0.76f) t = GRISTLE;
                    else if (y < 38 && noise3(wx * 0.08f, y * 0.1f, wz * 0.08f, g_seed + 45) > 0.72f) t = LIVER;
                    else if (noise3(wx * 0.13f, y * 0.13f, wz * 0.13f, g_seed + 47) > 0.80f) t = MAGGOT;
                    else if (noise3(wx * 0.2f, y * 0.2f, wz * 0.2f, g_seed + 51) > (bm == B_TUMOR ? 0.70f : 0.84f)) t = bm == B_TUMOR ? CYST : PUS;
                }
                // arteries: tunnels where two noise fields both cross zero; the deep ones are full of blood
                if (y > 2) {
                    float a = noise3(wx * 0.035f, y * 0.05f, wz * 0.035f, g_seed + 61), b = noise3(wx * 0.035f, y * 0.05f, wz * 0.035f, g_seed + 71);
                    if (a * a + b * b < 0.006f && (depth > 2 || y > SEA + 2)) t = y < 9 ? BLOOD : AIR;
                }
            } else if (y < SEA) t = liq;
            c->at(x, y, z) = t;
        }
    }
    // The Depths
    std::vector<Gullet> gs; { int qx = ifloor(ox / 144.0f), qz = ifloor(oz / 144.0f); for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { Gullet g = gulletFor(qx + i, qz + j); if (g.on) gs.push_back(g); } }
    for (int z = 0; z < CZ; z++) for (int x = 0; x < CX; x++) {
        int wx = ox + x, wz = oz + z, fl, ce; float nest; if (!depthsAt(wx, wz, hts[z][x], gs, fl, ce, nest)) continue;
        for (int y = fl; y < ce; y++) c->at(x, y, z) = y < 5 ? BLOOD : AIR;
        float k = noise2(wx * 0.07f, wz * 0.07f, g_seed + 311), k2 = noise2(wx * 0.09f, wz * 0.09f, g_seed + 312), r = hashf(wx, 15, wz, g_seed), r2 = hashf(wx, 16, wz, g_seed); u32 hh = hash3(wx, 17, wz, g_seed);
        u8 fb = k > 0.35f ? MAGGOT : k > 0.0f ? INTESTINE : k > -0.4f ? GUTWALL : LIVER; for (int y = tmax(1, fl - 2); y < fl; y++) c->at(x, y, z) = fb;
        for (int y = ce; y < ce + 2; y++) c->at(x, y, z) = k2 > 0.1f ? INTESTINE : k2 > -0.3f ? GUTWALL : MUSCLE;
        if (fl >= 5) {   // what grows down there
            float eggs = tmax(k2 > 0.25f ? 0.16f : 0.006f, nest * 0.34f * (nest < 0.93f ? 1.0f : 0.0f));
            if (r < eggs) c->at(x, fl, z) = EGG; else if (nest < 0.5f) {
                if (r > 0.990f) c->at(x, fl, z) = BOIL; else if (r > 0.984f) c->at(x, fl - 1, z) = GOB; else if (r > 0.976f) { for (int i = 0; i < 2 + (int)(hh % 4) && fl + i < ce; i++) c->at(x, fl + i, z) = NERVE; }
                else if (r > 0.964f) { for (int i = 0; i < 1 + (int)(hh % 3) && fl + i < ce; i++) c->at(x, fl + i, z) = TEETH; } else if (r > 0.950f) c->at(x, fl - 1, z) = EYE; } }
        if (fl >= 5 && c->at(x, fl, z) == AIR && nest < 0.5f && noise2(wx * 0.06f, wz * 0.06f, g_seed + 313) > 0.35f && r < 0.18f) c->at(x, fl, z) = ARM;
        if (fl >= 5 && r > 0.944f && r <= 0.950f) c->at(x, fl - 1, z) = FACE;
        if (r2 > 0.9955f && ce - fl >= 6) { for (int i = 1; i <= 3; i++) c->at(x, ce - i, z) = HUNG; } else if (r2 > 0.986f) c->at(x, ce, z) = FACE;
        else if (r2 < 0.02f) c->at(x, ce, z) = EYE; else if (r2 < 0.05f) c->at(x, ce - 1, z) = PUS; else if (r2 < 0.10f) { for (int i = 1; i < 3 + (int)(hh % 9) && ce - i > fl + 1; i++) c->at(x, ce - i, z) = SINEW; } else if (r2 < 0.12f) { for (int i = 1; i < 2 + (int)(hh % 3) && ce - i > fl + 2; i++) c->at(x, ce - i, z) = TEETH; }
    }
    // Surface decoration per biome.
    for (int z = 0; z < CZ; z++) for (int x = 0; x < CX; x++) {
        int wx = ox + x, wz = oz + z, h = hts[z][x], bm = bio[z][x]; if (h <= SEA || h >= CH - 12) continue;
        int tb = c->at(x, h - 1, z); if (tb == AIR || isLiquid(tb)) continue;
        float r = hashf(wx, 5, wz, g_seed); u32 hh = hash3(wx, 6, wz, g_seed);
        bool inner = x >= 1 && x < CX - 1 && z >= 1 && z < CZ - 1, inner2 = x >= 2 && x < CX - 2 && z >= 2 && z < CZ - 2;
        if (bm == B_SKIN) {
            if (inner && r < 0.0035f) {   // polyp: gristle stalk with a pus head
                int sh = 3 + hh % 4;
                for (int i = 0; i < sh; i++) c->at(x, h + i, z) = GRISTLE;
                for (int dy = 0; dy < 3; dy++) for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
                    if (dy != 1 && dx && dz) continue; if (dy == 2 && (dx || dz)) continue; c->at(x + dx, h + sh + dy - 1, z + dz) = PUS; }
            } else if (r < 0.0050f) { c->at(x, h - 1, z) = EYE; if (r < 0.0042f) c->at(x, h, z) = EYE; }
            else if (inner && r < 0.0068f) { int th = 2 + hh % 3; for (int i = 0; i < th; i++) { c->at(x, h + i, z) = TEETH; if (i < th - 1) c->at(x + 1, h + i, z) = TEETH; } }
            else if (r < 0.0125f) c->at(x, h, z) = PUS;   // zits
            else if (r < 0.0140f) c->at(x, h - 1, z) = GOB;
            else if (r < 0.0156f) c->at(x, h, z) = BOIL;
            else if (r < 0.0172f) c->at(x, h - 1, z) = FACE;
            else if (noise2(wx * 0.045f, wz * 0.045f, g_seed + 82) > 0.50f) { if (r < 0.34f) c->at(x, h, z) = ARM; }   // a field of arms
            else { float pn = noise2(wx * 0.08f, wz * 0.08f, g_seed + 81); if (pn > 0.15f && r < 0.06f + pn * 0.5f) { int n = 1 + hh % 2; for (int i = 0; i < n; i++) c->at(x, h + i, z) = HAIR; } }
        } else if (bm == B_GUT) {
            float pn = noise2(wx * 0.1f, wz * 0.1f, g_seed + 83);
            if (pn > 0.1f && r < 0.09f) { int n = 1 + hh % 3; for (int i = 0; i < n; i++) c->at(x, h + i, z) = INTESTINE; if (hh & 64) c->at(x, h + n, z) = PUS; }   // villi
            else if (r < 0.1f && r > 0.094f) c->at(x, h - 1, z) = EYE;
            else if (r > 0.1f && r < 0.104f) c->at(x, h - 1, z) = GOB;
            else if (r > 0.104f && r < 0.112f) c->at(x, h - 1, z) = MAGGOT;
            else if (r > 0.112f && r < 0.116f) c->at(x, h, z) = (hh & 1) ? BOIL : EGG;
        } else if (bm == B_BONE) {
            if (inner && r < 0.006f) { int th = 4 + hh % 6; for (int i = 0; i < th; i++) { c->at(x, h + i, z) = TEETH; if (i < th - 2) { c->at(x + 1, h + i, z) = TEETH; c->at(x, h + i, z + 1) = TEETH; } } }
            else if (r < 0.025f) { int n = 1 + hh % 3; for (int i = 0; i < n; i++) c->at(x, h + i, z) = BONE; if (n == 3) c->at(x, h + n, z) = MARROW; }
            else if (r < 0.04f) c->at(x, h, z) = HAIR;
        } else if (bm == B_TUMOR) {
            if (inner2 && r < 0.006f) {   // a cyst: a sphere of membrane full of pus, half sunk
                for (int dy = -2; dy <= 2; dy++) for (int dz = -2; dz <= 2; dz++) for (int dx = -2; dx <= 2; dx++) { int d2 = dx * dx + dy * dy + dz * dz; if (d2 > 6) continue; c->at(x + dx, h + dy, z + dz) = d2 <= 2 ? PUS : CYST; }
            } else if (r < 0.03f) { int n = 1 + hh % 3; for (int i = 0; i < n; i++) c->at(x, h - 1 + i, z) = EYE; }
            else if (inner && r < 0.045f) {   // nerve stalk with dendrites
                int n = 3 + hh % 5; for (int i = 0; i < n; i++) c->at(x, h + i, z) = NERVE;
                int dx = (hh & 1) ? 1 : -1, dz = (hh & 2) ? 1 : -1; c->at(x + dx, h + n - 1, z) = NERVE; c->at(x, h + n - 2, z + dz) = NERVE; c->at(x - dx, h + n, z) = NERVE;
            } else if (r < 0.07f) c->at(x, h, z) = TUMOR;
            else if (r < 0.073f) c->at(x, h - 1, z) = GOB;
            else if (noise2(wx * 0.15f, wz * 0.15f, g_seed + 87) > 0.55f) c->at(x, h - 1, z) = MAGGOT;
        }
    }
    auto put = [&](int wx, int y, int wz, u8 t) { int lx = wx - ox, lz = wz - oz; if (lx < 0 || lz < 0 || lx >= CX || lz >= CZ || y < 1 || y >= CH) return; c->at(lx, y, lz) = t; };
    // Ribcages: arches of bone with a marrow-cored spine along the top.
    int rx0 = ifloor(ox / 112.0f), rz0 = ifloor(oz / 112.0f);
    for (int rz = rz0 - 1; rz <= rz0 + 1; rz++) for (int rx = rx0 - 1; rx <= rx0 + 1; rx++) {
        RibCage rc = ribcageFor(rx, rz); if (!rc.on) continue;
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
    // ...and what is still rotting inside them: scraps of meat stretched between the ribs, and heaps of organs.
    for (int rz = rz0 - 1; rz <= rz0 + 1; rz++) for (int rx = rx0 - 1; rx <= rx0 + 1; rx++) {
        RibCage rc = ribcageFor(rx, rz); if (!rc.on) continue;
        for (int s = 1; s < rc.len; s++) {
            if (s % 4 == 0) continue; float rr = rc.rad * (1.0f - 0.35f * fabsf(s / (float)rc.len - 0.5f));
            for (int i = 0; i <= 80; i++) {
                float th = PI * i / 80.0f; int lat = (int)lrintf(cosf(th) * rr), up = (int)lrintf(sinf(th) * rr * 1.25f); int ax = rc.alongX ? rc.x0 + s : rc.x0 + lat, az = rc.alongX ? rc.z0 + lat : rc.z0 + s;
                float nn = noise3(ax * 0.16f, (rc.base + up) * 0.16f, az * 0.16f, g_seed + 201) - up * 0.02f; if (nn > 0.18f) put(ax, rc.base + up, az, nn > 0.42f ? MUSCLE : FLESH);
            }
        }
        int nb = 5 + rc.len / 6;
        for (int k = 0; k < nb; k++) {
            static const u8 kinds[8] = { LIVER, INTESTINE, MAGGOT, LIVER, MUSCLE, INTESTINE, CYST, MAGGOT };
            u32 h = hash3(rx * 31 + k, 78, rz, g_seed); u8 kd = kinds[(h >> 24) & 7]; float s = 2 + (h % 1000) * 0.001f * (rc.len - 4), lat = (((h >> 10) % 1000) * 0.001f - 0.5f) * rc.rad * 1.1f, R = 1.5f + ((h >> 20) & 7) * 0.24f, W = R * 1.4f;
            float px = rc.x0 + (rc.alongX ? s : lat), pz = rc.z0 + (rc.alongX ? lat : s), py = tmax((float)SEA, terrainHeight((int)px, (int)pz)) + R * 0.35f;
            for (int y = ifloor(py - R); y <= ifloor(py + R); y++) for (int z = ifloor(pz - W); z <= ifloor(pz + W); z++) for (int x = ifloor(px - W); x <= ifloor(px + W); x++) {
                float dx = (x + 0.5f - px) / 1.4f, dy = y + 0.5f - py, dz = (z + 0.5f - pz) / 1.4f; if (dx * dx + dy * dy + dz * dz < R * R) put(x, y, z, kd); }
        }
    }
    // Intestine coils piled on the gut marsh.
    int qx0 = ifloor(ox / 64.0f), qz0 = ifloor(oz / 64.0f);
    for (int rz = qz0 - 1; rz <= qz0 + 1; rz++) for (int rx = qx0 - 1; rx <= qx0 + 1; rx++) {
        Coil k = coilFor(rx, rz); if (!k.on) continue;
        if (k.cx + 14 < ox || k.cx - 14 > ox + CX || k.cz + 14 < oz || k.cz - 14 > oz + CZ) continue;
        float tmax_ = k.turns * 2 * PI;
        for (float t = 0; t < tmax_; t += 0.12f) {
            float R = k.R + 1.8f * sinf(t * 2.7f) + t * 0.25f; float px = k.cx + cosf(t) * R, pz = k.cz + sinf(t) * R, py = k.base + 1.5f + 1.6f * sinf(t * 1.9f) + t * 0.35f;
            for (int dy = -2; dy <= 2; dy++) for (int dz = -2; dz <= 2; dz++) for (int dx = -2; dx <= 2; dx++) {
                int bx = ifloor(px) + dx, by = ifloor(py) + dy, bz = ifloor(pz) + dz; float ddx = bx + 0.5f - px, ddy = by + 0.5f - py, ddz = bz + 0.5f - pz; float d2 = ddx * ddx + ddy * ddy + ddz * ddz;
                if (d2 < 2.2f) put(bx, by, bz, d2 < 0.5f ? BILE : INTESTINE);
            }
        }
    }
    // Gullets
    int gx0 = ifloor(ox / 144.0f), gz0 = ifloor(oz / 144.0f);
    for (int rz = gz0 - 1; rz <= gz0 + 1; rz++) for (int rx = gx0 - 1; rx <= gx0 + 1; rx++) {
        Gullet g = gulletFor(rx, rz); if (!g.on || g.x + 12 < ox || g.x - 12 > ox + CX || g.z + 12 < oz || g.z - 12 > oz + CZ) continue;
        for (int z = 0; z < CZ; z++) for (int x = 0; x < CX; x++) {
            float dx = ox + x - (float)g.x, dz = oz + z - (float)g.z, d = sqrtf(dx * dx + dz * dz); if (d > g.r + 6) continue; float an = atan2f(dz, dx);
            for (int y = 2; y < CH; y++) {
                float r = g.r + 0.7f * sinf(y * 1.05f) + (y < 14 ? (14 - y) * 0.25f : 0) + (y > g.top - 3 ? 0.6f : 0); u8& t = c->at(x, y, z);
                if (d < r) {
                    t = y < 5 ? BLOOD : AIR; bool rim = y == g.top || y == g.top - 1;   // rows of teeth down the throat, and a crown of them at the lip
                    if (y > 19 && y <= g.top && (y % 7 == 0 || rim) && d > r - 1.5f && (ifloor((an + PI) / (2 * PI) * 14 + (rim ? 0 : y * 0.5f)) & 1)) t = TEETH;
                } else if (y < 20 && !isSolid(t)) continue;   // open to the Depths
                else if (y <= g.top + 1 && d < r + 2.2f) { if (y <= g.top || d < r + 1.3f) t = y >= g.top - 1 ? FLESH : (y % 7 < 2 ? MUSCLE : INTESTINE); }
                else if (y > g.top && y < g.top + 12 && d < r + 1) t = AIR;
            }
        }
        for (int y = 5; y <= g.top + 1; y++) put(g.x + (int)g.r - 1, y, g.z, SINEW);   // a rope of sinew to climb out by
    }
    // Great Eyes: a socket of raw flesh, a clearing, and the core
    { int qx = ifloor(ox / 128.0f), qz = ifloor(oz / 128.0f); for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        GreatEye e = greatEyeFor(qx + i, qz + j); if (!e.on) continue;
        for (int dz = -7; dz <= 7; dz++) for (int dx = -7; dx <= 7; dx++) { float d2 = (float)(dx * dx + dz * dz); if (d2 > 49) continue;
            for (int dy = -4; dy <= 9; dy++) { float d = sqrtf(d2 + dy * dy); if (d < 3.1f) put(e.x + dx, e.y + dy, e.z + dz, GRISTLE); else if (dy >= 1 && d2 < 36) put(e.x + dx, e.y + dy, e.z + dz, AIR); else if (dy <= 0 && d2 < 30) put(e.x + dx, e.y + dy, e.z + dz, dy == 0 && d2 < 24 ? AIR : FLESH); } } } }
    // Choirs: a stepped bowl in a wall of flesh, with an aisle on the +x side
    { int qx = ifloor(ox / 160.0f), qz = ifloor(oz / 160.0f); for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        Choir q = choirFor(qx + i, qz + j); if (!q.on || q.x + 16 < ox || q.x - 16 > ox + CX || q.z + 16 < oz || q.z - 16 > oz + CZ) continue;
        for (int dz = -15; dz <= 15; dz++) for (int dx = -15; dx <= 15; dx++) { float d = sqrtf((float)(dx * dx + dz * dz)); if (d > 14.6f) continue; bool aisle = abs(dz) <= 1 && dx > 0, wall = d >= 12.5f && !aisle;
            int lv = d < 4.2f ? q.y : wall ? q.y + 8 + (int)(noise2((q.x + dx) * 0.3f, (q.z + dz) * 0.3f, g_seed + 321) * 2.5f) : q.y + 1 + tmin(3, (int)((d - 4.2f) / 2.1f));
            for (int y = q.y - 3; y < q.y + 18; y++) { u8 t = y >= lv ? AIR : wall ? (y % 3 ? MUSCLE : INTESTINE) : d < 1.6f ? INTESTINE : ((int)(d / 2.1f) & 1) ? FLESH : GUTWALL; if (wall && d < 13.5f && y > q.y + 4 && y < lv - 1 && hashf(q.x + dx, y, q.z + dz, g_seed + 322) < 0.30f) t = FACE; put(q.x + dx, y, q.z + dz, t); } }
        for (int k = 0; k < 4; k++) { float rk = 5.3f + 2.1f * k; int n = (int)(2 * PI * rk / 2.4f); for (int a = 0; a < n; a++) { float an = (a + k * 0.5f) * 2 * PI / n; int dx = (int)lrintf(cosf(an) * rk), dz = (int)lrintf(sinf(an) * rk); if (abs(dz) <= 1 && dx > 0) continue; float d = sqrtf((float)(dx * dx + dz * dz)); if (d < 4.2f || d >= 12.5f) continue; put(q.x + dx, q.y + 1 + tmin(3, (int)((d - 4.2f) / 2.1f)), q.z + dz, FACE); } } } }
    // Dinners: skin walls on bone corner posts, eyes for windows, a portrait, nerves for lamps, the door on the +x side
    { int qx = ifloor(ox / 176.0f), qz = ifloor(oz / 176.0f); for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        Dinner q = dinnerFor(qx + i, qz + j); if (!q.on || q.x + 11 < ox || q.x - 11 > ox + CX || q.z + 11 < oz || q.z - 11 > oz + CZ) continue;
        for (int dz = -5; dz <= 5; dz++) for (int dx = -6; dx <= 10; dx++) { if (dx > 6 && abs(dz) > 1) continue; int ax = abs(dx), az = abs(dz); bool path = dx > 6, wall = !path && (ax == 6 || az == 5), post = ax == 6 && az == 5;
            for (int y = q.y - 4; y <= q.y + 13; y++) { int f = y - q.y; u8 t = AIR;
                if (f < 0) t = FLESH; else if (f == 0) t = path ? GUTWALL : ((dx + dz) & 1) ? BONEBRICK : MUSCLE; else if (path) t = AIR;
                else if (f <= 4) { if (post) t = BONE; else if (wall) t = dx == 6 && dz == 0 && f <= 3 ? AIR : az == 5 && ax == 3 && f == 2 ? EYE : dx == -6 && dz == 0 && f == 3 ? FACE : SKIN; else if (f == 1 && ax <= 2 && az <= 1) t = BONEBRICK; }
                else if (f == 5) t = az == 0 && ax == 2 ? NERVE : wall ? SKIN : MUSCLE; else if (f == 6 && az <= 3) t = SKIN; else if (f == 7 && az <= 1) t = SKIN;
                put(q.x + dx, y, q.z + dz, t); } } } }
    // Sinew hangs off everything that overhangs.
    for (int z = 0; z < CZ; z++) for (int x = 0; x < CX; x++) for (int y = CH - 2; y > 2; y--) {
        if (c->at(x, y, z) != AIR) continue; int up = c->at(x, y + 1, z); if (!isSolid(up) || isBall(up)) continue;
        float p = up == BONE ? 0.22f : (up == INTESTINE || up == PUS) ? 0.16f : 0.07f; if (hashf(ox + x, y, oz + z, g_seed + 9) > p) continue;
        int n = 1 + hash3(ox + x, y, oz + z, g_seed + 10) % (up == BONE ? 5 : 3); for (int k = 0; k < n && y - k > 2 && c->at(x, y - k, z) == AIR; k++) c->at(x, y - k, z) = SINEW;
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
        // glow reaches 4 blocks, so neighbours up to 4 away need remeshing too
        int lx = x & 15, lz = z & 15;
        for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) { if (!dx && !dz) continue;
            if ((dx < 0 && lx > 4) || (dx > 0 && lx < 11) || (dz < 0 && lz > 4) || (dz > 0 && lz < 11)) continue;
            Chunk* n = find((x >> 4) + dx, (z >> 4) + dz); if (n) n->dirty = true; }
    }
    int topSolid(int x, int z, bool countLiquid = true) { for (int y = CH - 1; y >= 0; y--) { int b = get(x, y, z); if (isSolid(b) || (countLiquid && isLiquid(b))) return y; } return -1; }

    bool raycast(vec3 o, vec3 d, float maxD, int hit[3], int prev[3]) {
        int x = ifloor(o.x), y = ifloor(o.y), z = ifloor(o.z); int sx = d.x > 0 ? 1 : -1, sy = d.y > 0 ? 1 : -1, sz = d.z > 0 ? 1 : -1;
        float tdx = fabsf(1 / (d.x == 0 ? 1e-9f : d.x)), tdy = fabsf(1 / (d.y == 0 ? 1e-9f : d.y)), tdz = fabsf(1 / (d.z == 0 ? 1e-9f : d.z));
        float tx = (sx > 0 ? (x + 1 - o.x) : (o.x - x)) * tdx, ty = (sy > 0 ? (y + 1 - o.y) : (o.y - y)) * tdy, tz = (sz > 0 ? (z + 1 - o.z) : (o.z - z)) * tdz;
        int px = x, py = y, pz = z;
        for (int i = 0; i < 256; i++) {
            int b = get(x, y, z);
            if (b != AIR && !isLiquid(b)) { hit[0] = x; hit[1] = y; hit[2] = z; prev[0] = px; prev[1] = py; prev[2] = pz; return true; }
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

// The world is stored as cubes but drawn as flesh: every corner between meat and air slides to where a smooth surface
// would pass (surface nets), so terraces turn into folds and stalks into limbs. Built blocks keep their corners.
// get(dx,dy,dz) reads the 8 cells around the corner (each -1 or 0); wx, y, wz is the corner in world space.
template<class G> static vec3 cornerOff(G&& get, int wx, int y, int wz, vec3& N) {
    bool s[8]; int cnt = 0; N = V(0, 0, 0); auto half = [](int i, int k) { return ((i >> k) & 1) - 0.5f; };
    for (int i = 0; i < 8; i++) {
        int b = get((i & 1) - 1, ((i >> 1) & 1) - 1, ((i >> 2) & 1) - 1); s[i] = isSolid(b); if (!s[i]) continue;
        if (!BI[b].natural && b != BEDBONE) { N = V(0, 0, 0); return N; }
        cnt++; N = N - V(half(i, 0), half(i, 1), half(i, 2));
    }
    if (cnt == 0 || cnt == 8) return V(0, 0, 0);
    vec3 a = V(0, 0, 0); int e = 0;
    for (int i = 0; i < 8; i++) for (int k = 0; k < 3; k++) { int j = i | (1 << k); if (j == i || s[i] == s[j]) continue; vec3 m = V(half(i, 0), half(i, 1), half(i, 2)); (&m.x)[k] = 0; a = a + m; e++; }
    bool upright = cnt == 2 && ((s[0] && s[2]) || (s[1] && s[3]) || (s[4] && s[6]) || (s[5] && s[7]));
    a = a * ((cnt == 1 ? 0.55f : upright ? 0.6f : 1.0f) / e);
    float q = 0.9f; vec3 l = V(noise3(wx * q, y * q, wz * q, 5), noise3(wx * q + 40, y * q, wz * q, 5), noise3(wx * q, y * q, wz * q + 40, 5)); return a + l * 0.13f;
}

struct Mesher {
    static const int P = 4, PX = CX + 2 * P, PZ = CZ + 2 * P;
    u8 pad[CH][PZ][PX]; u8 glow[CH][PZ][PX]; int top[PZ][PX];
    int g(int x, int y, int z) { if (y < 0) return BEDBONE; if (y >= CH) return AIR; return pad[y][z + P][x + P]; }
    int lightAt(int x, int y, int z) { if (y >= CH) return 31; int t = top[z + P][x + P]; if (y > t) return 31; return tmax(2, 31 - (t - y) * 3); }
    int glowAt(int x, int y, int z) { if (y < 0 || y >= CH) return 0; return glow[y][z + P][x + P]; }

    // Eyes and mouths: a sphere bulging out of its socket. The shader finds the centre again from the normal.
    Chunk* out = 0;
    void ball(std::vector<VV>& op, int b, int x, int y, int z, float ox, float oz) {
        bool seen = false; for (int f = 0; f < 6; f++) { int nb = g(x + FACE_N[f][0], y + FACE_N[f][1], z + FACE_N[f][2]); if (!isOpaque(nb) && !(b == PUS && nb == PUS)) seen = true; } if (!seen) return;
        const int n = b == PUS ? 4 : b == FACE ? 10 : 6; bool open = !isOpaque(g(x, y + 1, z)) && !isBall(g(x, y + 1, z)); float R = b == EYE ? 0.68f : b == PUS ? 0.74f : b == EGG ? 0.90f : b == BOIL ? 1.05f : b == FACE ? 0.88f : 0.80f; vec3 c = V(ox + x + 0.5f, y + 0.5f + (open ? 0.18f : 0.0f), oz + z + 0.5f);
        int L = 4, G = 0; for (int f = 0; f < 6; f++) { int nx = x + FACE_N[f][0], ny = y + FACE_N[f][1], nz = z + FACE_N[f][2]; if (isOpaque(g(nx, ny, nz))) continue; L = tmax(L, lightAt(nx, ny, nz)); G = tmax(G, glowAt(nx, ny, nz)); }
        int seed = hash3((int)ox + x, y, (int)oz + z, 3) % 190; static const int ix[6][2] = { {0,0},{1,0},{1,1},{0,0},{1,1},{0,1} };
        for (int f = 0; f < 6; f++) for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) for (int k = 0; k < 6; k++) {
            float s = (i + ix[k][0]) / (float)n, t = (j + ix[k][1]) / (float)n; const int (*q)[3] = FACE_C[f];
            vec3 p; for (int a = 0; a < 3; a++) (&p.x)[a] = q[0][a] + (q[1][a] - q[0][a]) * s + (q[3][a] - q[0][a]) * t - 0.5f;
            p = norm(p); VV v = { c.x + p.x * R, c.y + p.y * R, c.z + p.z * R, packD(b, 3, L, 1, seed, G), packN(p) }; op.push_back(v);
        }
        if (b == FACE) out->props.push_back((u32)(y << 8 | z << 4 | x));   // up close it is a real head
    }

    void build(World& w, Chunk* c,std::vector<VV>& op, std::vector<VV>& lq) {
        op.clear(); lq.clear(); c->props.clear(); out = c;
        for (int dz = -P; dz < CZ + P; dz++) for (int dx = -P; dx < CX + P; dx++) {
            int wx = c->cx * CX + dx, wz = c->cz * CZ + dz; Chunk* n = w.find(wx >> 4, wz >> 4);
            for (int y = 0; y < CH; y++) pad[y][dz + P][dx + P] = n ? n->at(wx & 15, y, wz & 15) : AIR;
            int t = -1; for (int y = CH - 1; y >= 0; y--) { int b = pad[y][dz + P][dx + P]; if (b != AIR && !isWisp(b)) { t = y; break; } } top[dz + P][dx + P] = t;
        }
        // glow from pus, nerves, cysts, bile: a soft yellow light that reaches 4 blocks
        memset(glow, 0, sizeof glow);
        for (int y = 0; y < CH; y++) for (int z = 0; z < PZ; z++) for (int x = 0; x < PX; x++) {
            int b = pad[y][z][x]; int s = BI[b].glow; if (!s) continue;
            if (b == BILE && y + 1 < CH && pad[y + 1][z][x] == BILE) continue;
            for (int dy = -4; dy <= 4; dy++) { int yy = y + dy; if (yy < 0 || yy >= CH) continue;
                for (int dz = -4; dz <= 4; dz++) { int zz = z + dz; if (zz < 0 || zz >= PZ) continue;
                    for (int dx = -4; dx <= 4; dx++) { int xx = x + dx; if (xx < 0 || xx >= PX) continue;
                        int d2 = dx * dx + dy * dy + dz * dz; if (d2 > 17) continue; int v = s - (int)(sqrtf((float)d2) * 5.5f); if (v > glow[yy][zz][xx]) glow[yy][zz][xx] = (u8)v; } } }
        }
        float ox = (float)(c->cx * CX), oz = (float)(c->cz * CZ);
        c->split = 0;   // top down, so the ground is drawn before what it hides
        for (int y = CH - 1; y >= 0; y--) for (int z = 0; z < CZ; z++) for (int x = 0; x < CX; x++) {
            if (y == 21 && !x && !z) c->split = (uint32_t)op.size();
            int b = pad[y][z + P][x + P]; if (b == AIR) continue;
            if (b == ARM || b == HUNG) { if (b == ARM || g(x, y + 1, z) != HUNG) c->props.push_back((u32)(y << 8 | z << 4 | x)); continue; }
            if (b == HAIR) {   // two crossed quads
                int L = lightAt(x, y, z), G = glowAt(x, y, z); float bx = ox + x, bz = oz + z; u32 d0 = packD(HAIR, 3, L, 1, 0, G), d1 = packD(HAIR, 3, L, 1, 255, G), nn = packN(V(0, 1, 0));
                float q[2][4][3] = { { {0.15f,0,0.15f},{0.85f,0,0.85f},{0.85f,1,0.85f},{0.15f,1,0.15f} }, { {0.85f,0,0.15f},{0.15f,0,0.85f},{0.15f,1,0.85f},{0.85f,1,0.15f} } };
                for (int k = 0; k < 2; k++) { int ix[6] = { 0,1,2,0,2,3 }; for (int i = 0; i < 6; i++) { float* p = q[k][ix[i]]; VV v = { bx + p[0], y + p[1], bz + p[2], p[1] > 0.5f ? d1 : d0, nn }; op.push_back(v); } }
                continue;
            }
            if (b == SINEW) {   // hanging strands; ao tapers the lowest end, extra runs across the strand
                int L = lightAt(x, y, z), G = glowAt(x, y, z); float bx = ox + x, bz = oz + z; bool last = g(x, y - 1, z) != SINEW, first = g(x, y + 1, z) != SINEW; float y1 = y + (first ? 1.25f : 1.0f); u32 nn = packN(V(0.4f, 0.2f, 0.8f));
                for (int k = 0; k < 2; k++) for (int i = 0; i < 6; i++) {
                    static const int ix[6] = { 0,1,2,0,2,3 }; bool r = ix[i] == 1 || ix[i] == 2, u = ix[i] >= 2; float a = r ? 0.95f : 0.05f;
                    VV v = { bx + a, u ? y1 : (float)y, bz + (k ? 1 - a : a), packD(SINEW, (!u && last) ? 0 : 3, L, 1, r ? 255 : 0, G), nn }; op.push_back(v); }
                continue;
            }
            if (isBall(b)) { ball(op, b, x, y, z, ox, oz); continue; }
            bool liquid = isLiquid(b);
            for (int f = 0; f < 6; f++) {
                int nx = x + FACE_N[f][0], ny = y + FACE_N[f][1], nz = z + FACE_N[f][2]; int nb = g(nx, ny, nz);
                if (liquid) { if (isLiquid(nb) || isOpaque(nb)) continue; }
                else if (isOpaque(nb)) continue;
                int L = lightAt(nx, ny, nz), G = glowAt(nx, ny, nz);
                int ao[4];
                int na = f / 2, ua = (na + 1) % 3, va = (na + 2) % 3;
                for (int k = 0; k < 4; k++) {
                    if (liquid) { ao[k] = 3; continue; }
                    int su = FACE_C[f][k][ua] ? 1 : -1, sv = FACE_C[f][k][va] ? 1 : -1;
                    int pu[3] = { nx, ny, nz }, pv[3] = { nx, ny, nz }, puv[3];
                    pu[ua] += su; pv[va] += sv; memcpy(puv, pu, sizeof puv); puv[va] += sv;
                    int s1 = isOpaque(g(pu[0], pu[1], pu[2])), s2 = isOpaque(g(pv[0], pv[1], pv[2])), cc = isOpaque(g(puv[0], puv[1], puv[2]));
                    ao[k] = (s1 && s2) ? 0 : 3 - (s1 + s2 + cc);
                }
                bool wob = !liquid && BI[b].natural; float lower = (liquid && !isLiquid(g(x, y + 1, z))) ? 0.14f : 0.0f;
                VV v[4]; u32 nn = packN(V((float)FACE_N[f][0], (float)FACE_N[f][1], (float)FACE_N[f][2]));
                vec3 fn = V((float)FACE_N[f][0], (float)FACE_N[f][1], (float)FACE_N[f][2]);
                for (int k = 0; k < 4; k++) {
                    int cx = x + FACE_C[f][k][0], cy = y + FACE_C[f][k][1], cz = z + FACE_C[f][k][2]; vec3 off = V(0, 0, 0); u32 nk = nn;
                    if (liquid) { for (int j = 0; j < 4; j++) if (isSolid(g(cx - 1 + (j & 1), y, cz - 1 + (j >> 1)))) { off.x += (j & 1) ? 0.2f : -0.2f; off.z += (j >> 1) ? 0.2f : -0.2f; } }   // run in under the banks
                    else if (BI[b].natural) { vec3 N; off = cornerOff([&](int i, int j, int l) { return g(cx + i, cy + j, cz + l); }, c->cx * CX + cx, cy, c->cz * CZ + cz, N); if (dot(N, fn) > 0) nk = packN(norm(norm(N) * 1.4f + fn * 0.5f)); }
                    v[k].x = ox + cx + off.x; v[k].y = cy + off.y - (FACE_C[f][k][1] ? lower : 0); v[k].z = oz + cz + off.z; v[k].d = packD(b, ao[k], L, wob, f, G); v[k].n = nk;
                }
                std::vector<VV>& out = liquid ? lq : op;
                if (ao[0] + ao[2] < ao[1] + ao[3]) { VV t[6] = { v[1], v[2], v[3], v[1], v[3], v[0] }; out.insert(out.end(), t, t + 6); }
                else { VV t[6] = { v[0], v[1], v[2], v[0], v[2], v[3] }; out.insert(out.end(), t, t + 6); }
            }
        }
    }
};
