// bins.h - a trash can: a ring of twelve steel walls round an open top, so a ball really drops in, and a light rigid body that slides, wobbles,
// tips over and rolls when it is hit. While it stands still it costs nothing.
#pragma once
#include "guy.h"

struct Bin {
    static constexpr float R = 0.35f, H = 0.85f, T = 0.012f, MID = 0.41f, MASS = 1.6f, FULL = 0.28f; static const int N = 12;      // outside, how high, half the thickness of a wall, middle of its weight, how deep the trash in it is
    int first = -1; M34 m, old; vec3 v = { 0, 0, 0 }, w = { 0, 0, 0 }, foot = { 0, 0, 0 }; bool awake = false, fell = false; float still = 0, age = 0;      // fell: it has been over, and does not bounce back onto its feet

    void add(Phys& W, vec3 at_) { foot = at_; first = (int)W.shapes.size(); const vec3 no = V(1, 1, 1); for (int i = 0; i < N; i++) Yard::addBox(W, at_, V(R * tanf(PI / N), H / 2, T), SF_BIN, no, -1); Yard::addBox(W, at_, V(R * 0.68f, FULL / 2, R * 0.68f), SF_SAND, no, -1); stand(W); }
    void stand(Phys& W) { m = mTo(foot + V(0, MID, 0)) * rotY(foot.x); old = m; v = w = V(0, 0, 0); awake = fell = false; still = age = 0; pose(W); }
    void pose(Phys& W) const {      // what the ball and you run into goes where the can is
        const vec3 mid = m.p + m.y * (H / 2 - MID); for (int i = 0; i < N; i++) { const float a = i * 2 * PI / N; const vec3 out = m.x * sinf(a) + m.z * cosf(a); Shape& s = W.shapes[first + i]; s.c = D(mid + out * (R - T)); s.ax[1] = D(m.y); s.ax[2] = D(out); s.ax[0] = D(cross(m.y, out)); }
        Shape& b = W.shapes[first + N]; b.c = D(m.p + m.y * (FULL / 2 - MID)); b.ax[0] = D(m.x); b.ax[1] = D(m.y); b.ax[2] = D(m.z);
    }
    bool down() const { return m.y.y < 0.5f; }
    bool holds(vec3 p) const { const vec3 q = into(m, p); return sqrtf(q.x * q.x + q.z * q.z) < R && q.y > -MID && q.y < H - MID - 0.09f; }      // most of a ball is below the rim
    static vec3 turned(const M34& a, vec3 t) { const float lon = MASS * R * R * 0.8f, lat = MASS * (R * R * 0.5f + H * H / 12), k = dot(t, a.y); return a.y * (k / lon) + (t - a.y * k) * (1 / lat); }
    void push(vec3 p, vec3 J) { v += J * (1 / MASS); w += turned(m, cross(p - m.p, J)); awake = true; still = age = 0; }
    float nearest(const Phys& W, vec3 p, vec3& n) const {
        float best = p.y; n = V(0, 1, 0); for (int i = 0; i < (int)W.shapes.size(); i++) { if (i >= first && i <= first + N) continue; const Shape& s = W.shapes[i]; if (!s.solid) continue; const d3 o = D(p) - s.c; const double far_ = s.bound + 0.02; if (dot(o, o) > far_ * far_) continue; d3 k; const float d = (float)Phys::distTo(s, D(p), k); if (d < best) { best = d; n = F(k); } } return best;
    }
    // hits: how hard it knocked against something, to be heard
    void tick(Phys& W, float dt, float& knocks) {
        old = m; knocks = 0; if (!awake) return; age += dt; bool touch = false; const int SUB = 3; const float h = dt / SUB;
        for (int it = 0; it < SUB; it++) {
            v.y -= 9.81f * h; m.p += v * h; m = frame(m.y + cross(w, m.y) * h, m.z + cross(w, m.z) * h, m.p); vec3 shift = V(0, 0, 0);
            for (int k = 0; k < 3; k++) for (int i = 0; i < 14; i++) { const float a = i * 2 * PI / 14, y = (k == 0 ? 0 : k == 1 ? H : H / 2) - MID; const vec3 r = m.x * (cosf(a) * R) + m.y * y + m.z * (sinf(a) * R); vec3 n; float d = nearest(W, m.p + r, n); if (d >= 0) continue; d = tmax(d, -0.05f); touch = true; shift += n * tmax(0.0f, -d - dot(shift, n));
                vec3 u = v + cross(w, r); const float vn = dot(u, n); if (vn >= 0) continue; auto soft = [&](vec3 e) { return 1 / MASS + dot(cross(turned(m, cross(r, e)), r), e); }; const float j = -(1 + (vn < -0.8f && !fell ? 0.28f : 0)) * vn / soft(n); knocks = tmax(knocks, -vn); v += n * (j / MASS); w += turned(m, cross(r, n * j));
                u = v + cross(w, r); vec3 t = u - n * dot(u, n); const float sl = len(t); if (sl < 1e-4f) continue; t = t * (1 / sl); const float f = tmin(sl / soft(t), 0.55f * j); v += t * (-f / MASS); w += turned(m, cross(r, t * -f)); }
            m.p += shift * 0.5f; fell |= down(); if (touch) { w = w * expf(-1.6f * h); v = v * expf(-0.5f * h); }
            if (fell && m.y.y > 0.1f) { const vec3 up = cross(m.y, V(0, 1, 0)); const float l = len(up), r = l > 0.01f ? dot(w, up) / l : 0; if (r > 0) w += up * (-r / l * (1 - expf(-25 * h))); if (touch && m.y.y > 0.45f) w += (l > 0.01f ? up * (-1 / l) : m.x) * (45 * h); } if (fell && touch) w = w * expf(-1.8f * h); }
        if (touch && len(v) < 0.08f && len(w) < 0.30f) still += dt; else still = 0; if (still > 0.35f || age > 9 || m.p.y < -3) { awake = false; v = w = V(0, 0, 0); }
        pose(W); for (Ball& b : W.balls) if (b.asleep && len(F(b.p) - m.p) < 1) { b.asleep = false; b.still = 0; }
    }

    // ------------------------------------------------------------------ what it looks like: green slats round a black bag that is folded over the rim
    static const Mesh& shape() {
        static Mesh o; if (!o.empty()) return o; const vec3 green = V(0.11f, 0.38f, 0.28f), bag = V(0.17f, 0.17f, 0.185f); const int SEG = 60; const M34 I = mTo(V(0, 0, 0)); auto ring = [&](const float (*p)[2], int n, vec3 c, int mat, float sign) { for (int k = 0; k + 1 < n; k++) { const float dr = p[k + 1][0] - p[k][0], dy = p[k + 1][1] - p[k][1], l = sqrtf(dr * dr + dy * dy); for (int i = 0; i < SEG; i++) { auto P = [&](int j, int e) { const float a = j * 2 * PI / SEG, s = sinf(a), q = cosf(a); return vtx(at(I, V(s * p[e][0], p[e][1], q * p[e][0])), V(0, 0, 0), c, mat, V(s * dy / l, -dr / l, q * dy / l) * sign); }; const Vtx A = P(i, k), B = P(i + 1, k), C = P(i + 1, k + 1), E = P(i, k + 1); for (const Vtx& v : { A, B, C, A, C, E }) o.push_back(v); } } };
        for (int i = 0; i < 24; i++) { const float a = i * 2 * PI / 24; const vec3 out = V(sinf(a), 0, cosf(a)), ax[3] = { cross(V(0, 1, 0), out), V(0, 1, 0), out }; box(o, at(I, out * 0.290f + V(0, 0.43f, 0)), ax, V(0.027f, 0.385f, 0.004f), green, M_METAL); }
        const float foot_[][2] = { { 0, 0.004f }, { 0.272f, 0.004f }, { 0.280f, 0.012f }, { 0.280f, 0.055f }, { 0.262f, 0.060f } }, low[][2] = { { 0.284f, 0.085f }, { 0.300f, 0.085f }, { 0.300f, 0.125f }, { 0.284f, 0.125f } }, mid[][2] = { { 0.284f, 0.440f }, { 0.300f, 0.440f }, { 0.300f, 0.470f }, { 0.284f, 0.470f } }; ring(foot_, 5, green * 0.7f, M_METAL, 1); ring(low, 4, green, M_METAL, 1); ring(mid, 4, green, M_METAL, 1);
        { float rim[9][2]; for (int i = 0; i < 9; i++) { const float a = i * 2 * PI / 8; rim[i][0] = 0.284f - 0.017f * cosf(a); rim[i][1] = 0.843f - 0.017f * sinf(a) * -1.0f; } ring(rim, 9, green, M_METAL, -1); }
        const float in[][2] = { { 0.0f, 0.255f }, { 0.200f, 0.250f }, { 0.252f, 0.285f }, { 0.262f, 0.45f }, { 0.264f, 0.835f }, { 0.274f, 0.864f }, { 0.290f, 0.866f }, { 0.3035f, 0.850f }, { 0.3055f, 0.800f }, { 0.3025f, 0.755f } }, side[][2] = { { 0.258f, 0.050f }, { 0.270f, 0.10f }, { 0.270f, 0.50f } }; ring(in, 10, bag, M_CLOTH, -1); ring(side, 3, bag, M_CLOTH, 1); u32 r = 5;
        static const vec3 J[7] = { { 0.86f, 0.85f, 0.80f }, { 0.72f, 0.18f, 0.15f }, { 0.62f, 0.47f, 0.30f }, { 0.30f, 0.50f, 0.66f }, { 0.90f, 0.74f, 0.28f }, { 0.80f, 0.79f, 0.76f }, { 0.35f, 0.55f, 0.34f } }; for (int i = 0; i < 16; i++) { const float a = i * 2.4f, d = 0.045f * sqrtf((float)i); vec3 ax[3]; axesFor(rndDir(r), ax); box(o, at(I, V(cosf(a) * d, 0.262f + 0.012f * rnd01(r), sinf(a) * d)), ax, V(0.026f + 0.026f * rnd01(r), 0.010f + 0.02f * rnd01(r), 0.026f + 0.016f * rnd01(r)), J[i % 7], M_FLAT); }
        for (Vtx& v : o) { v.x *= R / 0.30f; v.z *= R / 0.30f; v.y = v.y * (H / 0.86f) - MID; } return o;      // drawn 30 cm wide and 86 high, brought to size here
    }
    void draw(FrameDesc& f, float al) const {
        M34 q = m; if (awake) { q = frame(mix(old.y, m.y, al), mix(old.z, m.z, al), mix(old.p, m.p, al)); } for (Vtx e : shape()) { const vec3 p = at(q, V(e.x, e.y, e.z)), n = turn(q, V(e.nx / 127.0f, e.ny / 127.0f, e.nz / 127.0f)); e.x = p.x; e.y = p.y; e.z = p.z; e.nx = (i8)(clampf(n.x, -1, 1) * 127); e.ny = (i8)(clampf(n.y, -1, 1) * 127); e.nz = (i8)(clampf(n.z, -1, 1) * 127); f.dyn.push_back(e); }
        Caster k; memset(&k, 0, sizeof k); const vec3 a = at(q, V(0, R - MID, 0)), b = at(q, V(0, H - R - MID, 0)); k.a[0] = a.x; k.a[1] = a.y; k.a[2] = a.z; k.a[3] = R - 0.01f; k.b[3] = 2; k.d[0] = 1; k.c[0] = b.x; k.c[1] = b.y; k.c[2] = b.z; f.cast.push_back(k); f.nBins++;      // its shadow
    }
};
