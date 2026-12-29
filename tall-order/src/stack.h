// stack.h - the pile of dishes, and nothing else. No drawing, no game.
//
// A general physics engine makes tall piles of loose things buzz and creep. Here every dish is still its own object with its own
// weight, size and grip, but the pile is solved as one system: dish k may rock on the dish under it, and it may slide on it.
//   Rocking: the contact can hold a moment of at most (weight above) x (radius of the patch where the two touch). Close to that the
//            dish stands on its edge, and past it the pile goes over unless somebody gets under it again.
//   Sliding: starts when the sideways push is more than grip x weight, and stays where it ends up, so a jolt leaves a crooked pile.
// The rocking is one linear system per step, solved implicitly, so a pile at rest is really at rest.
// A dish that has tipped or slid too far leaves the pile together with everything on it, and becomes a falling object (crash.h).
#pragma once
#include "base.h"

enum { D_PLATTER, D_PLATE, D_SIDE, D_BOWL, D_CUP, D_TUMBLER, D_SUNDAE, D_N };
struct DishDef { const char* name; float R, foot, top, rise, nest, h, com, m, mu, tough; };   // tough: how fast it may hit something, m/s
static const DishDef DISH[D_N] = {
    { "PLATTER",      0.175f, 0.120f, 0.150f, 0.032f, 0.030f, 0.040f, 0.014f, 1.00f, 0.46f, 2.2f },
    { "DINNER PLATE", 0.135f, 0.090f, 0.115f, 0.028f, 0.025f, 0.034f, 0.012f, 0.62f, 0.46f, 2.2f },
    { "SIDE PLATE",   0.098f, 0.062f, 0.082f, 0.022f, 0.019f, 0.026f, 0.010f, 0.30f, 0.46f, 2.5f },
    { "SOUP BOWL",    0.086f, 0.055f, 0.078f, 0.056f, 0.026f, 0.058f, 0.024f, 0.40f, 0.46f, 3.2f },
    { "COFFEE CUP",   0.058f, 0.046f, 0.054f, 0.070f, 0.058f, 0.070f, 0.032f, 0.32f, 0.46f, 3.4f },
    { "TUMBLER",      0.047f, 0.042f, 0.045f, 0.096f, 0.034f, 0.096f, 0.040f, 0.22f, 0.44f, 1.8f },
    { "SUNDAE GLASS", 0.058f, 0.050f, 0.055f, 0.125f, 0.125f, 0.125f, 0.050f, 0.36f, 0.44f, 1.8f },
};
// The pile lives a little slower than the room, or nobody could react in time: PULL is the gravity in it, and the arm passes on
// only SOAK of what the legs do. Once something stands on its edge the pile (not the hand) drops to SLOWEST speed: the long, awful
// lean in which it can still be saved.
static float SLOWEST = 0.28f;
static float PULL = 5.0f, SOAK = 0.46f; static const float GRAV = 9.81f;

struct Item { int kind = 0; u32 tint = ~0u; int food = 0; float yaw = 0; float s[2] = {}, sv[2] = {}, f[2] = {}, w[2] = {}, fr[2] = {}; float strain = 0; };

struct Stack {
    static const int MAXN = 64; std::vector<Item> it; float tilt[2] = {}, tiltV[2] = {};   // the tray
    float danger = 0, dot2[2] = {}, clat = 0, stiff = 1, damp = 0.35f, slow = 1; int weak = 0;       // for the dial, the sound and the people

    int n() const { return (int)it.size(); }
    float upOf(int k) const { const DishDef& d = DISH[it[k].kind]; bool same = k + 1 < n() && it[k + 1].kind == it[k].kind; return (same && !it[k].food ? d.nest : d.rise) + (it[k].food && it[k].kind <= D_SIDE ? 0.014f : 0); }
    float height() const { float h = 0; for (int k = 0; k < n(); k++) h += k + 1 < n() ? upOf(k) : DISH[it[k].kind].h; return h; }
    float mass() const { float m = 0; for (const Item& i : it) m += DISH[i.kind].m; return m; }
    float grip(int k) const { const DishDef& d = DISH[it[k].kind]; if (!k) return 0.55f; const Item& u = it[k - 1]; if (u.food && u.kind <= D_SIDE) return 0.27f; return u.kind == it[k].kind ? d.mu * (it[k].kind >= D_BOWL && it[k].kind <= D_TUMBLER ? 2.4f : 1.15f) : tmin(d.mu, DISH[u.kind].mu); }
    // how far from its own middle dish k is held up, toward (dx, dz)
    float support(int k, float dx, float dz) const {
        const DishDef& d = DISH[it[k].kind]; if (!k) return tmin(d.foot, 0.20f - (it[0].s[0] * dx + it[0].s[1] * dz)); const Item& u = it[k - 1]; bool same = u.kind == it[k].kind && !u.food; float foot = same && u.kind >= D_BOWL ? d.R * 0.8f : d.foot, top = DISH[u.kind].top * (u.food ? 0.8f : 1.0f);
        return tmin(foot, top - (it[k].s[0] * dx + it[k].s[1] * dz));
    }
    void add(const Item& a) { Item i = a; int k = n(); for (int q = 0; q < 2; q++) { i.f[q] = k ? it[k - 1].f[q] : 0; i.w[q] = k ? it[k - 1].w[q] : 0; i.sv[q] = i.fr[q] = 0; } it.push_back(i); }
    void clear() { it.clear(); danger = clat = dot2[0] = dot2[1] = 0; }
    static M34 frameOf(vec3 p, float fx, float fz, float yaw) { vec3 y = norm(V(sinf(fx), cosf(fx) * cosf(fz), sinf(fz))), x = norm(cross(y, V(-sinf(yaw), 0, cosf(yaw)))); M34 m; m.y = y; m.x = x; m.z = cross(x, y); m.t = p; return m; }
    // where every dish is, for a tray surface whose middle is at p; the last one is the spot the next dish goes
    void frames(vec3 p, std::vector<M34>& o) const {
        o.clear(); M34 b = frameOf(p, tilt[0], tilt[1], 0); for (int k = 0; k <= n(); k++) { if (k == n()) { b.t = p; o.push_back(b); break; } const Item& i = it[k]; vec3 y = b.y; p = p + V(i.s[0], -(i.s[0] * y.x + i.s[1] * y.z) / tmax(0.3f, y.y), i.s[1]); b = frameOf(p, i.f[0] + tilt[0], i.f[1] + tilt[1], i.yaw); o.push_back(b); p = p + b.y * upOf(k); }
    }
    // mean lean of the whole pile against the vertical, and how fast it changes
    void lean(float* L, float* Ld) const { float x[2] = {}, v[2] = {}, h = 0, sm = 0, sx[2] = {}, sv[2] = {}, sh = 0; for (int k = 0; k < n(); k++) { const DishDef& d = DISH[it[k].kind]; for (int q = 0; q < 2; q++) { x[q] += it[k].s[q]; sx[q] += d.m * (x[q] + d.com * it[k].f[q]); sv[q] += d.m * (v[q] + d.com * it[k].w[q]); x[q] += upOf(k) * it[k].f[q]; v[q] += upOf(k) * it[k].w[q]; } sh += d.m * (h + d.com); h += upOf(k); sm += d.m; } for (int q = 0; q < 2; q++) { L[q] = sh > 1e-5f ? sx[q] / sh : 0; Ld[q] = sh > 1e-5f ? sv[q] / sh : 0; } }

    // ax, az: how the hand is accelerating; ay: up and down. Returns the lowest dish that can't be held any more, or -1.
    int step(float dt, float ax, float az, float ay) {
        int N = tmin(n(), (int)MAXN); if (!N) { danger = clat = dot2[0] = dot2[1] = 0; slow = 1; return -1; } const float real = dt; dt *= slow;
        static float A[MAXN][MAXN], up[MAXN], c[MAXN], Q[MAXN], W[MAXN + 1], b[2][MAXN], kk[MAXN], e[MAXN], x[MAXN]; const float g = tmax(PULL * 0.5f, PULL + ay * SOAK), acc[2] = { ax - g * tilt[0], az - g * tilt[1] }; const float d0 = 0.0045f / stiff, tau = 0.020f; int fail = -1;
        W[N] = 0; for (int k = N - 1; k >= 0; k--) { const DishDef& d = DISH[it[k].kind]; up[k] = upOf(k); c[k] = d.com; W[k] = W[k + 1] + d.m; Q[k] = d.m * c[k] + W[k + 1] * up[k]; }
        auto Mk = [&](int k, int j) { if (k > j) std::swap(k, j); const DishDef& d = DISH[it[k].kind]; return k == j ? d.m * c[k] * c[k] + W[k + 1] * up[k] * up[k] + d.m * d.R * d.R * 0.27f : up[k] * Q[j]; };
        float md = 1 + dt * damp; danger = 0; float cl = 0;
        for (int q = 0; q < 2; q++) for (int k = 0; k < N; k++) { float s = 0; for (int j = 0; j < N; j++) s += Mk(k, j) * it[j].w[q]; b[q][k] = s + dt * (g * Q[k] * sinf(it[k].f[q]) - acc[q] * Q[k] + (k + 1 < N ? g * W[k + 1] * it[k + 1].s[q] : 0)); }
        for (int k = 0; k < N; k++) for (int j = k; j < N; j++) A[j][k] = Mk(k, j) * md; for (int k = 0; k < N; k++) A[k][k] -= dt * dt * g * Q[k];
        for (int k = 0; k < N; k++) {
            float dx = it[k].f[0] - (k ? it[k - 1].f[0] : 0), dz = it[k].f[1] - (k ? it[k - 1].f[1] : 0), m = sqrtf(dx * dx + dz * dz), ux = m > 1e-7f ? dx / m : 1, uz = m > 1e-7f ? dz / m : 0, rs = support(k, ux, uz);
            float sm = sqrtf(it[k].s[0] * it[k].s[0] + it[k].s[1] * it[k].s[1]); if (fail < 0 && (m > 0.45f || it[k].f[0] * it[k].f[0] + it[k].f[1] * it[k].f[1] > 0.9f || (sm > 0.02f && support(k, it[k].s[0] / sm, it[k].s[1] / sm) < 0.006f))) fail = k;
            rs = tmax(rs, 0.004f); float mm = W[k] * g * rs, th = tanhf(m / d0); kk[k] = m > 1e-6f ? mm * th / m : mm / d0; e[k] = dt * kk[k] * tau + dt * dt * kk[k]; it[k].strain = th; if (th > danger) { danger = th; weak = k; dot2[0] = ux * th; dot2[1] = uz * th; }
            A[k][k] += e[k]; if (k) { A[k - 1][k - 1] += e[k]; A[k][k - 1] -= e[k]; } const float D[2] = { dx, dz }; for (int q = 0; q < 2; q++) { b[q][k] -= dt * kk[k] * D[q]; if (k) b[q][k - 1] += dt * kk[k] * D[q]; float pw = k ? it[k - 1].w[q] : 0; cl += fabsf(it[k].w[q] - pw) * 0.5f + fabsf(it[k].sv[q]) * 2; }
        }
        clat += (cl / sqrtf((float)N) - clat) * tmin(1.0f, real * 30); slow += (lerpf(1, SLOWEST, smooth(0.78f, 0.96f, danger)) - slow) * tmin(1.0f, real * 14);
        for (int j = 0; j < N; j++) { float s = A[j][j]; for (int k = 0; k < j; k++) s -= A[j][k] * A[j][k]; s = sqrtf(tmax(s, 1e-9f)); A[j][j] = s; for (int i = j + 1; i < N; i++) { float t = A[i][j]; for (int k = 0; k < j; k++) t -= A[i][k] * A[j][k]; A[i][j] = t / s; } }
        for (int q = 0; q < 2; q++) {
            for (int i = 0; i < N; i++) { float s = b[q][i]; for (int k = 0; k < i; k++) s -= A[i][k] * x[k]; x[i] = s / A[i][i]; } for (int i = N - 1; i >= 0; i--) { float s = x[i]; for (int k = i + 1; k < N; k++) s -= A[k][i] * x[k]; x[i] = s / A[i][i]; }
            float run = acc[q], ma[MAXN]; for (int k = 0; k < N; k++) { x[k] = clampf(x[k], -12, 12); float al = (x[k] - it[k].w[q]) / dt; ma[k] = DISH[it[k].kind].m * (run + c[k] * al); run += up[k] * al; it[k].w[q] = x[k]; it[k].f[q] += x[k] * dt; }
            float S = 0; for (int k = N - 1; k >= 0; k--) { S += ma[k]; float r = S / (W[k] * g) - (k ? it[k - 1].f[q] : 0); it[k].fr[q] += (r - it[k].fr[q]) * tmin(1.0f, dt / 0.014f); }
        }
        for (int k = 0; k < N; k++) {
            Item& i = it[k]; float mu = grip(k), v = sqrtf(i.sv[0] * i.sv[0] + i.sv[1] * i.sv[1]), f = sqrtf(i.fr[0] * i.fr[0] + i.fr[1] * i.fr[1]); if (v < 0.002f && f <= mu) { i.sv[0] = i.sv[1] = 0; continue; }
            float ux, uz; if (v < 0.002f) { ux = -i.fr[0] / f; uz = -i.fr[1] / f; } else { ux = i.sv[0] / v; uz = i.sv[1] / v; } float nx = i.sv[0] + (-mu * ux - i.fr[0]) * g * dt, nz = i.sv[1] + (-mu * uz - i.fr[1]) * g * dt; if (nx * ux + nz * uz <= 0) nx = nz = 0; i.sv[0] = nx; i.sv[1] = nz; i.s[0] += nx * dt; i.s[1] += nz * dt;
        }
        return fail;
    }
};

// ---- the waiter's legs and arm, shared by the game and the tests
struct Carrier {
    static constexpr float WALK = 1.75f, HURRY = 2.9f, SHUFFLE = 0.55f, GO = 2.0f, STOP = 1.6f; float p[2] = {}, v[2] = {}, h[2] = {}, hv[2] = {}, a[2] = {}, ay = 0, ph = 0, load = 0;   // load: height of the pile; a tall one makes for careful feet
    void place(float x, float z) { p[0] = h[0] = x; p[1] = h[1] = z; v[0] = v[1] = hv[0] = hv[1] = a[0] = a[1] = ay = 0; }
    // want: speed to reach; ox, oz: where the hand is, seen from the feet
    void step(float dt, float wx, float wz, float ox, float oz) {
        float dx = wx - v[0], dz = wz - v[1], l = sqrtf(dx * dx + dz * dz), r = (wx * wx + wz * wz < v[0] * v[0] + v[1] * v[1] ? STOP * (v[0] * v[0] + v[1] * v[1] > WALK * WALK * 1.1f ? 1.45f : 1) : GO * (wx * wx + wz * wz > WALK * WALK * 1.1f ? 1.6f : 1)) / (1 + 1.1f * load) * dt; if (l > r) { dx *= r / l; dz *= r / l; } v[0] += dx; v[1] += dz; p[0] += v[0] * dt; p[1] += v[1] * dt;
        float sp = sqrtf(v[0] * v[0] + v[1] * v[1]); ph += dt * (sp > 0.05f ? 1.1f + sp * 1.0f : 0) * PI; float bob = tmin(1.4f, sp / WALK), tx = p[0] + ox, tz = p[1] + oz; const float w = 9, T[2] = { tx, tz };
        for (int q = 0; q < 2; q++) { a[q] = clampf(w * w * (T[q] - h[q]) + 2 * w * (v[q] - hv[q]), -8, 8); hv[q] += a[q] * dt; h[q] += hv[q] * dt; }
        if (sp > 0.05f) { float sx = -v[1] / sp, sz = v[0] / sp, k = 0.16f * bob * sinf(ph); a[0] += sx * k; a[1] += sz * k; } ay = 0.5f * bob * bob * sinf(ph * 2);
    }
};
// The tray follows the wrist. The pile's own leans are measured from the tray, so a tilt acts as gravity pulling toward the low side;
// the whip a real tray would give when it is turned fast is left out (an earlier version had it, and every correction made things worse).
static void trayFollow(Stack& s, const float* want, float dt) { const float w = 14; for (int q = 0; q < 2; q++) { float a = w * w * (want[q] - s.tilt[q]) - 2 * w * s.tiltV[q]; s.tiltV[q] += a * dt; s.tilt[q] += s.tiltV[q] * dt; } }
static float SKP = 0.8f, SKD = 0.06f, SFF = 1, SRL = 2.0f, SDI = 0.15f;
// somebody who knows what they are doing: leans the tray into the push, and against the way the pile is going, with slow human eyes
struct Wrist {
    float hist[2][64] = {}; int hp = 0; float out[2] = {}; float kp = 1.1f, kd = 0.42f, ff = 1, rl = 2.0f, dial = SDI, lim = 0.34f; int delay = 26;   // steps of 1/240 s
    void step(const Stack& s, const float* acc, float dt) { float L[2], D[2]; s.lean(L, D); for (int q = 0; q < 2; q++) { float g = acc[q] / PULL * ff; hist[q][hp & 63] = (-kp * L[q] - kd * D[q] * s.slow) * (1 + dial * smooth(0.6f, 1.0f, s.danger)); float t = clampf(g + hist[q][(hp - delay) & 63], -lim, lim); out[q] = approach(out[q], t, rl * dt); } hp++; }
};
static Item randomDish(Rng& r) { static const int B[20] = { 0, 0, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 4, 4, 5, 5, 6 }; Item i; i.kind = B[r.i(20)]; i.yaw = r.f(0, 6.28f); i.food = i.kind <= D_SIDE && r.f() < 0.22f ? 1 + r.i(3) : 0; for (float& s : i.s) s = r.f(-0.006f, 0.006f); return i; }
// what a sensible person would do: big ones first, sorted within a table's worth
static void sensiblePile(Stack& s, int n, Rng& r) { s.clear(); while (s.n() < n) { std::vector<Item> t; for (int k = 0; k < tmin(8, n - s.n()); k++) t.push_back(randomDish(r)); std::sort(t.begin(), t.end(), [](const Item& a, const Item& b) { return a.kind < b.kind; }); for (Item& i : t) s.add(i); } }
static void sortedPile(Stack& s, int n, Rng& r) { std::vector<Item> t; for (int k = 0; k < n; k++) { Item i = randomDish(r); i.food = 0; t.push_back(i); } std::sort(t.begin(), t.end(), [](const Item& a, const Item& b) { return a.kind < b.kind; }); s.clear(); for (Item& i : t) s.add(i); }

// carries a pile through a room-sized route with two corners, a sudden stop and a bump. Returns how many are left; peak danger in *pk.
static int carryRun(Stack& s, bool skilled, float speed, bool bump, float* pk = 0) {
    Carrier c; c.place(0, 0); c.h[0] = 0.38f; c.h[1] = -0.28f; Wrist w; w.kp = SKP; w.kd = SKD; w.ff = SFF; w.rl = SRL; const float dt = 1 / 240.0f; const float WP[5][2] = { {0, -4}, {3.4f, -4}, {3.4f, 0}, {3.4f, -3}, {0, -3} }; int k = 0, wait = 0; float mx = 0, zero[2] = {}; bool bumped = false;
    for (int i = 0; i < 240 * 60 && k < 5; i++) {
        float dx = WP[k][0] - c.p[0], dz = WP[k][1] - c.p[1], l = sqrtf(dx * dx + dz * dz), sp = tmin(speed, sqrtf(2 * 0.8f * Carrier::STOP / (1 + 1.1f * c.load) * l)); c.load = s.height(); if (wait) sp = 0; if (l < 0.12f && !wait) wait = 90; if (wait && !--wait) k++; float q = l > 1e-4f ? sp / l : 0; if (bump && k == 2 && l < 2 && !bumped) { bumped = true; c.v[1] *= 0.35f; c.v[0] += 0.5f; }
        c.step(dt, dx * q, dz * q, 0.38f, -0.28f); float ac[2] = { c.a[0] * SOAK, c.a[1] * SOAK }; if (skilled) w.step(s, ac, dt); trayFollow(s, skilled ? w.out : zero, dt); int f = s.step(dt, ac[0], ac[1], c.ay); mx = tmax(mx, s.danger); if (f >= 0) s.it.resize(f); if (!s.n()) break;
    }
    if (pk) *pk = mx; return s.n();
}
