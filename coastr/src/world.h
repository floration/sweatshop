// The land: six biomes laid out as a soft Voronoi map, a height function per biome, and a spatial hash of the track
// so the ground is carved into a cutting wherever the coaster runs low (it never has to tunnel).
#pragma once
#include "base.h"

enum { B_MEADOW, B_DESERT, B_TUNDRA, B_NEON, B_VOLCANO, B_AUTUMN, NB };

struct Biome {
  const char* name;
  V3 grassLo, grassHi, rock, sand, water;
  V3 skyTop, skyHor, sunDir; float sunI;
  V3 rail, spine, support, car;
  float fog;  // fog density (1/m)
  bool glowTrack, glowWater, stars;
  float clouds;
};

static Biome g_bio[NB];
static uint32_t g_seed = 1;

static void initBiomes() {
  auto& m = g_bio[B_MEADOW];
  m = {"GREEN VALLEY", hexc(0x5d9c3a), hexc(0x9cc455), hexc(0x8a8478), hexc(0xe3d39a), hexc(0x3a8fc4),
       hexc(0x3f7fd8), hexc(0xc4e2f4), norm(v3(0.4f, 0.62f, 0.3f)), 1.0f,
       hexc(0xe0262f), hexc(0xf4f4f4), hexc(0xf2efe6), hexc(0xffd23a), 1 / 950.0f, false, false, false, 0.55f};
  auto& d = g_bio[B_DESERT];
  d = {"RED MESAS", hexc(0xd99a5b), hexc(0xc66c3a), hexc(0xa5532f), hexc(0xf0cc8e), hexc(0x2aa198),
       hexc(0x4a86c5), hexc(0xf3d6ae), norm(v3(-0.5f, 0.55f, 0.35f)), 1.08f,
       hexc(0x19b8a8), hexc(0x1a5f7a), hexc(0xece1cd), hexc(0xff4f6a), 1 / 1100.0f, false, false, false, 0.15f};
  auto& t = g_bio[B_TUNDRA];
  t = {"WHITE PEAKS", hexc(0xdde6ee), hexc(0xffffff), hexc(0x5f6b78), hexc(0xc9d6df), hexc(0x5a7fa8),
       hexc(0x5d78c4), hexc(0xf6c2a8), norm(v3(0.75f, 0.17f, 0.2f)), 0.9f,
       hexc(0x8b4bd6), hexc(0x2b2b3a), hexc(0x3a3f55), hexc(0x2fd5ff), 1 / 800.0f, false, false, false, 0.4f};
  auto& n = g_bio[B_NEON];
  n = {"NIGHT CIRCUIT", hexc(0x1c1236), hexc(0x2c1650), hexc(0x120a22), hexc(0x3a1d5c), hexc(0xff2fd0),
       hexc(0x04030c), hexc(0x3a1258), norm(v3(-0.3f, 0.5f, 0.45f)), 0.35f,
       hexc(0x21f5ff), hexc(0xff2fd0), hexc(0x2b2140), hexc(0xb6ff2f), 1 / 900.0f, true, true, true, 0.0f};
  auto& v = g_bio[B_VOLCANO];
  v = {"ASH LANDS", hexc(0x3b3433), hexc(0x2a2424), hexc(0x1c1818), hexc(0x5a4a42), hexc(0xff5a1a),
       hexc(0x2a0f0c), hexc(0xc0532a), norm(v3(0.2f, 0.32f, -0.6f)), 0.8f,
       hexc(0xffb31a), hexc(0x3a3333), hexc(0x252020), hexc(0xff3a2a), 1 / 700.0f, false, true, false, 0.2f};
  auto& a = g_bio[B_AUTUMN];
  a = {"AMBER WOODS", hexc(0x8c7a3a), hexc(0xb08a3e), hexc(0x7d756a), hexc(0xd9c38f), hexc(0x4a7f9e),
       hexc(0x5f8fc9), hexc(0xf2d9b5), norm(v3(0.5f, 0.42f, -0.3f)), 0.95f,
       hexc(0x2e6be6), hexc(0xf0f0f0), hexc(0x6b4a32), hexc(0xff8a1a), 1 / 900.0f, false, false, false, 0.5f};
}

// soft Voronoi: cells of 1500 m, each with its own biome; weights blend over ~100 m at the borders
static void biomeW(float x, float z, float w[NB]) {
  const float cs = 1500;
  float gx = x / cs, gz = z / cs;
  int ix = (int)floorf(gx), iz = (int)floorf(gz);
  for (int i = 0; i < NB; i++) w[i] = 0;
  float tot = 0;
  for (int dz = -1; dz <= 1; dz++)
    for (int dx = -1; dx <= 1; dx++) {
      int cx = ix + dx, cz = iz + dz;
      float px = cx + 0.15f + 0.7f * hashf(cx, cz, g_seed + 11), pz = cz + 0.15f + 0.7f * hashf(cx, cz, g_seed + 12);
      float d2 = (gx - px) * (gx - px) + (gz - pz) * (gz - pz);
      float wt = expf(-d2 * 30.0f);
      int b = (int)(hash3(cx, cz, g_seed + 13) % NB);
      w[b] += wt; tot += wt;
    }
  if (tot < 1e-20f) { w[0] = 1; return; }
  for (int i = 0; i < NB; i++) w[i] /= tot;
}
static int biomeAt(float x, float z) {
  float w[NB]; biomeW(x, z, w);
  int b = 0;
  for (int i = 1; i < NB; i++) if (w[i] > w[b]) b = i;
  return b;
}

static float terrainRawW(float x, float z, const float* w) {
  uint32_t s = g_seed;
  float base = fbm(x * 0.0021f, z * 0.0021f, 4, s);
  float det = fbm(x * 0.012f, z * 0.012f, 3, s + 7);
  float rid = 1 - fabsf(fbm(x * 0.0042f, z * 0.0042f, 3, s + 3)); rid *= rid;
  float h = 0;
  if (w[B_MEADOW] > 0.001f) h += w[B_MEADOW] * (10 + base * 30 + det * 4);
  if (w[B_DESERT] > 0.001f) {
    float m = 14 + base * 34 + rid * 18;
    float st = floorf(m / 13) * 13, fr = (m - st) / 13;
    float ter = st + smooth01((fr - 0.7f) / 0.3f) * 13;
    h += w[B_DESERT] * (ter + det * 1.5f);
  }
  if (w[B_TUNDRA] > 0.001f) h += w[B_TUNDRA] * (16 + base * 40 + rid * 75 + det * 6);
  if (w[B_NEON] > 0.001f) {
    float p = floorf((base * 0.5f + 0.5f) * 5) * 9;
    h += w[B_NEON] * (2 + p + det * 1.5f);
  }
  if (w[B_VOLCANO] > 0.001f) h += w[B_VOLCANO] * (6 + base * 38 + rid * 50 + det * 9);
  if (w[B_AUTUMN] > 0.001f) h += w[B_AUTUMN] * (14 + base * 36 + det * 6);
  return h;
}
static float terrainRaw(float x, float z) { float w[NB]; biomeW(x, z, w); return terrainRawW(x, z, w); }

// ---- spatial hash of track points (every 2 m) ----
static const float HCELL = 16;
static std::unordered_map<uint64_t, std::vector<V3>> g_thash;
static std::vector<V3> g_touched;  // points added since the chunk manager last looked
static inline uint64_t hkey(int x, int z) { return ((uint64_t)(uint32_t)x << 32) | (uint32_t)z; }
static void hashInsert(V3 p) {
  int cx = (int)floorf(p.x / HCELL), cz = (int)floorf(p.z / HCELL);
  g_thash[hkey(cx, cz)].push_back(p);
  g_touched.push_back(p);
}
static const float CARVE_R = 34;
static float carveLimit(float x, float z) {
  float lim = 1e9f;
  int x0 = (int)floorf((x - CARVE_R) / HCELL), x1 = (int)floorf((x + CARVE_R) / HCELL);
  int z0 = (int)floorf((z - CARVE_R) / HCELL), z1 = (int)floorf((z + CARVE_R) / HCELL);
  for (int cz = z0; cz <= z1; cz++)
    for (int cx = x0; cx <= x1; cx++) {
      auto it = g_thash.find(hkey(cx, cz));
      if (it == g_thash.end()) continue;
      for (const V3& q : it->second) {
        float dx = q.x - x, dz = q.z - z, d2 = dx * dx + dz * dz;
        if (d2 > CARVE_R * CARVE_R) continue;
        float d = sqrtf(d2);
        float l = q.y - 2.8f - (d > 3.5f ? (d - 3.5f) * 0.8f : 0);
        if (l < lim) lim = l;
      }
    }
  return lim;
}
static float groundHW(float x, float z, const float* w) {
  float h = terrainRawW(x, z, w);
  float c = carveLimit(x, z);
  return h < c ? h : c;
}
static float groundH(float x, float z) { float w[NB]; biomeW(x, z, w); return groundHW(x, z, w); }
// is there track near (x,z) low enough that something of height ht at ground y would poke into it?
static bool trackNear(float x, float z, float r, float y, float ht) {
  int x0 = (int)floorf((x - r) / HCELL), x1 = (int)floorf((x + r) / HCELL);
  int z0 = (int)floorf((z - r) / HCELL), z1 = (int)floorf((z + r) / HCELL);
  for (int cz = z0; cz <= z1; cz++)
    for (int cx = x0; cx <= x1; cx++) {
      auto it = g_thash.find(hkey(cx, cz));
      if (it == g_thash.end()) continue;
      for (const V3& q : it->second) {
        float dx = q.x - x, dz = q.z - z;
        if (dx * dx + dz * dz < r * r && q.y < y + ht + 3) return true;
      }
    }
  return false;
}
static const float WATER_Y = 0.0f;
