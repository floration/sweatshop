// The arena map: goochie's Quake 3 .map (resource 107), parsed and built at startup by mapLoadText. The older
// Aerowalk .bsm path (resources 103/104 from tools/export_map.py) is kept below but no longer built in. Also builds
// the practice bot's walking graph over the map.
#pragma once

static bool gWorldDepth = false;   // F1 debug menu: draw the map as its z-buffer (depth as grey); off so the concrete shows
static int gDistFog = 0;           // F1 debug menu: distance fog thickness, 0-100 (goochie's default: off)
static int gVolFog = 35;           // F1 debug menu: volumetric fog amount, 0-100
// flat colours (F1 FLAT WORLD): every vertex of the map mesh remembers its baked light (-1 on additive faces) and
// its surface class (0 floor, 1 wall, 2 ceiling, 255 additive), so the mesh can be recoloured live
static std::vector<float> gMapVLight;
static std::vector<uint8_t> gMapVClass;
// flat on: mode 5 (no texture, colour * light in the vertex); off: back to textured concrete. shade 0..1 mixes
// the baked light in (0 = pure flat colour)
static void mapRecolour(bool flat, const float cols[3][3], float shade) {
  Vtx* v = rendererMapVerts();
  if (!v || gMapVLight.empty()) return;
  rendererWaitIdle();
  for (size_t i = 0; i < gMapVLight.size(); i++) {
    if (gMapVClass[i] == 255) continue;
    float l = gMapVLight[i];
    if (flat) {
      float k = 1 + (l - 1) * shade;
      const float* c = cols[gMapVClass[i]];
      v[i].n[0] = c[0] * k; v[i].n[1] = c[1] * k; v[i].n[2] = c[2] * k;
      v[i].c[3] = 5 * 256;
    } else {
      v[i].n[0] = l; v[i].n[1] = l * 0.98f; v[i].n[2] = l * 0.95f;
      v[i].c[3] = 1 * 256;
    }
  }
}
// texture layers with box-filtered mip chains, uploaded as the map's texture array
static void mapUploadLayers(uint32_t w, uint32_t nLayers, std::vector<uint8_t> px) {
  std::vector<std::vector<uint8_t>> levels;
  levels.push_back(std::move(px));
  uint32_t lw = w;
  while (lw > 1) {
    uint32_t nw = lw / 2;
    const std::vector<uint8_t>& s = levels.back();
    std::vector<uint8_t> o((size_t)nw * nw * 4 * nLayers);
    for (uint32_t l = 0; l < nLayers; l++) {
      const uint8_t* sl = &s[(size_t)l * lw * lw * 4];
      uint8_t* ol = &o[(size_t)l * nw * nw * 4];
      for (uint32_t y = 0; y < nw; y++)
        for (uint32_t x = 0; x < nw; x++)
          for (int c = 0; c < 4; c++) {
            int sum = sl[((2 * y) * lw + 2 * x) * 4 + c] + sl[((2 * y) * lw + 2 * x + 1) * 4 + c] +
                      sl[((2 * y + 1) * lw + 2 * x) * 4 + c] + sl[((2 * y + 1) * lw + 2 * x + 1) * 4 + c];
            ol[(y * nw + x) * 4 + c] = (uint8_t)((sum + 2) / 4);
          }
    }
    levels.push_back(std::move(o));
    lw = nw;
  }
  rendererMapTexture(w, w, nLayers, levels);
}

// ---- seamless concrete (made here, no image file) -------------------------------------------------------------------
// Periodic value noise: the lattice wraps every `per` cells, so the whole texture tiles with no seam.
static float cnHash(int x, int y, int s) {
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)s * 2246822519u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return ((h ^ (h >> 16)) & 0xffff) / 65535.0f;
}
static float cnNoise(float x, float y, int per, int s) {
  int x0 = (int)floorf(x), y0 = (int)floorf(y);
  float fx = x - x0, fy = y - y0;
  fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
  auto g = [&](int a, int b) { return cnHash(((a % per) + per) % per, ((b % per) + per) % per, s); };
  float a = g(x0, y0), b = g(x0 + 1, y0), c = g(x0, y0 + 1), d = g(x0 + 1, y0 + 1);
  return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fy;
}
// layer 0: concrete; layer 1: the teleporter shimmer
static std::vector<uint8_t> concreteLayers(uint32_t W) {
  std::vector<uint8_t> px((size_t)W * W * 4 * 2);
  std::vector<float> v((size_t)W * W);
  for (uint32_t y = 0; y < W; y++)
    for (uint32_t x = 0; x < W; x++) {
      float u = (float)x / W, w = (float)y / W;
      float f = 0, amp = 0.5f;
      for (int o = 0, per = 4; o < 7; o++, per *= 2, amp *= 0.55f) f += amp * cnNoise(u * per, w * per, per, o);
      float blot = cnNoise(u * 3, w * 3, 3, 11);                       // large, soft water stains
      float grit = cnHash(x, y, 7);                                     // per-texel aggregate speckle
      float c = 0.50f + (f - 0.5f) * 0.32f - (blot - 0.5f) * 0.10f + (grit - 0.5f) * 0.07f;
      v[(size_t)y * W + x] = c;
    }
  // air pockets: small dark pits with a faint lit rim, wrapped across the edges
  for (int k = 0; k < (int)(W * W / 900); k++) {
    float cx = cnHash(k, 1, 21) * W, cy = cnHash(k, 2, 21) * W, r = 0.8f + cnHash(k, 3, 21) * cnHash(k, 4, 21) * 3.2f;
    for (int dy = -5; dy <= 5; dy++)
      for (int dx = -5; dx <= 5; dx++) {
        float dd = sqrtf((float)(dx * dx + dy * dy)) / r;
        if (dd > 1.4f) continue;
        int px_ = (((int)cx + dx) % (int)W + W) % W, py = (((int)cy + dy) % (int)W + W) % W;
        float& c = v[(size_t)py * W + px_];
        if (dd < 1) c -= 0.22f * (1 - dd * dd);
        else c += 0.03f * (1.4f - dd) / 0.4f * (dy < 0 ? 1 : -0.5f);
      }
  }
  for (size_t i = 0; i < (size_t)W * W; i++) {
    float c = v[i] < 0 ? 0 : v[i] > 1 ? 1 : v[i];
    px[i * 4 + 0] = (uint8_t)(c * 255 * 1.00f);
    px[i * 4 + 1] = (uint8_t)(c * 255 * 0.98f);
    px[i * 4 + 2] = (uint8_t)(c * 255 * 0.95f);
    px[i * 4 + 3] = 255;
  }
  uint8_t* t = &px[(size_t)W * W * 4];
  for (uint32_t y = 0; y < W; y++)
    for (uint32_t x = 0; x < W; x++) {
      float u = (float)x / W, w = (float)y / W;
      float f = 0.6f * cnNoise(u * 4, w * 4, 4, 31) + 0.4f * cnNoise(u * 16, w * 16, 16, 32);
      size_t i = ((size_t)y * W + x) * 4;
      t[i + 0] = (uint8_t)(10 + f * 30); t[i + 1] = (uint8_t)(40 + f * 70); t[i + 2] = (uint8_t)(60 + f * 70); t[i + 3] = 255;
    }
  return px;
}

// ---- the arena from a Quake 3 .map (brushes as plane triples), read at startup -------------------------------------
// goochie's map (uploads/acidwdm2_converted.map, "unbalanced by acid") is baked in as text and turned into collision
// brushes, a mesh with world-aligned concrete UVs and vertex lighting (ambient occlusion), items, spawns and teleporters.
struct MapFace { V3 n; float d; bool draw; };
struct MapBrush { std::vector<MapFace> f; };
struct MapEnt { std::vector<std::pair<std::string, std::string>> kv; std::vector<MapBrush> b;
  std::string get(const char* k) const { for (auto& p : kv) if (p.first == k) return p.second; return ""; } };
static V3 vmin(V3 a, V3 b) { return {minf(a.x, b.x), minf(a.y, b.y), minf(a.z, b.z)}; }
static V3 vmax(V3 a, V3 b) { return {maxf(a.x, b.x), maxf(a.y, b.y), maxf(a.z, b.z)}; }
static V3 vecOf(const std::string& s) { V3 v = {0, 0, 0}; sscanf(s.c_str(), "%f %f %f", &v.x, &v.y, &v.z); return v; }
// keep the part of a convex polygon behind the plane (dot(n,p) <= d)
static void clipPoly(std::vector<V3>& poly, V3 n, float d) {
  std::vector<V3> out;
  size_t m = poly.size();
  for (size_t i = 0; i < m; i++) {
    V3 a = poly[i], b = poly[(i + 1) % m];
    float da = dot(n, a) - d, db = dot(n, b) - d;
    if (da <= 0) out.push_back(a);
    if ((da < 0 && db > 0) || (da > 0 && db < 0)) out.push_back(a + (b - a) * (da / (da - db)));
  }
  poly.swap(out);
}
static std::vector<V3> brushFacePoly(const MapBrush& b, size_t i) {
  V3 n = b.f[i].n;
  V3 up = fabsf(n.z) < 0.9f ? V3{0, 0, 1} : V3{1, 0, 0};
  V3 r = norm(cross(up, n)); up = cross(n, r);
  V3 c = n * b.f[i].d;
  const float S = 65536;
  std::vector<V3> poly = {c - r * S - up * S, c + r * S - up * S, c + r * S + up * S, c - r * S + up * S};
  for (size_t j = 0; j < b.f.size() && poly.size() >= 3; j++) {
    if (j == i) continue;
    if (dot(b.f[j].n, n) > 0.9999f && fabsf(b.f[j].d - b.f[i].d) < 0.01f) { if (j < i) poly.clear(); continue; }
    clipPoly(poly, b.f[j].n, b.f[j].d + 0.01f);
  }
  return poly;
}
static bool parseMapText(const char* src, size_t srcLen, std::vector<MapEnt>& ents) {
  std::string all(src, srcLen);
  size_t pos = 0;
  int depth = 0;
  while (pos < all.size()) {
    size_t e = all.find('\n', pos);
    if (e == std::string::npos) e = all.size();
    std::string ln = all.substr(pos, e - pos);
    pos = e + 1;
    size_t a = ln.find_first_not_of(" \t\r");
    if (a == std::string::npos) continue;
    ln = ln.substr(a);
    if (ln.compare(0, 2, "//") == 0) continue;
    if (ln[0] == '{') {
      depth++;
      if (depth == 1) ents.emplace_back();
      else if (depth == 2 && !ents.empty()) ents.back().b.emplace_back();
    } else if (ln[0] == '}') {
      depth--;
    } else if (ln[0] == '"' && depth == 1 && !ents.empty()) {
      size_t k1 = ln.find('"', 1), v0 = ln.find('"', k1 + 1), v1 = ln.find('"', v0 + 1);
      if (k1 == std::string::npos || v0 == std::string::npos || v1 == std::string::npos) continue;
      ents.back().kv.push_back({ln.substr(1, k1 - 1), ln.substr(v0 + 1, v1 - v0 - 1)});
    } else if (ln[0] == '(' && depth == 2 && !ents.empty() && !ents.back().b.empty()) {
      float q[9]; char tex[256] = {0};
      if (sscanf(ln.c_str(), "( %f %f %f ) ( %f %f %f ) ( %f %f %f ) %255s", &q[0], &q[1], &q[2], &q[3], &q[4], &q[5], &q[6], &q[7], &q[8], tex) < 10) continue;
      V3 p0 = {q[0], q[1], q[2]}, p1 = {q[3], q[4], q[5]}, p2 = {q[6], q[7], q[8]};
      V3 n = cross(p2 - p0, p1 - p0);
      float l = len(n);
      if (l < 1e-6f) continue;
      n = n * (1.0f / l);
      std::string t = tex;
      for (auto& ch : t) ch = (char)tolower(ch);
      bool hidden = t.find("discard") != std::string::npos || t.find("trigger") != std::string::npos || t.find("clip") != std::string::npos ||
                    t.find("nodraw") != std::string::npos || t.find("caulk") != std::string::npos || t.find("skip") != std::string::npos ||
                    t.find("hint") != std::string::npos;
      ents.back().b.back().f.push_back({n, dot(n, p0), !hidden});
    }
  }
  return !ents.empty();
}
static bool mapLoadText(const uint8_t* d, size_t n, bool gpu) {
  std::vector<MapEnt> ents;
  if (!parseMapText((const char*)d, n, ents)) return false;
  gPlanes.clear(); gBrushes.clear(); gSpawns.clear(); gMapItems.clear(); gPads.clear(); gTeles.clear();
  struct Face { std::vector<V3> p; V3 n; bool add; };
  std::vector<Face> faces;
  V3 lo = {1e9f, 1e9f, 1e9f}, hi = {-1e9f, -1e9f, -1e9f};
  std::vector<std::pair<std::string, std::pair<V3, V3>>> triggers;  // target, bounds
  for (auto& e : ents) {
    std::string cl = e.get("classname");
    bool trig = cl.compare(0, 8, "trigger_") == 0;
    // a func_plat rests lowered by its height, which here puts it under the floor: left out
    bool solid = cl == "worldspawn" || (cl.compare(0, 5, "func_") == 0 && cl != "func_plat");
    for (auto& b : e.b) {
      V3 bmn = {1e9f, 1e9f, 1e9f}, bmx = {-1e9f, -1e9f, -1e9f};
      bool any = false;
      std::vector<std::vector<V3>> polys(b.f.size());
      for (size_t i = 0; i < b.f.size(); i++) {
        std::vector<V3> poly = brushFacePoly(b, i);
        polys[i] = poly;
        if (poly.size() < 3) continue;
        any = true;
        for (auto& p : poly) { bmn = vmin(bmn, p); bmx = vmax(bmx, p); }
        if (solid && b.f[i].draw) faces.push_back({poly, b.f[i].n, false});
        if (trig && cl == "trigger_teleport") faces.push_back({poly, b.f[i].n, true});
      }
      if (!any) continue;
      if (solid) {
        Brush br = {(uint32_t)gPlanes.size(), 0, 3u, bmn, bmx, (uint32_t)b.f.size()};
        for (auto& f : b.f) gPlanes.push_back({f.n, f.d});
        // bevels (what q3map2 adds when compiling a BSP): extra planes that just touch the brush, so pushing the
        // planes out by the player's size doesn't turn sharp corners into long invisible spikes. Without them
        // the spike of a diagonal brush's acute corner pokes out of the wall it meets: you snag in the corner.
        auto have = [&](V3 n) {
          for (uint32_t k = br.p0; k < gPlanes.size(); k++) if (dot(gPlanes[k].n, n) > 0.9999f) return true;
          return false;
        };
        auto support = [&](V3 n) {
          float d = -1e30f;
          for (auto& pl : polys) for (auto& v : pl) d = maxf(d, dot(v, n));
          return d;
        };
        // axial bevels: the brush's bounding box
        for (int a = 0; a < 3; a++)
          for (int sg = -1; sg <= 1; sg += 2) {
            V3 n = {0, 0, 0}; setComp(n, a, (float)sg);
            if (!have(n)) gPlanes.push_back({n, support(n)});
          }
        // vertical-edge bevels: where two steep faces meet, a plane halfway between them (rounds the corner
        // for the player's upright cylinder)
        auto shares = [&](size_t i, size_t j) {
          int c = 0;
          for (auto& u : polys[i]) for (auto& v : polys[j]) if (len(u - v) < 0.1f) { c++; break; }
          return c >= 2;
        };
        for (size_t i = 0; i < b.f.size(); i++)
          for (size_t j = i + 1; j < b.f.size(); j++) {
            V3 ni = b.f[i].n, nj = b.f[j].n;
            if (fabsf(ni.z) > 0.3f || fabsf(nj.z) > 0.3f || dot(ni, nj) > 0.99f || dot(ni, nj) < -0.99f) continue;
            if (polys[i].size() < 3 || polys[j].size() < 3 || !shares(i, j)) continue;
            V3 n = norm(ni + nj);
            if (!have(n)) gPlanes.push_back({n, support(n)});
          }
        br.np = (uint32_t)gPlanes.size() - br.p0;
        gBrushes.push_back(br);
        lo = vmin(lo, bmn); hi = vmax(hi, bmx);
      }
      if (trig) triggers.push_back({cl + "|" + e.get("target"), {bmn, bmx}});
    }
  }
  if (gBrushes.empty()) return false;
  gMapMn = lo - V3{64, 64, 64}; gMapMx = hi + V3{64, 64, 64};
  gridBuild();
  // entities
  struct ItemName { const char* n; int t; };
  static const ItemName IT[] = {
      {"item_health", 0}, {"item_health_medium", 0}, {"item_health_large", 0}, {"item_health_mega", 1}, {"item_health_small", 7},
      {"item_armor_body", 2}, {"item_armor_ra", 2}, {"item_armor_combat", 3}, {"item_armor_ya", 3}, {"item_armor_jacket", 8},
      {"item_armor_ga", 8}, {"item_armor_shard", 9},
      {"weapon_railgun", 4}, {"weapon_lightning", 4}, {"weapon_electrobolt", 4}, {"weapon_lasergun", 4}, {"ammo_slugs", 4},
      {"ammo_lightning", 4}, {"ammo_electrobolt", 4}, {"ammo_lasergun", 4},
      {"weapon_rocketlauncher", 5}, {"weapon_grenadelauncher", 5}, {"ammo_rockets", 5}, {"ammo_grenades", 5},
      {"ammo_rocketlauncher", 5}, {"ammo_grenadelauncher", 5},
      {"weapon_shotgun", 6}, {"weapon_plasmagun", 6}, {"weapon_riotgun", 6}, {"ammo_shells", 6}, {"ammo_cells", 6},
      {"ammo_plasmagun", 6}, {"ammo_riotgun", 6}};
  for (auto& e : ents) {
    std::string cl = e.get("classname");
    if (cl == "info_player_deathmatch" || cl == "info_player_start") {
      V3 o = vecOf(e.get("origin"));
      // settle the spawn onto the floor below it
      Tr t = trace(o + V3{0, 0, 16}, o - V3{0, 0, 128}, PMIN, PMAX, -1, false);
      if (t.frac < 1 && t.frac > 0) o = t.end + V3{0, 0, 1};
      gSpawns.push_back({o, (float)atof(e.get("angle").c_str()) * 3.14159265f / 180});
    }
    for (auto& it : IT) if (cl == it.n) { gMapItems.push_back({it.t, vecOf(e.get("origin"))}); break; }
  }
  for (auto& tg : triggers) {
    size_t bar = tg.first.find('|');
    if (tg.first.compare(0, bar, "trigger_teleport") != 0) continue;
    std::string target = tg.first.substr(bar + 1);
    for (auto& e : ents)
      if (e.get("targetname") == target) {
        V3 dst = vecOf(e.get("origin"));
        Tr t = trace(dst + V3{0, 0, 16}, dst - V3{0, 0, 128}, PMIN, PMAX, -1, false);
        if (t.frac < 1 && t.frac > 0) dst = t.end + V3{0, 0, 1};
        gTeles.push_back({tg.second.first, tg.second.second, dst, (float)atof(e.get("angle").c_str()) * 3.14159265f / 180});
        break;
      }
  }
  if (gSpawns.empty()) return false;
  if (gpu) {
    // mesh: each face is cut into cells of up to CELL units so the baked lighting has points to live on
    const float CELL = 48, TEX = 1.0f / 256;  // one concrete tile per 256 units
    std::vector<Vtx> verts; std::vector<uint32_t> idx, add;
    gMapVLight.clear(); gMapVClass.clear();
    static const V3 AO_DIR[12] = {{0.0f, 0.0f, 1.0f}, {0.6f, 0.0f, 0.8f}, {-0.6f, 0.0f, 0.8f}, {0.0f, 0.6f, 0.8f}, {0.0f, -0.6f, 0.8f},
                                  {0.9f, 0.3f, 0.3f}, {-0.9f, -0.3f, 0.3f}, {0.3f, -0.9f, 0.3f}, {-0.3f, 0.9f, 0.3f},
                                  {0.7f, 0.7f, 0.15f}, {-0.7f, 0.7f, 0.15f}, {0.7f, -0.7f, 0.15f}};
    const V3 KEY = norm(V3{0.45f, 0.3f, 0.85f});
    std::unordered_map<uint64_t, float> lcache;
    auto light = [&](V3 p, V3 n) -> float {
      uint64_t key = ((uint64_t)(uint16_t)(int)lroundf(p.x * 2) << 48) ^ ((uint64_t)(uint16_t)(int)lroundf(p.y * 2) << 32) ^
                     ((uint64_t)(uint16_t)(int)lroundf(p.z * 2) << 16) ^ (uint64_t)(((int)lroundf(n.x * 15 + 15) * 31 + (int)lroundf(n.y * 15 + 15)) * 31 + (int)lroundf(n.z * 15 + 15));
      auto hit = lcache.find(key);
      if (hit != lcache.end()) return hit->second;
      V3 t1 = norm(cross(fabsf(n.z) < 0.9f ? V3{0, 0, 1} : V3{1, 0, 0}, n)), t2 = cross(n, t1);
      V3 s = p + n * 1.5f;
      float open = 0;
      for (auto& d : AO_DIR) {
        V3 w = t1 * d.x + t2 * d.y + n * d.z;
        Tr t = traceLine(s, s + w * 112, -1, false);
        open += t.frac;
      }
      float ao = open / 12;
      float k = 0.62f + 0.30f * dot(n, KEY) + 0.08f * n.z;
      float r = k * (0.25f + 0.85f * ao * ao);
      lcache[key] = r;
      return r;
    };
    for (auto& f : faces) {
      V3 n = f.n;
      int ax = fabsf(n.x) > fabsf(n.y) ? (fabsf(n.x) > fabsf(n.z) ? 0 : 2) : (fabsf(n.y) > fabsf(n.z) ? 1 : 2);
      auto uvOf = [&](V3 p) -> std::pair<float, float> {
        if (ax == 0) return {p.y * TEX, -p.z * TEX};
        if (ax == 1) return {p.x * TEX, -p.z * TEX};
        return {p.x * TEX, p.y * TEX};
      };
      auto emit = [&](const std::vector<V3>& poly) {
        uint32_t base = (uint32_t)verts.size();
        for (auto& p : poly) {
          Vtx v = {};
          v.p[0] = p.x; v.p[1] = p.y; v.p[2] = p.z;
          auto uv = uvOf(p);
          v.uv[0] = uv.first; v.uv[1] = uv.second;
          if (f.add) {
            v.n[0] = v.n[1] = v.n[2] = 1;
            v.c[2] = 1; v.c[3] = 2 * 256;
            v.uv[0] *= 2; v.uv[1] *= 2;
          } else {
            float l = light(p, n);
            v.n[0] = l; v.n[1] = l * 0.98f; v.n[2] = l * 0.95f;
            v.c[2] = 0; v.c[3] = 1 * 256;
          }
          gMapVLight.push_back(f.add ? -1.0f : light(p, n));
          gMapVClass.push_back(f.add ? 255 : n.z > 0.7f ? 0 : n.z < -0.7f ? 2 : 1);
          verts.push_back(v);
        }
        for (uint32_t i = 2; i < poly.size(); i++) {
          auto& L = f.add ? add : idx;
          L.push_back(base); L.push_back(base + i - 1); L.push_back(base + i);
        }
      };
      if (f.add) { emit(f.p); continue; }
      // cell grid on the face's two in-plane world axes
      int a0 = ax == 0 ? 1 : 0, a1 = ax == 2 ? 1 : 2;
      auto comp = [](V3 v, int a) { return a == 0 ? v.x : a == 1 ? v.y : v.z; };
      auto axis = [](int a) { return a == 0 ? V3{1, 0, 0} : a == 1 ? V3{0, 1, 0} : V3{0, 0, 1}; };
      float u0 = 1e9f, u1 = -1e9f, w0 = 1e9f, w1 = -1e9f;
      for (auto& p : f.p) { u0 = minf(u0, comp(p, a0)); u1 = maxf(u1, comp(p, a0)); w0 = minf(w0, comp(p, a1)); w1 = maxf(w1, comp(p, a1)); }
      int cu0 = (int)floorf(u0 / CELL), cu1 = (int)ceilf(u1 / CELL), cw0 = (int)floorf(w0 / CELL), cw1 = (int)ceilf(w1 / CELL);
      for (int i = cu0; i < cu1; i++) {
        std::vector<V3> strip = f.p;
        clipPoly(strip, axis(a0), (i + 1) * CELL);
        clipPoly(strip, axis(a0) * -1, -i * CELL);
        if (strip.size() < 3) continue;
        for (int j = cw0; j < cw1; j++) {
          std::vector<V3> cell = strip;
          clipPoly(cell, axis(a1), (j + 1) * CELL);
          clipPoly(cell, axis(a1) * -1, -j * CELL);
          if (cell.size() >= 3) emit(cell);
        }
      }
    }
    uint32_t nOpaque = (uint32_t)idx.size();
    idx.insert(idx.end(), add.begin(), add.end());
    mapUploadLayers(512, 2, concreteLayers(512));
    rendererMapMesh(verts.data(), (uint32_t)verts.size(), idx.data(), nOpaque, (uint32_t)add.size());
  }
  gSolids.clear(); gDeco.clear(); gNav.clear();
  gHaveMap = true;
  for (auto& it : gMapItems) {
    Tr t = traceLine(it.p, it.p - V3{0, 0, 256}, -1, false);
    if (t.ent != -1) it.p = t.end;
  }
  return true;
}

static bool mapLoad(bool gpu = true) {
  const uint8_t* d; size_t n;
  if (loadResource(107, d, n) && n > 16) return mapLoadText(d, n, gpu);
  if (!loadResource(103, d, n) || n < 40 || memcmp(d, "DBSP", 4)) return false;
  const uint8_t* p = d + 4;
  const uint8_t* end = d + n;
  auto rd = [&](void* dst, size_t bytes) -> bool {
    if ((size_t)(end - p) < bytes) return false;
    memcpy(dst, p, bytes); p += bytes; return true;
  };
  uint32_t ver; float b[6]; uint32_t cnt[4];
  if (!rd(&ver, 4) || ver != 1 || !rd(b, 24) || !rd(cnt, 16)) return false;
  gMapMn = {b[0], b[1], b[2]}; gMapMx = {b[3], b[4], b[5]};
  uint32_t nv = cnt[0], nOpaque = cnt[1], nAdd = cnt[2], nLayers = cnt[3];
  std::vector<Vtx> verts(nv);
  std::vector<uint32_t> idx(nOpaque + nAdd);
  if (!rd(verts.data(), nv * sizeof(Vtx)) || !rd(idx.data(), idx.size() * 4)) return false;
  for (auto& i : idx) if (i >= nv) i = 0;
  uint32_t nb;
  if (!rd(&nb, 4)) return false;
  gPlanes.clear(); gBrushes.clear();
  for (uint32_t i = 0; i < nb; i++) {
    uint32_t h[2]; float bb[6];
    if (!rd(h, 8) || !rd(bb, 24)) return false;
    Brush br = {(uint32_t)gPlanes.size(), h[1], h[0], {bb[0], bb[1], bb[2]}, {bb[3], bb[4], bb[5]}};
    for (uint32_t k = 0; k < h[1]; k++) {
      float pl[4];
      if (!rd(pl, 16)) return false;
      gPlanes.push_back({{pl[0], pl[1], pl[2]}, pl[3]});
    }
    gBrushes.push_back(br);
  }
  uint32_t ns, ni, np, nt;
  if (!rd(&ns, 4)) return false;
  gSpawns.clear();
  for (uint32_t i = 0; i < ns; i++) { float s[4]; if (!rd(s, 16)) return false; gSpawns.push_back({{s[0], s[1], s[2]}, s[3]}); }
  if (!rd(&ni, 4)) return false;
  gMapItems.clear();
  for (uint32_t i = 0; i < ni; i++) {
    int32_t t; float o[3];
    if (!rd(&t, 4) || !rd(o, 12)) return false;
    gMapItems.push_back({t, {o[0], o[1], o[2]}});
  }
  if (!rd(&np, 4)) return false;
  gPads.clear();
  for (uint32_t i = 0; i < np; i++) { float q[9]; if (!rd(q, 36)) return false; gPads.push_back({{q[0], q[1], q[2]}, {q[3], q[4], q[5]}, {q[6], q[7], q[8]}}); }
  if (!rd(&nt, 4)) return false;
  gTeles.clear();
  for (uint32_t i = 0; i < nt; i++) {
    float q[10];
    if (!rd(q, 40)) return false;
    gTeles.push_back({{q[0], q[1], q[2]}, {q[3], q[4], q[5]}, {q[6], q[7], q[8]}, q[9]});
  }
  if (gSpawns.empty()) return false;
  if (gpu) {
  // textures: one tall JPEG, cut into layers, each with its own box-filtered mip chain
  uint32_t w, h; std::vector<uint8_t> px;
  if (!loadResource(104, d, n) || !decodeImage(d, n, w, h, px) || w != 256 || h != 256 * nLayers) return false;
  std::vector<std::vector<uint8_t>> levels;
  levels.push_back(px);
  uint32_t lw = w;
  while (lw > 1) {
    uint32_t nw = lw / 2;
    const std::vector<uint8_t>& s = levels.back();
    std::vector<uint8_t> o((size_t)nw * nw * 4 * nLayers);
    for (uint32_t l = 0; l < nLayers; l++) {
      const uint8_t* sl = &s[(size_t)l * lw * lw * 4];
      uint8_t* ol = &o[(size_t)l * nw * nw * 4];
      for (uint32_t y = 0; y < nw; y++)
        for (uint32_t x = 0; x < nw; x++)
          for (int c = 0; c < 4; c++) {
            int sum = sl[((2 * y) * lw + 2 * x) * 4 + c] + sl[((2 * y) * lw + 2 * x + 1) * 4 + c] +
                      sl[((2 * y + 1) * lw + 2 * x) * 4 + c] + sl[((2 * y + 1) * lw + 2 * x + 1) * 4 + c];
            ol[(y * nw + x) * 4 + c] = (uint8_t)((sum + 2) / 4);
          }
    }
    levels.push_back(std::move(o));
    lw = nw;
  }
  rendererMapTexture(w, w, nLayers, levels);
  rendererMapMesh(verts.data(), nv, idx.data(), nOpaque, nAdd);
  }
  gridBuild();
  gSolids.clear(); gDeco.clear(); gNav.clear();
  gHaveMap = true;
  // items sit on the floor below where the mapper put them (Quake 3 drops them too)
  for (auto& it : gMapItems) {
    Tr t = traceLine(it.p, it.p - V3{0, 0, 256}, -1, false);
    if (t.ent != -1) it.p = t.end;
  }
  return true;
}

// ---- the bot's walking graph -------------------------------------------------------------------------------------
// Nodes are standing spots on a 32-unit grid (every floor level in each column), linked to neighbours the player box
// can walk, step or drop to. Jump pads and teleporters become one-way links to where they send you.
struct NavNode { V3 p; std::vector<int> e; std::vector<uint8_t> jump; };  // jump[k]: link k needs a running jump
static std::vector<NavNode> gNodes;
static void navLink(int a, int b, bool jump) { gNodes[a].e.push_back(b); gNodes[a].jump.push_back(jump ? 1 : 0); }
static bool navHas(int a, int b) { for (int x : gNodes[a].e) if (x == b) return true; return false; }
static bool navIsJump(int a, int b) {
  for (size_t k = 0; k < gNodes[a].e.size(); k++) if (gNodes[a].e[k] == b) return gNodes[a].jump[k] != 0;
  return false;
}

static Tr traceP(V3 s, V3 e) { return trace(s, e, PMIN, PMAX, -1, false); }

static int nearestNode(V3 p, float maxD = 1e9f) {
  int best = -1; float bd = maxD * maxD;
  for (int i = 0; i < (int)gNodes.size(); i++) {
    V3 d = gNodes[i].p - p; d.z *= 2;  // prefer the same floor
    float dd = dot(d, d);
    if (dd < bd) { bd = dd; best = i; }
  }
  return best;
}

static void navBuild() {
  gNodes.clear();
  const float STEP = 32;
  int nx = (int)((gMapMx.x - gMapMn.x) / STEP), ny = (int)((gMapMx.y - gMapMn.y) / STEP);
  if (nx <= 0 || ny <= 0) return;
  std::vector<std::vector<int>> cols((size_t)nx * ny);
  for (int iy = 0; iy < ny; iy++)
    for (int ix = 0; ix < nx; ix++) {
      float x = gMapMn.x + (ix + 0.5f) * STEP, y = gMapMn.y + (iy + 0.5f) * STEP;
      V3 s = {x, y, gMapMx.z - 1}, e = {x, y, gMapMn.z + 1};
      for (int k = 0; k < 10; k++) {
        V3 nrm; bool as;
        float f = traceWorld(s, e, {0, 0, 0}, {0, 0, 0}, 1, nrm, as);
        if (as || f >= 1) break;
        V3 hit = s + (e - s) * f;
        if (nrm.z >= 0.7f) {
          // drop the player box onto it: on slopes and stair ramps it rests higher than on a flat floor
          for (float up : {40.0f, 20.0f, 4.0f}) {
            V3 o = hit + V3{0, 0, -PMIN.z + up};
            if (boxInSolid(o, PMIN, PMAX)) continue;
            Tr t = traceP(o, hit + V3{0, 0, -PMIN.z - 24});
            if (t.ent != -1 && t.n.z >= 0.7f && fabsf(t.end.z - (hit.z - PMIN.z)) < 24) {
              std::vector<int>& col = cols[(size_t)iy * nx + ix];
              bool dup = false;
              for (int c : col) if (fabsf(gNodes[c].p.z - t.end.z) < 8) dup = true;  // clip ramp over steps: same spot twice
              if (!dup) { col.push_back((int)gNodes.size()); gNodes.push_back({t.end, {}, {}}); }
            }
            break;
          }
        }
        s = hit - V3{0, 0, 1};
      }
    }
  // walk / step / drop links between neighbouring columns
  for (int iy = 0; iy < ny; iy++)
    for (int ix = 0; ix < nx; ix++)
      for (int a : cols[(size_t)iy * nx + ix])
        for (int dy = -1; dy <= 1; dy++)
          for (int dx = -1; dx <= 1; dx++) {
            if (!dx && !dy) continue;
            int jx = ix + dx, jy = iy + dy;
            if (jx < 0 || jy < 0 || jx >= nx || jy >= ny) continue;
            for (int b : cols[(size_t)jy * nx + jx]) {
              V3 A = gNodes[a].p, B = gNodes[b].p;
              float dz = B.z - A.z;
              if (dz > 18 || dz < -640) continue;
              float top = maxf(A.z, B.z) + 18;
              V3 a1 = {A.x, A.y, top}, b1 = {B.x, B.y, top};
              if (traceP(A, a1).ent != -1 || traceP(a1, b1).ent != -1) continue;
              Tr dn = traceP(b1, B - V3{0, 0, 4});
              if (fabsf(dn.end.z - B.z) > 3) continue;
              navLink(a, b, false);
            }
          }
  // jump pads: simulate the launch to find where it lands
  for (auto& pad : gPads) {
    V3 p = {(pad.mn.x + pad.mx.x) * 0.5f, (pad.mn.y + pad.mx.y) * 0.5f, pad.mn.z - PMIN.z + 1};
    V3 v = pad.vel;
    for (int k = 0; k < 400; k++) {
      v.z -= 800.0f / 100;
      Tr t = traceP(p, p + v * 0.01f);
      p = t.end;
      if (t.ent != -1) {
        if (t.n.z > 0.7f) break;
        v = v - t.n * dot(v, t.n);
      }
    }
    int land = nearestNode(p, 96);
    if (land < 0) continue;
    for (auto& nd : gNodes)
      if (boxesTouch(nd.p + PMIN, nd.p + PMAX, pad.mn, pad.mx)) { nd.e.assign(1, land); nd.jump.assign(1, 0); }
  }
  // teleporters
  for (auto& tp : gTeles) {
    Tr t = traceP(tp.dest + V3{0, 0, 1}, tp.dest - V3{0, 0, 256});
    int land = nearestNode(t.end, 96);
    if (land < 0) continue;
    for (auto& nd : gNodes)
      if (boxesTouch(nd.p + PMIN, nd.p + PMAX, tp.mn, tp.mx)) { nd.e.assign(1, land); nd.jump.assign(1, 0); }
  }
}
static bool navInTrigger(V3 p) {
  for (auto& pad : gPads) if (boxesTouch(p + PMIN, p + PMAX, pad.mn, pad.mx)) return true;
  for (auto& tp : gTeles) if (boxesTouch(p + PMIN, p + PMAX, tp.mn, tp.mx)) return true;
  return false;
}

// cheapest node path from a to b (Dijkstra), empty when unreachable
static std::vector<int> navPath(int a, int b) {
  std::vector<int> out;
  if (a < 0 || b < 0) return out;
  int N = (int)gNodes.size();
  std::vector<float> dist(N, 1e30f);
  std::vector<int> prev(N, -1);
  typedef std::pair<float, int> QE;
  std::vector<QE> heap;
  auto cmp = [](const QE& x, const QE& y) { return x.first > y.first; };
  dist[a] = 0; heap.push_back({0, a});
  while (!heap.empty()) {
    std::pop_heap(heap.begin(), heap.end(), cmp);
    QE q = heap.back(); heap.pop_back();
    if (q.first > dist[q.second]) continue;
    if (q.second == b) break;
    const NavNode& cur = gNodes[q.second];
    for (size_t k = 0; k < cur.e.size(); k++) {
      int nb = cur.e[k];
      float c = q.first + len(gNodes[nb].p - cur.p) + 1 + (cur.jump[k] ? 48.0f : 0.0f);
      if (c < dist[nb]) { dist[nb] = c; prev[nb] = q.second; heap.push_back({c, nb}); std::push_heap(heap.begin(), heap.end(), cmp); }
    }
  }
  if (prev[b] < 0 && a != b) return out;
  for (int c = b; c >= 0; c = prev[c]) out.push_back(c);
  std::reverse(out.begin(), out.end());
  return out;
}
