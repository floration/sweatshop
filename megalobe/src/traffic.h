// traffic.h - who else is on the road. City cars go from crossing to crossing, keep to the right, wait at the lights and behind each
// other; the interstate has eight lanes of its own; people walk up and down their block; parked cars wait along the curbs.
#pragma once
#include "models.h"

static const int DX[4] = { 0, 1, 0, -1 }, DZ[4] = { -1, 0, 1, 0 }; // north, east, south, west
static u32 carColor(u32 h) {
    static const u32 C[] = { 0xe8e8e4, 0xe8e8e4, 0x20242a, 0x20242a, 0x8c9196, 0xa8adb0, 0x8a1c18, 0x1f3f78, 0x31503c, 0xc8a03a, 0x5a2f20, 0x3a6f86 };
    return C[h % 12];
}
static int carKind(u32 h) { h %= 100; return h < 48 ? M_SEDAN : h < 66 ? M_PICKUP : h < 80 ? M_VAN : h < 93 ? M_SPORT : M_BUS; }

struct RoadCar { int mesh; u32 tint; int i, j, d, nd; float s, v; vec3 pos; float yaw; bool brake; };
struct FastCar { int mesh; u32 tint; float z, v; bool brake; };
struct Parked { int mesh; u32 tint; vec3 pos; float yaw; };
struct Walker { vec3 pos; float yaw; int mesh; u32 tint; };

struct Traffic {
    const City* C = 0;
    std::vector<RoadCar> car;
    std::vector<FastCar> fast[8];
    std::vector<Parked> parked[GZ][GX];
    std::vector<int> head, next;
    double t = 0;
    u32 r = 77;
    int honk = 0; // someone had to brake for the player
    static float laneX(int l) { float x = 4.05f + 3.6f * (l & 3); return HWY_X + (l < 4 ? x : -x); } // lanes 0-3 go north
    static constexpr float Z0 = -2400, Z1 = 6240;

    bool open(int i, int j, int d) const {
        if (d == 0) return j > 0 && C->open(true, i, j - 1);
        if (d == 2) return j < GZ && C->open(true, i, j);
        if (d == 3) return i > 0 && C->open(false, i - 1, j);
        return i < GX && C->open(false, i, j);
    }
    int edge(int i, int j, int d) const { return (j * (GX + 1) + i) * 4 + d; }
    int turnAt(int i, int j, int d) { // where to go on from here
        int o[4], n = 0;
        for (int k : { d, (d + 1) & 3, (d + 3) & 3 }) if (open(i, j, k)) { o[n++] = k; }
        if (!n) return (d + 2) & 3;
        if (o[0] == d && rnd01(r) < .62f) return d;
        return o[tmin(n - 1, (int)(rnd01(r) * n))];
    }
    static vec3 rightOf(int d) { return cross(V((float)DX[d], 0, (float)DZ[d]), UP); }
    void placeCar(RoadCar& c) const {
        const vec3 a = V((float)c.i * CELL, 0, (float)c.j * CELL), f = V((float)DX[c.d], 0, (float)DZ[c.d]), rt = rightOf(c.d) * 1.9f;
        if (c.s <= 90) { c.pos = a + f * c.s + rt; c.yaw = yawOf(f); return; }
        const vec3 e = a + f * CELL, g = V((float)DX[c.nd], 0, (float)DZ[c.nd]), rg = rightOf(c.nd) * 1.9f, A = e - f * 6 + rt, B = e + g * 6 + rg, M = c.nd == c.d ? (A + B) * .5f : c.nd == ((c.d + 2) & 3) ? e + f * 3 : e + rt + rg;
        const float u = clampf((c.s - 90) / 12, 0, 1);
        c.pos = A * ((1 - u) * (1 - u)) + M * (2 * u * (1 - u)) + B * (u * u);
        const vec3 v = (M - A) * (1 - u) + (B - M) * u;
        if (len(v) > .01f) c.yaw = yawOf(v);
    }
    bool green(int i, int j, int d) const { float p = (float)fmod(t + (i * 7 + j * 5) % 36, 36); return d & 1 ? p > 18 && p < 32 : p < 14; }
    u32 lamp(int i, int j, int d) const { float p = (float)fmod(t + (i * 7 + j * 5) % 36, 36); if (d & 1) p = fmodf(p + 18, 36); return p < 14 ? 0x20ff60 : p < 17 ? 0xffb020 : 0xff2818; }
    void start(const City& c, int n) {
        C = &c; r = 77 + c.seed * 31; car.clear(); t = 0;
        head.assign((GX + 1) * (GZ + 1) * 4, -1);
        while ((int)car.size() < n) {
            RoadCar k; k.i = (int)(rnd01(r) * (GX + .999f)); k.j = (int)(rnd01(r) * (GZ + .999f)); k.d = (int)(rnd01(r) * 3.999f);
            if (!open(k.i, k.j, k.d)) continue;
            k.s = 8 + 78 * rnd01(r); k.v = 8; k.brake = false; u32 h = hs((u32)car.size() + 5); k.mesh = carKind(h); k.tint = h % 9 == 0 ? 0xf0b020 : carColor(h >> 8);
            k.nd = turnAt(k.i + DX[k.d], k.j + DZ[k.d], k.d); placeCar(k); car.push_back(k);
        }
        for (int l = 0; l < 8; l++) { fast[l].clear(); float z = Z0; while (z < Z1 - 40) { u32 h = hs3(l, (u32)fast[l].size(), 4); FastCar f = { (h >> 4) % 100 < ((l & 3) > 1 ? 22u : 3u) ? M_TRUCK : carKind(h), carColor(h >> 8), z, 26, false }; fast[l].push_back(f); z += 22 + 60 * rnd01(r) * rnd01(r) + (f.mesh == M_TRUCK ? 14 : 0); } }
        for (int j = 0; j < GZ; j++) for (int i = 0; i < GX; i++) {
            auto& p = parked[j][i]; p.clear();
            for (int k = 0; k < 2; k++) { // along the west and the north side of the block
                if (!c.open(k == 0, i, j)) continue;
                for (int s = 0; s < 2; s++) for (int q = 0; q < 10; q++) {
                    u32 h = hs3(i * 91 + j * 7919, k * 40 + s * 20 + q, c.seed); if (h % 100 > 42) continue;
                    const float a = 17.6f + 6.5f * q, u = s ? 5.0f : -5.0f; Parked o; o.mesh = carKind(h >> 7) == M_BUS ? M_SEDAN : carKind(h >> 7); o.tint = carColor(h >> 15);
                    if (k == 0) o.pos = V(i * CELL + u, 0, j * CELL + a), o.yaw = s ? 0 : PI; else o.pos = V(i * CELL + a, 0, j * CELL + u), o.yaw = s ? PI / 2 : -PI / 2;
                    p.push_back(o);
                }
            }
            if (c.layer[j][i] == G_LOT) for (int row = 0; row < 8; row++) for (int q = 0; q < 24; q++) { u32 h = hs3(i * 91 + j * 7919, 500 + row * 30 + q, c.seed); if (h % 100 > 55) continue; Parked o = { h % 5 ? M_SEDAN : M_PICKUP, carColor(h >> 15), V(i * CELL + 14.4f + 2.75f * q, .25f, j * CELL + 10 + 19.0f * (row / 2) + (row & 1 ? 16.2f : 2.9f)), row & 1 ? 0 : PI }; p.push_back(o); }
        }
    }
    // the player is in the way at p (reach: how big), or not at all
    void tick(float dt, vec3 p, float reach, bool there) {
        t += dt; honk = 0;
        std::fill(head.begin(), head.end(), -1); next.assign(car.size(), -1);
        for (size_t i = 0; i < car.size(); i++) { int e = edge(car[i].i, car[i].j, car[i].d); next[i] = head[e]; head[e] = (int)i; }
        for (size_t i = 0; i < car.size(); i++) {
            RoadCar& c = car[i];
            const float half_ = c.mesh == M_BUS ? 5.8f : 2.4f; float gap = 200, want = c.mesh == M_BUS ? 11 : 13.5f;
            for (int k = head[edge(c.i, c.j, c.d)]; k >= 0; k = next[k]) if (k != (int)i && car[k].s > c.s) gap = tmin(gap, car[k].s - c.s - half_ - (car[k].mesh == M_BUS ? 5.8f : 2.4f));
            const int ti = c.i + DX[c.d], tj = c.j + DZ[c.d];
            if (c.s > 60) for (int k = head[edge(ti, tj, c.nd)]; k >= 0; k = next[k]) if (k != (int)i) gap = tmin(gap, car[k].s + CELL - c.s - half_ - (car[k].mesh == M_BUS ? 5.8f : 2.4f));
            if (c.s < 86 - half_ + 2.4f && !green(ti, tj, c.d)) gap = tmin(gap, 84 - half_ + 2.4f - c.s);
            if (c.s > 78 && c.nd != c.d) want = 6;
            if (there && fabsf(p.y - c.pos.y) < 3) { const vec3 d = p - c.pos, f = dirFrom(c.yaw, 0); const float a = dot(d, f), s = fabsf(dot(d, cross(f, UP))); if (a > 0 && a < 26 && s < 1.3f + reach) { float g = a - half_ - reach - 1; if (g < 4 && c.v > 1) honk++; gap = tmin(gap, g); } }
            const float safe = tmin(want, sqrtf(tmax(0.0f, gap - 1.2f) * 2 * 4.2f)); c.brake = safe < c.v - .3f;
            c.v = safe > c.v ? tmin(safe, c.v + 3.2f * dt) : tmax(safe, c.v - 9 * dt); c.s += c.v * dt;
            if (c.s >= 102) { c.i = ti; c.j = tj; c.d = c.nd; c.s -= CELL; c.nd = turnAt(c.i + DX[c.d], c.j + DZ[c.d], c.d); }
            placeCar(c);
        }
        for (int l = 0; l < 8; l++) {
            std::vector<FastCar>& q = fast[l]; const float dir = l < 4 ? -1.f : 1.f, x = laneX(l), top = 35.f - 3.2f * (l & 3), L = Z1 - Z0; const size_t n = q.size();
            for (size_t i = 0; i < n; i++) { // they stay in order for good
                FastCar &c = q[i], &o = q[(i + (l < 4 ? n - 1 : 1)) % n];
                float gap = fmodf((o.z - c.z) * dir + 2 * L, L) - (o.mesh == M_TRUCK ? 8 : 2.4f) - (c.mesh == M_TRUCK ? 8 : 2.4f);
                if (there && fabsf(p.y - DECK) < 3 && fabsf(p.x - x) < 1.4f + reach) { float g = (p.z - c.z) * dir; if (g > 0) { g -= 3.4f + reach + (c.mesh == M_TRUCK ? 6 : 0); if (g < 14 && c.v > 14) honk++; gap = tmin(gap, g); } }
                const float safe = tmin(top + 3 * hf(l, (u32)i, 9), tmin(tmax(0.0f, gap - 4) * .9f, sqrtf(tmax(0.0f, gap - 3) * 2 * 6))); c.brake = safe < c.v - .8f;
                c.v = safe > c.v ? tmin(safe, c.v + 3 * dt) : tmax(safe, c.v - 11 * dt);
            }
            for (FastCar& c : q) { c.z += c.v * dir * dt; if (c.z < Z0) c.z += L; if (c.z >= Z1) c.z -= L; }
        }
    }
    // person k of a block, right now. Nothing is remembered: they go up and down their side for ever
    static const int CROWD = 12;
    bool walker(int i, int j, int k, Walker& w) const {
        const u32 h = hs3(i + j * 64, k, 21); int s = h & 3;
        for (int q = 0; q < 4; q++, s = (s + 1) & 3) if (s == 0 ? C->open(true, i, j) : s == 1 ? C->open(false, i, j) : s == 2 ? C->open(true, i + 1, j) : C->open(false, i, j + 1)) break; else if (q == 3) return false;
        const float v = 1.05f + .6f * hf(h, 1, 1), L = 72, ph = (float)fmod(t * v + hf(h, 2, 2) * 2 * L, 2 * L), a = 12 + (ph < L ? ph : 2 * L - ph), in = 8.0f + 1.6f * hf(h, 3, 3); const bool back = ph >= L;
        w.pos = V(i * CELL + (s == 0 ? in : s == 2 ? CELL - in : a), .25f, j * CELL + (s == 1 ? in : s == 3 ? CELL - in : a)); w.yaw = s & 1 ? (back ? -PI / 2 : PI / 2) : (back ? 0 : PI);
        const bool lady = h >> 9 & 1, still = (h >> 10) % 9 == 0; if (still) { w.pos = V(i * CELL + (s == 0 ? in : s == 2 ? CELL - in : 20 + (h >> 14) % 50), .25f, j * CELL + (s == 1 ? in : s == 3 ? CELL - in : 20 + (h >> 14) % 50)); w.yaw = (h >> 20) * .01f; }
        w.mesh = (lady ? M_LADY : M_MAN) + (still ? 0 : ifloor((float)fmod(t * v * 1.7 + hf(h, 4, 4), 2.0)) + 1); w.tint = carColor(h >> 16) ^ ((h >> 3 & 31) * 0x040201); return true;
    }
};
