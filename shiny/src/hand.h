// hand.h - a hand to do nails on. It is sculpted as a distance field (bones with flesh around them, webs, folds of skin round every nail)
// and turned into triangles once for each way it can be held. Everything is in cm: x to the right, y up, the fingers toward -z.
// This is a right hand, seen from above, so the thumb is on the left. The left hand is the same one in a mirror.
#pragma once
#include "relief.h"
#include <thread>

enum { K_NAIL = 33, K_HAND = 34 };   // two more kinds of surface for world.frag
static const float HS = .42f;        // how big a cm is on the bench
struct Finger { vec3 a[4]; float r[4]; vec3 s, n, t, O; float hw, bed; };   // a: the joints and the middle of the tip. s, n, t, O: the frame of the nail, its origin in the middle of the cuticle. hw, bed: half the width and the length of the nail
enum { HP_FLAT, HP_FAN, HP_CLOSE, HP_ARCH, HP_CLAW, NHP }; static const char* HP_NAME[NHP] = { "Relaxed", "Spread wide", "Fingers together", "Arched", "Claws out" };
static Finger HF[5];                 // 0 thumb, 1 index, 2 middle, 3 ring, 4 little finger
static struct { vec3 a, b; float ra, rb; } g_palm[24]; static int g_npalm;

static float coneD(vec3 p, vec3 a, vec3 b, float ra, float rb) { const vec3 d = b - a, q = p - a; const float h = clampf(dot(q, d) / tmax(dot(d, d), 1e-6f), 0, 1); return len(q - d * h) - (ra + (rb - ra) * h); }
static float smn(float a, float b, float k) { const float h = clampf(.5f + .5f * (b - a) / k, 0, 1); return b + (a - b) * h - k * h * (1 - h); }
static float cuticleZ(const Finger& f, float x) { const float u = x / f.hw; return .24f * f.bed * u * u; }   // the cuticle runs back in the middle
static float plateY(const Finger& f, float x, float z) { const float R = f.hw * 1.36f, q = tmin(fabsf(x), R * .97f); return -(.07f * z + .03f * z * z) - (R - sqrtf(R * R - q * q)); }

static void poseHand(int pose) {
    static const vec3 K[5] = { { -4.35f, 1.62f, 3.3f }, { -2.80f, 2.15f, 0 }, { -.88f, 2.30f, -.35f }, { 1.02f, 2.15f, -.05f }, { 2.75f, 1.80f, .85f } };
    static const float L[5][3] = { { 0, 3.25f, 2.05f }, { 4.3f, 2.65f, 1.80f }, { 4.75f, 3.05f, 1.88f }, { 4.4f, 2.85f, 1.82f }, { 3.45f, 2.05f, 1.55f } }, RD[5][4] = { { 1.12f, 1.0f, .93f, .80f }, { .98f, .87f, .77f, .665f }, { 1.0f, .90f, .79f, .685f }, { .95f, .84f, .74f, .64f }, { .82f, .73f, .645f, .555f } };
    static const float HW[5] = { .70f, .53f, .56f, .525f, .43f }, BED[5] = { 1.45f, 1.22f, 1.28f, 1.22f, 1.00f };
    static const float YAW[NHP][5] = { { -.66f, -.12f, -.02f, .09f, .24f }, { -1.02f, -.30f, -.06f, .20f, .50f }, { -.36f, -.005f, .0f, .0f, -.005f }, { -.60f, -.10f, -.02f, .07f, .20f }, { -.72f, -.20f, -.05f, .12f, .32f } };
    static const float BEND[NHP][2] = { { .13f, .10f }, { .07f, .05f }, { .10f, .08f }, { .50f, .34f }, { .92f, .55f } };   // how far the middle and the last joint bend down
    auto dirOf = [](float yaw, float pitch) { return V(sinf(yaw) * cosf(pitch), -sinf(pitch), -cosf(yaw) * cosf(pitch)); };
    for (int i = 0; i < 5; i++) {
        Finger& f = HF[i]; const float yaw = YAW[pose][i]; f.hw = HW[i]; f.bed = BED[i]; for (int k = 0; k < 4; k++) f.r[k] = RD[i][k]; float roll = 0;
        if (i == 0) { const float cl = pose == HP_CLAW ? .26f : pose == HP_ARCH ? .14f : .04f; f.a[0] = V(-2.0f, 1.55f, 7.1f); f.a[1] = K[0] + (pose == HP_CLOSE ? V(.45f, 0, -.25f) : pose == HP_FAN ? V(-.35f, 0, .25f) : V(0, 0, 0)); f.a[2] = f.a[1] + dirOf(yaw, .04f + cl) * L[0][1]; f.a[3] = f.a[2] + dirOf(yaw + .20f, .10f + cl) * L[0][2]; roll = -.42f; }
        else { float lo = -1.2f, hi = .7f; for (int it = 0; it < 24; it++) { const float p = (lo + hi) / 2, b = BEND[pose][0], e = BEND[pose][1]; f.a[0] = K[i]; f.a[1] = f.a[0] + dirOf(yaw, p) * L[i][0]; f.a[2] = f.a[1] + dirOf(yaw, p + b) * L[i][1]; f.a[3] = f.a[2] + dirOf(yaw, p + b + e) * L[i][2]; if (f.a[3].y > f.r[3] + .02f) lo = p; else hi = p; } roll = (i - 2.4f) * .05f; }   // the knuckle gives until the tip of the finger rests on the cushion
        f.t = norm(f.a[3] - f.a[2]); const vec3 up = norm(V(0, 1, 0) - f.t * f.t.y), sd = cross(up, f.t); f.n = up * cosf(roll) + sd * sinf(roll) * -1.f; f.s = cross(f.n, f.t) * -1.f; if (f.s.x < 0) f.s = f.s * -1.f;
        const float all = len(f.a[3] - f.a[2]) + f.r[3], zc = all - f.bed - .10f, h = clampf(zc / len(f.a[3] - f.a[2]), 0, 1); f.O = f.a[2] + f.t * zc + f.n * (lerpf(f.r[2], f.r[3], h) - .055f);
    }
    int n = 0; auto put = [&](vec3 a, vec3 b, float ra, float rb) { g_palm[n].a = a; g_palm[n].b = b; g_palm[n].ra = ra; g_palm[n++].rb = rb; };
    static const vec3 W[4] = { { -1.75f, 2.0f, 8.3f }, { -.60f, 2.12f, 8.4f }, { .60f, 2.08f, 8.4f }, { 1.75f, 1.9f, 8.3f } }; for (int i = 0; i < 4; i++) put(W[i], K[i + 1] + V(0, -.14f, .12f), 1.05f, i == 3 ? .90f : 1.02f);
    put(V(-1.7f, 1.55f, 7.9f), HF[0].a[1], 1.35f, 1.10f); put(V(-3.2f, 1.45f, 5.0f), V(-2.75f, 1.65f, 1.9f), 1.0f, .85f); put(V(2.2f, 1.45f, 7.7f), V(3.0f, 1.45f, 2.4f), 1.25f, 1.05f); put(V(-.6f, 1.5f, 7.2f), V(.2f, 1.4f, 2.4f), 1.3f, 1.2f);
    put(V(-1.25f, 2.0f, 8.2f), V(-1.75f, 2.3f, 23), 1.45f, 2.2f); put(V(1.25f, 1.95f, 8.2f), V(1.75f, 2.3f, 23), 1.40f, 2.2f); put(V(0, 2.0f, 8.0f), V(0, 2.4f, 23), 1.42f, 2.35f);
    for (int i = 1; i < 4; i++) { const Finger &f = HF[i], &g = HF[i + 1]; const vec3 k = (f.a[0] + g.a[0]) * .5f; put(k + V(0, -.28f, .4f), (f.a[0] + (f.a[1] - f.a[0]) * .30f + g.a[0] + (g.a[1] - g.a[0]) * .30f) * .5f + V(0, -.35f, 0), .72f, .42f); }   // the webs
    { const vec3 a = HF[0].a[1], b = HF[1].a[0]; put(a * .55f + b * .45f + V(.3f, -.2f, .9f), a * .30f + b * .70f + V(.1f, -.25f, .5f), .75f, .7f); }
    g_npalm = n;
}
static float fingerD(int i, vec3 p, float* fold = 0) {
    const Finger& f = HF[i]; float d = coneD(p, f.a[2], f.a[3], f.r[2], f.r[3]); d = smn(d, coneD(p, f.a[1], f.a[2], f.r[1] * .97f, f.r[2] * .985f), .16f); if (i) d = smn(d, coneD(p, f.a[0], f.a[1], f.r[0], f.r[1]), .16f); if (fold) *fold = 0;
    const vec3 q = p - f.O; const float z = dot(q, f.t); if (z < -.7f || d > 1) return d; const float x = dot(q, f.s), y = dot(q, f.n); if (y < -.9f) return d; const float side = fabsf(x) - f.hw * .965f, back = cuticleZ(f, x) - z, foot = side > 0 && back > 0 ? sqrtf(side * side + back * back) : tmax(side, back);
    const float ridge = expf(-(foot - .035f) * (foot - .035f) / .0060f) * smooth(f.bed * 1.02f, f.bed * .55f, z) * smooth(-.62f, -.30f, y); d -= .052f * ridge * (side > back ? .75f : 1.f); if (fold) *fold = ridge;
    const float floor_ = plateY(f, x, z) - .035f, hole = tmax(foot, floor_ - y); return -smn(-d, hole, .060f);   // the skin makes room for the nail, and stands up a little around it
}
static float palmD(vec3 p) { float d = 9; for (int i = 0; i < g_npalm; i++) { const float e = coneD(p, g_palm[i].a, g_palm[i].b, g_palm[i].ra, g_palm[i].rb); d = i ? smn(d, e, .62f) : e; } return d; }
static float handD(vec3 p, int* who = 0) { const float m = palmD(p); float d = 9; for (int i = 0; i < 5; i++) { const float e = smn(fingerD(i, p), m, i ? .50f : .8f); if (e < d && who) *who = i; d = smn(d, e, .10f); } return d; }

// a surface from a field: one point in every little cube the surface passes through, and a face across every edge it cuts
template<class Fn> static void split(int n, Fn f) { std::thread t[6]; for (int k = 0; k < 6; k++) t[k] = std::thread([=]() { f((int)((long long)n * k / 6), (int)((long long)n * (k + 1) / 6)); }); for (auto& x : t) x.join(); }
template<class Fn> static void nets(const Fn& f, vec3 lo, vec3 hi, float c, std::vector<vec3>& P, std::vector<int>& Q) {
    const int B = 8, nx = ((int)((hi.x - lo.x) / c) / B + 1) * B + 1, ny = ((int)((hi.y - lo.y) / c) / B + 1) * B + 1, nz = ((int)((hi.z - lo.z) / c) / B + 1) * B + 1; std::vector<float> v((size_t)nx * ny * nz, 1.f); auto at = [&](int x, int y, int z) { return ((size_t)z * ny + y) * nx + x; }; auto pos = [&](float x, float y, float z) { return V(lo.x + x * c, lo.y + y * c, lo.z + z * c); };
    split((nz + B - 1) / B, [&](int k0, int k1) { for (int bz = k0 * B; bz < k1 * B; bz += B) for (int by = 0; by < ny; by += B) for (int bx = 0; bx < nx; bx += B) { const float m = f(pos(bx + B * .5f, by + B * .5f, bz + B * .5f)); const bool far2 = fabsf(m) > c * B * .87f * 1.25f + .08f; for (int z = bz; z < tmin(bz + B, nz); z++) for (int y = by; y < tmin(by + B, ny); y++) for (int x = bx; x < tmin(bx + B, nx); x++) v[at(x, y, z)] = far2 ? m : f(pos((float)x, (float)y, (float)z)); } });
    std::vector<int> id((size_t)nx * ny * nz, -1);
    for (int z = 0; z + 1 < nz; z++) for (int y = 0; y + 1 < ny; y++) for (int x = 0; x + 1 < nx; x++) { float e[8]; int in = 0; for (int k = 0; k < 8; k++) { e[k] = v[at(x + (k & 1), y + (k >> 1 & 1), z + (k >> 2))]; in += e[k] < 0; } if (!in || in == 8) continue; vec3 s = V(0, 0, 0); int n = 0; for (int a = 0; a < 8; a++) for (int ax = 1; ax < 8; ax <<= 1) { if (a & ax) continue; const int b = a | ax; if ((e[a] < 0) == (e[b] < 0)) continue; const float t = e[a] / (e[a] - e[b]); s += V((a & 1) + (ax == 1 ? t : 0), (a >> 1 & 1) + (ax == 2 ? t : 0), (a >> 2) + (ax == 4 ? t : 0)); n++; } id[at(x, y, z)] = (int)P.size(); P.push_back(pos(x + s.x / n, y + s.y / n, z + s.z / n)); }
    for (int z = 1; z + 1 < nz; z++) for (int y = 1; y + 1 < ny; y++) for (int x = 1; x + 1 < nx; x++) { const bool a = v[at(x, y, z)] < 0; auto q = [&](int i, int j, int k, int l) { if (i < 0 || j < 0 || k < 0 || l < 0) return; Q.push_back(i); Q.push_back(j); Q.push_back(k); Q.push_back(l); };
        if (a != (v[at(x + 1, y, z)] < 0)) q(id[at(x, y - 1, z - 1)], id[at(x, y, z - 1)], id[at(x, y, z)], id[at(x, y - 1, z)]); if (a != (v[at(x, y + 1, z)] < 0)) q(id[at(x - 1, y, z - 1)], id[at(x, y, z - 1)], id[at(x, y, z)], id[at(x - 1, y, z)]); if (a != (v[at(x, y, z + 1)] < 0)) q(id[at(x - 1, y - 1, z)], id[at(x, y - 1, z)], id[at(x, y, z)], id[at(x - 1, y, z)]); }
}
struct HandMesh { std::vector<Vtx> v; int pose = -1; }; static HandMesh g_hand;   // colors are how much redder (r) and paler (g) than the rest the skin is there: the tone itself is put on when it is drawn
static void meshHand(int pose) {
    if (g_hand.pose == pose) return; g_hand.pose = pose; poseHand(pose); g_hand.v.clear();
    auto emit = [&](const std::vector<vec3>& P, const std::vector<int>& Q, int only) {
        std::vector<Vtx> o(P.size()); std::vector<char> use(P.size(), 1); std::vector<char> need(P.size(), 0); for (int i : Q) need[i] = 1;
        split((int)P.size(), [&](int i0, int i1) { for (int i = i0; i < i1; i++) { if (!need[i]) continue; const float e = .012f; auto grad = [&](vec3 p) { return norm(V(handD(p + V(e, 0, 0)) - handD(p - V(e, 0, 0)), handD(p + V(0, e, 0)) - handD(p - V(0, e, 0)), handD(p + V(0, 0, e)) - handD(p - V(0, 0, e)))); };
            vec3 p = P[i]; int who = 0; for (int it = 0; it < 2; it++) p = p - grad(p) * clampf(handD(p), -.04f, .04f); handD(p, &who); if (only >= 0 && who != only) { use[i] = 0; continue; }   // each point is moved right onto the skin
            const vec3 n = grad(p); const Finger& f = HF[who]; const float pl = palmD(p); float fold = 0; const float own = fingerD(who, p, &fold); (void)own;
            float red = 0, pale = 0, along = 0, wr = 0; const float t2 = dot(p - f.a[2], f.t), dl = len(f.a[3] - f.a[2]); const vec3 m1 = norm(f.a[2] - f.a[1]); const float t1 = dot(p - f.a[1], m1); const float up = dot(n, f.n);
            { const float c = expf(-t2 * t2 / .045f), b = expf(-t1 * t1 / .16f) * (who ? 1.f : .5f), top = smooth(-.15f, .55f, up); if (c > b) { along = t2; wr = c * .55f * top; } else { along = t1; wr = b * top; } red += .55f * b * top + .35f * c * top; }
            red += .50f * smooth(dl * .55f, dl + f.r[3], t2) + .75f * fold; if (up < -.1f) red += .25f; if (pl < .12f && who == 0) red += .1f; const float k = expf(-dot(p - f.a[0], p - f.a[0]) / 1.3f) * smooth(.2f, .8f, n.y); if (who) red += .45f * k; pale = smooth(.02f, .15f, plateY(f, dot(p - f.O, f.s), dot(p - f.O, f.t)) - dot(p - f.O, f.n)) * 0;
            Vtx q = MB::raw(p, n, V(0, 0, 0), .5f, 0, 0, K_HAND, along, wr); q.c[0] = MB::un(red * .8f); q.c[1] = MB::un(pale); q.c[2] = (u8)who; o[i] = q; } });
        for (size_t q = 0; q + 3 < Q.size(); q += 4) { const int* k = &Q[q]; if (!use[k[0]] || !use[k[1]] || !use[k[2]] || !use[k[3]]) continue; const vec3 m = (P[k[0]] + P[k[2]]) * .5f; const Finger& f = HF[only >= 0 ? only : o[k[0]].c[2]]; const float t = dot(m - f.a[2], f.t); if (only >= 0 ? t < .22f : t > .48f && fingerD(o[k[0]].c[2], m) < .1f) continue; for (int c : { 0, 1, 2, 0, 2, 3 }) g_hand.v.push_back(o[k[c]]); } };   // the last joint of every finger is made of much smaller faces, and overlaps the rest a little so no gap can show
    std::vector<vec3> P; std::vector<int> Q; auto all = [](vec3 p) { return handD(p); }; vec3 lo = V(-5, -.6f, -2), hi = V(5.2f, 5.6f, 22.4f); for (const Finger& f : HF) for (int k = 0; k < 4; k++) { lo = V(tmin(lo.x, f.a[k].x - 1.4f), lo.y, tmin(lo.z, f.a[k].z - 1.4f)); hi = V(tmax(hi.x, f.a[k].x + 1.4f), tmax(hi.y, f.a[k].y + 1.4f), hi.z); } nets(all, lo, hi, .13f, P, Q); emit(P, Q, -1);
    for (int i = 0; i < 5; i++) { P.clear(); Q.clear(); const Finger& f = HF[i]; const vec3 a = f.a[2] + f.t * .15f, b = f.a[3]; const float r = f.r[2] + .25f; nets(all, V(tmin(a.x, b.x) - r, tmin(a.y, b.y) - r, tmin(a.z, b.z) - r), V(tmax(a.x, b.x) + r, tmax(a.y, b.y) + r, tmax(a.z, b.z) + r), .040f, P, Q); emit(P, Q, i); }
    for (Vtx& q : g_hand.v) q.c[2] = 0;
}
struct Tone { const char* n; vec3 c; }; static const Tone TONES[] = { { "Porcelain", { .95f, .82f, .76f } }, { "Fair", { .92f, .745f, .655f } }, { "Peach", { .90f, .69f, .56f } }, { "Golden", { .84f, .62f, .45f } }, { "Olive", { .75f, .56f, .40f } }, { "Tan", { .69f, .475f, .335f } }, { "Bronze", { .59f, .385f, .26f } }, { "Brown", { .48f, .305f, .21f } }, { "Deep", { .37f, .235f, .165f } }, { "Ebony", { .265f, .17f, .125f } }, { "Vampire", { .80f, .78f, .80f } }, { "Goblin", { .47f, .62f, .30f } }, { "Water nymph", { .36f, .60f, .68f } }, { "Alien", { .62f, .52f, .82f } }, { "Statue", { .72f, .70f, .66f } } }; static const int NTONE = sizeof TONES / sizeof TONES[0];
struct HandAt { bool left; float lift; vec3 w(vec3 p) const { return V((left ? -p.x : p.x) * HS + (left ? -.55f : .55f), p.y * HS + lift, p.z * HS + 2.15f); } vec3 d(vec3 v) const { return left ? V(-v.x, v.y, v.z) : v; } };   // where the hand lies on the bench
static void drawHand(const HandAt& H, int tone) {
    const Tone& T = TONES[tone]; const vec3 c = T.c, red = tone >= 10 ? c * V(.86f, .86f, .90f) : V(c.x * 1.01f, c.y * .77f, c.z * .74f); const size_t at = F.world.size(); F.world.insert(F.world.end(), g_hand.v.begin(), g_hand.v.end());
    for (size_t i = at; i < F.world.size(); i++) { Vtx& q = F.world[i]; const vec3 p = H.w(V(q.x, q.y, q.z)); q.x = p.x; q.y = p.y; q.z = p.z; if (H.left) q.n[0] = -q.n[0]; const float r = q.c[0] / 255.f; const vec3 k = mix(c, red, r); q.c[0] = MB::un(k.x); q.c[1] = MB::un(k.y); q.c[2] = MB::un(k.z); }
}
