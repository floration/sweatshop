// freecut.h - cuts nobody drew: a list of rings of facets, each with its own slope, height and twist, found by search (see design.h).
#pragma once
#include "pocket.h"

struct Ring { float th, z, az; int mir; };   // th: how far the facet leans away from straight up, in degrees. z: where its plane meets the rim (radius 1); for the table, its height. az: twist, as a share of one sector. mir: also its mirror image
// g: grooves ruled into the facets, crown then pavilion: lines per micron, and which way they run (0: they push light straight up or down the facet)
struct FreeCut { int sym, n; Ring r[16]; float g[4]; };
static vec3 groove(const float* g, vec3 N) {   // what the grooves add to the sideways part of a crossing wave, for each micron of wavelength. None on the table or the girdle
    if (!g || fabsf(N.z) < .02f || fabsf(N.z) > .9999f) return V(0, 0, 0); const float* q = N.z > 0 ? g : g + 2; if (q[0] == 0) return V(0, 0, 0); vec3 up = norm(V(0, 0, 1) - N * N.z), side = cross(N, up); return (up * cosf(q[1]) + side * sinf(q[1])) * q[0];
}
static bool passFacet(vec3 I, vec3 N, float e, vec3 push, vec3& o) { vec3 t = (I - N * dot(I, N)) * e + push; float k = 1 - dot(t, t); if (k < 0) return false; o = t - N * sqrtf(k); return true; }   // Snell's law with a push. N faces the ray, e is the index it leaves over the one it enters
// Wildfire: made for synthetic rutile by design.h, out of about 200,000 tries in its last run. Its grooves lie 0.70 and 0.66 microns apart
static const FreeCut WILDFIRE = { 8, 7, { { 0, .3818f, 0, 0 }, { 23.816f, -.0628f, .7462f, 1 }, { 126.002f, .0877f, .7622f, 1 }, { 143.617f, -.1695f, .2481f, 0 }, { 7.045f, .0707f, .6131f, 1 }, { 122.873f, .0956f, .5348f, 0 }, { 130.859f, -.1680f, .6382f, 0 } }, { 1.4268f, .0108f, 1.5223f, 8.1962f } };
static std::vector<FreeCut> g_free = { WILDFIRE };

static int freeGirdle(const FreeCut& c) { return c.sym * tmax(1, (15 + c.sym) / c.sym); }
static int freeCount(const FreeCut& c) { int k = freeGirdle(c); for (int i = 0; i < c.n; i++) k += c.r[i].th < .5f || c.r[i].th > 179.5f ? 1 : c.sym * (c.r[i].mir ? 2 : 1); return k; }
static bool freeStone(const FreeCut& c, int mat, float dc, float dp, Stone& s, std::vector<Poly>& P, float& scale) {   // dc, dp: crown and pavilion bent steeper by so many degrees, hinged at the rim
    s = Stone(); s.species = mat; if (freeCount(c) > MAXPL) return false; const int g = freeGirdle(c); for (int i = 0; i < g; i++) { float a = i * TAU / g; addPlane(s, V(cosf(a), sinf(a), 0), 1, 0); }
    for (int i = 0; i < c.n; i++) { const Ring& r = c.r[i]; if (r.th < .5f || r.th > 179.5f) { float k = r.th < 90 ? 1.f : -1.f; addPlane(s, V(0, 0, k), k * r.z, 0); continue; } float th = r.th; if (th < 90) th = clampf(th + dc, 3, 88); else th = clampf(th - dp, 92, 177); th *= PI / 180;
        for (int j = 0; j < c.sym; j++) for (int m = 0; m <= (r.mir ? 1 : 0); m++) { float a = (j + (m ? -r.az : r.az)) * TAU / c.sym; addPlane(s, V(sinf(th) * cosf(a), sinf(th) * sinf(a), cosf(th)), sinf(th) + r.z * cosf(th), 0); } }
    for (int i = 0; i < s.n; i++) if (s.pl[i][3] < .03f) return false;   // the middle has to stay inside
    buildPolys(s, P); if (P.size() < 8) return false; float area = 0, reach = 0, lo = 9, hi = -9; for (auto& p : P) { float z = s.pl[p.id][2]; if (z > 0) area += polyArea(p) * z; for (vec3 v : p.p) { reach = tmax(reach, len(v)); lo = tmin(lo, v.z); hi = tmax(hi, v.z); } } if (area < .8f || reach > 2.4f || hi - lo > 2.9f) return false;
    scale = sqrtf(PI / area); for (int i = 0; i < s.n; i++) s.pl[i][3] *= scale; for (auto& p : P) for (vec3& v : p.p) v = v * scale; return true;   // the same size from above as every other cut, so they compare fairly
}
