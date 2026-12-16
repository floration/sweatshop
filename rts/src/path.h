// Pathfinding on the 128x128 grid:
//  - A* over 8 neighbours with octile costs and terrain weights (forest, rocks and fords cost more), no diagonal
//    corner cutting, plus a soft penalty for cells where units are parked so movers route around blocked chokes.
//  - Unreachable targets are swapped for the closest reachable point (connected regions, ring search).
//  - Paths are string-pulled with a swept-circle line of sight that also refuses to cut through costlier
//    terrain than the A* route itself went through, so units walk straight lines but still go round forests.
//  - Group orders get spread-out goal slots on a 0.6-cell lattice, keeping the group's formation when it is tight.
#pragma once
#include <vector>

struct P2 { float x, y; };
static float g_penalty[MN];  // per-cell extra cost from parked units, rebuilt every tick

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
  float g[MN]; int parent[MN]; uint32_t stamp[MN], closedStamp[MN]; uint32_t cur = 0;
  struct HN { float f; int i; };
  std::vector<HN> heap;
  void push(HN n) { heap.push_back(n); size_t i = heap.size() - 1; while (i > 0) { size_t p = (i - 1) / 2; if (heap[p].f <= heap[i].f) break; std::swap(heap[p], heap[i]); i = p; } }
  HN pop() {
    HN top = heap[0]; heap[0] = heap.back(); heap.pop_back();
    size_t i = 0, n = heap.size();
    for (;;) { size_t l = i * 2 + 1, r = l + 1, m = i; if (l < n && heap[l].f < heap[m].f) m = l; if (r < n && heap[r].f < heap[m].f) m = r; if (m == i) break; std::swap(heap[m], heap[i]); i = m; }
    return top;
  }
  // cell path from (sx,sy) to (tx,ty); both must be in the same region (the start may be a blocked cell)
  bool run(int sx, int sy, int tx, int ty, std::vector<int>& out) {
    out.clear();
    if (++cur == 0) { memset(stamp, 0, sizeof stamp); memset(closedStamp, 0, sizeof closedStamp); cur = 1; }
    heap.clear();
    int s = cidx(sx, sy), t = cidx(tx, ty);
    auto H = [&](int x, int y) { float dx = fabsf((float)(x - tx)), dy = fabsf((float)(y - ty)); return (dx + dy) + (1.41421356f - 2) * fminf(dx, dy); };
    g[s] = 0; parent[s] = -1; stamp[s] = cur;
    push({H(sx, sy), s});
    static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DY[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    int expanded = 0;
    while (!heap.empty()) {
      HN n = pop();
      if (closedStamp[n.i] == cur) continue;
      closedStamp[n.i] = cur;
      expanded++;
      if (n.i == t) break;
      int x = n.i % MW, y = n.i / MW;
      float cc = (n.i == s && !passable(x, y)) ? 1.0f : cellCost(x, y);
      for (int d = 0; d < 8; d++) {
        int nx = x + DX[d], ny = y + DY[d];
        if (!passable(nx, ny)) continue;
        if (d >= 4 && (!passable(x + DX[d], y) || !passable(x, y + DY[d]))) continue;
        int j = cidx(nx, ny);
        if (closedStamp[j] == cur) continue;
        float step = (d >= 4 ? 1.41421356f : 1.0f) * (cc + cellCost(nx, ny)) * 0.5f + g_penalty[j];
        float ng = g[n.i] + step;
        if (stamp[j] != cur || ng < g[j]) {
          stamp[j] = cur; g[j] = ng; parent[j] = n.i;
          push({ng + H(nx, ny) * 1.001f, j});
        }
      }
    }
    g_pstat.expanded += expanded;
    if (stamp[t] != cur || closedStamp[t] != cur) return false;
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
  static std::vector<int> cells;
  bool ok;
  if (scx == gcx && scy == gcy) { cells.clear(); cells.push_back(cidx(scx, scy)); ok = true; }
  else ok = g_astar.run(scx, scy, gcx, gcy, cells);
  g_pstat.searches++;
  if (ok) {
    // string pulling: from each anchor jump to the furthest path point we can walk to in a straight line
    std::vector<P2> pts;
    for (size_t i = 1; i + 1 < cells.size(); i++) pts.push_back({cells[i] % MW + 0.5f, cells[i] / MW + 0.5f});
    pts.push_back({gx, gy});
    float ax = sx, ay = sy;
    size_t i = 0;
    while (i < pts.size()) {
      size_t best = i;
      float maxC = cellCost(cells[i] % MW, cells[i] / MW);
      if (cells.size() > i + 1) maxC = fmaxf(maxC, cellCost(cells[i + 1] % MW, cells[i + 1] / MW));
      for (size_t j = i + 1; j < pts.size() && j < i + 40; j++) {
        if (j + 1 < cells.size()) maxC = fmaxf(maxC, cellCost(cells[j + 1] % MW, cells[j + 1] / MW));
        if (walkLine(ax, ay, pts[j].x, pts[j].y, r + 0.02f, maxC)) best = j;
      }
      out.push_back(pts[best]);
      ax = pts[best].x; ay = pts[best].y;
      i = best + 1;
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
