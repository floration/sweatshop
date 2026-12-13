// Terrain chunks (96 m, 4 m flat-shaded cells) with biome scenery, built around the camera and rebuilt when new track
// gets carved into them.
#pragma once
#include "track.h"

static const float CHUNK = 96;
static const int CN = 24;
static const int CRAD = 9;
struct Chunk { GpuMesh gm; bool dirty; V3 c; };
static std::unordered_map<uint64_t, Chunk> g_chunks;

static V3 bmix(const float* w, V3 Biome::*m) {
  V3 c = {0, 0, 0};
  for (int i = 0; i < NB; i++) if (w[i] > 0.001f) c += g_bio[i].*m * w[i];
  return c;
}

static void scenery(Mesh& o, int b, V3 p, Rng& r) {
  auto C = [](uint32_t h) { return rgba(hexc(h)); };
  switch (b) {
    case B_MEADOW: {
      if (r.chance(0.03f)) {  // a little barn
        float a = r.r(0, TAU);
        V3 ax = v3(cosf(a), 0, sinf(a)) * 3.2f, az = v3(-sinf(a), 0, cosf(a)) * 2.4f;
        box(o, p + v3(0, 1.8f, 0), ax, v3(0, 2.2f, 0), az, C(0xb8322a));
        V3 t = p + v3(0, 4.0f, 0);
        V3 ridge = v3(0, 2.0f, 0);
        quad(o, t + ax + az, t - ax + az, t - ax + ridge, t + ax + ridge, C(0xeeeeee));
        quad(o, t + ax - az, t - ax - az, t - ax + ridge, t + ax + ridge, C(0xeeeeee));
        break;
      }
      float h = r.r(2.0f, 3.2f);
      beam(o, p - v3(0, 0.3f, 0), p + v3(0, h, 0), 0.22f, 0.22f, v3(1, 0, 0), C(0x6b4a2e));
      static const uint32_t gr[4] = {0x4f8f2f, 0x3f7a2a, 0x6aa53a, 0x2f6a2a};
      float s = r.r(2.0f, 3.2f);
      blob(o, p + v3(0, h + s * 0.7f, 0), v3(s, s * 1.1f, s), C(gr[r.i(4)]), r);
    } break;
    case B_AUTUMN: {
      if (r.chance(0.25f)) {
        float h = r.r(7, 12);
        beam(o, p - v3(0, 0.3f, 0), p + v3(0, 1.5f, 0), 0.25f, 0.25f, v3(1, 0, 0), C(0x5a3a22));
        cone(o, p + v3(0, 1.2f, 0), h * 0.3f, h * 0.75f, 6, C(0x3d5a2a), r.f());
        break;
      }
      float h = r.r(2.0f, 3.5f);
      beam(o, p - v3(0, 0.3f, 0), p + v3(0, h, 0), 0.22f, 0.22f, v3(1, 0, 0), C(0x5a3a22));
      static const uint32_t gr[5] = {0xe0701f, 0xc8401f, 0xf0b02a, 0xd85a1a, 0xa83224};
      float s = r.r(2.2f, 3.4f);
      blob(o, p + v3(0, h + s * 0.7f, 0), v3(s, s * 1.05f, s), C(gr[r.i(5)]), r);
    } break;
    case B_TUNDRA: {
      if (r.chance(0.2f)) { float s = r.r(1, 3); blob(o, p, v3(s * 1.3f, s, s), C(0x6c7784), r); break; }
      float h = r.r(6, 13);
      beam(o, p - v3(0, 0.3f, 0), p + v3(0, 1.2f, 0), 0.22f, 0.22f, v3(1, 0, 0), C(0x4a3a2c));
      float rot = r.f() * TAU;
      cone(o, p + v3(0, 1.0f, 0), h * 0.3f, h * 0.5f, 6, C(0x274a3a), rot);
      cone(o, p + v3(0, 1.0f + h * 0.3f, 0), h * 0.23f, h * 0.45f, 6, C(0x2e5a44), rot + 0.5f);
      cone(o, p + v3(0, 1.0f + h * 0.58f, 0), h * 0.14f, h * 0.38f, 6, C(0xf4f8fa), rot);
    } break;
    case B_DESERT: {
      if (r.chance(0.5f)) {
        float h = r.r(3, 6);
        uint32_t g = C(0x4f8a3a);
        beam(o, p - v3(0, 0.3f, 0), p + v3(0, h, 0), 0.35f, 0.35f, v3(1, 0, 0), g);
        float a = r.r(0, TAU);
        V3 sd = v3(cosf(a), 0, sinf(a));
        float y1 = h * r.r(0.35f, 0.6f);
        beam(o, p + v3(0, y1, 0), p + v3(0, y1, 0) + sd * 1.2f, 0.25f, 0.25f, UPV, g);
        beam(o, p + v3(0, y1, 0) + sd * 1.2f, p + v3(0, y1 + 1.6f, 0) + sd * 1.2f, 0.25f, 0.25f, sd, g);
        if (r.chance(0.6f)) {
          float y2 = h * r.r(0.45f, 0.7f);
          beam(o, p + v3(0, y2, 0), p + v3(0, y2, 0) - sd * 1.0f, 0.22f, 0.22f, UPV, g);
          beam(o, p + v3(0, y2, 0) - sd * 1.0f, p + v3(0, y2 + 1.3f, 0) - sd * 1.0f, 0.22f, 0.22f, sd, g);
        }
      } else {
        float s = r.r(1, 3.5f);
        blob(o, p, v3(s * 1.4f, s, s * 1.2f), C(0xa5532f), r);
      }
    } break;
    case B_NEON: {
      static const uint32_t gl[4] = {0xff2fd0, 0x21f5ff, 0xb6ff2f, 0x8a5bff};
      float h = r.r(3, 11);
      if (r.chance(0.3f)) {  // lamp post
        beam(o, p - v3(0, 0.3f, 0), p + v3(0, 6, 0), 0.12f, 0.12f, v3(1, 0, 0), C(0x2b2140));
        box(o, p + v3(0, 6.2f, 0), v3(0.3f, 0, 0), v3(0, 0.3f, 0), v3(0, 0, 0.3f), C(gl[r.i(4)]), true);
        break;
      }
      blob(o, p + v3(0, h * 0.4f, 0), v3(h * 0.16f, h * 0.55f, h * 0.16f), C(gl[r.i(4)]), r, true);
    } break;
    case B_VOLCANO: {
      if (r.chance(0.3f)) {
        float s = r.r(0.6f, 1.4f);
        blob(o, p + v3(0, 0.2f, 0), v3(s, s * 0.5f, s), C(0xff6a1a), r, true);
        break;
      }
      if (r.chance(0.4f)) {
        float h = r.r(3, 6);
        beam(o, p - v3(0, 0.3f, 0), p + v3(0, h, 0), 0.15f, 0.15f, v3(1, 0, 0), C(0x1a1412));
        float a = r.r(0, TAU);
        beam(o, p + v3(0, h * 0.6f, 0), p + v3(cosf(a) * 1.5f, h * 0.9f, sinf(a) * 1.5f), 0.08f, 0.08f, UPV, C(0x1a1412));
        break;
      }
      float s = r.r(1.2f, 3.5f);
      blob(o, p, v3(s * 1.2f, s, s * 1.1f), C(0x2a2222), r);
    } break;
  }
}

static void buildChunk(int cx, int cz, Mesh& o) {
  o.clear();
  const float cs = CHUNK / CN;
  float x0 = cx * CHUNK, z0 = cz * CHUNK;
  static float H[CN + 1][CN + 1];
  static V3 cLo[CN + 1][CN + 1], cHi[CN + 1][CN + 1], cRock[CN + 1][CN + 1], cSand[CN + 1][CN + 1];
  for (int j = 0; j <= CN; j++)
    for (int i = 0; i <= CN; i++) {
      float x = x0 + i * cs, z = z0 + j * cs;
      float w[NB]; biomeW(x, z, w);
      H[j][i] = groundHW(x, z, w);
      cLo[j][i] = bmix(w, &Biome::grassLo); cHi[j][i] = bmix(w, &Biome::grassHi);
      cRock[j][i] = bmix(w, &Biome::rock); cSand[j][i] = bmix(w, &Biome::sand);
    }
  for (int j = 0; j < CN; j++)
    for (int i = 0; i < CN; i++) {
      V3 p00 = {x0 + i * cs, H[j][i], z0 + j * cs}, p10 = {x0 + (i + 1) * cs, H[j][i + 1], z0 + j * cs};
      V3 p01 = {x0 + i * cs, H[j + 1][i], z0 + (j + 1) * cs}, p11 = {x0 + (i + 1) * cs, H[j + 1][i + 1], z0 + (j + 1) * cs};
      bool flip = ((i + j) & 1) != 0;
      V3 tris[2][3];
      if (!flip) { tris[0][0] = p00; tris[0][1] = p01; tris[0][2] = p11; tris[1][0] = p00; tris[1][1] = p11; tris[1][2] = p10; }
      else { tris[0][0] = p00; tris[0][1] = p01; tris[0][2] = p10; tris[1][0] = p10; tris[1][1] = p01; tris[1][2] = p11; }
      for (int t = 0; t < 2; t++) {
        V3 a = tris[t][0], b = tris[t][1], c = tris[t][2];
        V3 n = norm(cross(b - a, c - a));
        if (n.y < 0) n = -n;
        float hc = (a.y + b.y + c.y) / 3;
        V3 lo = (cLo[j][i] + cLo[j + 1][i + 1]) * 0.5f, hi = (cHi[j][i] + cHi[j + 1][i + 1]) * 0.5f;
        V3 rock = (cRock[j][i] + cRock[j + 1][i + 1]) * 0.5f, sand = (cSand[j][i] + cSand[j + 1][i + 1]) * 0.5f;
        V3 col = lerp(lo, hi, smooth01((hc - 4) / 70));
        if (hc < WATER_Y + 1.6f) col = lerp(sand, col, smooth01((hc - WATER_Y - 0.6f) / 1.0f));
        float st = smooth01((0.8f - n.y) / 0.22f);
        col = lerp(col, rock, st);
        col *= 0.92f + 0.12f * hashf(cx * CN + i, cz * CN + j * 2 + t, g_seed + 5);
        tri(o, a, b, c, rgba(col));
      }
    }
  Rng r; r.s = hash3(cx, cz, g_seed + 99) | 1;
  static const float dens[NB] = {0.75f, 0.3f, 0.7f, 0.35f, 0.4f, 0.9f};
  for (int k = 0; k < 30; k++) {
    float px = x0 + r.f() * CHUNK, pz = z0 + r.f() * CHUNK;
    float w[NB]; biomeW(px, pz, w);
    float pick = r.f(), acc = 0;
    int b = 0;
    for (int i = 0; i < NB; i++) { acc += w[i]; if (pick <= acc) { b = i; break; } }
    if (r.f() > dens[b]) continue;
    float h = groundHW(px, pz, w);
    if (h < WATER_Y + 0.8f) continue;
    if (h < terrainRawW(px, pz, w) - 1.5f) continue;  // in a cutting
    if (trackNear(px, pz, 7, h, 14)) continue;
    scenery(o, b, v3(px, h, pz), r);
  }
}

static void chunkUpdate(V3 cam, int budget) {
  // new track carves into chunks that are already built: rebuild them
  for (V3 p : g_touched) {
    int x0 = (int)floorf((p.x - CARVE_R) / CHUNK), x1 = (int)floorf((p.x + CARVE_R) / CHUNK);
    int z0 = (int)floorf((p.z - CARVE_R) / CHUNK), z1 = (int)floorf((p.z + CARVE_R) / CHUNK);
    for (int z = z0; z <= z1; z++)
      for (int x = x0; x <= x1; x++) {
        auto it = g_chunks.find(hkey(x, z));
        if (it != g_chunks.end()) it->second.dirty = true;
      }
  }
  g_touched.clear();
  int ccx = (int)floorf(cam.x / CHUNK), ccz = (int)floorf(cam.z / CHUNK);
  struct Cand { int x, z; float d; };
  static std::vector<Cand> want;
  want.clear();
  for (int z = ccz - CRAD; z <= ccz + CRAD; z++)
    for (int x = ccx - CRAD; x <= ccx + CRAD; x++) {
      float dx = (x + 0.5f) * CHUNK - cam.x, dz = (z + 0.5f) * CHUNK - cam.z;
      float d = sqrtf(dx * dx + dz * dz);
      if (d > CRAD * CHUNK) continue;
      auto it = g_chunks.find(hkey(x, z));
      if (it == g_chunks.end() || it->second.dirty) want.push_back({x, z, d});
    }
  std::sort(want.begin(), want.end(), [](const Cand& a, const Cand& b) { return a.d < b.d; });
  static Mesh tmp;
  for (int i = 0; i < (int)want.size() && i < budget; i++) {
    buildChunk(want[i].x, want[i].z, tmp);
    Chunk& c = g_chunks[hkey(want[i].x, want[i].z)];
    freeMesh(c.gm);
    c.gm = uploadMesh(tmp);
    c.dirty = false;
    c.c = v3((want[i].x + 0.5f) * CHUNK, 0, (want[i].z + 0.5f) * CHUNK);
  }
  for (auto it = g_chunks.begin(); it != g_chunks.end();) {
    float dx = it->second.c.x - cam.x, dz = it->second.c.z - cam.z;
    if (dx * dx + dz * dz > (CRAD + 2.5f) * CHUNK * (CRAD + 2.5f) * CHUNK) { freeMesh(it->second.gm); it = g_chunks.erase(it); }
    else ++it;
  }
}
static void clearChunks() {
  for (auto& kv : g_chunks) freeMesh(kv.second.gm);
  g_chunks.clear();
}
