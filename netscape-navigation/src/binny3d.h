// binny3d.h - Binny's second look: a real little 3D model, drawn the way a 1996 render farm would have.
// Triangles, one sample per pixel, hard shadows, a fake studio reflected in the steel, few shades, 12 frames a second. No outlines, no smoothing.
// binny.h decides what he does (B3Pose); this file only draws it. The first look is still in binny.h, see BN_LOOK.
#pragma once

enum { M3_STEEL, M3_INSIDE, M3_EYE, M3_LID, M3_BROW };
enum { P3_BODY, P3_TOP, P3_EYEL, P3_EYER };
struct B3Mesh { int part, mat; std::vector<Bv> p, n, wp, wn; std::vector<int> t; };
struct B3Pose { float top = 0, open = 1, gx = 0, gy = 0, yaw = 0, lean = 0, sq = 1, hop = 0, ly = 0, lt = 0, lc = 0, ry = 0, rt = 0, rc = 0, duck = 0, dx = 0, sick = 0, flip = 0; };   // flip: how far he has turned over backwards
static const int B3W = 190, B3H = 216, B3OX = 95, B3OY = 138, B3S = 200; static const float B3K = 47;
static std::vector<B3Mesh> B3M; static size_t g_b3fixed = 0; static u32 B3C[B3W * B3H]; static u8 B3A[B3W * B3H]; static float B3Z[B3W * B3H], B3L[B3S * B3S];
static Bv b3sub(Bv a, Bv b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; } static float b3dot(Bv a, Bv b) { return a.x * b.x + a.y * b.y + a.z * b.z; } static Bv b3cross(Bv a, Bv b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static Bv b3norm(Bv a) { float l = std::max(1e-9f, sqrtf(b3dot(a, a))); return { a.x / l, a.y / l, a.z / l }; }
template <class F> static void b3grid(int part, int mat, int nu, int nv, F f) {
    B3Mesh m; m.part = part; m.mat = mat; const float e = .0015f; for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) { float u = (float)i / nu, v = (float)j / nv, w = clampv(v, .004f, .996f); m.p.push_back(f(u, v)); m.n.push_back(b3norm(b3cross(b3sub(f(u + e, w), f(u - e, w)), b3sub(f(u, w + e), f(u, w - e))))); }
    for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { int a = j * (nu + 1) + i, b = a + nu + 1; for (int k : { a, a + 1, b, a + 1, b + 1, b }) m.t.push_back(k); } B3M.push_back(m);
}
static void b3torus(int part, float R, float y, float t, float ys = 1) { b3grid(part, M3_STEEL, 72, 10, [=](float u, float v) { float a = u * TAU, b = v * TAU, r = R + t * cosf(b); return Bv{ r * cosf(a), y + t * ys * sinf(b), r * sinf(a) }; }); }
static float b3wall(float y) { return .705f + .085f * y; }
static void b3build() {
    b3grid(P3_BODY, M3_STEEL, 224, 26, [](float u, float v) { float y = -.96f + 1.76f * v, a = u * TAU, win = smooth(-.86f, -.76f, y) * (1 - smooth(.60f, .70f, y)), c = .5f + .5f * cosf(a * 13), r = b3wall(y) + win * (.075f * smooth(.25f, .75f, c) - .035f); return Bv{ r * cosf(a), y, r * sinf(a) }; });
    b3grid(P3_BODY, M3_STEEL, 72, 3, [](float u, float v) { float y = .80f + .2f * v, r = b3wall(y) + .012f, a = u * TAU; return Bv{ r * cosf(a), y, r * sinf(a) }; }); b3grid(P3_BODY, M3_INSIDE, 72, 8, [](float u, float v) { float y = -.9f + 1.9f * v, r = b3wall(y) - .065f, a = u * TAU; return Bv{ r * cosf(a), y, r * sinf(a) }; }); b3grid(P3_BODY, M3_INSIDE, 48, 2, [](float u, float v) { float a = u * TAU; return Bv{ .62f * v * cosf(a), -.9f, .62f * v * sinf(a) }; });
    b3torus(P3_BODY, .80f, 1, .055f); b3torus(P3_BODY, .785f, .79f, .03f); b3torus(P3_BODY, .635f, -.99f, .06f); b3torus(P3_BODY, .645f, -.86f, .024f); for (int s = -1; s <= 1; s += 2) b3grid(P3_BODY, M3_STEEL, 40, 8, [=](float u, float v) { float a = u * TAU, b = v * TAU, r = .19f + .04f * cosf(b); return Bv{ s * (.80f + r * cosf(a)), .46f + 1.2f * r * sinf(a), .04f * sinf(b) }; });
    // the lid, around its own middle; its hinge is at the back
    b3grid(P3_TOP, M3_STEEL, 72, 14, [](float u, float v) { float a = u * TAU, q = v * TAU / 4, r = .86f * cosf(q); return Bv{ r * cosf(a), .30f * sinf(q), r * sinf(a) }; }); b3grid(P3_TOP, M3_INSIDE, 72, 8, [](float u, float v) { float a = u * TAU, q = v * TAU / 4, r = .82f * cosf(q); return Bv{ r * cosf(a), .25f * sinf(q) - .01f, r * sinf(a) }; }); b3grid(P3_TOP, M3_STEEL, 72, 2, [](float u, float v) { float a = u * TAU; return Bv{ .875f * cosf(a), -.11f + .11f * v, .875f * sinf(a) }; }); b3torus(P3_TOP, .87f, 0, .05f); b3torus(P3_TOP, .52f, .235f, .03f);
    b3grid(P3_TOP, M3_STEEL, 28, 8, [](float u, float v) { float a = u * TAU / 2, b = v * TAU, r = .20f + .042f * cosf(b); return Bv{ r * cosf(a), .25f + 1.05f * r * sinf(a), .05f * sinf(b) }; });
    for (int e = 0; e < 2; e++) for (int k = 0; k < 2; k++) { float g = k ? 1.07f : 1, rx = .265f * g, ry = (e ? .375f : .35f) * g, rz = .25f * g; b3grid(P3_EYEL + e, k ? M3_LID : M3_EYE, 32, 20, [=](float u, float v) { float a = u * TAU, b = (v - .5f) * TAU / 2; return Bv{ rx * cosf(b) * cosf(a), ry * sinf(b), rz * cosf(b) * sinf(a) }; }); }
    g_b3fixed = B3M.size();
}
template <class F> static void b3tri(const float* a, const float* b, const float* c, int W, int H, F f) {   // a b c: x, y; f gets the three weights of every pixel whose middle is inside
    float ar = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); if (fabsf(ar) < 1e-6f) return; int x0 = std::max(0, (int)ceilf(std::min({ a[0], b[0], c[0] }) - .5f)), x1 = std::min(W - 1, (int)floorf(std::max({ a[0], b[0], c[0] }) - .5f)), y0 = std::max(0, (int)ceilf(std::min({ a[1], b[1], c[1] }) - .5f)), y1 = std::min(H - 1, (int)floorf(std::max({ a[1], b[1], c[1] }) - .5f));
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { float X = x + .5f, Y = y + .5f, w1 = ((X - a[0]) * (c[1] - a[1]) - (Y - a[1]) * (c[0] - a[0])) / ar, w2 = ((b[0] - a[0]) * (Y - a[1]) - (b[1] - a[1]) * (X - a[0])) / ar; if (w1 < 0 || w2 < 0 || w1 + w2 > 1) continue; f(x, y, 1 - w1 - w2, w1, w2); }
}
static void b3render(const B3Pose& P) {
    B3M.resize(g_b3fixed); if (P.duck < .5f) for (int e = 0; e < 2; e++) {   // the eyebrows are bent new for every picture
        float dir = e ? -1.f : 1.f, cx = e ? .33f : -.33f, cy = (e ? .86f : .77f) - (e ? P.ry : P.ly) / 42, tl = e ? P.rt : P.lt, ar = (e ? P.rc : P.lc) / 42; b3grid(P3_BODY, M3_BROW, 18, 8, [=](float u, float v) { float t = u * 2 - 1, x = cx + t * .27f * dir, y = cy - t * .27f * tl + ar * (1 - t * t), r = (.036f + .040f * u) * sqrtf(std::max(.02f, 1 - powf(fabsf(t), 7))), a = v * TAU, z = 1.02f - .28f * x * x; return Bv{ x - r * sinf(a) * tl * dir * -.5f, y + r * 1.15f * sinf(a), z + r * cosf(a) }; });
    }
    const Bv L = b3norm({ -.50f, .80f, .62f }), Lr = b3norm(b3cross({ 0, 1, 0 }, L)), Lu = b3cross(L, Lr); const float pit = .30f, cp = cosf(pit), sp = sinf(pit), cy = cosf(P.yaw), sy = sinf(P.yaw), cl = cosf(P.lean), sl = sinf(P.lean), ct = cosf(P.top), st = sinf(P.top), wide = 1 / sqrtf(P.sq), GY = -1.05f; const Bv V = { 0, sp, cp };
    auto place = [&](Bv p, int part, bool dir) {
        if (part == P3_TOP) { float y = p.y, z = dir ? p.z : p.z + .87f; p.y = y * ct + z * st; p.z = z * ct - y * st; if (!dir) { p.y += 1.06f; p.z -= .87f; } } else if (part >= P3_EYEL && !dir) { bool r = part == P3_EYER; if (P.duck > .5f) p = { p.x * .8f + (r ? .27f : -.27f) + P.dx, p.y * .62f + (r ? 1.13f : 1.10f), p.z * .8f + .42f }; else p = { p.x + (r ? .30f : -.29f), p.y + (r ? .33f : .25f), p.z + .77f }; }
        if (!dir) { p.x *= wide; p.z *= wide; p.y = (p.y + 1) * P.sq - 1; } float x = p.x * cy + p.z * sy, z = -p.x * sy + p.z * cy, y = p.y; if (!dir) y += 1; float x2 = x * cl + y * sl, y2 = -x * sl + y * cl; if (!dir) y2 -= 1; if (P.flip != 0) { const float cf = cosf(P.flip), sf = sinf(P.flip), y3 = y2 * cf + z * sf; z = z * cf - y2 * sf; y2 = y3; } return Bv{ x2, dir ? y2 : y2 + P.hop, z }; };
    auto scr = [&](Bv p, float* o) { float y = p.y * cp - p.z * sp, z = p.y * sp + p.z * cp, k = B3K * 7.5f / (7.5f - z); o[0] = B3OX + p.x * k; o[1] = B3OY - y * k; o[2] = z; };
    memset(B3A, 0, sizeof B3A); std::fill_n(B3Z, B3W * B3H, -1e9f); std::fill_n(B3L, B3S * B3S, -1e9f); for (auto& m : B3M) { m.wp.resize(m.p.size()); m.wn.resize(m.p.size()); for (size_t i = 0; i < m.p.size(); i++) { m.wp[i] = place(m.p[i], m.part, false); m.wn[i] = b3norm(place(m.n[i], m.part, true)); } }
    // what the lamp sees, and the shadow on the floor
    for (auto& m : B3M) if (m.mat != M3_LID) for (size_t i = 0; i < m.t.size(); i += 3) { float q[3][3], g[3][3]; for (int k = 0; k < 3; k++) { Bv p = m.wp[m.t[i + k]]; q[k][0] = (b3dot(p, Lr) / 2.4f * .5f + .5f) * B3S; q[k][1] = (b3dot(p, Lu) / 2.4f * .5f + .5f) * B3S; q[k][2] = b3dot(p, L); float h = (p.y - GY) / L.y; scr({ p.x - L.x * h, GY, p.z - L.z * h }, g[k]); } b3tri(q[0], q[1], q[2], B3S, B3S, [&](int x, int y, float a, float b, float c) { float z = a * q[0][2] + b * q[1][2] + c * q[2][2]; float& d = B3L[y * B3S + x]; if (z > d) d = z; }); b3tri(g[0], g[1], g[2], B3W, B3H, [&](int x, int y, float, float, float) { B3A[y * B3W + x] = 2; }); }
    const float cut = 1.15f - 2.0f * (1 - P.open); auto env = [](Bv r) { float az = atan2f(r.x, r.z), e = r.y > 0 ? .46f + .40f * r.y : .40f + .34f * r.y; auto g = [&](float m, float w) { float a = (az - m) / w; return expf(-a * a); }; return e + .66f * g(-.95f, .26f) + .40f * g(1.20f, .20f) - .20f * g(.20f, .40f) - .20f * g(1.8f, .30f) - .16f * g(-1.7f, .3f); };
    static const u32 R[] = { 0x080A10, 0x2C3440, 0x606C7C, 0x9AA6B4, 0xD2DAE2, 0xFFFFFF }; auto steel = [&](float v, int steps) { v = floorf(sat(v) * steps + .5f) / steps * 5; int k = std::min(4, (int)v); return mixu(R[k], R[k + 1], v - k); };
    for (auto& m : B3M) for (size_t i = 0; i < m.t.size(); i += 3) {
        const int A = m.t[i], B = m.t[i + 1], C = m.t[i + 2]; float q[3][3]; scr(m.wp[A], q[0]); scr(m.wp[B], q[1]); scr(m.wp[C], q[2]); b3tri(q[0], q[1], q[2], B3W, B3H, [&](int x, int y, float a, float b, float c) {
            float z = a * q[0][2] + b * q[1][2] + c * q[2][2]; const int at_ = y * B3W + x; if (z <= B3Z[at_]) return; auto mix3 = [&](const std::vector<Bv>& v) { return Bv{ a * v[A].x + b * v[B].x + c * v[C].x, a * v[A].y + b * v[B].y + c * v[C].y, a * v[A].z + b * v[B].z + c * v[C].z }; }; Bv o = {}; float ry = m.part == P3_EYER ? .375f : .35f; if (m.mat == M3_EYE || m.mat == M3_LID) { o = mix3(m.p); float g = m.mat == M3_LID ? 1.07f : 1; o = { o.x / (.265f * g), o.y / (ry * g), o.z / (.25f * g) }; if (m.mat == M3_LID && o.y + .25f * o.z < cut) return; }
            B3Z[at_] = z; B3A[at_] = 1; Bv n = b3norm(mix3(m.wn)), w = mix3(m.wp); if (b3dot(n, V) < 0) n = { -n.x, -n.y, -n.z }; float nl = b3dot(n, L), d = std::max(0.f, nl); int lx = (int)((b3dot(w, Lr) / 2.4f * .5f + .5f) * B3S), ly = (int)((b3dot(w, Lu) / 2.4f * .5f + .5f) * B3S); bool sh = nl < .02f || (lx >= 0 && ly >= 0 && lx < B3S && ly < B3S && B3L[ly * B3S + lx] > b3dot(w, L) + .10f); float nv = b3dot(n, V); Bv r = { 2 * nv * n.x - V.x, 2 * nv * n.y - V.y, 2 * nv * n.z - V.z }; float s = sh ? 0 : powf(std::max(0.f, b3dot(r, L)), 30); u32 col;
            switch (m.mat) {
            case M3_STEEL: col = steel((.24f + .42f * env(r) + (sh ? .06f : .30f * d)) * (sh ? .84f : 1) + .45f * s, 20); break; case M3_LID: col = steel(.34f + .08f * env(r) + (sh ? .05f : .34f * d) + .2f * s, 14); break;
            case M3_INSIDE: { float k = m.part == P3_TOP ? .30f : .06f + .34f * sat((w.y - .35f) / .8f); col = steel(k * (.5f + .7f * env(r)), 16); break; }
            case M3_BROW: { float k = floorf(sat(.05f + .10f * d + .55f * s) * 7 + .5f) / 7; col = mixu(0x040406, 0xC8D0DC, k); break; }
            default: { float k = floorf(sat(.30f + (sh ? 0 : .85f * d)) * 9 + .5f) / 9; col = mixu(0x66708C, 0xFFFFFF, k); float gz = P.gx, gh = P.gy, u = (o.x - gz) / .43f, v = (o.y - gh) / .40f; if (o.z > 0) { if (u * u + v * v < 1) col = u * .5f - v > .62f ? 0x30384C : 0x05060A; u = (o.x - gz + .17f) / .15f; v = (o.y - gh - .16f) / .12f; if (u * u + v * v < 1) col = 0xFFFFFF; } } }
            if (P.sick > 0 && (m.mat == M3_STEEL || m.mat == M3_LID)) {   // green in the face
                const u32 l = (col >> 16 & 255) * 3 + (col >> 8 & 255) * 5 + (col & 255) * 2, g = l / 10;
                col = mixu(col, g * 150 / 255 << 16 | std::min(255u, g * 235 / 255 + 8) << 8 | g * 88 / 255, P.sick * (m.mat == M3_LID ? .95f : .62f));
            }
            B3C[at_] = col; }); }
}
static void b3draw(int X, int Y, const B3Pose& want, double now) {   // a new picture 12 times a second, and only if something moved. It takes 7 ms, so a thread draws it and the mouse never waits for Binny
    static B3Pose last, job; static double t = -1e9; static u32 C[B3W * B3H]; static u8 A[B3W * B3H]; static std::mutex m; static std::condition_variable cv; static bool have = false, up = false;
    if (now - t > 80 || now < t) { B3Pose q = want; float* f = &q.top; for (size_t i = 0; i < sizeof q / sizeof(float); i++) f[i] = floorf(f[i] * 64 + .5f) / 64; if (t < -1e8 || memcmp(&q, &last, sizeof q)) { last = q;
            if (g_test && !g_timing) { b3render(q); memcpy(C, B3C, sizeof C); memcpy(A, B3A, sizeof A); } else { { std::lock_guard<std::mutex> l(m); job = q; have = true; } if (!up) { up = true; std::thread([] { for (;;) { B3Pose p; { std::unique_lock<std::mutex> l(m); cv.wait(l, [] { return have; }); have = false; p = job; } b3render(p); std::lock_guard<std::mutex> l(m); memcpy(C, B3C, sizeof C); memcpy(A, B3A, sizeof A); } }).detach(); } cv.notify_one(); } } t = now; }
    std::lock_guard<std::mutex> l(m); for (int j = 0; j < B3H; j++) for (int i = 0; i < B3W; i++) { u8 a = A[j * B3W + i]; int x = X - B3OX + i, y = Y - B3OY + 64 + j - 64; if (a == 1) dot1(x, y, C[j * B3W + i]); else if (a == 2 && ((x + y) & 1)) dot1(x, y, 0x10181C); }
}
