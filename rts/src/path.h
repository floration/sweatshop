// Pathfinding on the movement grid: half-tile cells, 256x256 over the 128x128 map (each tile is 2x2 nav cells):
//  - A* over 8 neighbours, costed by how long a move takes on screen (see isoLen), no diagonal corner cutting.
//  - Unreachable targets are swapped for the closest reachable point (connected regions, ring search).
//  - Units walk the route nav cell to nav cell, through each half-tile's centre, and end on their goal spot.
//  - Each map tile holds up to 5 soldiers on slots laid out like the five on a die (see game.h).
#pragma once
#include <vector>

static const int NW = MW * 2, NH = MH * 2, NN = NW * NH;  // the movement grid
static inline int nidx(int x, int y) { return y * NW + x; }
static inline bool passableN(int x, int y) { return x >= 0 && y >= 0 && x < NW && y < NH && passable(x >> 1, y >> 1); }

struct P2 { float x, y; };
// Length of a world move as it looks on screen, in "screen-across cells": a move that shows as straight left/right
// counts its true length, one that shows as up/down (squashed to half height by the iso view) counts half. Soldiers
// move at a constant speed in these units, so they look equally fast in every direction, and routes are costed by it.
// (the camera can turn, so the move is turned with it first)
static inline float isoLen(float dx, float dy) {
  float rx, ry; yawRot(dx, dy, rx, ry);
  float a = (rx - ry) * 32, b = (rx + ry) * 16;
  return sqrtf(a * a + b * b) * (1.0f / 45.254834f);
}
static float g_penalty[MN];  // per-cell extra cost from parked units, rebuilt every tick
// A* cost factor for cliff cells: NPC routes go round them unless there's no other way. The player's soldier goes
// where he's sent (factor 1): it's up to you to find the ramps.
static float g_steepMul = 400;
static bool g_noClimb = false;  // the player's man: never up a cliff (down one, deliberately, is a fall)
// ground height at each nav cell centre (for "no climbing up cliffs")
static float g_navH[NN];
static void buildNavH() { for (int i = 0; i < NN; i++) g_navH[i] = groundH((i % NW + 0.5f) * 0.5f, (i / NW + 0.5f) * 0.5f); }
// a straight run from a to b that never climbs up a cliff (going down one is allowed: that's a fall)
static bool lineNoClimb(float ax, float ay, float bx, float by) {
  float dx = bx - ax, dy = by - ay, len = sqrtf(dx * dx + dy * dy);
  int steps = (int)(len / 0.2f) + 1;
  steps *= 2;
  for (int i = 0; i <= steps; i++) {
    float t = i / (float)steps, x = ax + dx * t, y = ay + dy * t;
    if (!steepCell((int)floorf(x), (int)floorf(y))) continue;
    float gx, gy;
    if (slopeAt(x, y, &gx, &gy) > STEEP && gx * dx + gy * dy > 0) return false;  // heading up a cliff face
  }
  return true;
}
// a straight run from a to b that never touches a cliff cell
static bool lineNoSteep(float ax, float ay, float bx, float by) {
  float dx = bx - ax, dy = by - ay, len = sqrtf(dx * dx + dy * dy);
  int steps = (int)(len / 0.2f) + 1;
  for (int i = 0; i <= steps; i++) {
    float t = i / (float)steps;
    if (steepCell((int)floorf(ax + dx * t), (int)floorf(ay + dy * t))) return false;
  }
  return true;
}

static struct PathStats { int searches = 0, expanded = 0; double ms = 0; } g_pstat;

// Swept circle of radius r from a to b stays clear of blocked cells (and of cells costing more than maxCost).
static bool walkLine(float ax, float ay, float bx, float by, float r, float maxCost = 99) {
  float dx = bx - ax, dy = by - ay, len = sqrtf(dx * dx + dy * dy);
  int steps = (int)(len / 0.15f) + 1;
  int lastCell = -1;
  for (int i = 0; i <= steps; i++) {
    float t = i / (float)steps, x = ax + dx * t, y = ay + dy * t;
    int x0 = (int)floorf(x - r), x1 = (int)floorf(x + r), y0 = (int)floorf(y - r), y1 = (int)floorf(y + r);
    for (int cy = y0; cy <= y1; cy++)
      for (int cx = x0; cx <= x1; cx++) {
        if (!passable(cx, cy)) {
          float nx = fmaxf((float)cx, fminf(x, (float)cx + 1)), ny = fmaxf((float)cy, fminf(y, (float)cy + 1));
          if ((nx - x) * (nx - x) + (ny - y) * (ny - y) < r * r) return false;
        }
      }
    int cc = cidx((int)floorf(x), (int)floorf(y));
    if (cc != lastCell && maxCost < 99) {
      lastCell = cc;
      if (cellCost((int)floorf(x), (int)floorf(y)) > maxCost + 0.01f) return false;
    }
  }
  return true;
}
static bool circleFree(float x, float y, float r) {
  int x0 = (int)floorf(x - r), x1 = (int)floorf(x + r), y0 = (int)floorf(y - r), y1 = (int)floorf(y + r);
  for (int cy = y0; cy <= y1; cy++)
    for (int cx = x0; cx <= x1; cx++)
      if (!passable(cx, cy)) {
        float nx = fmaxf((float)cx, fminf(x, (float)cx + 1)), ny = fmaxf((float)cy, fminf(y, (float)cy + 1));
        if ((nx - x) * (nx - x) + (ny - y) * (ny - y) < r * r) return false;
      }
  return true;
}

// The closest cell to (tx,ty) inside region `comp` (or any passable cell if comp < 0).
static bool nearestInComp(float tx, float ty, int comp, int& ox, int& oy) {
  computeComponents();
  int cx = (int)floorf(tx), cy = (int)floorf(ty);
  float best = 1e9f;
  for (int r = 0; r < MW; r++) {
    if (r > best + 1) break;
    for (int y = cy - r; y <= cy + r; y++)
      for (int x = cx - r; x <= cx + r; x++) {
        if (r > 0 && x != cx - r && x != cx + r && y != cy - r && y != cy + r) continue;
        if (!inMap(x, y) || !passable(x, y)) continue;
        if (comp >= 0 && M.comp[cidx(x, y)] != comp) continue;
        float d = hypotf(x + 0.5f - tx, y + 0.5f - ty);
        if (d < best) { best = d; ox = x; oy = y; }
      }
  }
  return best < 1e8f;
}

// Region the unit at (x,y) is in, even if collisions have nudged it onto the edge of a blocked cell.
static int compOfPoint(float x, float y) {
  computeComponents();
  int cx = (int)floorf(x), cy = (int)floorf(y);
  if (passable(cx, cy)) return M.comp[cidx(cx, cy)];
  int ox, oy;
  if (nearestInComp(x, y, -1, ox, oy)) return M.comp[cidx(ox, oy)];
  return -1;
}

struct AStar {
  float g[NN]; int parent[NN]; uint32_t stamp[NN], closedStamp[NN]; uint32_t cur = 0;
  bool partial = false;  // last run only got as close as it could
  struct HN { float f; int i; };
  std::vector<HN> heap;
  void push(HN n) { heap.push_back(n); size_t i = heap.size() - 1; while (i > 0) { size_t p = (i - 1) / 2; if (heap[p].f <= heap[i].f) break; std::swap(heap[p], heap[i]); i = p; } }
  HN pop() {
    HN top = heap[0]; heap[0] = heap.back(); heap.pop_back();
    size_t i = 0, n = heap.size();
    for (;;) { size_t l = i * 2 + 1, r = l + 1, m = i; if (l < n && heap[l].f < heap[m].f) m = l; if (r < n && heap[r].f < heap[m].f) m = r; if (m == i) break; std::swap(heap[m], heap[i]); i = m; }
    return top;
  }
  // nav-cell path from (sx,sy) to (tx,ty) on the half-tile grid; both must be in the same region (the start may be
  // a blocked cell)
  bool run(int sx, int sy, int tx, int ty, std::vector<int>& out) {
    out.clear();
    if (++cur == 0) { memset(stamp, 0, sizeof stamp); memset(closedStamp, 0, sizeof closedStamp); cur = 1; }
    heap.clear();
    int s = nidx(sx, sy), t = nidx(tx, ty);
    auto H = [&](int x, int y) { return 0.5f * isoLen((float)(tx - x), (float)(ty - y)); };  // straight on-screen time: never overestimates
    g[s] = 0; parent[s] = -1; stamp[s] = cur;
    partial = false; int bestI = -1; float bestH = 1e30f;
    push({H(sx, sy), s});
    static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DY[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    int expanded = 0;
    while (!heap.empty()) {
      HN n = pop();
      if (closedStamp[n.i] == cur) continue;
      closedStamp[n.i] = cur;
      expanded++;
      if (n.i == t) break;
      int x = n.i % NW, y = n.i / NW;
      { float hh = H(x, y) + 0.3f * g[n.i]; if (hh < bestH) { bestH = hh; bestI = n.i; } }  // close to the goal, but not via a huge trek
      for (int d = 0; d < 8; d++) {
        int nx = x + DX[d], ny = y + DY[d];
        if (!passableN(nx, ny)) continue;
        if (d >= 4 && (!passableN(x + DX[d], y) || !passableN(x, y + DY[d]))) continue;
        int j = nidx(nx, ny);
        if (closedStamp[j] == cur) continue;
        float step = 0.5f * isoLen((float)DX[d], (float)DY[d]);  // half-tile steps; all ground costs the same...
        if (g_steepMul > 1 && steepCell(nx >> 1, ny >> 1)) step *= g_steepMul;   // ...except cliffs: a long way round beats a fall
        // the player's man: can't go up a cliff at all (he'd take the ramp), can go down one (and fall)
        if (g_noClimb && (steepCell(nx >> 1, ny >> 1) || steepCell(x >> 1, y >> 1))) {
          if (g_navH[j] > g_navH[n.i] + 0.02f) continue;
          bool up = false;
          for (int q = 0; q <= 4 && !up; q++) {
            float px = (x + 0.5f + DX[d] * q * 0.25f) * 0.5f, py = (y + 0.5f + DY[d] * q * 0.25f) * 0.5f, gx, gy;
            if (slopeAt(px, py, &gx, &gy) > STEEP && gx * DX[d] + gy * DY[d] > 0) up = true;
          }
          if (up) continue;
        }
        float ng = g[n.i] + step;
        if (stamp[j] != cur || ng < g[j]) {
          stamp[j] = cur; g[j] = ng; parent[j] = n.i;
          push({ng + H(nx, ny) * 1.001f, j});
        }
      }
    }
    g_pstat.expanded += expanded;
    if (stamp[t] != cur || closedStamp[t] != cur) {
      // the player's man can't get there (it's up a cliff): take him as close as he can get instead
      if (!g_noClimb || bestI < 0 || bestI == s) return false;
      partial = true; t = bestI;
    }
    for (int k = t; k != -1; k = parent[k]) out.push_back(k);
    std::reverse(out.begin(), out.end());
    return true;
  }
};
static AStar g_astar;

// Full path for a unit of radius r from (sx,sy) to the point (gx,gy). Returns waypoints (not including the start).
static bool findPath(float sx, float sy, float gx, float gy, float r, std::vector<P2>& out, float* finalX = 0, float* finalY = 0) {
  LARGE_INTEGER t0, t1, fq; QueryPerformanceCounter(&t0);
  out.clear();
  int comp = compOfPoint(sx, sy);
  int scx = (int)floorf(sx), scy = (int)floorf(sy);
  if (!inMap(scx, scy)) return false;
  int gcx = (int)floorf(gx), gcy = (int)floorf(gy);
  bool exact = inMap(gcx, gcy) && passable(gcx, gcy) && M.comp[cidx(gcx, gcy)] == comp && circleFree(gx, gy, r * 0.9f);
  if (!exact) {
    int ox, oy;
    if (!nearestInComp(gx, gy, comp, ox, oy)) return false;
    // the reachable cell closest to the wanted point; stand at its point nearest to the target
    float px = fmaxf(ox + r + 0.02f, fminf(gx, ox + 1 - r - 0.02f)), py = fmaxf(oy + r + 0.02f, fminf(gy, oy + 1 - r - 0.02f));
    if (!circleFree(px, py, r * 0.9f)) { px = ox + 0.5f; py = oy + 0.5f; }
    gx = px; gy = py; gcx = ox; gcy = oy;
  }
  if (finalX) { *finalX = gx; *finalY = gy; }
  // on the movement grid (half tiles)
  int snx = std::max(0, std::min(NW - 1, (int)floorf(sx * 2))), sny = std::max(0, std::min(NH - 1, (int)floorf(sy * 2)));
  int gnx = std::max(0, std::min(NW - 1, (int)floorf(gx * 2))), gny = std::max(0, std::min(NH - 1, (int)floorf(gy * 2)));
  if (!passableN(gnx, gny)) { gnx = gcx * 2 + (gx - gcx >= 0.5f); gny = gcy * 2 + (gy - gcy >= 0.5f); }
  static std::vector<int> cells;
  bool ok;
  g_astar.partial = false;
  if (snx == gnx && sny == gny) { cells.clear(); cells.push_back(nidx(snx, sny)); ok = true; }
  else ok = g_astar.run(snx, sny, gnx, gny, cells);
  g_pstat.searches++;
  if (ok && g_astar.partial && !cells.empty()) {
    int c = cells.back();
    gx = (c % NW + 0.5f) * 0.5f; gy = (c / NW + 0.5f) * 0.5f;
    if (finalX) { *finalX = gx; *finalY = gy; }
  }
  if (ok) {
    // A* finds the way on the half-tile grid; the walk itself is free: pull the route tight into straight runs
    // (any angle) that only bend where something is in the way, ending exactly on the goal point
    static std::vector<P2> pts;
    pts.clear();
    for (size_t i = 1; i + 1 < cells.size(); i++) pts.push_back({(cells[i] % NW + 0.5f) * 0.5f, (cells[i] / NW + 0.5f) * 0.5f});
    pts.push_back({gx, gy});
    float cr = fminf(r + 0.03f, 0.24f);
    P2 anchor = {sx, sy};
    // which route points sit on a cliff: a shortcut may only cross cliff ground where the route itself does
    static std::vector<char> stp;
    stp.assign(pts.size(), 0);
    for (size_t i = 0; i < pts.size(); i++) stp[i] = steepCell((int)floorf(pts[i].x), (int)floorf(pts[i].y));
    size_t j = 0;
    while (j < pts.size()) {
      size_t k = j;
      bool steepRun = stp[j];
      while (k + 1 < pts.size() && walkLine(anchor.x, anchor.y, pts[k + 1].x, pts[k + 1].y, cr)) {
        bool sr = steepRun || stp[k + 1];
        bool okLine = g_noClimb ? lineNoClimb(anchor.x, anchor.y, pts[k + 1].x, pts[k + 1].y) && (sr || lineNoSteep(anchor.x, anchor.y, pts[k + 1].x, pts[k + 1].y))
                                : lineNoSteep(anchor.x, anchor.y, pts[k + 1].x, pts[k + 1].y);
        if (!okLine) break;
        steepRun = sr; k++;
      }
      out.push_back(pts[k]); anchor = pts[k]; j = k + 1;
    }
  }
  QueryPerformanceCounter(&t1); QueryPerformanceFrequency(&fq);
  g_pstat.ms += (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart;
  return ok;
}

// Goal slots for a group order: a lattice of points 0.6 cells apart, each clear of walls and in the region the
// mover can reach. `used` collects taken slots so no two units are sent to the same spot.
static bool slotNear(float wx, float wy, int comp, float r, std::vector<P2>& used, P2& out) {
  const float S = 0.6f;
  int ci = (int)floorf(wx / S + 0.5f), cj = (int)floorf(wy / S + 0.5f);
  float best = 1e9f;
  for (int ring = 0; ring < 40; ring++) {
    if (ring * S > best + S) break;
    for (int j = cj - ring; j <= cj + ring; j++)
      for (int i = ci - ring; i <= ci + ring; i++) {
        if (ring > 0 && i != ci - ring && i != ci + ring && j != cj - ring && j != cj + ring) continue;
        float x = i * S, y = j * S;
        int cx = (int)floorf(x), cy = (int)floorf(y);
        if (!inMap(cx, cy) || !passable(cx, cy) || M.comp[cidx(cx, cy)] != comp) continue;
        if (!circleFree(x, y, r)) continue;
        bool taken = false;
        for (auto& u : used) if (fabsf(u.x - x) < 0.3f && fabsf(u.y - y) < 0.3f) { taken = true; break; }
        if (taken) continue;
        float d = hypotf(x - wx, y - wy);
        if (d < best) { best = d; out = {x, y}; }
      }
  }
  if (best > 1e8f) return false;
  used.push_back(out);
  return true;
}
