// planet.h - the Earth, 1 to 1,000: 12.74 km across, so a kilometer is a meter and Everest would not reach the ceiling of a tall room. Nothing of it
// is a finished model. Each frame squares of ground are chosen, small ones near the eye and large ones far off, and shaders/planet.vert lifts
// them to the heights of the maps, with hills added that the maps are too coarse for. The same sums are done here for whoever stands on it.
// Included by scene.h.
#pragma once
#include "earth.h"
#include <set>

namespace planet {
static const double ER = 6371;
static const double OVAL[3] = { 6378.137 / 6371, 6356.752 / 6371, 6378.137 / 6371 };
static const float EYE = .3f, TOP = 60000; // how close to the ground one gets, and how far away, in meters

struct D3 {
    double x, y, z;
};
static inline D3 D(double x, double y, double z) { return { x, y, z }; }
static inline D3 D(vec3 a) { return { a.x, a.y, a.z }; }
static inline D3 operator+(D3 a, D3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static inline D3 operator-(D3 a, D3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static inline D3 operator*(D3 a, double s) { return { a.x * s, a.y * s, a.z * s }; }
static inline double dot(D3 a, D3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline double len(D3 a) { return sqrt(dot(a, a)); }
static inline D3 norm(D3 a) { return a * (1 / tmax(len(a), 1e-12)); }
static inline D3 cross(D3 a, D3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static inline vec3 F(D3 a) { return V((float)a.x, (float)a.y, (float)a.z); }
static inline D3 oval(D3 a) { return { a.x * OVAL[0], a.y * OVAL[1], a.z * OVAL[2] }; }
static inline D3 unoval(D3 a) { return { a.x / OVAL[0], a.y / OVAL[1], a.z / OVAL[2] }; }

struct Ball { // one of them, and how it stands in the world
    bool on = false;
    D3 c = {};               // its middle
    vec3 ax = {}, ay = {}, az = {}; // where its own axes point
    float s = 1, tall = 1, cloudy = 0;
    int code = 0;            // 1 without water, 2 lights at night, 4 map lines
    D3 geo(vec3 p) const { // from the world to its own meters
        const D3 q = D(p) - c;
        return D(dot(D(ax), q) / s, dot(D(ay), q) / s, dot(D(az), q) / s);
    }
    vec3 turn(D3 g) const { return F(D(ax) * g.x + D(ay) * g.y + D(az) * g.z); } // a direction out into the world
    vec3 world(D3 g) const { return F(c + (D(ax) * g.x + D(ay) * g.y + D(az) * g.z) * (double)s); }
    vec3 unturn(vec3 w) const { return V(::dot(ax, w), ::dot(ay, w), ::dot(az, w)); }
};
static Ball ballOf(const Part& p) {
    Ball b;
    const MeshDef& d = lib().m[p.mesh];
    if (!d.big) return b;
    const Xf m = partXf(p);
    const float ct = d.earth & 8 ? cosf(grow::EARTH_TILT) : 1, st = d.earth & 8 ? sinf(grow::EARTH_TILT) : 0;
    const vec3 x = ::norm(m.x), y = ::norm(m.y);
    b.on = true;
    b.s = ::len(m.y);
    b.c = D(m.t) + D(m.y) * (double)d.mid;
    b.ax = x * ct - y * st, b.ay = x * st + y * ct, b.az = ::norm(m.z);
    b.tall = d.tall, b.cloudy = d.cloudy;
    b.code = d.earth & 7;
    return b;
}
static Ball ballIn(const TileData* d) {
    if (d)
        for (const Part& p : d->parts)
            if (lib().m[p.mesh].big && p.mat == MAT_MODEL) return ballOf(p);
    return Ball();
}

// ---- the ground: the same as landAt in shaders/planet.glsl
static inline float hashf(int x, int y, int z) {
    u32 h = (u32)x * 0x27d4eb2du ^ (u32)y * 0x165667b1u ^ (u32)z * 0x9e3779b1u;
    h ^= h >> 15, h *= 0x85ebca6bu, h ^= h >> 13, h *= 0xc2b2ae35u, h ^= h >> 16;
    return (h >> 8) / 16777216.0f;
}
static float noised(D3 p, vec3& g) {
    const double fx = floor(p.x), fy = floor(p.y), fz = floor(p.z);
    const int i = (int)fx, j = (int)fy, k = (int)fz;
    const float f[3] = { (float)(p.x - fx), (float)(p.y - fy), (float)(p.z - fz) };
    float u[3], du[3];
    for (int q = 0; q < 3; q++) u[q] = f[q] * f[q] * f[q] * (f[q] * (f[q] * 6 - 15) + 10), du[q] = 30 * f[q] * f[q] * (f[q] * (f[q] - 2) + 1);
    const float a = hashf(i, j, k), b = hashf(i + 1, j, k), c = hashf(i, j + 1, k), d = hashf(i + 1, j + 1, k), e = hashf(i, j, k + 1), G = hashf(i + 1, j, k + 1), h = hashf(i, j + 1, k + 1), l = hashf(i + 1, j + 1, k + 1);
    const float k1 = b - a, k2 = c - a, k3 = e - a, k4 = a - b - c + d, k5 = a - c - e + h, k6 = a - b - e + G, k7 = -a + b + c - d + e - G - h + l;
    g = V(du[0] * (k1 + k4 * u[1] + k6 * u[2] + k7 * u[1] * u[2]), du[1] * (k2 + k5 * u[2] + k4 * u[0] + k7 * u[2] * u[0]), du[2] * (k3 + k6 * u[0] + k5 * u[1] + k7 * u[0] * u[1]));
    return a + k1 * u[0] + k2 * u[1] + k3 * u[2] + k4 * u[0] * u[1] + k5 * u[1] * u[2] + k6 * u[2] * u[0] + k7 * u[0] * u[1] * u[2];
}
static void uvOf(D3 d, double& u, double& v) {
    u = (atan2(-d.z, d.x) + (double)grow::EARTH_TURN) / (2 * 3.14159265358979) + .5;
    u -= floor(u);
    v = .5 - asin(tmax(-1.0, tmin(1.0, d.y))) / 3.14159265358979;
}
static D3 dirOf(double lat, double lon) {
    const double a = lon * 3.14159265358979 / 180 - (double)grow::EARTH_TURN, b = lat * 3.14159265358979 / 180;
    return D(cos(b) * cos(a), sin(b), -cos(b) * sin(a));
}
static void degrees(D3 d, float& lat, float& lon) {
    double u, v;
    uvOf(d, u, v);
    lat = (float)(90 - v * 180), lon = (float)(u * 360 - 180);
}
static float layAt(double u, double v) { // the height map without its corners
    const EarthMaps& m = earthMaps();
    const double x = u * m.w2 - .5, y = v * m.h2 - .5;
    const int i = (int)floor(x), j = (int)floor(y);
    auto four = [](float f, float* w) { w[0] = (1 - f) * (1 - f) * (1 - f) / 6, w[1] = (4 - 6 * f * f + 3 * f * f * f) / 6, w[3] = f * f * f / 6, w[2] = 1 - w[0] - w[1] - w[3]; };
    float a[4], b[4], sum = 0;
    four((float)(x - i), a), four((float)(y - j), b);
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++) sum += a[c] * b[r] * m.lay[((size_t)tmax(0, tmin(m.h2 - 1, j + r - 1)) * m.w2 + (i + c - 1 + m.w2) % m.w2) * 4];
    return sum / 256;
}
static const std::vector<float>& coarse() { // the height map eight times smaller, as the card has it
    static const std::vector<float> all = [] {
        const EarthMaps& m = earthMaps();
        std::vector<float> o((size_t)tmax(1, m.w2 / 8) * tmax(1, m.h2 / 8), 0);
        for (int y = 0; y < m.h2 / 8 * 8; y++)
            for (int x = 0; x < m.w2 / 8 * 8; x++) o[(size_t)(y / 8) * (m.w2 / 8) + x / 8] += m.lay[((size_t)y * m.w2 + x) * 4] / (256.0f * 64);
        return o;
    }();
    return all;
}
static float wetAt(double u, double v) { // a little blurred, as in setFine in render.h
    const EarthFine& m = earthFine();
    const double x = u * m.w - .5, y = v * m.h - .5;
    const int i = (int)floor(x), j = (int)floor(y);
    const float fx = (float)(x - i), fy = (float)(y - j);
    auto at = [&](int a, int b) {
        static const float W[3] = { .125f, .75f, .125f };
        float s = 0;
        for (int r = -1; r < 2; r++)
            for (int c = -1; c < 2; c++) s += W[r + 1] * W[c + 1] * m.wet(a + c, b + r);
        return s;
    };
    return lerpf(lerpf(at(i, j), at(i + 1, j), fx), lerpf(at(i, j + 1), at(i + 1, j + 1), fx), fy);
}
static float riverAt(double u, double v, double cs) {
    const EarthFine& m = earthFine();
    const int cx = tmax(0, tmin(m.gw - 1, (int)(u * m.gw))), cy = tmax(0, tmin(m.gh - 1, (int)(v * m.gh)));
    const size_t k = 2 + ((size_t)cy * m.gw + cx) * 2;
    const u32 at = m.riv[k], n = tmin(m.riv[k + 1], 48u);
    double best = 81;
    const double mx = 2 * 3.14159265358979 * ER * cs, my = 3.14159265358979 * ER;
    for (u32 i = 0; i < n; i++) {
        const u32 a = m.riv[at + i * 2], b = m.riv[at + i * 2 + 1];
        double px = (a & 65535) / 65536.0 - u, py = (a >> 16) / 65536.0 - v, qx = (b & 65535) / 65536.0 - u, qy = (b >> 16) / 65536.0 - v;
        px = (px - floor(px + .5)) * mx, qx = (qx - floor(qx + .5)) * mx, py *= my, qy *= my;
        const double ex = qx - px, ey = qy - py, t = tmax(0.0, tmin(1.0, -(px * ex + py * ey) / tmax(ex * ex + ey * ey, 1e-9))), rx = px + ex * t, ry = py + ey * t;
        best = tmin(best, rx * rx + ry * ry);
    }
    return (float)sqrt(best);
}
// The map of heights has a point every 20 m, so it knows no peaks. These are measured: north, east, height
static const float PEAK[24][3] = { { 27.988f, 86.925f, 8.849f }, { 35.881f, 76.514f, 8.611f }, { 27.703f, 88.147f, 8.586f }, { 28.596f, 83.820f, 8.091f }, { 28.697f, 83.487f, 8.167f }, { 28.549f, 84.560f, 8.163f }, { 35.237f, 74.589f, 8.126f }, { 45.833f, 6.865f, 4.808f },
                                   { 45.976f, 7.658f, 4.478f }, { 46.537f, 7.962f, 4.158f }, { 46.382f, 9.908f, 4.049f }, { 35.361f, 138.728f, 3.776f }, { -3.066f, 37.359f, 5.895f }, { 63.069f, -151.006f, 6.190f }, { -32.653f, -70.011f, 6.961f }, { 46.853f, -121.760f, 4.392f },
                                   { 43.349f, 42.445f, 5.642f }, { 39.702f, 44.298f, 5.137f }, { 40.822f, 14.426f, 1.281f }, { 37.751f, 14.993f, 3.357f }, { -.684f, -78.437f, 5.897f }, { -1.469f, -78.817f, 6.263f }, { -43.595f, 170.142f, 3.724f }, { 19.023f, -98.622f, 5.426f } };
static float cliffs(float r) { // the Grand Canyon, from its river to its rim, in steps
    const float t = (1 - smooth(0, 7, r)) * 6;
    return (floorf(t) + smooth(.35f, 1, t - floorf(t))) / 6;
}
struct Spot {
    float h, sd, river, km; // meters over the sea, over 0 on land, meters to a river, what the map alone says
};
static Spot spotAt(D3 d, float tall, bool dry, float cut = .06f) {
    const EarthMaps& m = earthMaps();
    double u, v;
    uvOf(d, u, v);
    const double cs = sqrt(tmax(d.x * d.x + d.z * d.z, 1e-6)), sx = 1.0 / 2048 / tmax(cs, .04), sy = 1.0 / 1024;
    auto tap = [&](double a, double b) { const float k = earthKm(grow::earthTap(m.lay, m.w2, m.h2, 0, (float)a, (float)b)); return dry ? k : tmax(k, 0.0f); };
    const float ex = tap(u + sx, v) - tap(u - sx, v), ny = tap(u, v - sy) - tap(u, v + sy), lie = sqrtf(ex * ex + ny * ny) / (float)(4 * 3.14159265358979 * ER / 2048);
    const std::vector<float>& co = coarse();
    const int cw = m.w2 / 8, ch = m.h2 / 8;
    float far_ = 100;
    if (cw > 1 && ch > 1) {
        const double x = u * cw - .5, y = tmax(0.0, tmin(ch - 1.001, v * ch - .5));
        const int i = (int)floor(x), j = (int)y, a = (i % cw + cw) % cw, b = (a + 1) % cw;
        const float fx = (float)(x - i), fy = (float)(y - j);
        far_ = lerpf(lerpf(co[(size_t)j * cw + a], co[(size_t)j * cw + b], fx), lerpf(co[(size_t)(j + 1) * cw + a], co[(size_t)(j + 1) * cw + b], fx), fy);
    }
    const float lum = (grow::earthTap(m.look, m.w, m.h, 0, (float)u, (float)v) * .3f + grow::earthTap(m.look, m.w, m.h, 1, (float)u, (float)v) * .59f + grow::earthTap(m.look, m.w, m.h, 2, (float)u, (float)v) * .11f) / 255;
    const float rough = (.05f + .95f * smooth(.0012f, .020f, lie)) * (1 - .8f * smooth(.70f, .86f, lum));
    float hr = 0, f = 0, L = 24, A = 1.65f, c = .16f;
    vec3 g = V(0, 0, 0);
    const D3 p = d * ER;
    for (int i = 0; i < 9; i++) {
        const float w = smooth(1, 2, L / cut);
        if (w <= 0) break;
        vec3 n;
        const float s = noised(p * (1.0 / L) + D(17.3, 5.9, 31.7) * (double)i, n) * 2 - 1, a = A * w / (1 + 1.6f * ::dot(g, g));
        hr += a * (.62f - fabsf(s));
        g = g - n * (a * (s > 0 ? 2.0f : s < 0 ? -2.0f : 0.0f) / L);
        if (i > 1) f += s * c * w, c *= .62f;
        L *= .5f, A *= .5f * .93f;
    }
    Spot o;
    o.km = earthKm(layAt(u, v));
    o.sd = dry ? 1 : .5f - wetAt(u, v) + f;
    o.river = 9;
    if (!dry) { // the lines of the rivers, bent in between their points
        vec3 a, b, e;
        noised(p * (1 / 9.0) + D(3.1, 3.1, 3.1), a), noised(p * (1 / 3.1) + D(8.7, 8.7, 8.7), b), noised(p * (1 / 1.1), e);
        const D3 m2 = D(a * 1.1f + b * .38f + e * .12f), E = D(d.z / cs, 0, -d.x / cs), U = D(-d.x * d.y / cs, cs, -d.z * d.y / cs);
        o.river = riverAt(u + dot(m2, E) / (2 * 3.14159265358979 * tmax(cs, .04) * ER), v - dot(m2, U) / (3.14159265358979 * ER), cs);
    }
    const float shore = smooth(0, .35f, o.sd), sea = smooth(104, 96, far_), vale = .12f + .88f * smooth(0, 6, o.river);
    const float base = dry ? o.km : tmax(o.km, 0.0f) * lerpf(1, shore, sea);
    o.h = base + (rough * hr * vale + (dry ? 0 : .012f)) * shore;
    static const std::vector<D3> PK = [] {
        std::vector<D3> q;
        for (auto& k : PEAK) q.push_back(dirOf(k[0], k[1]) * ER);
        return q;
    }();
    for (int i = 0; i < 24; i++) {
        const D3 q = p - PK[i];
        const double r2 = dot(q, q);
        if (r2 > 196) continue;
        float r = (float)sqrt(r2), s = PEAK[i][2] * .05f + .10f;
        if (!(i == 11 || i == 12 || (i > 14 && i != 22))) { // no volcano: it has three faces, and ridges between them
            const float e = (float)((d.z * q.x - d.x * q.z) / cs), n = (float)((-d.x * d.y * q.x + cs * cs * q.y - d.z * d.y * q.z) / cs);
            float m2 = -1e9f;
            for (int j = 0; j < 3; j++) m2 = tmax(m2, e * cosf(i * 1.7f + j * 2.0944f) + n * sinf(i * 1.7f + j * 2.0944f));
            r = lerpf(r, m2 * 1.4f, .55f), s *= 1.1f;
        }
        const float t = PEAK[i][2] - r * s * clampf(.9f - .45f * hr, .55f, 1.5f) + (hr - .4f) * .65f * rough * smooth(0, 1.6f, r), y = tmax(.7f - fabsf(t - o.h), 0.0f);
        o.h = tmax(o.h, t) + y * y / 2.8f * smooth(0, 1, r);
    }
    static const D3 CANYON = dirOf(36.15, -112.35) * ER;
    const float in_ = dry ? 0 : 1 - smooth(60, 95, (float)len(p - CANYON));
    if (in_ > 0) o.h -= cliffs(o.river - .2f + 1.5f * (hr - .35f) * smooth(.3f, 2.5f, o.river)) * in_ * 1.45f;
    o.h *= tall;
    if (!dry) o.h = tmax(o.h, 0.0f);
    return o;
}
static float heightAt(double lat, double lon, bool sea, float cut) { // for the nodes
    const Spot s = spotAt(dirOf(lat, lon), 1, false, cut);
    return s.sd < 0 ? (sea ? tmin(-.02f, s.km) : 0) : s.h;
}
static Spot spotAt(const Ball& b, D3 d) { return spotAt(d, b.tall, (b.code & 1) != 0); }

// ---- standing on it: north, east and up are different everywhere
struct Stand {
    D3 dir;      // from the middle, as if it were a perfect ball
    float h;     // over the sea
    vec3 e, u, n; // in the world
};
static Stand standAt(const Ball& b, vec3 p) {
    Stand o;
    const D3 q = unoval(b.geo(p));
    const double r = len(q);
    o.dir = r > 1e-6 ? q * (1 / r) : D(0, 1, 0);
    o.h = (float)(r - ER);
    const D3 up = norm(unoval(o.dir));
    D3 e = D(o.dir.z, 0, -o.dir.x);
    e = len(e) > 1e-6 ? norm(e) : D(1, 0, 0);
    o.e = b.turn(e), o.u = b.turn(up), o.n = b.turn(cross(up, e));
    return o;
}
static vec3 placeAt(const Ball& b, D3 dir, float h) { return b.world(oval(dir * (ER + h))); }
static vec3 outOf(const Stand& s, vec3 a) { return s.e * a.x + s.u * a.y - s.n * a.z; } // yaw and pitch are kept as if one stood on a plane
static vec3 into(const Stand& s, vec3 w) { return V(::dot(s.e, w), ::dot(s.u, w), -::dot(s.n, w)); }
static void turnView(const Ball& b, ViewDesc& v) {
    const Stand s = standAt(b, v.cam);
    v.r = outOf(s, v.r), v.u = outOf(s, v.u), v.f = outOf(s, v.f);
}

// ---- which squares are drawn
static void squares(const Ball& b, FrameDesc& f, int lines) {
    const ViewDesc& v = f.view;
    const D3 eye = b.geo(v.cam), ball = unoval(eye);
    const double r = len(ball), h = r - ER;
    f.globe.on = true;
    const D3 up = ball * (1 / tmax(r, 1e-9));
    const float g[8][4] = { { (float)up.x, (float)up.y, (float)up.z, b.s }, { b.ax.x, b.ax.y, b.ax.z, 0 }, { b.ay.x, b.ay.y, b.ay.z, 0 }, { b.az.x, b.az.y, b.az.z, 0 }, { b.cloudy, b.tall, (float)b.code, (float)h } };
    memcpy(f.globe.v, g, sizeof g);
    const bool dry = (b.code & 1) != 0;
    const double low = dry ? 11.0 * b.tall : 0, top = 11.0 * b.tall, rim = sqrt(tmax(0.0, (h + low) * (2 * ER + h - low))) + sqrt((top + low) * (2 * ER + top)); // further off it is behind the horizon
    const double split = 32 * 13 * 2 * v.ty / lines;
    static const D3 A[6] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } }, B[6] = { { 0, 1, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { 0, 0, 1 }, { 1, 0, 0 }, { 1, 0, 0 } };
    struct Sq {
        int f;
        double x, y, w;
    };
    std::vector<Sq> todo;
    for (int i = 0; i < 6; i++) todo.push_back({ i, 0, 0, 1 });
    while (!todo.empty() && f.globe.sq.size() < 6000) {
        const Sq q = todo.back();
        todo.pop_back();
        const D3 at = A[q.f] + B[q.f] * q.x + cross(A[q.f], B[q.f]) * q.y;
        const double l = len(at), wide = 2 * q.w * ER / l, rad = wide * .75 + 1.2 * b.tall + (dry ? 5 * b.tall : 0); // the surface bulges in the middle of a large one
        const D3 rel = oval(at * (ER / l)) - eye;
        const double dist = len(rel);
        if (q.w < .5) {
            if (dist - rad - 9 * b.tall > rim) continue;
            if (!inView(v, b.turn(rel) * b.s, (float)((rad + 9 * b.tall) * b.s))) continue;
        }
        if (q.w > .3 || (wide > tmax(dist - rad * .8, .3) * split && wide > 1.6)) {
            for (int i = 0; i < 4; i++) todo.push_back({ q.f, q.x + (i & 1 ? .5 : -.5) * q.w, q.y + (i & 2 ? .5 : -.5) * q.w, q.w * .5 });
            continue;
        }
        Inst n = {};
        n.r[0] = (float)rel.x, n.r[1] = (float)rel.y, n.r[2] = (float)rel.z;
        n.tint[0] = (float)q.f, n.tint[1] = (float)q.x, n.tint[2] = (float)q.y, n.tint[3] = (float)q.w;
        f.globe.sq.push_back(n);
    }
}

// ---- places to go to. Cities have how many millions live there, other sights how wide they are in kilometers
#ifdef _MSC_VER
#pragma optimize("st", off) // small rather than fast
#pragma optimize("gs", on)
#endif
struct Place {
    const char* name;
    float lat, lon, much;
    int sight;
};
static const Place PLACES[] = {
    { "Tokyo", 35.68f, 139.77f, 37, 0 }, { "Delhi", 28.64f, 77.22f, 32, 0 }, { "Shanghai", 31.23f, 121.47f, 28, 0 }, { "Sao Paulo", -23.55f, -46.63f, 22, 0 }, { "Mexico City", 19.43f, -99.13f, 22, 0 }, { "Cairo", 30.05f, 31.24f, 21, 0 },
    { "Mumbai", 19.08f, 72.88f, 21, 0 }, { "Beijing", 39.91f, 116.39f, 21, 0 }, { "New York", 40.73f, -73.99f, 19, 0 }, { "Los Angeles", 34.05f, -118.24f, 13, 0 }, { "Chicago", 41.88f, -87.65f, 9, 0 }, { "Fort Worth", 32.755f, -97.33f, 2.5f, 0 },
    { "Dallas", 32.78f, -96.80f, 5, 0 }, { "Houston", 29.76f, -95.37f, 7, 0 }, { "Austin", 30.27f, -97.74f, 2.3f, 0 }, { "San Antonio", 29.42f, -98.49f, 2.5f, 0 }, { "Phoenix", 33.45f, -112.07f, 4.8f, 0 }, { "Denver", 39.74f, -104.99f, 2.9f, 0 },
    { "Seattle", 47.61f, -122.31f, 3.5f, 0 }, { "San Francisco", 37.76f, -122.43f, 4.6f, 0 }, { "Las Vegas", 36.17f, -115.14f, 2.3f, 0 }, { "Miami", 25.78f, -80.23f, 6.1f, 0 }, { "Atlanta", 33.75f, -84.39f, 6, 0 }, { "Washington", 38.90f, -77.03f, 5.4f, 0 },
    { "Boston", 42.36f, -71.08f, 4.4f, 0 }, { "Detroit", 42.35f, -83.06f, 3.5f, 0 }, { "Minneapolis", 44.98f, -93.27f, 2.9f, 0 }, { "New Orleans", 29.96f, -90.08f, 1, 0 }, { "Anchorage", 61.20f, -149.86f, .3f, 0 }, { "Honolulu", 21.33f, -157.84f, 1, 0 },
    { "Toronto", 43.67f, -79.39f, 6.3f, 0 }, { "Montreal", 45.51f, -73.58f, 4.3f, 0 }, { "Vancouver", 49.25f, -123.11f, 2.6f, 0 }, { "Calgary", 51.05f, -114.07f, 1.6f, 0 }, { "Havana", 23.11f, -82.37f, 2.1f, 0 }, { "Guatemala City", 14.63f, -90.51f, 3, 0 },
    { "Panama City", 9.00f, -79.52f, 1.9f, 0 }, { "Bogota", 4.65f, -74.08f, 11, 0 }, { "Caracas", 10.49f, -66.90f, 2.9f, 0 }, { "Quito", -.18f, -78.48f, 1.9f, 0 }, { "Lima", -12.06f, -77.03f, 11, 0 }, { "La Paz", -16.50f, -68.14f, 1.9f, 0 },
    { "Santiago", -33.45f, -70.66f, 6.8f, 0 }, { "Buenos Aires", -34.61f, -58.44f, 15, 0 }, { "Rio de Janeiro", -22.90f, -43.25f, 13, 0 }, { "Brasilia", -15.79f, -47.89f, 4.7f, 0 }, { "Manaus", -3.10f, -60.00f, 2.2f, 0 }, { "Ushuaia", -54.80f, -68.32f, .08f, 0 },
    { "London", 51.51f, -.12f, 9.5f, 0 }, { "Paris", 48.86f, 2.35f, 11, 0 }, { "Madrid", 40.42f, -3.70f, 6.7f, 0 }, { "Barcelona", 41.40f, 2.15f, 5.6f, 0 }, { "Lisbon", 38.74f, -9.15f, 2.9f, 0 }, { "Rome", 41.90f, 12.49f, 4.3f, 0 },
    { "Berlin", 52.52f, 13.40f, 3.6f, 0 }, { "Munich", 48.14f, 11.57f, 1.6f, 0 }, { "Vienna", 48.21f, 16.37f, 1.9f, 0 }, { "Zurich", 47.38f, 8.53f, 1.4f, 0 }, { "Amsterdam", 52.36f, 4.90f, 1.2f, 0 }, { "Copenhagen", 55.68f, 12.55f, 1.4f, 0 },
    { "Stockholm", 59.33f, 18.05f, 1.7f, 0 }, { "Oslo", 59.92f, 10.76f, 1.1f, 0 }, { "Helsinki", 60.19f, 24.94f, 1.3f, 0 }, { "Reykjavik", 64.13f, -21.88f, .23f, 0 }, { "Dublin", 53.34f, -6.27f, 1.3f, 0 }, { "Warsaw", 52.23f, 21.01f, 1.8f, 0 },
    { "Kyiv", 50.45f, 30.52f, 3, 0 }, { "Athens", 37.99f, 23.74f, 3.2f, 0 }, { "Istanbul", 41.02f, 28.96f, 16, 0 }, { "Moscow", 55.75f, 37.62f, 12.6f, 0 }, { "Saint Petersburg", 59.94f, 30.33f, 5.5f, 0 }, { "Novosibirsk", 55.03f, 82.93f, 1.7f, 0 },
    { "Vladivostok", 43.13f, 131.91f, .6f, 0 }, { "Tehran", 35.70f, 51.42f, 9.4f, 0 }, { "Baghdad", 33.32f, 44.39f, 7.5f, 0 }, { "Riyadh", 24.67f, 46.71f, 7.5f, 0 }, { "Dubai", 25.20f, 55.29f, 3, 0 }, { "Jerusalem", 31.78f, 35.22f, 1, 0 },
    { "Karachi", 24.88f, 67.04f, 17, 0 }, { "Kabul", 34.53f, 69.17f, 4.6f, 0 }, { "Bangalore", 12.97f, 77.59f, 13, 0 }, { "Kolkata", 22.56f, 88.36f, 15, 0 }, { "Dhaka", 23.76f, 90.39f, 22, 0 }, { "Kathmandu", 27.71f, 85.32f, 1.5f, 0 },
    { "Lhasa", 29.65f, 91.12f, .9f, 0 }, { "Bangkok", 13.75f, 100.51f, 11, 0 }, { "Hanoi", 21.03f, 105.84f, 5, 0 }, { "Ho Chi Minh City", 10.78f, 106.69f, 9, 0 }, { "Singapore", 1.33f, 103.84f, 6, 0 }, { "Kuala Lumpur", 3.14f, 101.70f, 8.4f, 0 },
    { "Jakarta", -6.20f, 106.83f, 11, 0 }, { "Manila", 14.60f, 121.00f, 14, 0 }, { "Hong Kong", 22.35f, 114.16f, 7.6f, 0 }, { "Guangzhou", 23.13f, 113.28f, 14, 0 }, { "Chongqing", 29.56f, 106.55f, 17, 0 }, { "Taipei", 25.05f, 121.53f, 2.7f, 0 },
    { "Seoul", 37.56f, 126.99f, 10, 0 }, { "Osaka", 34.68f, 135.50f, 19, 0 }, { "Ulaanbaatar", 47.92f, 106.91f, 1.6f, 0 }, { "Lagos", 6.52f, 3.38f, 16, 0 }, { "Accra", 5.58f, -.20f, 2.6f, 0 }, { "Dakar", 14.72f, -17.45f, 3.3f, 0 },
    { "Casablanca", 33.58f, -7.61f, 3.8f, 0 }, { "Algiers", 36.75f, 3.06f, 2.9f, 0 }, { "Kinshasa", -4.35f, 15.31f, 16, 0 }, { "Luanda", -8.84f, 13.26f, 9, 0 }, { "Nairobi", -1.29f, 36.82f, 5.1f, 0 }, { "Addis Ababa", 9.03f, 38.74f, 5.4f, 0 },
    { "Khartoum", 15.58f, 32.53f, 6.2f, 0 }, { "Johannesburg", -26.20f, 28.05f, 6.1f, 0 }, { "Cape Town", -33.95f, 18.47f, 4.8f, 0 }, { "Antananarivo", -18.91f, 47.53f, 3.7f, 0 }, { "Sydney", -33.87f, 151.19f, 5.1f, 0 }, { "Melbourne", -37.81f, 144.96f, 5.2f, 0 },
    { "Perth", -31.95f, 115.87f, 2.1f, 0 }, { "Brisbane", -27.47f, 153.02f, 2.5f, 0 }, { "Alice Springs", -23.70f, 133.88f, .03f, 0 }, { "Auckland", -36.86f, 174.76f, 1.7f, 0 }, { "Wellington", -41.28f, 174.77f, .42f, 0 },
    { "Mount Everest", 27.988f, 86.925f, 40, 1 }, { "K2", 35.881f, 76.514f, 40, 1 }, { "Mont Blanc", 45.833f, 6.865f, 35, 1 }, { "Mount Fuji", 35.361f, 138.728f, 35, 1 }, { "Kilimanjaro", -3.066f, 37.359f, 50, 1 }, { "Denali", 63.069f, -151.006f, 45, 1 },
    { "Aconcagua", -32.653f, -70.011f, 40, 1 }, { "Mauna Kea", 19.82f, -155.47f, 80, 1 }, { "Mount Rainier", 46.853f, -121.76f, 35, 1 }, { "Grand Canyon", 36.10f, -112.10f, 60, 1 }, { "Strait of Gibraltar", 35.97f, -5.55f, 60, 1 }, { "Nile Delta", 30.9f, 31.1f, 180, 1 },
    { "Bosporus", 41.12f, 29.08f, 35, 1 }, { "Suez", 30.0f, 32.55f, 90, 1 }, { "Panama Canal", 9.12f, -79.75f, 60, 1 }, { "Lake Baikal", 53.5f, 108.0f, 420, 1 }, { "Great Lakes", 45.0f, -84.5f, 700, 1 }, { "Amazon", -3.2f, -60.4f, 140, 1 },
    { "Sahara dunes", 27.5f, 7.0f, 40, 1 }, { "Norwegian fjords", 61.1f, 6.6f, 110, 1 }, { "Alps", 46.4f, 9.5f, 220, 1 }, { "Himalaya", 28.6f, 84.5f, 320, 1 }, { "Andes", -14.0f, -72.5f, 320, 1 }, { "Rocky Mountains", 39.6f, -106.3f, 180, 1 },
    { "Patagonia", -50.0f, -73.2f, 180, 1 }, { "Great Barrier Reef coast", -16.9f, 145.9f, 90, 1 }, { "Iceland", 64.9f, -18.6f, 400, 1 }, { "Galapagos", -.6f, -91.0f, 170, 1 }, { "Easter Island", -27.12f, -109.35f, 25, 1 }, { "Greek islands", 37.0f, 25.4f, 140, 1 },
    { "Hawaii", 20.6f, -157.0f, 420, 1 }, { "Japan", 37.0f, 138.5f, 1100, 1 }, { "Italy", 42.3f, 12.6f, 900, 1 }, { "Dead Sea", 31.5f, 35.5f, 70, 1 }, { "Cape Horn", -55.95f, -67.3f, 70, 1 }, { "Bering Strait", 65.8f, -169.0f, 130, 1 },
    { "North Pole", 89.9f, 0, 400, 1 }, { "South Pole", -89.9f, 0, 400, 1 }, { "Mariana Trench", 11.35f, 142.2f, 200, 1 }, { "Antarctic Peninsula", -65.0f, -63.0f, 260, 1 }, { "Greenland coast", 69.2f, -50.5f, 120, 1 }, { "Mississippi Delta", 29.3f, -89.4f, 110, 1 },
};
static const int NPLACE = sizeof PLACES / sizeof PLACES[0];
static int find(const char* name) {
    for (int i = 0; i < NPLACE; i++)
        if (!strcmp(PLACES[i].name, name)) return i;
    return NPLACE;
}
static float apart(float lat, float lon, float lat2, float lon2) { return (float)(acos(tmax(-1.0, tmin(1.0, dot(dirOf(lat, lon), dirOf(lat2, lon2))))) * ER); }
static int nearest(float lat, float lon, float& far_) { // a city
    int best = 0;
    far_ = 1e9f;
    for (int i = 0; i < NPLACE; i++) {
        const float d = PLACES[i].sight ? 1e9f : apart(lat, lon, PLACES[i].lat, PLACES[i].lon);
        if (d < far_) far_ = d, best = i;
    }
    return best;
}

// ---- the middle of each city, to scale: a tower 300 m high is 30 cm
static const std::vector<Inst>& town(const Ball& b, int i) {
    static std::vector<Inst> kept;
    static int at = -1;
    static Ball of;
    if (at == i && of.s == b.s && of.tall == b.tall && of.code == b.code && !memcmp(&of.c, &b.c, sizeof b.c) && !memcmp(&of.ax, &b.ax, sizeof(vec3) * 3)) return kept;
    at = i, of = b;
    kept.clear();
    const Place& q = PLACES[i];
    const D3 mid = dirOf(q.lat, q.lon), e = norm(D(mid.z, 0, -mid.x)), n = cross(mid, e);
    const float R = clampf(6.5f * sqrtf(q.much), 1.5f, 34), core = clampf(.55f * powf(q.much, .35f), .3f, 1.8f), turn_ = hashf(i, 3, 9) * 1.5f, big = clampf(q.much / 9, .12f, 1);
    const int many = (int)clampf(1200 + 1500 * sqrtf(q.much), 800, 7000);
    const float ct = cosf(turn_), st = sinf(turn_), GRID = .11f; // blocks of 110 m
    std::set<std::pair<int, int>> taken;
    for (int k = 0; k < many * 2 && (int)kept.size() < many; k++) {
        const float a = hashf(k, i, 1) * 2 * PI, r = R * .7f * powf(hashf(k, i, 2), 1.25f);
        const int gx = (int)floorf(cosf(a) * r / GRID + .5f), gy = (int)floorf(sinf(a) * r / GRID + .5f);
        if (gx % 7 == 0 || gy % 6 == 0 || !taken.insert({ gx, gy }).second) continue; // avenues
        const float lx = gx * GRID, ly = gy * GRID, x = lx * ct - ly * st, y = lx * st + ly * ct, far_ = sqrtf(x * x + y * y);
        const D3 dir = norm(mid * ER + e * (double)x + n * (double)y);
        const Spot g = spotAt(b, dir);
        if (g.sd < .04f || g.river < .32f) continue;
        const float w = hashf(k, i, 4), tower = expf(-far_ / core) * (hashf(k, i, 5) > .45f ? 1.0f : .3f);
        const float wx = GRID * (.42f + .34f * hashf(k, i, 6)) * (1 - .35f * tower), wz = GRID * (.42f + .34f * hashf(k, i, 7)) * (1 - .35f * tower), h = .012f + .03f * w * expf(-far_ / (R * .5f)) + tower * big * (.08f + .27f * w * w);
        const vec3 up = b.turn(dir), ex = b.turn(e), ea = ::norm(ex - up * ::dot(ex, up)), no = ::cross(up, ea), X = (ea * ct + no * st) * (wx * b.s), Z = (no * ct - ea * st) * (wz * b.s), Y = up * ((h + .03f) * b.s), t = placeAt(b, dir, g.h + h * .5f - .015f);
        const float c = hashf(k, i, 8);
        const vec3 col = tower > .35f ? mix(V(.50f, .56f, .62f), V(.72f, .70f, .66f), c) : c < .3f ? V(.66f, .52f, .44f) : c < .7f ? V(.74f, .71f, .66f) : V(.60f, .60f, .60f);
        const Inst o = { { X.x, Y.x, Z.x, t.x, X.y, Y.y, Z.y, t.y, X.z, Y.z, Z.z, t.z }, { col.x, col.y, col.z, 1 }, { 0, 0, 0, (float)(k % 900) } };
        kept.push_back(o);
    }
    return kept;
}
static void add(const Ball& b, FrameDesc& f, int lines) {
    if (f.globe.on) return; // one is plenty
    squares(b, f, lines);
    const Stand s = standAt(b, f.view.cam);
    if (s.h > 70) return; // smaller than a point of the picture
    float lat, lon, far_;
    degrees(s.dir, lat, lon);
    const int i = nearest(lat, lon, far_);
    if (far_ > 260) return;
    double cu, cv;
    uvOf(dirOf(PLACES[i].lat, PLACES[i].lon), cu, cv);
    const EarthMaps& maps = earthMaps();
    if (b.cloudy > .01f && s.h > 4.9f && grow::earthTap(maps.lay, maps.w2, maps.h2, 1, (float)cu, (float)cv) > 45) return; // it lies under clouds, and one is above them
    static const int cube = plants::meshOf("block");
    for (const Inst& q : town(b, i)) f.add(cube, q);
    const Place& q = PLACES[i]; // and the streets under them, for the shader: the same numbers as in town()
    const D3 mid = dirOf(q.lat, q.lon), e = norm(D(mid.z, 0, -mid.x)), n = cross(mid, e);
    const double turn_ = hashf(i, 3, 9) * 1.5f, ct = cos(turn_), st = sin(turn_);
    const D3 X = e * ct + n * st, Y = n * ct - e * st;
    const float g[3][4] = { { (float)(mid.x * ER), (float)(mid.y * ER), (float)(mid.z * ER), clampf(6.5f * sqrtf(q.much), 1.5f, 34) }, { (float)X.x, (float)X.y, (float)X.z, 0 }, { (float)Y.x, (float)Y.y, (float)Y.z, 0 } };
    memcpy(f.globe.v[5], g, sizeof g);
}

// ---- flying about
struct Trip { // on the way to somewhere
    bool on = false;
    float t = 0, time = 1, h0 = 0, h1 = 0, yaw0 = 0, yaw1 = 0, pit0 = 0, pit1 = 0, far_ = 0;
    D3 a = {}, b = {};
};
static D3 moved(D3 dir, D3 way, double m) { // so many meters over the ground
    const D3 t = norm(way - dir * dot(way, dir));
    const double a = m / ER;
    return norm(dir * cos(a) + t * sin(a));
}
static float usual(float a) { // how far one looks down at some height over the ground
    const float t = clampf(log2f(tmax(a, 1.0f) / 5) / log2f(2200.0f / 5), 0, 1);
    return lerpf(-.16f, -PI / 2 + .02f, t * t * (3 - 2 * t));
}
static void aimFor(const Place& p, float& a, float& pitch, float& back) { // the height, and how far to the south of it one stands
    const float w = p.sight ? p.much : clampf(8 * sqrtf(p.much), 4, 40);
    if (w > 600) a = w * 1.25f, pitch = -1.35f;
    else a = p.sight ? clampf(w * .22f, 5, 110) : clampf(w * .16f, 1.6f, 6), pitch = p.sight ? -.42f : -.38f;
    back = a / tanf(-pitch);
}
static std::string degreesText(float lat, float lon) {
    char t[80];
    snprintf(t, sizeof t, "%.2f %s, %.2f %s", fabsf(lat), lat < 0 ? "south" : "north", fabsf(lon), lon < 0 ? "west" : "east");
    return t;
}
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
}
