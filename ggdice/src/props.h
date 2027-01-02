// props.h - dice towers, cups and trays. Each is a list of boxes and tubes; the same list is drawn, bumped into and 3D printed.
#pragma once
#include "model.h"

enum { PF_DECOR = 1, PF_RIM = 2, PF_SLICK = 4 };   // decor: seen but never bumped into. slick: waxed, or dice arch up in front of the door. rim: the side of a tray, endlessly high for dice that are inside
struct Part { int tube = 0, slot = 0, flags = 0; vec3 c, x{ 1, 0, 0 }, y{ 0, 1, 0 }, z{ 0, 0, 1 }, h; float slope = 0, round = .05f; };   // tube: h is radius at half height, half height, wall; slope: radius gained per unit up
struct Zone { int shape = 0, mat = 0; float x = 0, z = 0, yaw = 0, hx = 1, hz = 1; u32 col = 0; };
struct Placed { int def = 0, lamp = -1, first = 0, n = 0; vec3 at, c; float yaw = 0, scale = 1, raise = 0, r = 1, foot = 1, own = 0, wide = 1; bool inner = false; };   // inner: the ramps of a tower, which have their own material. wide: how many times the usual width a tower is. own: how many times the usual size a tower's own tray is, 0 for none
struct LampSpot { vec3 p; float r; };
static vec3 partL(const Part& p, vec3 v) { return vec3(dot(v, p.x), dot(v, p.y), dot(v, p.z)); }
static vec3 partW(const Part& p, vec3 v) { return p.x * v.x + p.y * v.y + p.z * v.z; }
static float tubeR(const Part& p, float y) { return p.h.x + p.slope * y; }

static const float TW_X = 2.1f, TW_Z = 2.3f, TW_W = .14f, TW_H = 12.4f, TW_TX = 3.1f, TW_TD = 6.4f, CUP_R = 2.45f, CUP_H = 5.6f, RIM_H = 1.0f, RIM_W = .16f;
struct Maker {
    std::vector<Part>& o; float s, lift; Maker(std::vector<Part>& out, float scale, float up) : o(out), s(scale), lift(up) {}
    Part& box(float x, float y, float z, float hx, float hy, float hz, int slot, int flags = 0) { Part p; p.slot = slot; p.flags = flags; p.c = vec3(x * s, y * s + lift, z * s); p.h = vec3(hx * s, hy * s, hz * s); p.round = std::min(.06f * s, std::min(p.h.x, std::min(p.h.y, p.h.z)) * .9f); o.push_back(p); return o.back(); }
    Part& tube(float x, float y, float z, float r, float hy, float wall, float slope, int slot, int flags = 0) { Part p; p.tube = 1; p.slot = slot; p.flags = flags; p.c = vec3(x * s, y * s + lift, z * s); p.h = vec3(r * s, hy * s, wall * s); p.slope = slope; o.push_back(p); return o.back(); }
    void spin(float a) { Part& p = o.back(); auto t = [&](vec3 v) { return vec3(v.x * cosf(a) + v.z * sinf(a), v.y, -v.x * sinf(a) + v.z * cosf(a)); }; p.c = t(p.c); p.x = t(p.x); p.y = t(p.y); p.z = t(p.z); }   // the last part, around the middle of the tower
    void slab(float y, float out, float half, float drop, float side, int slot) {   // one side of a roof: starts out from the middle, hangs over by half * 2 and down by drop
        const float a = atan2f(drop, half * 2); Part& p = box(0, y - drop / 2, out + half, side, .07f, half / cosf(a), slot, PF_SLICK); p.z = vec3(0, -sinf(a), cosf(a)); p.y = vec3(0, cosf(a), sinf(a));
    }
    void plank(float z0, float y0, float z1, float y1, float hx, int slot) {   // its top side runs from (z0,y0) to (z1,y1)
        float dz = z1 - z0, dy = y1 - y0, l = len2(dz, dy), th = .11f; vec3 d(0, dy / l, dz / l), up(0, d.z, -d.y); if (up.y < 0) up = up * -1; Part& p = box(0, (y0 + y1) / 2 - up.y * th, (z0 + z1) / 2 - up.z * th, hx, th, l / 2, slot, PF_SLICK); p.y = up; p.z = d;
    }
};
static float towerH(const PropDef& d) { return TW_H * d.tall; }
static size_t makeTower(const PropDef& d, float scale, float raise, float own, std::vector<Part>& o) {   // returns where the ramps begin, they come last. raise: the plinth it stands on, so dice drop clear of the ramp instead of queueing in the door. own: comes with a tray
    Maker m(o, scale, raise); const float ix = TW_X * d.wide, iz = TW_Z, w = TW_W, H = towerH(d), ox = ix + 2 * w, oz = iz + 2 * w, door = 4.0f;
    m.box(0, H / 2, -iz - w, ox, H / 2, w, 0, PF_SLICK); m.box(-ix - w, H / 2, 0, w, H / 2, iz, 0, PF_SLICK); m.box(ix + w, H / 2, 0, w, H / 2, iz, 0, PF_SLICK); { Part& f = m.box(0, (door + H) / 2, iz + w, ox, (H - door) / 2, w, 0); if (d.front) f.slot = 2; }
    if (raise > .01f) { float r = raise / scale; m.box(0, -r / 2, 0, ox + .12f, r / 2, oz, 1); }
    auto band = [&](float y, float hy, float out) { m.box(0, y, -oz - out / 2, ox + out, hy, out / 2, 1); m.box(-ox - out / 2, y, 0, out / 2, hy, oz, 1); m.box(ox + out / 2, y, 0, out / 2, hy, oz, 1); };
    if (d.style == 0) { band(H - .3f, .3f, .14f); m.box(0, H - .3f, oz + .07f, ox + .14f, .3f, .07f, 1); band(.35f, .35f, .14f); m.box(0, door + .18f, oz + .07f, ox + .14f, .18f, .07f, 1); }
    if (d.style == 1) {
        const int teeth = std::max(2, (int)(ix / .95f)); for (int k = 0; k < teeth; k++) { const float x = (k - (teeth - 1) * .5f) * 1.7f; m.box(x, H + .32f, -iz - w, .38f, .32f, w, 0); m.box(x, H + .32f, iz + w, .38f, .32f, w, d.front ? 2 : 0); } for (int k = 0; k < 2; k++) for (int j = 0; j < 2; j++) m.box(k ? ix + w : -ix - w, H + .32f, j ? .85f : -.85f, w, .32f, .38f, 0);
        for (int k = 0; k < 4; k++) { float x = (k & 1 ? 1 : -1) * (ix + w + .42f), z = (k & 2 ? 1 : -1) * (iz + w + .42f); m.tube(x, H / 2 + .4f, z, .62f, H / 2 + .4f, 9, -.012f, 0); m.tube(x, H + .95f, z, .82f, .3f, .24f, .12f, 0); m.tube(x, H + .64f, z, .8f, .07f, 9, 0, 1); }
        m.box(0, door + .22f, oz + .1f, ox - .3f, .22f, .1f, 1); for (float y = 3.2f; y < H - 1.5f; y += 5.2f) band(y, .1f, .1f);
    }
    if (d.style == 3) {   // pagoda: a roof over every floor, upturned at the corners
        const int n = std::max(2, std::min(6, (int)((H - 4.6f) / 2.6f + .5f))); for (int t = 0; t <= n; t++) {
            const float y = t == n ? H + .02f : 4.95f + (H - 4.95f) * t / n, over = .56f - .12f * t / n, fall = .46f; for (int k = 0; k < 8; k++) { const bool s = k & 1, low = k > 3; m.slab(low ? y - .31f : y, (s ? ox : oz) + (low ? over : 0), over / 2, low ? .15f : .31f, (s ? oz : ox) + over * (low ? 1.55f : .55f), 1); m.spin(k % 4 * PI / 2); }   /* two rows of tiles a side, the lower one flatter */
            for (int k = 0; k < 4; k++) { const float e = over * 1.72f; m.tube((k & 1 ? 1 : -1) * (ox + e), y - fall + .17f, (k & 2 ? 1 : -1) * (oz + e), .16f, .24f, 9, -.4f, 1, PF_DECOR); }
        }
        for (int k = 0; k < 4; k++) m.box((k & 1 ? 1 : -1) * ox, H / 2, (k & 2 ? 1 : -1) * oz, .13f, H / 2, .13f, 1); band(.2f, .2f, .3f);
    }
    if (d.style == 4) {   // gothic: buttresses with pinnacles, lancets, a rose window over the door
        for (int k = 0; k < 4; k++) { const float x = (k & 1 ? 1 : -1) * (ox + .32f), z = (k & 2 ? 1 : -1) * (oz + .2f); m.box(x, H / 2, z, .42f, H / 2, .42f, 0); m.box(x, H * .3f, z, .56f, H * .3f, .56f, 0); m.box(x, H + .1f, z, .52f, .1f, .52f, 1); m.tube(x, H + 1.35f, z, .24f, 1.15f, 9, -.2f, 0); m.tube(x, H + 2.55f, z, .1f, .1f, 9, 0, 1, PF_DECOR); }
        for (int side = 0; side < 2; side++) { const float e = side ? 1.f : -1.f; for (int k = -1; k < 2; k++) { const float z = k * 1.25f, y1 = H - 2.1f - abs(k) * .5f; for (int j = -1; j < 2; j += 2) { m.box(e * (ox + .06f), (1.2f + y1) / 2, z + j * .4f, .06f, (y1 - 1.2f) / 2, .06f, 1); Part& p = m.box(e * (ox + .06f), y1 + .32f, z + j * .2f, .06f, .41f, .06f, 1); const float a = -j * .53f; p.y = vec3(0, cosf(a), sinf(a)); p.z = vec3(0, -sinf(a), cosf(a)); } } }
        const float r = std::min(1.35f, (H - door) * .22f), cy = (door + H) / 2 + .1f; auto turned = [&](Part& p) { p.y = vec3(0, 0, 1); p.z = vec3(0, -1, 0); }; turned(m.tube(0, cy, oz + .1f, r, .1f, .18f, 0, 1)); turned(m.tube(0, cy, oz + .1f, r * .3f, .1f, .1f, 0, 1)); for (int k = 0; k < 8; k++) { const float a = k * PI / 4; Part& p = m.box(sinf(a) * r * .62f, cy + cosf(a) * r * .62f, oz + .08f, .05f, r * .36f, .05f, 1); p.y = vec3(sinf(a), cosf(a), 0); p.x = vec3(cosf(a), -sinf(a), 0); }
        m.box(0, door + .16f, oz + .1f, ox - .3f, .16f, .1f, 1); m.box(0, H - .15f, oz + .07f, ox, .15f, .07f, 1); band(H - .15f, .15f, .1f); band(.3f, .3f, .25f);
    }
    if (d.style == 5) {   // clock tower: pilasters, a cornice that steps out, a dial on the front
        for (int k = 0; k < 4; k++) m.box((k & 1 ? 1 : -1) * (ox + .06f), H / 2, (k & 2 ? 1 : -1) * (oz + .02f), .3f, H / 2, .14f, 1); for (int t = 0; t < 3; t++) { const float y = H - .95f + t * .38f, out = .16f + .17f * t; band(y, .19f, out); m.box(0, y, oz + out / 2, ox + out, .19f, out / 2, 1); } band(.4f, .4f, .28f); m.box(0, door + .15f, oz + .1f, ox + .1f, .15f, .1f, 1);
        const float r = std::min(1.55f, (H - door) * .24f), cy = (door + H) / 2 - .3f; auto turned = [&](Part& p) { p.y = vec3(0, 0, 1); p.z = vec3(0, -1, 0); }; turned(m.tube(0, cy, oz + .07f, r, .07f, 9, 0, 0)); turned(m.tube(0, cy, oz + .12f, r + .14f, .12f, .2f, 0, 1));
        auto bar = [&](float a, float from, float to, float hw, float z) { Part& p = m.box(sinf(a) * (from + to) / 2, cy + cosf(a) * (from + to) / 2, oz + z, hw, (to - from) / 2, .03f, 1, PF_DECOR); p.y = vec3(sinf(a), cosf(a), 0); p.x = vec3(cosf(a), -sinf(a), 0); }; for (int k = 0; k < 12; k++) bar(k * PI / 6, r * (k % 3 ? .8f : .68f), r * .9f, k % 3 ? .035f : .06f, .16f); bar(-.95f, -r * .12f, r * .48f, .07f, .18f); bar(.95f, -r * .16f, r * .74f, .05f, .22f);
    }
    if (d.style == 2) {
        for (int k = 0; k < 3; k++) { float h = H * (.42f + .2f * k), out = .5f - .16f * k, hz = iz * (.9f - .22f * k); m.box(-ox - out / 2, h / 2, 0, out / 2, h / 2, hz, 0); m.box(ox + out / 2, h / 2, 0, out / 2, h / 2, hz, 0); }
        for (int k = -2; k <= 2; k++) m.box(k * .72f * d.wide, (door + H) / 2 + .35f - abs(k) * .3f, oz + .06f, .07f, (H - door) / 2 - .1f - abs(k) * .3f, .06f, 1);
        band(H - .1f, .1f, .12f); m.box(0, H - .1f, oz + .06f, ox + .12f, .1f, .06f, 1); m.box(0, door + .1f, oz + .08f, ox, .1f, .08f, 1); band(.14f, .14f, .62f);
    }
    if (own) { m.lift = 0; float tx = TW_TX * own, z0 = oz, z1 = oz + TW_TD * own, hy = .45f, rw = .14f; m.box(-tx - rw, hy, (z0 + z1) / 2, rw, hy, (z1 - z0) / 2, 0); m.box(tx + rw, hy, (z0 + z1) / 2, rw, hy, (z1 - z0) / 2, 0); m.box(0, hy, z1 + rw, tx + 2 * rw, hy, rw, 0); for (int k = -1; k < 2; k += 2) m.box(k * (ox + tx + 2 * rw) / 2, hy, oz - rw, (tx + 2 * rw - ox) / 2, hy, rw, 0); m.box(0, 2 * hy + .05f, z1 + rw, tx + 2 * rw + .05f, .05f, rw + .05f, 1); for (int k = -1; k < 2; k += 2) m.box(k * (tx + rw), 2 * hy + .05f, (z0 + z1) / 2, rw + .05f, .05f, (z1 - z0) / 2, 1); }
    // the ramps, last. Every one covers about a third of the shaft and is steep enough that nothing stays on it; the lowest leads out
    const size_t first = o.size(); m.lift = raise; m.plank(-iz, 4.1f, oz, .1f, ix, 3); if (d.inside == IN_FREE) return first;
    const int n = std::max(1, (int)((H - 6.2f) / 3.1f + .1f)); const float gap = (H - 6.2f) / n; for (int k = 0; k < n; k++) {
        const float y = 6.9f + gap * k; const int dir = d.inside == IN_SPIRAL ? k % 4 : k % 2 * 2; const bool across = dir & 1; const float from = across ? ix : iz; m.plank(from, y, from - 1.6f, y - 1.4f, across ? iz : ix, 3); m.spin(dir * PI / 2);   /* turned around the middle: front, right, back, left */
    }
    return first;
}
static void makeCup(const PropDef& d, float scale, std::vector<Part>& o) {
    Maker m(o, scale, 0); float sl = d.style == 0 ? .07f : d.style == 1 ? .0f : .16f, H = CUP_H, y0 = d.style == 2 ? 1.0f : 0, R = CUP_R + (d.style == 2 ? .1f : .05f); auto at = [&](float y) { return R + sl * (y - H / 2); };
    m.tube(0, H / 2 + y0, 0, R, H / 2, .22f, sl, 0); m.tube(0, .17f + y0, 0, at(.17f) - .1f, .17f, 9, sl, 0); m.tube(0, H / 2 + .17f + y0, 0, R - .2f, H / 2 - .2f, .06f, sl, 1, PF_DECOR);
    auto ring = [&](float y, float hy, float out) { m.tube(0, y + y0, 0, at(y) + out, hy, out + .05f, sl, 1, PF_DECOR); }; ring(H - .12f, .13f, .07f); ring(.16f, .16f, .07f);
    if (d.style == 0) { ring(H - .62f, .035f, .035f); ring(.66f, .035f, .035f); } if (d.style == 1) { ring(H * .3f, .12f, .06f); ring(H * .5f, .12f, .06f); ring(H * .7f, .12f, .06f); } if (d.style == 2) { m.tube(0, .1f, 0, 1.7f, .1f, 9, -.4f, 1); m.tube(0, .6f, 0, .62f, .42f, 9, .1f, 1); ring(H * .55f, .05f, .05f); }
}
static void makeTray(const PropDef& d, float I, float scale, std::vector<Part>& o) {   // I: free half width inside, already scaled
    const float hy = RIM_H * scale / 2, w = RIM_W * scale; Maker m(o, 1, 0);
    if (d.style == 1) { m.tube(0, hy, 0, I + 2 * w, hy, 2 * w, 0, 0, PF_RIM); m.tube(0, 2 * hy + .06f * scale, 0, I + 2 * w + .06f * scale, .06f * scale, 2 * w + .12f * scale, 0, 1, PF_DECOR); return; }
    int n = d.style == 0 ? 4 : 6; float half = (I + 2 * w) * tanf(PI / n);
    for (int k = 0; k < n; k++) { float a = k * 2 * PI / n; vec3 z(sinf(a), 0, cosf(a)), x(cosf(a), 0, -sinf(a)); for (int t = 0; t < 2; t++) { float e = t ? .06f * scale : 0; Part& p = m.box(0, t ? 2 * hy + e : hy, 0, half + e * tanf(PI / n), t ? e : hy, w + e, t, t ? PF_DECOR : PF_RIM); p.c = z * (I + w) + vec3(0, p.c.y, 0); p.x = x; p.z = z; } }
}
static void placeParts(std::vector<Part>& o, size_t from, vec3 at, quat q) { for (size_t i = from; i < o.size(); i++) { Part& p = o[i]; p.c = qrot(q, p.c) + at; p.x = qrot(q, p.x); p.y = qrot(q, p.y); p.z = qrot(q, p.z); } }

// where everything stands: dice in rows, a tray around them, a tower behind, a cup and lamps beside
struct Stage {
    std::vector<Part> part; std::vector<Placed> grp; std::vector<Zone> zone; std::vector<vec3> spot; std::vector<LampSpot> lamp; int tower = -1, cup = -1, tray = -1, floor = MT_WOOD; float area = 5, wall = 6.4f, big = 1.3f, cupR = 2.5f, cupH = 5.6f, cupY0 = 0; vec3 drop, cupAt, lo, hi; float size = 1;
};
static vec3 rotY(float yaw, vec3 v) { return vec3(v.x * cosf(yaw) + v.z * sinf(yaw), v.y, -v.x * sinf(yaw) + v.z * cosf(yaw)); }
static void dieRows(const SetDef& s, bool square, std::vector<vec3>& out) {
    int n = (int)s.d.size(), R; std::vector<int> row; if (square) { R = std::max(1, (int)(sqrtf((float)n) + .35f)); for (int r = 0; r < R; r++) row.push_back((r + 1) * n / R - r * n / R); } else if (n <= 4 || (n == 5 && s.d[0].size * 1.5f < s.d[4].size)) row = { n };   /* a row of growing sizes: in two rows the big ones would hide the small ones */ else if (n <= 7) row = { n / 2, n - n / 2 }; else row = { n / 3, (n - n / 3) / 2, n - n / 3 - (n - n / 3) / 2 };
    std::vector<float> dep; float total = 0; int i = 0; for (int k : row) { float m = 0; for (int j = 0; j < k; j++, i++) m = std::max(m, g_shape[s.d[i].shape].R * s.d[i].size * 2.1f); dep.push_back(m); total += m; } out.resize(n); i = 0; float z = -total / 2;
    for (size_t r = 0; r < row.size(); r++) { float w = 0; for (int j = 0; j < row[r]; j++) w += g_shape[s.d[i + j].shape].R * s.d[i + j].size * 2.16f; float x = -w / 2; for (int j = 0; j < row[r]; j++, i++) { float q = g_shape[s.d[i].shape].R * s.d[i].size * 2.16f; out[i] = vec3(x + q / 2, 0, z + dep[r] / 2 + (hashf(i, 3, 5) - .5f) * .2f * q * .5f); x += q; } z += dep[r]; }
}
static void makeStage(const SetDef& s, Stage& g) {
    g = Stage(); float big = .3f, vol = 0, flatA = 0; for (auto& d : s.d) { float R = g_shape[d.shape].R * d.size; big = std::max(big, R); flatA += PI * R * R; vol += R * R * R * 4.19f; } g.big = big; for (int i = 0; i < (int)s.s.prop.size(); i++) if (s.s.prop[i].on && s.s.prop[i].kind == PR_TRAY && g.tray < 0) g.tray = i;
    g.floor = std::max(0, std::min(MTS - 1, g.tray >= 0 ? s.s.prop[g.tray].floor : s.s.table)); dieRows(s, g.tray >= 0, g.spot); int shape = g.tray >= 0 ? s.s.prop[g.tray].style : 1; for (size_t i = 0; i < s.d.size(); i++) { vec3 p = g.spot[i]; float a = fabsf(p.x), b = fabsf(p.z), R = g_shape[s.d[i].shape].R * s.d[i].size; g.area = i ? g.area : 0; g.area = std::max(g.area, R * 1.05f + (shape == 0 ? std::max(a, b) : shape == 1 ? len2(a, b) : std::max(b, a * .8660254f + b * .5f))); }
    float edge = g.area, rim = 0; vec3 tc;
    // the first tray stands in the middle, with the dice in it
    int side[2] = {}; for (int pass = 0; pass < 2; pass++) for (int i = 0; i < (int)s.s.prop.size(); i++) {
        const PropDef& d = s.s.prop[i]; if (!d.on || (d.kind == PR_TRAY) != (pass == 0)) continue; Placed q; q.def = i; q.first = (int)g.part.size(); q.yaw = d.yaw;
        if (d.kind == PR_TRAY) {
            float I = std::max(g.area + .2f * big, 3.4f * big) * d.size; q.scale = std::max(.6f, big / 1.32f); if (!d.moved && i != g.tray) q.at = vec3((g.area + I) * 1.25f * (float)i, 0, 0); if (d.moved) q.at = vec3(d.x, 0, d.z); makeTray(d, I, q.scale, g.part);
            Zone z; z.shape = d.style; z.mat = d.floor; z.col = d.colF; z.x = q.at.x; z.z = q.at.z; z.yaw = d.yaw; z.hx = z.hz = I + RIM_W * q.scale; if ((int)g.zone.size() < 8) g.zone.push_back(z); if (i == g.tray) { edge = I + 2 * RIM_W * q.scale; rim = RIM_H * q.scale; tc = q.at; g.area = I; }
        } else if (d.kind == PR_TOWER) {
            q.scale = std::max(.35f, big / 1.32f) * d.size; q.wide = d.wide; const float oz = (TW_Z + 2 * TW_W) * q.scale, ox = (TW_X * d.wide + 2 * TW_W + .7f) * q.scale; int k = side[0]++; const float own = q.own = d.tray && rim == 0 ? std::max(clampf(sqrtf(flatA / (q.scale * q.scale * 36)), 1, 2.5f), (TW_X * d.wide + 2 * TW_W + .3f) / TW_TX) : 0; size_t ramps = 0; q.raise = std::max(1.1f * q.scale, rim + .16f * q.scale);
            if (d.moved) q.at = vec3(d.x, 0, d.z); else if (own) q.at = vec3(-(edge + (TW_TX * own + .6f) * q.scale) - k * 2.4f * ox, 0, -edge * .35f - oz); else if (rim > 0) q.at = tc + vec3(k * 2.2f * ox, 0, -edge - oz - .02f); else { q.at = vec3(-edge * .5f + k * 2.3f * ox, 0, -edge - oz * 1.05f); q.yaw = d.yaw + .32f; }
            ramps = makeTower(d, q.scale, q.raise, own, g.part); if (own && (int)g.zone.size() < 8) { Zone z; z.mat = d.floor; z.col = d.colF; z.yaw = q.yaw; vec3 c = rotY(q.yaw, vec3(0, 0, oz + TW_TD * own * .5f * q.scale)) + q.at; z.x = c.x; z.z = c.z; z.hx = (TW_TX * own + .1f) * q.scale; z.hz = (TW_TD * own * .5f + .1f) * q.scale; g.zone.push_back(z); }
            if (g.tower < 0) { g.tower = (int)g.grp.size(); g.drop = q.at + vec3(0, q.raise + (towerH(d) + 1.9f) * q.scale, 0) + rotY(q.yaw, vec3(0, 0, -.2f * q.scale)); }
            placeParts(g.part, q.first, q.at, qaxis(vec3(0, 1, 0), q.yaw)); q.n = (int)ramps - q.first; g.grp.push_back(q); q.first = (int)ramps; q.n = (int)g.part.size() - q.first; q.inner = true; g.grp.push_back(q); continue;
        } else {
            q.scale = std::max(big / 1.42f, cbrtf(vol / .36f / 92)) * d.size; int k = side[1]++; if (d.moved) q.at = vec3(d.x, 0, d.z); else q.at = tc + vec3(edge + (CUP_R + .75f) * q.scale + k * 6.2f * q.scale, 0, -edge * .42f); makeCup(d, q.scale, g.part); if (g.cup < 0) { g.cup = (int)g.grp.size(); g.cupAt = q.at; g.cupR = CUP_R * q.scale; g.cupH = CUP_H * q.scale; g.cupY0 = (d.style == 2 ? 1.f : 0.f) * q.scale; }
        }
        placeParts(g.part, q.first, q.at, qaxis(vec3(0, 1, 0), q.yaw)); q.n = (int)g.part.size() - q.first; g.grp.push_back(q);
    }
    int nl = 0; g.lamp.resize(s.s.lamp.size()); for (int i = 0; i < (int)s.s.lamp.size(); i++) {   // lamps that stand on the table
        const LampDef& l = s.s.lamp[i]; if (!l.on || !l.local()) continue; Placed q; q.lamp = i; q.def = -1; q.first = (int)g.part.size(); float e = edge + .9f + l.w; int k = nl++; if (l.x != 0 || l.z != 0) q.at = vec3(l.x, 0, l.z); else { static const float SX[4] = { .97f, -.97f, -.8f, .6f }, SZ[4] = { .55f, .5f, .95f, 1.05f }; q.at = tc + vec3(SX[k & 3] * e, 0, SZ[k & 3] * e); }
        Maker m(g.part, 1, 0); if (l.kind == LK_CANDLE) { float r = l.w * 2.4f; m.tube(0, .07f, 0, r * 2.1f, .07f, 9, .5f, 1); m.tube(0, l.h / 2, 0, r, l.h / 2, 9, -.01f, 0); m.tube(0, l.h + .07f, 0, .035f, .07f, 9, 0, 1, PF_DECOR); g.lamp[i] = { q.at + vec3(0, l.h + .12f + l.w * 2.2f, 0), l.w }; }
        else { m.tube(0, .06f, 0, l.w * .85f, .06f, 9, -.5f, 1); float top = std::max(.2f, l.h); m.tube(0, top / 2, 0, .09f, top / 2, 9, 0, 1); m.tube(0, top, 0, l.w * .4f, .07f, 9, .5f, 1); g.lamp[i] = { q.at + vec3(0, top + l.w * .93f, 0), l.w }; }
        placeParts(g.part, q.first, q.at, quat()); q.n = (int)g.part.size() - q.first; g.grp.push_back(q);
    }
    g.wall = std::max(6.4f * std::max(1.f, big / 1.32f), edge + 1.2f); g.lo = vec3(-g.area, 0, -g.area); g.hi = vec3(g.area, big, g.area); g.size = 1;
    for (auto& q : g.grp) { vec3 lo(1e9f), hi(-1e9f); for (int i = q.first; i < q.first + q.n; i++) { const Part& p = g.part[i]; vec3 h = p.h; if (p.tube) { h.x += fabsf(p.slope) * h.y; h.z = h.x; } for (int k = 0; k < 8; k++) { vec3 c = p.c + partW(p, vec3(k & 1 ? h.x : -h.x, k & 2 ? h.y : -h.y, k & 4 ? h.z : -h.z)); lo = vec3(std::min(lo.x, c.x), std::min(lo.y, c.y), std::min(lo.z, c.z)); hi = vec3(std::max(hi.x, c.x), std::max(hi.y, c.y), std::max(hi.z, c.z)); } } q.c = (lo + hi) * .5f; q.r = len(hi - lo) * .5f; q.foot = std::max(hi.x - lo.x, hi.z - lo.z) * .5f; if (q.lamp >= 0) hi.y = g.lamp[q.lamp].p.y + g.lamp[q.lamp].r; g.lo = vec3(std::min(g.lo.x, lo.x), 0, std::min(g.lo.z, lo.z)); g.hi = vec3(std::max(g.hi.x, hi.x), std::max(g.hi.y, hi.y), std::max(g.hi.z, hi.z)); }
}

// the way in, for picking with the mouse and for finding out how open a spot is. Tubes count as their outside or inside wall, rims are skipped
static bool partRay(const Part& p, vec3 o, vec3 d, float& t) {
    vec3 lo = partL(p, o - p.c), ld = partL(p, d); auto fix = [](float& v) { if (fabsf(v) < 1e-7f) v = 1e-7f; }; fix(ld.x); fix(ld.y); fix(ld.z); float b = t; bool hit = false;
    if (!p.tube) { float tn = -1e9f, tf = 1e9f; const float O[3] = { lo.x, lo.y, lo.z }, D[3] = { ld.x, ld.y, ld.z }, H[3] = { p.h.x, p.h.y, p.h.z }; for (int k = 0; k < 3; k++) { float s = D[k] > 0 ? 1.f : -1.f; tn = std::max(tn, (-s * H[k] - O[k]) / D[k]); tf = std::min(tf, (s * H[k] - O[k]) / D[k]); } if (tn < tf && tn > 1e-4f && tn < b) { t = tn; return true; } return false; }
    float m = p.slope, A = ld.x * ld.x + ld.z * ld.z - m * m * ld.y * ld.y; bool hollow = p.h.z < p.h.x - .001f; for (int s = 0; s < (hollow ? 2 : 1); s++) { float r0 = p.h.x - (s ? p.h.z : 0) + m * lo.y, B = lo.x * ld.x + lo.z * ld.z - m * ld.y * r0, C = lo.x * lo.x + lo.z * lo.z - r0 * r0, D = B * B - A * C; if (D <= 0 || fabsf(A) < 1e-7f) continue; float u = (-B + (s ? sqrtf(D) : -sqrtf(D))) / A; if (u > 1e-4f && u < b && fabsf(lo.y + ld.y * u) <= p.h.y) { b = u; hit = true; } }
    float u = ((ld.y > 0 ? -1 : 1) * p.h.y - lo.y) / ld.y, r = len2(lo.x + ld.x * u, lo.z + ld.z * u), ro = tubeR(p, ld.y > 0 ? -p.h.y : p.h.y); if (u > 1e-4f && u < b && r <= ro && (!hollow || r >= ro - p.h.z)) { b = u; hit = true; } if (hit) t = b; return hit;
}
static float partField(const Part& p, vec3 w) {   // signed distance, for the print mesh
    vec3 v = partL(p, w - p.c); if (!p.tube) { vec3 q(fabsf(v.x) - p.h.x, fabsf(v.y) - p.h.y, fabsf(v.z) - p.h.z), o(std::max(q.x, 0.f), std::max(q.y, 0.f), std::max(q.z, 0.f)); return len(o) + std::min(0.f, std::max(q.x, std::max(q.y, q.z))); }
    float r = len2(v.x, v.z), ro = tubeR(p, v.y), a = (r - ro) / sqrtf(1 + p.slope * p.slope), y = fabsf(v.y) - p.h.y; if (p.h.z < p.h.x - .001f) a = std::max(a, ro - p.h.z - r); return std::min(std::max(a, y), 0.f) + len2(std::max(a, 0.f), std::max(y, 0.f));
}
