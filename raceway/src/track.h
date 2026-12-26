// track.h - the four courses. Every course is a closed centerline, resampled to about a metre a step, with a frame at each step.
#pragma once
#include "base.h"

enum Kind { TETHER, COIN, MARBLE, WING, KINDS };
struct Frame { vec3 p, t, r, u; };
struct Post { vec3 p; float s; bool corner; int side; float s0, s1, rad; };      // side: which way the corner turns, +1 right. s0, s1: where the arc starts and ends
struct Rock { vec3 p; float r, h; };
struct Corner { float x, z, r, h; };

struct Track {
    int kind = 0; std::vector<vec3> P, T, R, U; float L = 0, ds = 1, hw = 10; int n = 0; std::vector<Post> posts; std::vector<Rock> rocks; int gates = 8;
    float wrap(float s) const { s = fmodf(s, L); return s < 0 ? s + L : s; }
    float diff(float a, float b) const { float d = wrap(a - b); return d > L / 2 ? d - L : d; }      // a - b the short way round
    Frame at(float s) const { s = wrap(s) / ds; int i = (int)s; float k = s - i; i %= n; int j = (i + 1) % n; Frame f; f.p = mix(P[i], P[j], k); f.t = norm(mix(T[i], T[j], k)); vec3 r = mix(R[i], R[j], k); f.r = norm(r - f.t * dot(r, f.t)); f.u = cross(f.r, f.t); return f; }
    // walks from idx to the nearest step, so a course may pass close to itself
    float locate(vec3 q, int& idx) const {
        for (int guard = 0; guard < n; guard++) { int best = idx; float bd = 1e30f; for (int k = -6; k <= 6; k++) { int i = ((idx + k) % n + n) % n; vec3 d = q - P[i]; float e = dot(d, d); if (e < bd - 1e-5f) { bd = e; best = i; } } if (best == idx) break; idx = best; }
        return wrap((idx + clampf(dot(q - P[idx], T[idx]) / ds, -0.6f, 0.6f)) * ds);
    }
    void resample(const std::vector<vec3>& fine) {
        std::vector<float> a(1, 0.0f); size_t m = fine.size(); for (size_t i = 0; i < m; i++) a.push_back(a.back() + len(fine[(i + 1) % m] - fine[i])); L = a.back(); n = (int)L; ds = L / n; P.resize(n); size_t j = 0;
        for (int i = 0; i < n; i++) { float s = i * ds; while (j + 1 < m && a[j + 1] < s) j++; P[i] = mix(fine[j], fine[(j + 1) % m], (s - a[j]) / tmax(a[j + 1] - a[j], 1e-6f)); }
    }
    void tangents() { T.resize(n); for (int i = 0; i < n; i++) T[i] = norm(P[(i + 1) % n] - P[(i + n - 1) % n]); }
    void flatFrames() { tangents(); R.resize(n); U.resize(n); for (int i = 0; i < n; i++) { R[i] = norm(cross(flat(T[i]), UP)); U[i] = cross(R[i], T[i]); } }

    // straights and round corners through a list of points: cannot fail to close, and every corner has a true center for a post
    void roads(const std::vector<Corner>& c, float half) {
        hw = half; std::vector<vec3> f; size_t m = c.size(); struct Arc { size_t a, b; }; std::vector<Arc> arcs; std::vector<float> heights;
        for (size_t i = 0; i < m; i++) {
            vec3 p = V(c[i].x, 0, c[i].z), q = V(c[(i + m - 1) % m].x, 0, c[(i + m - 1) % m].z), w = V(c[(i + 1) % m].x, 0, c[(i + 1) % m].z), a = norm(p - q), b = norm(w - p), ar = cross(a, UP); float ang = atan2f(dot(b, ar), dot(b, a)); int side = ang > 0 ? 1 : -1; float r = c[i].r, tl = r * tanf(fabsf(ang) / 2);
            float room = len(w - p) - tl; { vec3 e = V(c[(i + 2) % m].x, 0, c[(i + 2) % m].z), b2 = norm(e - w); room -= c[(i + 1) % m].r * tanf(acosf(clampf(dot(b, b2), -1, 1)) / 2); } if (room < 0) LOG("  corner %d: arcs overlap by %.1f m", (int)i, -room);
            vec3 st = p - a * tl, ce = st + ar * (r * side); int steps = (int)(r * fabsf(ang) / 0.25f) + 1; Arc A; A.a = f.size(); for (int k = 0; k <= steps; k++) { vec3 o = rotAbout(st - ce, UP, -ang * k / steps); f.push_back(ce + o); } A.b = f.size() - 1; arcs.push_back(A); Post o; o.p = ce; o.corner = true; o.side = side; o.rad = r; o.s = o.s0 = o.s1 = 0; posts.push_back(o);
        }
        std::vector<vec3> g; std::vector<size_t> mapA(m), mapB(m);      // fill the straights, note where the arcs ended up
        for (size_t i = 0; i < m; i++) { mapA[i] = g.size(); for (size_t k = arcs[i].a; k <= arcs[i].b; k++) g.push_back(f[k]); mapB[i] = g.size() - 1; vec3 a = f[arcs[i].b], b = f[arcs[(i + 1) % m].a]; int k = (int)(len(b - a) / 0.25f); for (int j = 1; j < k; j++) g.push_back(mix(a, b, j / (float)k)); }
        std::vector<float> cum(1, 0.0f); for (size_t i = 0; i < g.size(); i++) cum.push_back(cum.back() + len(g[(i + 1) % g.size()] - g[i])); for (size_t i = 0; i < m; i++) { posts[i].s0 = cum[mapA[i]]; posts[i].s1 = cum[mapB[i]]; posts[i].s = (posts[i].s0 + posts[i].s1) / 2; } resample(g);
        // the start line goes to the middle of the straight before the first corner
        float gap = wrap(posts[0].s0 - posts[m - 1].s1), st = wrap(posts[m - 1].s1 + gap * 0.3f); int sh = (int)(st / ds); std::vector<vec3> q(n); for (int i = 0; i < n; i++) q[i] = P[(i + sh) % n]; P = q; for (Post& o : posts) { o.s0 = wrap(o.s0 - sh * ds); o.s1 = wrap(o.s1 - sh * ds); o.s = wrap(o.s - sh * ds); }
        for (int i = 0; i < n; i++) { float s = i * ds; for (size_t k = 0; k < m; k++) { size_t j = (k + 1) % m; float span = wrap(posts[j].s - posts[k].s), at_ = wrap(s - posts[k].s); if (at_ <= span) { P[i].y = lerpf(c[k].h, c[j].h, smooth(0, 1, at_ / span)); break; } } }
    }
    void spline(const std::vector<vec3>& c) {
        std::vector<vec3> f; int m = (int)c.size(); for (int i = 0; i < m; i++) { vec3 a = c[(i + m - 1) % m], b = c[i], d = c[(i + 1) % m], e = c[(i + 2) % m]; for (int k = 0; k < 200; k++) { float t = k / 200.0f, t2 = t * t, t3 = t2 * t; f.push_back((b * 2 + (d - a) * t + (a * 2 - b * 5 + d * 4 - e) * t2 + (b * 3 - a - d * 3 + e) * t3) * 0.5f); } }
        resample(f); tangents(); R.resize(n); U.resize(n); vec3 r = norm(cross(T[0], UP)); for (int i = 0; i < n; i++) { r = norm(r - T[i] * dot(r, T[i])); R[i] = r; U[i] = cross(r, T[i]); }
        // carried once around, the frame comes back twisted; spread that out so the seam does not show
        vec3 e = norm(r - T[0] * dot(r, T[0])); float tw = atan2f(dot(cross(e, R[0]), T[0]), dot(e, R[0])); for (int i = 0; i < n; i++) { R[i] = rotAbout(R[i], T[i], tw * i / n); U[i] = cross(R[i], T[i]); }
    }
    float minRadius(float f0 = 0, float f1 = 1) const { float m = 1e9f; for (int i = (int)(f0 * n); i < (int)(f1 * n); i++) { vec3 p = T[i], q = T[(i + 4) % n]; if (kind == COIN) { p = norm(flat(p)); q = norm(flat(q)); } float a = acosf(clampf(dot(p, q), -1, 1)); if (a > 1e-4f) m = tmin(m, 4 * ds / a); } return m; }

    // ---- the marble's tunnel: which pieces of its wall exist. 24 panels around, 3 m long; what is drawn is exactly what is hit
    static const int PANELS = 24; static constexpr float PLEN = 3.0f;
    bool panel(int ring, int a) const {
        float s = (ring + 0.5f) * PLEN, f = s / L; Frame w = at(s); float an = (a + 0.5f) * 2 * PI / PANELS; vec3 o = w.r * cosf(an) + w.u * sinf(an);
        if (f < 0.10f) return o.y < 0.35f; if (f < 0.24f) return true; if (f < 0.34f) return ((ring / 3) + a / 6) % 3 != 0; if (f < 0.40f) return true; if (f < 0.435f) return false;
        if (f < 0.55f) return o.y < 0.5f; if (f < 0.66f) return a % 6 < 4; if (f < 0.70f) return false; if (f < 0.82f) return true; if (f < 0.93f) return ((ring / 4) + a / 8) % 2 != 0; return true;
    }
    bool wallAt(float s, float ang) const { if (ang < 0) ang += 2 * PI; return panel((int)(wrap(s) / PLEN), tmin((int)(ang / (2 * PI) * PANELS), PANELS - 1)); }
    // ---- the wing's jet stream: 1 in the middle of a rail, fading out to its edge
    static constexpr float RAIL_R = 16.0f;
    bool railOn(float s) const { float f = wrap(s) / L * 5; f -= floorf(f); return f > 0.10f && f < 0.52f; }
    float rail(float s, float dist) const { return railOn(s) ? 1 - smooth(RAIL_R * 0.55f, RAIL_R, dist) : 0; }
    static const int PACERS = 3;
    vec3 pacerOff(int i, float s) const { float k = 2 * PI * s / L; return V(sinf(k * 5 + i * 2.1f) * 15, sinf(k * 4 + i * 1.3f) * 5 - 2, 0); }      // sideways and up from the line. It depends only on where, so a trail stays where it was flown
    float pacerS(int i, float t) const { static const float sp[3] = { 39, 42, 45 }; return 90 + i * 85.0f + sp[i] * t; }
    vec3 pacerPos(int i, float s) const { Frame f = at(s); vec3 o = pacerOff(i, s); return f.p + cross(flat(f.t), UP) * o.x + UP * o.y; }

    void build(int k) {
        kind = k;
        if (k == TETHER) {
            roads({ { 0, 0, 30, 0 }, { 170, 0, 32, 0 }, { 170, 92, 22, 0 }, { 80, 92, 22, 0 }, { 80, 172, 22, 0 }, { 205, 172, 28, 0 }, { 250, 262, 30, 0 }, { 130, 310, 30, 0 }, { 20, 255, 26, 0 }, { -52, 190, 24, 0 }, { 0, 100, 24, 0 }, { -72, 60, 20, 0 } }, 11); flatFrames();
            size_t m = posts.size(); for (size_t i = 0; i < m; i++) { Post& a = posts[i]; Post& b = posts[(i + 1) % m]; float gap = wrap(b.s0 - a.s1); if (gap < 66) continue; int c = (int)(gap / 44); for (int q = 1; q <= c; q++) { Post o = a; o.corner = false; o.s = o.s0 = o.s1 = wrap(a.s1 + gap * q / (c + 1)); o.side = q & 1 ? -b.side : b.side; o.rad = 0; Frame w = at(o.s); o.p = w.p + w.r * (o.side * (hw + 5)); posts.push_back(o); } }
            gates = 12;
        } else if (k == COIN) {
            roads({ { 0, 0, 30, 0 }, { 220, 0, 34, 0 }, { 260, 110, 30, 9 }, { 150, 130, 14, 14 }, { 240, 210, 20, 10 }, { 120, 280, 30, 3 }, { 60, 180, 16, 10 }, { -30, 250, 22, 5 }, { -90, 120, 34, 0 } }, 11.5f);
            float a = posts[7].s1 + 30; for (int i = 0; i < n; i++) { float d = wrap(i * ds - a); if (d < 17) P[i].y += 2.6f * powf(d / 17, 1.4f); }      // a ramp that ends in thin air
            flatFrames(); gates = 9;
        } else if (k == MARBLE) {
            spline({ V(0, 0, 0), V(80, 0, 0), V(150, -8, 25), V(190, -45, 90), V(160, -80, 160), V(95, -72, 205), V(35, -35, 185), V(-15, 10, 150), V(-70, 45, 165), V(-125, 50, 208), V(-185, 30, 180), V(-205, 0, 115), V(-168, -10, 48), V(-108, 0, 8), V(-52, 3, -4) }); hw = 8; gates = 10;
        } else {
            spline({ V(0, 60, 0), V(160, 72, 0), V(310, 45, 60), V(390, 24, 200), V(330, 48, 345), V(200, 92, 390), V(85, 105, 315), V(-10, 66, 320), V(-120, 26, 390), V(-240, 22, 310), V(-250, 52, 160), V(-150, 72, 45) }); hw = 13; gates = 16;
            u32 r = 77; for (int i = 0; i < 400 && rocks.size() < 46; i++) { Rock o; o.p = V(-420 + rnd01(r) * 980, 0, -190 + rnd01(r) * 760); o.r = 12 + rnd01(r) * 22; o.h = 24 + rnd01(r) * 90; bool ok = true; for (int j = 0; j < n && ok; j += 6) ok = len2(P[j], o.p) > o.r + 34 || P[j].y > o.h + 30; for (Rock& q : rocks) ok = ok && len2(q.p, o.p) > q.r + o.r + 6; if (ok) rocks.push_back(o); }
        }
    }
    static float len2(vec3 a, vec3 b) { return len(flat(a - b)); }
};
