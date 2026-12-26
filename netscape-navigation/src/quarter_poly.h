// quarter_poly.h - models made of triangles for Quarter-Life. The hands are built the way it was done in 1998: every finger is a box with six flat
// sides and a blunt end, the palm and the bare arm have twelve and share the ring at the wrist, and creases, veins, hair and nails are only painted on.
// They follow the joints of QlHand (quarter_hand.h), so every pose there works here too. One unit is 10 centimeters.
#pragma once
#include "quarter_play.h"

struct QlMesh {
    struct Corner { V3 p, n; float open; V3 t; float bend = 0; };   /* bend: how much a corner of the arm goes with the hand */ struct Tri { int a, b, c; int m; V3 flat[3] = {}; float hard = 0; }; std::vector<Corner> v; std::vector<Tri> t;   // open: how much light gets there, t: the place on the texture
    // ---- out of a shape. map: what is made into triangles. cell: how fine
    template <class M> void build(const M& map, V3 lo, V3 hi, V3 cell) {
        const int nx = (int)ceilf((hi.x - lo.x) / cell.x) + 1, ny = (int)ceilf((hi.y - lo.y) / cell.y) + 1, nz = (int)ceilf((hi.z - lo.z) / cell.z) + 1; std::vector<float> d((size_t)nx * ny * nz); auto id = [&](int i, int j, int k) { return ((size_t)k * ny + j) * nx + i; }; auto at = [&](int i, int j, int k) { return V3{ lo.x + i * cell.x, lo.y + j * cell.y, lo.z + k * cell.z }; };
        pRows(nz, [&](int k) { for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) d[id(i, j, k)] = map(at(i, j, k)).d; }); std::vector<int> own(d.size(), -1); const int first = (int)v.size();
        for (int k = 0; k + 1 < nz; k++) for (int j = 0; j + 1 < ny; j++) for (int i = 0; i + 1 < nx; i++) {   // one corner in every cell that the surface goes through, in the middle of where it does
            V3 sum = {}; int n = 0; for (int e = 0; e < 12; e++) { const int ax = e >> 2, b = e & 1, c = e >> 1 & 1; int q[3] = { i, j, k }; q[(ax + 1) % 3] += b; q[(ax + 2) % 3] += c; int r[3] = { q[0], q[1], q[2] }; r[ax]++; const float x = d[id(q[0], q[1], q[2])], y = d[id(r[0], r[1], r[2])]; if ((x < 0) == (y < 0)) continue; const V3 A = at(q[0], q[1], q[2]), B = at(r[0], r[1], r[2]); sum = sum + A + (B - A) * (x / (x - y)); n++; }
            if (n) { own[id(i, j, k)] = (int)v.size(); const V3 p = sum * (1.f / n); v.push_back({ p, {}, 1, p }); }
        }
        for (int k = 1; k + 1 < nz; k++) for (int j = 1; j + 1 < ny; j++) for (int i = 1; i + 1 < nx; i++) for (int ax = 0; ax < 3; ax++) {
            int r[3] = { i, j, k }; r[ax]++; if ((d[id(i, j, k)] < 0) == (d[id(r[0], r[1], r[2])] < 0)) continue; int q[4]; for (int s = 0; s < 4; s++) { int o[3] = { i, j, k }; if (s == 1 || s == 2) o[(ax + 1) % 3]--; if (s >= 2) o[(ax + 2) % 3]--; q[s] = own[id(o[0], o[1], o[2])]; }
            if (q[0] < 0 || q[1] < 0 || q[2] < 0 || q[3] < 0) continue; const int m = map((v[q[0]].p + v[q[1]].p + v[q[2]].p + v[q[3]].p) * .25f).m; t.push_back({ q[0], q[1], q[2], m }); t.push_back({ q[0], q[2], q[3], m });
        }
        const int n = (int)v.size() - first; pRows(n / 64 + 1, [&](int b) { for (int i = b * 64; i < std::min(n, b * 64 + 64); i++) { Corner& c = v[first + i]; c.n = pNormal(map, c.p, .012f); float shut = 0; for (float r : { .06f, .14f, .30f }) shut += std::max(0.f, 1 - map(c.p + c.n * r).d / r) / 3; c.open = 1 - .85f * shut; } });
    }
    // where a point of a triangle looks, u and v: its share of a and b. hard: how much of it comes from the flat side of the tube and not from the round
    // one, so that one sees the long edges. Along the tube a side bends softly (flat has one direction for each corner), or it looks like a wooden doll
    V3 normal(const Tri& T, float u, float v_) const { const float w = 1 - u - v_; const V3 sm = norm(v[T.a].n * u + v[T.b].n * v_ + v[T.c].n * w); return T.hard > 0 ? norm(sm * (1 - T.hard) + (T.flat[0] * u + T.flat[1] * v_ + T.flat[2] * w) * T.hard) : sm; }
    // ---- a tube with flat sides through some rings. a, b: how wide and how high a ring is, s: how far along it is. tex: the place on the texture
    // form: the corners of a ring, x to the side, y up. A finger is a box with two edges cut off at the top
    struct Ring { V3 c, side, up; float a, b, s; };
    static std::vector<V2> fingerForm() { return { { -.60f, 1.02f }, { -1.04f, .40f }, { -.80f, -.95f }, { .80f, -.95f }, { 1.04f, .40f }, { .60f, 1.02f } }; }
    static std::vector<V2> palmForm() { return { { -.38f, 1.05f }, { -.76f, .84f }, { -1.0f, .42f }, { -1.03f, -.08f }, { -.90f, -.58f }, { -.50f, -.98f }, { .50f, -.98f }, { .90f, -.58f }, { 1.03f, -.08f }, { 1.0f, .42f }, { .76f, .84f }, { .38f, 1.05f } }; }   // the arm has the same one, so that they fit together
    static std::vector<V2> roundForm(int n) { std::vector<V2> o; const float fat = 1 / cosf(PI_ / n); for (int i = 0; i < n; i++) { const float w = (i + .5f) * TAU / n + PI_ / 2; o.push_back({ cosf(w) * fat, sinf(w) * fat }); } return o; }
    template <class T> void tube(const std::vector<Ring>& R, const std::vector<V2>& form, float hard, int m, bool closed, const T& tex, bool seam = false) {   // seam: another tube begins at the first ring, and both get the same light there
        const int first = (int)v.size(), n = (int)R.size(), sides = (int)form.size();
        for (auto& r : R) for (auto& q : form) { const V3 p = r.c + r.side * (r.a * q.x) + r.up * (r.b * q.y); v.push_back({ p, {}, 1, tex(r.s, q.y, q.x, p) }); }
        auto tri = [&](int a, int b, int c, V3 out) { V3 q = hvCross(v[b].p - v[a].p, v[c].p - v[a].p); if (dot(q, out) < 0) q = q * -1; for (int i : { a, b, c }) v[i].n = v[i].n + q; t.push_back({ a, b, c, m, { q, q, q }, hard }); }; const size_t t0 = t.size();
        for (int j = 0; j + 1 < n; j++) for (int i = 0; i < sides; i++) { const int a = first + j * sides + i, b = first + j * sides + (i + 1) % sides, c = a + sides, d = b + sides; const V3 out = (v[a].p + v[b].p + v[c].p + v[d].p) * .25f - (R[j].c + R[j + 1].c) * .5f; tri(a, b, c, out); tri(b, d, c, out); }
        if (n > 1) { std::vector<V3> side_; for (size_t i = t0; i < t.size(); i += 2) side_.push_back(norm(t[i].flat[0] + t[i + 1].flat[0])); auto at = [&](int j, int i) { return norm(side_[(size_t)std::max(0, j - 1) * sides + i] + side_[(size_t)std::min(n - 2, j) * sides + i]); };   // at ring j: between the piece before and the one after it
            for (int j = 0; j + 1 < n; j++) for (int i = 0; i < sides; i++) { Tri &x = t[t0 + ((size_t)j * sides + i) * 2], &y = (&x)[1]; const V3 p = at(j, i), q = at(j + 1, i); x.flat[0] = x.flat[1] = p; x.flat[2] = q; y.flat[0] = p; y.flat[1] = y.flat[2] = q; } }
        if (closed) { const Ring& r = R[n - 1]; const V3 out = norm(r.c - R[n - 2].c), tip = r.c + out * (r.b * .18f); const int c = (int)v.size(); v.push_back({ tip, {}, 1, tex(r.s + .1f, 0, 0, tip) }); for (int i = 0; i < sides; i++) tri(first + (n - 1) * sides + i, first + (n - 1) * sides + (i + 1) % sides, c, out); for (int i = 0; i < sides; i++) for (V3& q : t[t.size() - 1 - i].flat) q = norm(q); }
        for (int i = first; i < (int)v.size(); i++) v[i].n = norm(v[i].n);
        if (seam) {                                          // only the outline of the ring counts there, not where the tube goes
            const Ring& r = R[0]; std::vector<V3> f; for (int i = 0; i < sides; i++) { const V2 a = form[i], b = form[(i + 1) % sides]; V3 q = r.side * ((b.y - a.y) * r.b) - r.up * ((b.x - a.x) * r.a); if (dot(q, r.side * ((a.x + b.x) * r.a) + r.up * ((a.y + b.y) * r.b)) < 0) q = q * -1; f.push_back(norm(q)); }
            for (int i = 0; i < sides; i++) { v[first + i].n = norm(f[i] + f[(i + sides - 1) % sides]); Tri &x = t[t0 + (size_t)i * 2], &y = (&x)[1]; x.flat[0] = x.flat[1] = y.flat[0] = f[i]; }
        }
    }
};

struct QlArm {                                               // one hand in one pose, and the arm with a sleeve that is rolled up. The hand can bend at the wrist
    static constexpr float HARD = .56f; QlMesh hand, sleeve; V3 wrist = {};
    static V3 finger(float s, float up, float side, V3) { return { s, up, side }; } static V3 thumb(float s, float up, float side, V3) { return { s < 1 ? 1 - (1 - s) * .4f : s, up, side }; }   // its first piece is seen whole, so it does not get the shadow between the fingers
    static V3 flat(float, float up, float, V3 p) { return { p.y, up, p.x }; }    // p: four joints. out: where the back of the finger looks at each joint. root: where it begins, inside of the palm
    void digit(const V3 (&p)[4], const V3 (&out)[4], const float (&r)[4], V3 root, V3 (*tex)(float, float, float, V3) = finger) {
        std::vector<QlMesh::Ring> R; auto ring = [&](V3 c, V3 along, V3 back, float w, float s) { back = norm(back - along * dot(back, along)); R.push_back({ c, hvCross(along, back), back, w * 1.06f, w, s }); };
        V3 d[3]; for (int i = 0; i < 3; i++) d[i] = norm(p[i + 1] - p[i]); const V3 in_ = norm(p[0] - root); ring(root, in_, V3{ 0, 0, 1 }, r[0] * .75f, -.4f); ring(p[0], norm(in_ + d[0]), out[0] + V3{ 0, 0, 1 }, r[0], 0); ring(p[0] + (p[1] - p[0]) * .55f, d[0], out[0] + out[1], (r[0] + r[1]) * .47f, .55f);
        for (int i = 1; i < 3; i++) { const V3 m = norm(d[i - 1] + d[i]); ring(p[i], m, out[i], r[i], (float)i); R.back().b *= std::min(1.25f, 1 / std::max(.3f, dot(m, d[i]))); ring(p[i] + (p[i + 1] - p[i]) * .55f, d[i], i == 1 ? out[1] + out[2] : out[3], i == 1 ? (r[1] + r[2]) * .47f : r[3], i + .55f); }
        ring(p[3] + norm(out[3]) * (r[3] * .13f), d[2], out[3], r[3] * .82f, 2.95f); hand.tube(R, QlMesh::fingerForm(), HARD, QM_FINGER, true, tex);
    }
    static float armW(float s) { return s < .3f ? .262f + .02f * s : .268f + .082f * std::min(s - .3f, 1.9f); } static float armH(float s) { return armW(s) * mixf(.70f, .80f, sat(s / 1.5f)); }   // half as wide and as high as the arm is, s from the wrist
    explicit QlArm(int pose, float bare = .80f) {            // bare: how much of the arm one sees before the sleeve begins
        const QlHand H(pose); wrist = H.wrist;
        for (int i = 0; i < 4; i++) {                        // a finger bends in one plane, and its back is always on the same side of it
            const float l = QL_POSE[pose].lean[i] * PI_ / 180; const V3 side = { cosf(l), -sinf(l), 0 }; V3 d[3], out[4]; for (int j = 0; j < 3; j++) d[j] = hvCross(side, norm(H.f[i][j + 1] - H.f[i][j]));
            out[0] = d[0]; out[1] = d[0] + d[1]; out[2] = d[1] + d[2]; out[3] = d[2]; const float r = QL_THICK[i]; digit(H.f[i], out, { r * 1.16f, r * 1.04f, r * .95f, r * .86f }, H.f[i][0] + V3{ -.12f * H.f[i][0].x, -.26f, -.11f });
        }
        { V3 out[4]; for (int j = 0; j < 4; j++) out[j] = pose == QH_FIST ? V3{ -.25f, H.thumb[j].y - QL_GRIP.y, j < 2 ? .1f : H.thumb[j].z - QL_GRIP.z } : V3{ -.62f, 0, .78f }; if (pose == QH_FIST) digit(H.thumb, out, { .140f, .122f, .108f, .090f }, { -.02f, -1.0f, H.wrist.z }, thumb); else digit(H.thumb, out, { .128f, .108f, .096f, .084f }, { -.02f, -1.0f, H.wrist.z }, thumb); }
        const V3 row = norm(H.f[3][0] - H.f[0][0]), mid = (H.f[0][0] + H.f[3][0]) * .5f; const float wz = H.wrist.z; const V3 X = { 1, 0, 0 }, Z = { 0, 0, 1 };
        hand.tube({ { wrist, X, Z, armW(0), armH(0), 0 }, { { 0, -.84f, mixf(wz, mid.z, .22f) }, X, Z, .278f, .174f, 0 }, { { -.01f, -.66f, mixf(wz, mid.z, .5f) }, X, Z, .315f, .166f, 0 }, { { -.01f, -.46f, mixf(wz, mid.z, .8f) }, norm(X * 2 + row), Z, .358f, .156f, 0 }, { { 0, -.26f, mid.z }, norm(X + row), Z, .392f, .148f, 0 }, { mid + V3{ 0, -.07f, .006f }, row, Z, .412f, .138f, 0 }, { mid + V3{ 0, .06f, .0f }, row, Z, .408f, .126f, 0 }, { mid + V3{ 0, .13f, -.025f }, row, Z, .385f, .085f, 0 } }, QlMesh::palmForm(), HARD * .70f, QM_PALM, true, flat, true);
        // the arm. Its place 0, 0, 0 is the wrist, it goes along -y. Then the white coat, rolled up: a thick ring of cloth, and the rest of the sleeve
        auto along = [](float s, float up, float side, V3) { return V3{ s, up, side }; }; std::vector<QlMesh::Ring> R;
        for (float s : { .0f, .07f, .16f, .28f, .44f, .66f, .95f, 1.35f, 1.8f, 2.3f }) { R.push_back({ { 0, -s, 0 }, X, Z, armW(s), armH(s), s }); if (s > bare) break; } sleeve.tube(R, QlMesh::palmForm(), HARD * .70f, QM_ARM, false, along, true); for (auto& c : sleeve.v) c.bend = smooth(.44f, 0, -c.p.y);
        auto cuff = [&](float s, float more) { return QlMesh::Ring{ { 0, -bare - s, 0 }, X, Z, armW(bare + s) + more, armH(bare + s) + more, s }; }; sleeve.tube({ cuff(.012f, -.03f), cuff(0, .062f), cuff(.03f, .100f), cuff(.24f, .108f), cuff(.275f, .062f), cuff(.70f, .085f), cuff(1.3f, .105f), cuff(3.4f, .16f) }, QlMesh::roundForm(10), HARD * .8f, QM_SLEEVE, false, along);
    }
    QlMesh whole() const { QlMesh m = hand; const int n = (int)m.v.size(); for (auto c : sleeve.v) { c.p = c.p + wrist; m.v.push_back(c); } for (auto q : sleeve.t) { q.a += n; q.b += n; q.c += n; m.t.push_back(q); } return m; }
};

// ------------------------------------------------------------------ the hands over the desk: pictures made once. What they hold is a shape (tool), the hand is triangles
template <class M> static HvSpr qlArmPicture(int n, const QlMesh& A, bool left, const M& tool, const QlLooked& L, bool wire = false) {   // wire: with yellow lines around the triangles, for the tests
    const int F = 2, N = n * F; HvSpr s; s.n = n; s.c.assign((size_t)n * n, 0); const V3 d = norm(L.from) * -1, r = norm(hvCross(d, L.up)), u = hvCross(r, d), sun = norm(V3{ -.5f, -.55f, .75f }); auto turn = [&](V3 p) { return V3{ left ? -p.x : p.x, p.y, p.z }; };
    struct Dot { float t; int tri; float a, b; }; std::vector<Dot> dots((size_t)N * N, Dot{ 1e9f, -1, 0, 0 }); std::vector<V3> at; for (auto& c : A.v) { const V3 q = turn(c.p) - L.mid; at.push_back({ (dot(q, r) / L.size + .5f) * N, (.5f - dot(q, u) / L.size) * N, dot(q, d) + 5 }); }
    for (size_t i = 0; i < A.t.size(); i++) {
        const V3 &a = at[A.t[i].a], &b = at[A.t[i].b], &c = at[A.t[i].c]; const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); if (fabsf(area) < 1e-6f) continue;
        for (int y = std::max(0, (int)std::min({ a.y, b.y, c.y })); y <= std::min(N - 1, (int)std::max({ a.y, b.y, c.y })); y++) for (int x = std::max(0, (int)std::min({ a.x, b.x, c.x })); x <= std::min(N - 1, (int)std::max({ a.x, b.x, c.x })); x++) { const float X = x + .5f, Y = y + .5f, p = ((b.x - X) * (c.y - Y) - (b.y - Y) * (c.x - X)) / area, q = ((c.x - X) * (a.y - Y) - (c.y - Y) * (a.x - X)) / area; if (p < -1e-4f || q < -1e-4f || p + q > 1.0001f) continue; const float t = a.z * p + b.z * q + c.z * (1 - p - q); Dot& o = dots[(size_t)y * N + x]; if (t < o.t) o = { t, (int)i, p, q }; }
    }
    pRows(n, [&](int y) { for (int x = 0; x < n; x++) {
        C4 sum = { 0, 0, 0, 0 }; int hits = 0;
        for (int k = 0; k < F * F; k++) {
            const int X = x * F + k % F, Y = y * F + k / F; const Dot& o = dots[(size_t)Y * N + X]; const V3 p = L.mid + r * (((X + .5f) / N - .5f) * L.size) + u * ((.5f - (Y + .5f) / N) * L.size) - d * 5; float t = 0; PHit h = { 9, 0 }; bool hit = false; C4 c;
            for (int i = 0; i < 90 && t < std::min(10.f, o.t); i++) { h = tool(p + d * t); if (h.d < .003f) { hit = true; break; } t += h.d * .85f; }
            if (hit && t < o.t) { const V3 q = p + d * t, m = pNormal(tool, q, .006f); c = hvLit(qlSkin(h.m, q, m), d, m, sun, pShadow(tool, q + m * .02f, sun, 3, 9)); }
            else if (o.tri >= 0) { const auto& T = A.t[o.tri]; const auto &a = A.v[T.a], &b = A.v[T.b], &e = A.v[T.c]; const float w = 1 - o.a - o.b; const V3 m = turn(A.normal(T, o.a, o.b)); c = hvLit(qlSkin(T.m, a.t * o.a + b.t * o.b + e.t * w, m), d, m, sun, 1); if (wire && X + 1 < N && Y + 1 < N && (dots[(size_t)Y * N + X + 1].tri != o.tri || dots[(size_t)(Y + 1) * N + X].tri != o.tri)) c = hex(0xFFE020); }
            else continue; hits++; c = satc(c); sum = { sum.r + c.r, sum.g + c.g, sum.b + c.b, 0 };
        }
        if (hits * 2 >= F * F) s.c[(size_t)y * n + x] = bDither(mulc(sum, 1.f / hits), x, y) | 0xFF000000u;
    } }); return s;
}
static QlSprite qlHandPicture(int pose, int n) {
    const QlLooked L = { QL_ABOVE, { 0, 1, 0 }, { 0, -.42f, .2f }, 3.1f }; QlSprite o; o.s = qlArmPicture(n, QlArm(pose).whole(), false, [&](V3 p) { RmForm f; f.add(9, 0); qlTool(f, p, pose); return f.o; }, L); L.place(QL_TOUCH[pose], n, o.px, o.py); return o;
}
static QlSprite qlLensPicture(int n, float& radius) {        // the left hand. px, py: the middle of the glass
    const QlLooked L = { QL_ABOVE, { 0, 1, 0 }, { 1.15f, -.42f, .2f }, 3.9f }; QlSprite o; o.s = qlArmPicture(n, QlArm(QH_FIST).whole(), true, qlLensMap, L); L.place({ -QL_LENS.x, QL_LENS.y, QL_LENS.z }, n, o.px, o.py); radius = (QL_LENS_R - .05f) / L.size * n; return o;
}
